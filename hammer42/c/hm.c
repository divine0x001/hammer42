/*
 * hammer42 runtime: allocation tracker + fork-per-case harness.
 * Compiled WITHOUT hm_alloc.h, so malloc/free/read here are the real ones.
 */
#include "hm.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <stdint.h>
#include <sys/wait.h>
#if defined(__APPLE__)
# include <mach-o/dyld.h>
# include <mach-o/getsect.h>
#endif

#if defined(__GNUC__) || defined(__clang__)
# define HM_NOASAN __attribute__((no_sanitize_address))
#else
# define HM_NOASAN
#endif

/* ======================= allocation tracker ======================= */

#define HM_SLOTS (1u << 19)
#define HM_CANARY 16
#define HM_TOMB ((void *)1)
#define HM_POISON 65536   /* bytes poisoned per block: keeps huge BUFFER_SIZEs fast */

typedef struct s_blk { void *p; size_t n; } t_blk;

static t_blk	g_tab[HM_SLOTS];
static size_t	g_live, g_live_bytes, g_calls, g_last_req, g_bad_free;
static size_t	g_fail_at, g_fail_from;
static size_t	g_rd_calls, g_rd_bytes, g_rd_fail_at;
#define HM_USED_MAX 65536
static unsigned	g_used[HM_USED_MAX]; /* slots filled since the last reset */
static size_t	g_nused;
static int		g_used_ovf;          /* too many: reset/scan the whole table */
static char		g_bad_msg[256];
static char		g_ovf_msg[256];

static size_t	slot_of(const void *p)
{
	uintptr_t x = (uintptr_t)p;
	x ^= x >> 17; x *= 0x9E3779B97F4A7C15ull; x ^= x >> 29;
	return (size_t)(x & (HM_SLOTS - 1));
}

static void	canary_set(unsigned char *p, size_t n)
{
	memset(p + n, 0xCA, HM_CANARY);
}

static int	canary_ok(const unsigned char *p, size_t n)
{
	for (size_t i = 0; i < HM_CANARY; i++)
		if (p[n + i] != 0xCA)
			return (0);
	return (1);
}

static void	note_overflow(size_t n)
{
	if (!g_ovf_msg[0])
		snprintf(g_ovf_msg, sizeof g_ovf_msg,
			"heap overflow: wrote past the end of a %zu-byte block", n);
}

static void	tab_put(void *p, size_t n)
{
	size_t i = slot_of(p);
	while (g_tab[i].p && g_tab[i].p != HM_TOMB)
		i = (i + 1) & (HM_SLOTS - 1);
	g_tab[i].p = p;
	g_tab[i].n = n;
	if (g_nused < HM_USED_MAX)
		g_used[g_nused++] = (unsigned)i;
	else
		g_used_ovf = 1;
	g_live++;
	g_live_bytes += n;
}

static t_blk	*tab_find(const void *p)
{
	size_t i = slot_of(p);
	size_t probes = 0;
	while (g_tab[i].p && probes++ < HM_SLOTS)
	{
		if (g_tab[i].p == p)
			return (&g_tab[i]);
		i = (i + 1) & (HM_SLOTS - 1);
	}
	return (NULL);
}

static int	should_fail(void)
{
	g_calls++;
	if (g_fail_at && g_calls == g_fail_at)
		return (1);
	if (g_fail_from && g_calls >= g_fail_from)
		return (1);
	return (0);
}

static void	*track_alloc(size_t n, int zero)
{
	unsigned char *p;

	g_last_req = n;
	if (should_fail())
		return (NULL);
	if (n > SIZE_MAX - HM_CANARY - 1)
		return (NULL);
	p = malloc(n + HM_CANARY + 1);
	if (!p)
		return (NULL);
	if (zero)
		memset(p, 0, n);
	else                             /* garbage: catches missing '\0' */
		memset(p, 0xBE, n < HM_POISON ? n : HM_POISON);
	canary_set(p, n);
	tab_put(p, n);
	return (p);
}

void	*hm_malloc(size_t n) { return (track_alloc(n, 0)); }

void	*hm_calloc(size_t c, size_t s)
{
	if (s && c > SIZE_MAX / s)
	{
		g_last_req = SIZE_MAX;
		should_fail();
		return (NULL);
	}
	return (track_alloc(c * s, 1));
}

void	hm_free(void *p)
{
	t_blk *b;

	if (!p)
		return ;
	b = tab_find(p);
	if (!b)
	{
		g_bad_free++;
		if (!g_bad_msg[0])
			snprintf(g_bad_msg, sizeof g_bad_msg,
				"invalid or double free(%p)", p);
		return ;
	}
	if (!canary_ok(p, b->n))
		note_overflow(b->n);
	memset(p, 0xDF, b->n < HM_POISON ? b->n : HM_POISON);   /* catches use-after-free */
	g_live--;
	g_live_bytes -= b->n;
	b->p = HM_TOMB;
	free(p);
}

void	*hm_realloc(void *p, size_t n)
{
	t_blk	*b;
	void	*q;

	if (!p)
		return (hm_malloc(n));
	b = tab_find(p);
	if (!b)
	{
		g_bad_free++;
		return (NULL);
	}
	q = hm_malloc(n);
	if (!q)
		return (NULL);
	memcpy(q, p, b->n < n ? b->n : n);
	hm_free(p);
	return (q);
}

ssize_t	hm_read(int fd, void *buf, size_t n)
{
	ssize_t r;

	g_rd_calls++;
	if (g_rd_fail_at && g_rd_calls == g_rd_fail_at)
	{
		errno = EIO;
		return (-1);
	}
	r = read(fd, buf, n);
	if (r > 0)
		g_rd_bytes += (size_t)r;
	return (r);
}

void	hm_reset(void)
{
	if (g_used_ovf)
		memset(g_tab, 0, sizeof g_tab);
	else
		for (size_t k = 0; k < g_nused; k++)
			g_tab[g_used[k]].p = NULL;
	g_nused = 0;
	g_used_ovf = 0;
	g_live = g_live_bytes = g_calls = g_last_req = g_bad_free = 0;
	g_fail_at = g_fail_from = 0;
	g_rd_calls = g_rd_bytes = g_rd_fail_at = 0;
	g_bad_msg[0] = g_ovf_msg[0] = 0;
}

size_t	hm_live_count(void) { return (g_live); }
size_t	hm_live_bytes(void) { return (g_live_bytes); }
size_t	hm_alloc_calls(void) { return (g_calls); }
size_t	hm_last_request(void) { return (g_last_req); }
void	hm_fail_at(size_t n) { g_fail_at = n; g_calls = 0; }
void	hm_fail_from(size_t n) { g_fail_from = n; g_calls = 0; }
size_t	hm_bad_frees(void) { return (g_bad_free); }
size_t	hm_read_calls(void) { return (g_rd_calls); }
size_t	hm_read_bytes(void) { return (g_rd_bytes); }
void	hm_read_fail_at(size_t n) { g_rd_fail_at = n; g_rd_calls = 0; }

/* ---- "still reachable": live blocks pointed to by static/global variables ----
 * Like valgrind: a block is reachable if a pointer to it (or into it) sits in
 * the program's static data (.data/.bss), directly or through other reachable
 * blocks. A GNL that keeps its static stash after EOF is not leaking. */

typedef struct s_rb { uintptr_t lo, hi; int mark; } t_rb;

static t_rb	*g_rb;
static size_t	g_nrb;

static int	rb_cmp(const void *a, const void *b)
{
	uintptr_t x = ((const t_rb *)a)->lo, y = ((const t_rb *)b)->lo;
	return (x < y ? -1 : x > y);
}

static t_rb	*rb_find(uintptr_t v)
{
	size_t lo = 0, hi = g_nrb;

	while (lo < hi)
	{
		size_t mid = (lo + hi) / 2;
		if (v < g_rb[mid].lo)
			hi = mid;
		else if (v >= g_rb[mid].hi)
			lo = mid + 1;
		else
			return (&g_rb[mid]);
	}
	return (NULL);
}

/* scan [from, to) for pointers into live blocks; skip the tracker's own tables */
HM_NOASAN static void	rb_scan(const char *from, const char *to)
{
	const char *skip_lo = (const char *)g_tab, *skip_hi = (const char *)(g_tab + HM_SLOTS);
	const char *skip2_lo = (const char *)g_used, *skip2_hi = (const char *)(g_used + HM_USED_MAX);
	uintptr_t	a = ((uintptr_t)from + sizeof(void *) - 1) & ~(uintptr_t)(sizeof(void *) - 1);

	for (; a + sizeof(void *) <= (uintptr_t)to; a += sizeof(void *))
	{
		const char *c = (const char *)a;
		if ((c >= skip_lo && c < skip_hi) || (c >= skip2_lo && c < skip2_hi))
			continue ;
		t_rb *b = rb_find(*(const uintptr_t *)a);
		if (b && !b->mark)
			b->mark = 1;
	}
}

#if !defined(__APPLE__)
extern char	__data_start[] __attribute__((weak));
extern char	_end[] __attribute__((weak));
#endif

static void	rb_scan_statics(void)
{
#if defined(__APPLE__)
	const struct mach_header_64	*mh = (const struct mach_header_64 *)_dyld_get_image_header(0);
	const char	*segs[] = {"__DATA", "__DATA_DIRTY", NULL};

	for (int i = 0; mh && segs[i]; i++)
	{
		unsigned long	size = 0;
		uint8_t			*p = getsegmentdata(mh, segs[i], &size);
		if (p && size)
			rb_scan((const char *)p, (const char *)p + size);
	}
#else
	if (__data_start && _end && _end > __data_start)
		rb_scan(__data_start, _end);
#endif
}

/* Number of live blocks still reachable from static data (bytes in *nbytes). */
size_t	hm_reachable(size_t *nbytes)
{
	size_t	n = 0, k = 0, bytes = 0;
	int		grew = 1;

	if (nbytes)
		*nbytes = 0;
	if (!g_live)
		return (0);
	g_rb = malloc(sizeof(t_rb) * g_live);
	if (!g_rb)
		return (0);
	for (size_t i = 0; i < HM_SLOTS && k < g_live; i++)
		if (g_tab[i].p && g_tab[i].p != HM_TOMB)
		{
			g_rb[k].lo = (uintptr_t)g_tab[i].p;
			g_rb[k].hi = (uintptr_t)g_tab[i].p + (g_tab[i].n ? g_tab[i].n : 1);
			g_rb[k++].mark = 0;
		}
	g_nrb = k;
	qsort(g_rb, g_nrb, sizeof(t_rb), rb_cmp);
	rb_scan_statics();
	while (grew)                         /* blocks reachable through reachable blocks */
	{
		grew = 0;
		for (size_t i = 0; i < g_nrb; i++)
			if (g_rb[i].mark == 1)
			{
				g_rb[i].mark = 2;
				rb_scan((const char *)g_rb[i].lo, (const char *)g_rb[i].hi);
				grew = 1;
			}
	}
	for (size_t i = 0; i < g_nrb; i++)
		if (g_rb[i].mark)
		{
			n++;
			bytes += (size_t)(g_rb[i].hi - g_rb[i].lo);
		}
	free(g_rb);
	g_rb = NULL;
	g_nrb = 0;
	if (nbytes)
		*nbytes = bytes;
	return (n);
}

long	hm_size_of(const void *p)
{
	t_blk *b = p ? tab_find(p) : NULL;
	return (b ? (long)b->n : -1);
}

static void	scan_live_overflows(void)
{
	size_t	n = g_used_ovf ? HM_SLOTS : g_nused;

	if (!g_live)
		return ;
	for (size_t k = 0; k < n; k++)
	{
		t_blk *b = &g_tab[g_used_ovf ? k : g_used[k]];
		if (b->p && b->p != HM_TOMB && !canary_ok(b->p, b->n))
			note_overflow(b->n);
	}
}

/* ============================ harness ============================ */
/*
 * hm_init() turns the process into a supervisor that forks ONE worker; the
 * worker runs every case in a row (under macOS AddressSanitizer a fork costs
 * ~70 ms, so a fork per case is far too slow for thousands of cases). The
 * worker announces each case on a control pipe ("B" begin, "E" end, "D"
 * done). If it dies inside a case (signal, ASan report, alarm, exit()), the
 * supervisor reports that case and forks a fresh worker that skips every case
 * up to and including it.
 */

static const char	*g_group = "";
static const char	*g_title = "";
static const char	*g_filter;
static int			g_status;       /* 0 ok, 1 warn, 2 ko, 3 leak */
static char			g_detail[1024];
static int			g_leakcheck;
static int			g_timeout = 10;
static long			g_idx, g_skip;
static int			g_ctl = -1;

static size_t	put_field(char *line, size_t k, size_t cap, const char *s)
{
	line[k++] = '\t';
	for (; *s && k < cap - 2; s++)
		line[k++] = (*s == '\t' || *s == '\n' || *s == '\r') ? ' ' : *s;
	return (k);
}

static void	emit(const char *status, const char *group, const char *title,
				const char *detail)
{
	char	line[2048];
	size_t	k = 0;

	line[k++] = 'R';
	k = put_field(line, k, sizeof line, status);
	k = put_field(line, k, sizeof line, group);
	k = put_field(line, k, sizeof line, title);
	k = put_field(line, k, sizeof line, detail);
	line[k++] = '\n';
	(void)!write(1, line, k);
}

static void	ctl(char kind)
{
	char	line[2048];
	size_t	k;

	if (g_ctl < 0)
		return ;
	k = (size_t)snprintf(line, 64, "%c\t%ld", kind, g_idx);
	k = put_field(line, k, sizeof line, g_group);
	k = put_field(line, k, sizeof line, g_title);
	line[k++] = '\n';
	(void)!write(g_ctl, line, k);
}

static void	asan_summary(FILE *f, char *out, size_t cap)
{
	char line[512];

	out[0] = 0;
	if (!f)
		return ;
	rewind(f);
	while (fgets(line, sizeof line, f))
	{
		char *s = strstr(line, "ERROR: AddressSanitizer: ");
		if (!s)
			s = strstr(line, "SUMMARY: AddressSanitizer: ");
		if (s)
		{
			s = strstr(s, "Sanitizer: ") + 11;
			s[strcspn(s, "\n")] = 0;
			snprintf(out, cap, "AddressSanitizer: %s", s);
			if (strstr(line, "ERROR:"))
				return ;
		}
	}
}

static void	report_death(int st, FILE *errf, const char *group, const char *title)
{
	char	asan[400];
	char	msg[600];

	asan_summary(errf, asan, sizeof asan);
	if (WIFSIGNALED(st) && WTERMSIG(st) == SIGALRM)
		emit("TIMEOUT", group, title, "no answer after timeout (infinite loop?)");
	else if (asan[0])
		emit("CRASH", group, title, asan);
	else if (WIFSIGNALED(st))
	{
		snprintf(msg, sizeof msg, "killed by signal %d (%s)",
			WTERMSIG(st), strsignal(WTERMSIG(st)));
		emit("CRASH", group, title, msg);
	}
	else
	{
		snprintf(msg, sizeof msg, "process exited with code %d (exit() called?)",
			WEXITSTATUS(st));
		emit("CRASH", group, title, msg);
	}
}

/* Returns only in a worker. */
static void	supervise(void)
{
	for (;;)
	{
		int		pfd[2];
		int		st;
		FILE	*errf = tmpfile();
		pid_t	pid;
		char	line[2048], group[256] = "?", title[1024] = "?";
		int		open_case = 0, done = 0;
		long	idx = g_skip;

		if (pipe(pfd) < 0 || (pid = fork()) < 0)
		{
			perror("hammer42: pipe/fork");
			exit(2);
		}
		if (pid == 0)
		{
			close(pfd[0]);
			g_ctl = pfd[1];
			if (errf)
				dup2(fileno(errf), 2);
			signal(SIGPIPE, SIG_IGN);
			return ;
		}
		close(pfd[1]);
		FILE *in = fdopen(pfd[0], "r");
		while (in && fgets(line, sizeof line, in))
		{
			char *f[4] = {line, NULL, NULL, NULL};
			line[strcspn(line, "\n")] = 0;
			for (int i = 1; i < 4 && f[i - 1]; i++)
				if ((f[i] = strchr(f[i - 1], '\t')))
					*f[i]++ = 0;
			if (line[0] == 'B' && f[3])
			{
				idx = atol(f[1]);
				snprintf(group, sizeof group, "%s", f[2]);
				snprintf(title, sizeof title, "%s", f[3]);
				open_case = 1;
			}
			else if (line[0] == 'E')
				open_case = 0;
			else if (line[0] == 'D')
				done = 1;
		}
		if (in)
			fclose(in);
		while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
			;
		if (done && WIFEXITED(st))
			exit(WEXITSTATUS(st));
		if (!open_case)
		{
			report_death(st, errf, group, "test program died outside a case");
			exit(1);
		}
		report_death(st, errf, group, title);
		if (errf)
			fclose(errf);
		g_skip = idx;                    /* resume right after the dead case */
	}
}

void	hm_init(int argc, char **argv)
{
	const char *t = getenv("HM_TIMEOUT");

	g_filter = argc > 1 ? argv[1] : NULL;
	if (t && atoi(t) > 0)
		g_timeout = atoi(t);
	setvbuf(stdout, NULL, _IONBF, 0);
	supervise();
}

int	hm_group(const char *name)
{
	g_group = name;
	return (!g_filter || strcmp(g_filter, name) == 0);
}

static void	set_detail(int level, const char *fmt, va_list ap)
{
	if (level < g_status || (level == g_status && g_detail[0]))
		return ;
	g_status = level;
	vsnprintf(g_detail, sizeof g_detail, fmt, ap);
}

void	hm_fail(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	set_detail(2, fmt, ap);
	va_end(ap);
}

void	hm_warn(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	set_detail(1, fmt, ap);
	va_end(ap);
}

int		hm_failed(void) { return (g_status == 2); }
void	hm_no_leak_check(void) { g_leakcheck = 0; }

int	hm_case_begin(const char *title)
{
	if (++g_idx <= g_skip)
		return (0);
	g_title = title;
	ctl('B');
	hm_reset();
	g_status = 0;
	g_detail[0] = 0;
	g_leakcheck = 1;
	alarm((unsigned)g_timeout);
	return (1);
}

int	hm_case_end(void)
{
	char		buf[1024];
	const char	*st;

	alarm(0);
	g_fail_at = g_fail_from = g_rd_fail_at = 0;
	scan_live_overflows();
	if (g_ovf_msg[0])
		hm_fail("%s", g_ovf_msg);
	if (g_bad_free)
		hm_fail("%s", g_bad_msg);
	if (g_leakcheck && g_live && g_status < 2)
	{
		snprintf(buf, sizeof buf, "memory leak: %zu block(s), %zu byte(s) never freed",
			g_live, g_live_bytes);
		g_status = 3;
		snprintf(g_detail, sizeof g_detail, "%s", buf);
	}
	st = g_status == 0 ? "OK" : g_status == 1 ? "WARN" : g_status == 2 ? "KO" : "LEAK";
	emit(st, g_group, g_title, g_detail);
	ctl('E');
	g_status = 0;
	g_detail[0] = 0;
	return (0);
}

int	hm_finish(void)
{
	ctl('D');
	return (0);
}

/* ============================ helpers ============================ */

const char	*hm_fmt(const char *fmt, ...)
{
	static char	ring[8][512];
	static int	r;
	char		*o = ring[r++ & 7];
	va_list		ap;

	va_start(ap, fmt);
	vsnprintf(o, sizeof ring[0], fmt, ap);
	va_end(ap);
	return (o);
}

const char	*hm_reprn(const char *s, size_t n)
{
	static char	ring[8][200];
	static int	r;
	char		*o;
	size_t		k = 0;

	if (!s)
		return ("NULL");
	o = ring[r++ & 7];
	o[k++] = '"';
	for (size_t i = 0; i < n && k < 180; i++)
	{
		unsigned char c = (unsigned char)s[i];
		if (c == '\n') { o[k++] = '\\'; o[k++] = 'n'; }
		else if (c == '\t') { o[k++] = '\\'; o[k++] = 't'; }
		else if (c == '"' || c == '\\') { o[k++] = '\\'; o[k++] = (char)c; }
		else if (c < 32 || c >= 127) k += (size_t)snprintf(o + k, 8, "\\x%02x", c);
		else o[k++] = (char)c;
	}
	if (k >= 180)
	{
		memcpy(o + k, "...", 3);
		k += 3;
	}
	o[k++] = '"';
	o[k] = 0;
	return (o);
}

const char	*hm_repr(const char *s)
{
	return (s ? hm_reprn(s, strlen(s)) : "NULL");
}

int	hm_capture_begin(int fd)
{
	FILE	*f = tmpfile();
	int		saved;

	if (!f)
		return (-1);
	fflush(NULL);
	saved = dup(fd);
	dup2(fileno(f), fd);
	/* token encodes: saved fd, a dup of the tmpfile fd, and the target fd */
	saved = saved | (dup(fileno(f)) << 10) | (fd << 20);
	fclose(f);
	return (saved);
}

size_t	hm_capture_end(int token, char *buf, size_t cap)
{
	int		saved = token & 0x3ff;
	int		tmp = (token >> 10) & 0x3ff;
	int		fd = (token >> 20) & 0x3ff;
	size_t	n = 0;
	ssize_t	r;

	if (token < 0)
		return (0);
	fflush(NULL);
	dup2(saved, fd);
	close(saved);
	lseek(tmp, 0, SEEK_SET);
	while (n < cap && (r = read(tmp, buf + n, cap - n)) > 0)
		n += (size_t)r;
	close(tmp);
	return (n);
}

static unsigned	g_seed = 42;

void		hm_srand(unsigned seed) { g_seed = seed ? seed : 1; }

unsigned	hm_rand(void)
{
	g_seed ^= g_seed << 13;
	g_seed ^= g_seed >> 17;
	g_seed ^= g_seed << 5;
	return (g_seed);
}

/* "(nil)" (glibc) and "0x0" (macOS) are both a valid printf of a NULL %p. */
static size_t	nil_norm(const char *in, size_t n, char *out, size_t cap)
{
	size_t k = 0;

	for (size_t i = 0; i < n && k + 3 < cap; )
	{
		if (i + 5 <= n && memcmp(in + i, "(nil)", 5) == 0)
		{
			memcpy(out + k, "0x0", 3);
			k += 3;
			i += 5;
		}
		else
			out[k++] = in[i++];
	}
	return (k);
}

int	hm_nil_equiv(const char *got, size_t gn, const char *want, size_t wn)
{
	static char a[1 << 17], b[1 << 17];
	size_t na = nil_norm(got, gn, a, sizeof a);
	size_t nb = nil_norm(want, wn, b, sizeof b);

	return (na == nb && memcmp(a, b, na) == 0);
}
