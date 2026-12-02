/*
 * hammer42 test harness API (used by the generated / bundled test files).
 *
 * Every CASE runs in its own forked child: a segfault, abort, infinite loop
 * or AddressSanitizer report only kills that case. The child reports one
 * line on stdout:  R<TAB>STATUS<TAB>group<TAB>title<TAB>detail
 * At the end of each case the tracker verifies: no leak, no invalid/double
 * free, no write past the end of any heap block.
 */
#ifndef HM_H
# define HM_H

# include <stddef.h>
# include <sys/types.h>

/* ---- allocation tracker ---- */
void		hm_reset(void);
size_t		hm_live_count(void);
size_t		hm_live_bytes(void);
long		hm_size_of(const void *p);   /* -1 if not a live tracked block */
size_t		hm_alloc_calls(void);
size_t		hm_last_request(void);       /* size of the last malloc request */
void		hm_fail_at(size_t n);        /* fail the n-th allocation (1-based), 0 = never */
void		hm_fail_from(size_t n);      /* fail every allocation >= n, 0 = never */
size_t		hm_bad_frees(void);
size_t		hm_reachable(size_t *nbytes);   /* live blocks still pointed to by static data */

/* ---- read() wrapper (HM_WRAP_READ) ---- */
size_t		hm_read_calls(void);
size_t		hm_read_bytes(void);
void		hm_read_fail_at(size_t n);   /* n-th read() returns -1 */

/* ---- cases ---- */
void		hm_init(int argc, char **argv);
int			hm_group(const char *name);  /* returns 0 if the group is filtered out */
int			hm_case_begin(const char *title);
int			hm_case_end(void);
void		hm_fail(const char *fmt, ...);
void		hm_warn(const char *fmt, ...);
void		hm_no_leak_check(void);
int			hm_failed(void);
int			hm_finish(void);

/* ---- helpers ---- */
const char	*hm_fmt(const char *fmt, ...);             /* formatted title (ring of 8) */
const char	*hm_repr(const char *s);                 /* quoted, escaped, truncated */
const char	*hm_reprn(const char *s, size_t n);
int			hm_capture_begin(int fd);                /* redirect fd into a tmpfile */
size_t		hm_capture_end(int token, char *buf, size_t cap);
unsigned	hm_rand(void);
int			hm_nil_equiv(const char *got, size_t gn, const char *want, size_t wn);
void		hm_srand(unsigned seed);

# define CASE(title) for (int hm__c = hm_case_begin(title); hm__c; hm__c = hm_case_end())
# define CHECK(cond, ...) do { if (!(cond)) hm_fail(__VA_ARGS__); } while (0)
# define WCHECK(cond, ...) do { if (!(cond)) hm_warn(__VA_ARGS__); } while (0)
# define SIGN(x) (((x) > 0) - ((x) < 0))

#endif
