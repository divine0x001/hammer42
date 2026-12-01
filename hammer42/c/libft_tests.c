/*
 * hammer42 - libft tests (42 Next subject: Part 1 libc, Part 2 additional,
 * Part 3 linked lists). Built with -DHAS_ft_xxx for every function found in
 * the student's objects, so a missing function never breaks the build.
 */
#include "libft.h"
#include "hm.h"
#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>

static int	g_fuzz = 20000;   /* HM_FUZZ */
#define FUZZ g_fuzz

/* ---------------------------- references ---------------------------- */

static size_t	ref_strlcpy(char *d, const char *s, size_t n)
{
	size_t l = strlen(s);
	if (n)
	{
		size_t c = l < n - 1 ? l : n - 1;
		memcpy(d, s, c);
		d[c] = 0;
	}
	return (l);
}

static size_t	ref_strlcat(char *d, const char *s, size_t n)
{
	size_t dl = 0, sl = strlen(s);
	while (dl < n && d[dl])
		dl++;
	if (dl == n)
		return (n + sl);
	ref_strlcpy(d + dl, s, n - dl);
	return (dl + sl);
}

static const char	*ref_strnstr(const char *h, const char *nd, size_t len)
{
	size_t nl = strlen(nd);
	if (!nl)
		return (h);
	for (size_t i = 0; h[i] && i + nl <= len; i++)
		if (strncmp(h + i, nd, nl) == 0)
			return (h + i);
	return (NULL);
}

static void	rand_str(char *buf, size_t n, const char *alpha)
{
	size_t al = strlen(alpha);
	for (size_t i = 0; i < n; i++)
		buf[i] = alpha[hm_rand() % al];
	buf[n] = 0;
}

static void	rand_bytes(unsigned char *buf, size_t n)
{
	for (size_t i = 0; i < n; i++)
		buf[i] = (unsigned char)hm_rand();
}


/* extra coverage, defined in libft_more.inc */
#if defined(HAS_ft_isalpha)
static void	more_ft_isalpha(void);
#endif
#if defined(HAS_ft_isdigit)
static void	more_ft_isdigit(void);
#endif
#if defined(HAS_ft_isalnum)
static void	more_ft_isalnum(void);
#endif
#if defined(HAS_ft_isascii)
static void	more_ft_isascii(void);
#endif
#if defined(HAS_ft_isprint)
static void	more_ft_isprint(void);
#endif
#if defined(HAS_ft_toupper)
static void	more_ft_toupper(void);
#endif
#if defined(HAS_ft_tolower)
static void	more_ft_tolower(void);
#endif
#if defined(HAS_ft_strlen)
static void	more_ft_strlen(void);
#endif
#if defined(HAS_ft_memset)
static void	more_ft_memset(void);
#endif
#if defined(HAS_ft_bzero)
static void	more_ft_bzero(void);
#endif
#if defined(HAS_ft_memcpy)
static void	more_ft_memcpy(void);
#endif
#if defined(HAS_ft_memmove)
static void	more_ft_memmove(void);
#endif
#if defined(HAS_ft_memchr)
static void	more_ft_memchr(void);
#endif
#if defined(HAS_ft_memcmp)
static void	more_ft_memcmp(void);
#endif
#if defined(HAS_ft_strlcpy)
static void	more_ft_strlcpy(void);
#endif
#if defined(HAS_ft_strlcat)
static void	more_ft_strlcat(void);
#endif
#if defined(HAS_ft_strchr)
static void	more_ft_strchr(void);
#endif
#if defined(HAS_ft_strrchr)
static void	more_ft_strrchr(void);
#endif
#if defined(HAS_ft_strncmp)
static void	more_ft_strncmp(void);
#endif
#if defined(HAS_ft_strnstr)
static void	more_ft_strnstr(void);
#endif
#if defined(HAS_ft_atoi)
static void	more_ft_atoi(void);
#endif
#if defined(HAS_ft_calloc)
static void	more_ft_calloc(void);
#endif
#if defined(HAS_ft_strdup)
static void	more_ft_strdup(void);
#endif
#if defined(HAS_ft_substr)
static void	more_ft_substr(void);
#endif
#if defined(HAS_ft_strjoin)
static void	more_ft_strjoin(void);
#endif
#if defined(HAS_ft_strtrim)
static void	more_ft_strtrim(void);
#endif
#if defined(HAS_ft_split)
static void	more_ft_split(void);
#endif
#if defined(HAS_ft_itoa)
static void	more_ft_itoa(void);
#endif
#if defined(HAS_ft_strmapi)
static void	more_ft_strmapi(void);
#endif
#if defined(HAS_ft_striteri)
static void	more_ft_striteri(void);
#endif
#if defined(HAS_ft_putchar_fd)
static void	more_ft_putchar_fd(void);
#endif
#if defined(HAS_ft_putstr_fd)
static void	more_ft_putstr_fd(void);
#endif
#if defined(HAS_ft_putendl_fd)
static void	more_ft_putendl_fd(void);
#endif
#if defined(HAS_ft_putnbr_fd)
static void	more_ft_putnbr_fd(void);
#endif
#if defined(HAS_ft_lstnew)
static void	more_ft_lstnew(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstadd_front) && defined(HAS_ft_lstsize) && defined(HAS_ft_lstlast) && defined(HAS_ft_lstadd_back)
static void	more_ft_lstadd_front(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstadd_front) && defined(HAS_ft_lstsize) && defined(HAS_ft_lstlast) && defined(HAS_ft_lstadd_back)
static void	more_ft_lstsize(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstadd_front) && defined(HAS_ft_lstsize) && defined(HAS_ft_lstlast) && defined(HAS_ft_lstadd_back)
static void	more_ft_lstlast(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstadd_front) && defined(HAS_ft_lstsize) && defined(HAS_ft_lstlast) && defined(HAS_ft_lstadd_back)
static void	more_ft_lstadd_back(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstdelone) && defined(HAS_ft_lstclear)
static void	more_ft_lstdelone(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstdelone) && defined(HAS_ft_lstclear)
static void	more_ft_lstclear(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstiter)
static void	more_ft_lstiter(void);
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstmap) && defined(HAS_ft_lstclear)
static void	more_ft_lstmap(void);
#endif

/* ------------------------------- Part 1 ------------------------------ */

#define TEST_IS(NAME, REF) \
	if (hm_group(#NAME)) { \
		CASE("every char -1..255 vs libc, result must be exactly 1 or 0") { \
			for (int c = -1; c <= 255; c++) { \
				int got = NAME(c), want = REF(c) ? 1 : 0; \
				if (got != want) { \
					hm_fail("%s(%d) returned %d, expected %d", #NAME, c, got, want); \
					break; } } } \
		CASE("[UB] out of range values (256..1000, INT_MIN, INT_MAX) return 0") { \
			int vals[] = {256, 300, 1000, 'a' + 256, INT_MAX, INT_MIN, -2, -129}; \
			for (size_t i = 0; i < sizeof vals / sizeof *vals; i++) \
				if (NAME(vals[i]) != 0) \
					hm_warn("%s(%d) returned %d (libc returns 0; out of range is UB)", \
						#NAME, vals[i], NAME(vals[i])); } }

static int	ref_isascii(int c) { return (c >= 0 && c <= 127); }

static void	part1_chars(void)
{
#ifdef HAS_ft_isalpha
	TEST_IS(ft_isalpha, isalpha)
	if (hm_group("ft_isalpha")) more_ft_isalpha();
#endif
#ifdef HAS_ft_isdigit
	TEST_IS(ft_isdigit, isdigit)
	if (hm_group("ft_isdigit")) more_ft_isdigit();
#endif
#ifdef HAS_ft_isalnum
	TEST_IS(ft_isalnum, isalnum)
	if (hm_group("ft_isalnum")) more_ft_isalnum();
#endif
#ifdef HAS_ft_isascii
	if (hm_group("ft_isascii")) {
		CASE("every value -300..300 vs isascii, exactly 1 or 0") {
			for (int c = -300; c <= 300; c++)
				if (ft_isascii(c) != (ref_isascii(c) ? 1 : 0)) {
					hm_fail("ft_isascii(%d) returned %d", c, ft_isascii(c));
					break;
				}
		}
		more_ft_isascii();
	}
#endif
#ifdef HAS_ft_isprint
	TEST_IS(ft_isprint, isprint)
	if (hm_group("ft_isprint")) more_ft_isprint();
#endif
#ifdef HAS_ft_toupper
	if (hm_group("ft_toupper")) {
		CASE("every char -1..255 vs libc") {
			for (int c = -1; c <= 255; c++)
				if (ft_toupper(c) != toupper(c)) {
					hm_fail("ft_toupper(%d) = %d, expected %d", c, ft_toupper(c), toupper(c));
					break;
				}
		}
		CASE("out of range values are returned unchanged") {
			int v[] = {256, 'a' + 256, 1000, -2, INT_MIN, INT_MAX};
			for (size_t i = 0; i < 6; i++)
				CHECK(ft_toupper(v[i]) == v[i], "ft_toupper(%d) = %d, expected %d", v[i], ft_toupper(v[i]), v[i]);
		}
		more_ft_toupper();
	}
#endif
#ifdef HAS_ft_tolower
	if (hm_group("ft_tolower")) {
		CASE("every char -1..255 vs libc") {
			for (int c = -1; c <= 255; c++)
				if (ft_tolower(c) != tolower(c)) {
					hm_fail("ft_tolower(%d) = %d, expected %d", c, ft_tolower(c), tolower(c));
					break;
				}
		}
		CASE("out of range values are returned unchanged") {
			int v[] = {256, 'A' + 256, 1000, -2, INT_MIN, INT_MAX};
			for (size_t i = 0; i < 6; i++)
				CHECK(ft_tolower(v[i]) == v[i], "ft_tolower(%d) = %d, expected %d", v[i], ft_tolower(v[i]), v[i]);
		}
		more_ft_tolower();
	}
#endif
}

static void	part1_mem(void)
{
	static unsigned char a[4096 + 64], b[4096 + 64];

#ifdef HAS_ft_strlen
	if (hm_group("ft_strlen")) {
		CASE("empty, 1 char, classic strings") {
			const char *t[] = {"", "a", "hello", "hello\0world", "\t\n\v", "\xff\x80"};
			for (size_t i = 0; i < 6; i++)
				CHECK(ft_strlen(t[i]) == strlen(t[i]), "ft_strlen(%s) = %zu, expected %zu",
					hm_repr(t[i]), ft_strlen(t[i]), strlen(t[i]));
		}
		CASE("1 MB string") {
			char *s = malloc(1 << 20);
			memset(s, 'x', (1 << 20) - 1);
			s[(1 << 20) - 1] = 0;
			CHECK(ft_strlen(s) == (1 << 20) - 1, "wrong length on 1 MB string: %zu", ft_strlen(s));
			free(s);
		}
		CASE(hm_fmt("fuzz: %d random lengths and offsets", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				size_t n = hm_rand() % 300, off = hm_rand() % 16;
				memset(a, 'q', sizeof a);
				a[off + n] = 0;
				CHECK(ft_strlen((char *)a + off) == n, "ft_strlen returned %zu, expected %zu", ft_strlen((char *)a + off), n);
			}
		}
		more_ft_strlen();
	}
#endif
#ifdef HAS_ft_memset
	if (hm_group("ft_memset")) {
		CASE("returns its first argument") {
			CHECK(ft_memset(a, 'x', 10) == a, "return value is not the destination pointer");
		}
		CASE("n = 0 does not touch the buffer") {
			memset(a, 'A', 16);
			ft_memset(a, 'B', 0);
			CHECK(a[0] == 'A', "buffer modified with n = 0");
		}
		CASE("c is converted to unsigned char (c = 256 + 'z', c = -1)") {
			memset(a, 0, 32); memset(b, 0, 32);
			ft_memset(a, 256 + 'z', 10); memset(b, 256 + 'z', 10);
			CHECK(memcmp(a, b, 32) == 0, "wrong bytes for c = 256 + 'z'");
			ft_memset(a, -1, 10); memset(b, -1, 10);
			CHECK(memcmp(a, b, 32) == 0, "wrong bytes for c = -1");
		}
		CASE(hm_fmt("fuzz: %d random sizes / offsets / values vs libc", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				size_t n = hm_rand() % 600, off = hm_rand() % 32;
				int c = (int)(hm_rand() % 600) - 100;
				rand_bytes(a, 700); memcpy(b, a, 700);
				ft_memset(a + off, c, n); memset(b + off, c, n);
				CHECK(memcmp(a, b, 700) == 0, "mismatch with memset(buf+%zu, %d, %zu)", off, c, n);
			}
		}
		more_ft_memset();
	}
#endif
#ifdef HAS_ft_bzero
	if (hm_group("ft_bzero")) {
		CASE("zeroes exactly n bytes") {
			memset(a, 'A', 64);
			ft_bzero(a + 3, 20);
			for (int i = 0; i < 64; i++)
				CHECK(a[i] == ((i >= 3 && i < 23) ? 0 : 'A'), "byte %d is wrong after ft_bzero(buf+3, 20)", i);
		}
		CASE("n = 0 does not touch the buffer") {
			memset(a, 'A', 8);
			ft_bzero(a, 0);
			CHECK(a[0] == 'A', "buffer modified with n = 0");
		}
		CASE(hm_fmt("fuzz: %d random sizes vs memset(0)", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				size_t n = hm_rand() % 600, off = hm_rand() % 32;
				rand_bytes(a, 700); memcpy(b, a, 700);
				ft_bzero(a + off, n); memset(b + off, 0, n);
				CHECK(memcmp(a, b, 700) == 0, "mismatch with bzero(buf+%zu, %zu)", off, n);
			}
		}
		more_ft_bzero();
	}
#endif
#ifdef HAS_ft_memcpy
	if (hm_group("ft_memcpy")) {
		CASE("returns dst, copies exactly n bytes (embedded '\\0')") {
			char src[] = "ab\0cdef", dst[16];
			memset(dst, 'X', 16);
			CHECK(ft_memcpy(dst, src, 7) == dst, "return value is not dst");
			CHECK(memcmp(dst, src, 7) == 0 && dst[7] == 'X', "wrong copy: %s", hm_reprn(dst, 9));
		}
		CASE("n = 0 copies nothing") {
			memset(a, 'A', 4);
			ft_memcpy(a, "zzzz", 0);
			CHECK(a[0] == 'A', "copied with n = 0");
		}
		CASE("[UB] ft_memcpy(NULL, NULL, 3) does not crash (libc: returns NULL)") {
			WCHECK(ft_memcpy(NULL, NULL, 3) == NULL, "should return NULL");
		}
		CASE(hm_fmt("fuzz: %d random copies vs libc", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				size_t n = hm_rand() % 1000;
				unsigned char src[1000];
				rand_bytes(src, n);
				rand_bytes(a, 1100); memcpy(b, a, 1100);
				ft_memcpy(a + 7, src, n); memcpy(b + 7, src, n);
				CHECK(memcmp(a, b, 1100) == 0, "mismatch copying %zu bytes", n);
			}
		}
		more_ft_memcpy();
	}
#endif
#ifdef HAS_ft_memmove
	if (hm_group("ft_memmove")) {
		CASE("returns dst") {
			CHECK(ft_memmove(a, b, 5) == a, "return value is not dst");
		}
		CASE("overlap dst > src (copy backwards)") {
			char s[] = "0123456789abcdef", r[] = "0123456789abcdef";
			ft_memmove(s + 3, s, 10); memmove(r + 3, r, 10);
			CHECK(memcmp(s, r, 17) == 0, "got %s, expected %s", hm_repr(s), hm_repr(r));
		}
		CASE("overlap dst < src (copy forwards)") {
			char s[] = "0123456789abcdef", r[] = "0123456789abcdef";
			ft_memmove(s, s + 3, 10); memmove(r, r + 3, 10);
			CHECK(memcmp(s, r, 17) == 0, "got %s, expected %s", hm_repr(s), hm_repr(r));
		}
		CASE("dst == src, n = 0") {
			char s[] = "hello";
			ft_memmove(s, s, 5);
			ft_memmove(s, s + 1, 0);
			CHECK(strcmp(s, "hello") == 0, "got %s", hm_repr(s));
		}
		CASE("[UB] ft_memmove(NULL, NULL, 5) does not crash (libc: returns NULL)") {
			WCHECK(ft_memmove(NULL, NULL, 5) == NULL, "should return NULL");
		}
		CASE("every overlap: offsets 0..24 x lengths 0..48 both directions") {
			for (int so = 0; so <= 24 && !hm_failed(); so++)
				for (int dof = 0; dof <= 24 && !hm_failed(); dof++)
					for (int n = 0; n <= 48 && !hm_failed(); n++) {
						for (int i = 0; i < 100; i++) a[i] = b[i] = (unsigned char)(i * 7 + 1);
						ft_memmove(a + dof, a + so, n); memmove(b + dof, b + so, n);
						CHECK(memcmp(a, b, 100) == 0, "mismatch: dst=buf+%d src=buf+%d n=%d", dof, so, n);
					}
		}
		CASE("1 MB overlapping move") {
			unsigned char *x = malloc(1 << 20), *y = malloc(1 << 20);
			rand_bytes(x, 1 << 20); memcpy(y, x, 1 << 20);
			ft_memmove(x + 1000, x, (1 << 20) - 1000); memmove(y + 1000, y, (1 << 20) - 1000);
			CHECK(memcmp(x, y, 1 << 20) == 0, "mismatch on 1 MB move");
			free(x); free(y);
		}
		more_ft_memmove();
	}
#endif
#ifdef HAS_ft_memchr
	if (hm_group("ft_memchr")) {
		CASE("finds bytes, does not stop at '\\0'") {
			const char s[] = "abc\0def";
			CHECK(ft_memchr(s, 'e', 7) == s + 5, "did not find 'e' after the '\\0'");
			CHECK(ft_memchr(s, 0, 7) == s + 3, "did not find '\\0'");
			CHECK(ft_memchr(s, 'z', 7) == NULL, "found a missing byte");
		}
		CASE("n limits the search, n = 0 returns NULL") {
			CHECK(ft_memchr("abcdef", 'd', 3) == NULL, "searched past n");
			CHECK(ft_memchr("abcdef", 'a', 0) == NULL, "n = 0 must return NULL");
		}
		CASE("c converted to unsigned char (c = 'a' + 256, c = -1 / 0xff)") {
			const char s[] = "xyza\xff";
			CHECK(ft_memchr(s, 'a' + 256, 5) == s + 3, "c = 'a'+256 should find 'a'");
			CHECK(ft_memchr(s, -1, 5) == s + 4, "c = -1 should find '\\xff'");
		}
		CASE(hm_fmt("fuzz: %d random buffers vs libc", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				size_t n = hm_rand() % 200;
				int c = (int)(hm_rand() % 520) - 260;
				for (size_t k = 0; k < n; k++) a[k] = (unsigned char)(hm_rand() % 8 + 'a');
				CHECK(ft_memchr(a, c, n) == memchr(a, c, n), "mismatch: c=%d n=%zu", c, n);
			}
		}
		more_ft_memchr();
	}
#endif
#ifdef HAS_ft_memcmp
	if (hm_group("ft_memcmp")) {
		CASE("equal, n = 0, sign of difference") {
			CHECK(ft_memcmp("abc", "abc", 3) == 0, "equal buffers");
			CHECK(ft_memcmp("abc", "xyz", 0) == 0, "n = 0 must return 0");
			CHECK(ft_memcmp("abc", "abd", 3) < 0, "\"abc\" < \"abd\"");
			CHECK(ft_memcmp("abd", "abc", 3) > 0, "\"abd\" > \"abc\"");
		}
		CASE("continues after '\\0'") {
			CHECK(ft_memcmp("ab\0x", "ab\0y", 4) < 0, "stopped at '\\0'");
		}
		CASE("compares as unsigned char (\\x80 > \\0, \\xff > a)") {
			CHECK(ft_memcmp("\x80", "\0", 1) > 0, "\\x80 must be greater than \\0");
			CHECK(ft_memcmp("\xff", "a", 1) > 0, "\\xff must be greater than 'a'");
		}
		CASE(hm_fmt("fuzz: %d random buffers, sign vs libc", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				size_t n = hm_rand() % 64;
				for (size_t k = 0; k < n; k++) { a[k] = (unsigned char)(hm_rand() % 3 + 0x7f); b[k] = (unsigned char)(hm_rand() % 3 + 0x7f); }
				CHECK(SIGN(ft_memcmp(a, b, n)) == SIGN(memcmp(a, b, n)), "wrong sign, n=%zu", n);
			}
		}
		more_ft_memcmp();
	}
#endif
}

static void	part1_str(void)
{
	static char a[4096], b[4096];

#ifdef HAS_ft_strlcpy
	if (hm_group("ft_strlcpy")) {
		CASE("every size 0..len+3 on several strings, return value and buffer") {
			const char *src[] = {"", "a", "hello world", "lorem ipsum dolor sit amet"};
			for (int s = 0; s < 4 && !hm_failed(); s++)
				for (size_t n = 0; n <= strlen(src[s]) + 3 && !hm_failed(); n++) {
					memset(a, 'X', 64); memset(b, 'X', 64);
					size_t r1 = ft_strlcpy(a, src[s], n), r2 = ref_strlcpy(b, src[s], n);
					CHECK(r1 == r2, "ft_strlcpy(dst, %s, %zu) returned %zu, expected %zu", hm_repr(src[s]), n, r1, r2);
					CHECK(memcmp(a, b, 64) == 0, "ft_strlcpy(dst, %s, %zu): dst = %s, expected %s", hm_repr(src[s]), n, hm_reprn(a, 40), hm_reprn(b, 40));
				}
		}
		CASE(hm_fmt("fuzz: %d random strings and sizes", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				char s[300]; size_t l = hm_rand() % 250, n = hm_rand() % 300;
				rand_str(s, l, "abcdefgh");
				memset(a, 'X', 400); memset(b, 'X', 400);
				size_t r1 = ft_strlcpy(a, s, n), r2 = ref_strlcpy(b, s, n);
				CHECK(r1 == r2 && memcmp(a, b, 400) == 0, "mismatch: len(src)=%zu size=%zu", l, n);
			}
		}
		more_ft_strlcpy();
	}
#endif
#ifdef HAS_ft_strlcat
	if (hm_group("ft_strlcat")) {
		CASE("every size 0..total+3, return value and buffer") {
			const char *d0[] = {"", "abc", "hello "}, *s0[] = {"", "x", "world!!"};
			for (int d = 0; d < 3 && !hm_failed(); d++)
				for (int s = 0; s < 3 && !hm_failed(); s++)
					for (size_t n = 0; n <= strlen(d0[d]) + strlen(s0[s]) + 3 && !hm_failed(); n++) {
						memset(a, 'X', 64); memset(b, 'X', 64);
						strcpy(a, d0[d]); strcpy(b, d0[d]);
						size_t r1 = ft_strlcat(a, s0[s], n), r2 = ref_strlcat(b, s0[s], n);
						CHECK(r1 == r2, "dst=%s src=%s size=%zu: returned %zu, expected %zu", hm_repr(d0[d]), hm_repr(s0[s]), n, r1, r2);
						CHECK(memcmp(a, b, 64) == 0, "dst=%s src=%s size=%zu: dst = %s, expected %s", hm_repr(d0[d]), hm_repr(s0[s]), n, hm_reprn(a, 30), hm_reprn(b, 30));
					}
		}
		CASE("dst not terminated within size: returns size + strlen(src), dst untouched") {
			memset(a, 'A', 20); a[20] = 0; memcpy(b, a, 64);
			size_t r = ft_strlcat(a, "1234", 10);
			CHECK(r == 14, "returned %zu, expected 14", r);
			CHECK(memcmp(a, b, 64) == 0, "dst was modified");
		}
		CASE("[UB] ft_strlcat(NULL, \"abc\", 0) returns 3 without crashing (libc behavior)") {
			WCHECK(ft_strlcat(NULL, "abc", 0) == 3, "wrong return");
		}
		CASE(hm_fmt("fuzz: %d random strings and sizes", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				char s[200]; size_t dl = hm_rand() % 150, sl = hm_rand() % 150, n = hm_rand() % 320;
				rand_str(s, sl, "xyz");
				memset(a, 'X', 400); memset(b, 'X', 400);
				rand_str(a, dl, "abc"); memcpy(b, a, dl + 1);
				size_t r1 = ft_strlcat(a, s, n), r2 = ref_strlcat(b, s, n);
				CHECK(r1 == r2 && memcmp(a, b, 400) == 0, "mismatch: dstlen=%zu srclen=%zu size=%zu (ret %zu vs %zu)", dl, sl, n, r1, r2);
			}
		}
		more_ft_strlcat();
	}
#endif
#ifdef HAS_ft_strchr
	if (hm_group("ft_strchr")) {
		CASE("finds first occurrence, NULL if missing") {
			const char *s = "hello world";
			CHECK(ft_strchr(s, 'o') == s + 4, "wrong pointer for 'o'");
			CHECK(ft_strchr(s, 'z') == NULL, "should return NULL for 'z'");
			CHECK(ft_strchr(s, 'h') == s, "first char");
		}
		CASE("c = '\\0' returns a pointer to the terminator") {
			const char *s = "hello";
			CHECK(ft_strchr(s, 0) == s + 5, "must return pointer to '\\0'");
			CHECK(ft_strchr("", 0) != NULL, "empty string, c = '\\0'");
		}
		CASE("c converted to char (c = 't' + 256, c = 1024 -> '\\0')") {
			const char *s = "tripouille";
			CHECK(ft_strchr(s, 't' + 256) == s, "c = 't'+256 must find 't'");
			CHECK(ft_strchr(s, 1024) == s + 10, "c = 1024 is '\\0' once converted");
		}
		CASE(hm_fmt("fuzz: %d random strings vs libc", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				rand_str(a, hm_rand() % 100, "abcdefghij");
				int c = (int)(hm_rand() % 600) - 300;
				CHECK(ft_strchr(a, c) == strchr(a, c), "mismatch: c=%d in %s", c, hm_repr(a));
			}
		}
		more_ft_strchr();
	}
#endif
#ifdef HAS_ft_strrchr
	if (hm_group("ft_strrchr")) {
		CASE("finds last occurrence, NULL if missing") {
			const char *s = "hello world";
			CHECK(ft_strrchr(s, 'o') == s + 7, "wrong pointer for last 'o'");
			CHECK(ft_strrchr(s, 'z') == NULL, "should return NULL");
			CHECK(ft_strrchr(s, 'h') == s, "single occurrence at index 0");
		}
		CASE("c = '\\0' returns a pointer to the terminator") {
			const char *s = "hello";
			CHECK(ft_strrchr(s, 0) == s + 5, "must return pointer to '\\0'");
			CHECK(ft_strrchr("", 'a') == NULL, "empty string");
		}
		CASE("c converted to char (c = 't' + 256)") {
			const char *s = "tripouillet";
			CHECK(ft_strrchr(s, 't' + 256) == s + 10, "c = 't'+256 must find the last 't'");
		}
		CASE(hm_fmt("fuzz: %d random strings vs libc", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				rand_str(a, hm_rand() % 100, "abcdefghij");
				int c = (int)(hm_rand() % 600) - 300;
				CHECK(ft_strrchr(a, c) == strrchr(a, c), "mismatch: c=%d in %s", c, hm_repr(a));
			}
		}
		more_ft_strrchr();
	}
#endif
#ifdef HAS_ft_strncmp
	if (hm_group("ft_strncmp")) {
		CASE("equal, prefixes, n = 0, n bigger than strings") {
			CHECK(ft_strncmp("abc", "abc", 3) == 0, "equal");
			CHECK(ft_strncmp("abc", "abd", 2) == 0, "first 2 chars equal");
			CHECK(ft_strncmp("abc", "xyz", 0) == 0, "n = 0");
			CHECK(ft_strncmp("abc", "abc", 100) == 0, "n > length");
			CHECK(ft_strncmp("abc", "abcd", 100) < 0, "\"abc\" < \"abcd\"");
			CHECK(ft_strncmp("abcd", "abc", 100) > 0, "\"abcd\" > \"abc\"");
		}
		CASE("stops at '\\0' (does not compare past the end)") {
			CHECK(ft_strncmp("ab\0x", "ab\0y", 4) == 0, "compared past '\\0'");
		}
		CASE("compares as unsigned char") {
			CHECK(ft_strncmp("\x80", "\x01", 1) > 0, "\\x80 must be greater than \\x01");
			CHECK(ft_strncmp("test\200", "test\0", 6) > 0, "\\200 vs \\0");
		}
		CASE("n = SIZE_MAX") {
			CHECK(ft_strncmp("abc", "abc", SIZE_MAX) == 0, "equal strings with n = SIZE_MAX");
			CHECK(ft_strncmp("abc", "abb", SIZE_MAX) > 0, "different strings with n = SIZE_MAX");
		}
		CASE(hm_fmt("fuzz: %d random pairs, sign vs libc", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				rand_str(a, hm_rand() % 12, "ab\x80\xff");
				rand_str(b, hm_rand() % 12, "ab\x80\xff");
				size_t n = hm_rand() % 15;
				CHECK(SIGN(ft_strncmp(a, b, n)) == SIGN(strncmp(a, b, n)), "wrong sign: %s vs %s n=%zu", hm_repr(a), hm_repr(b), n);
			}
		}
		more_ft_strncmp();
	}
#endif
#ifdef HAS_ft_strnstr
	if (hm_group("ft_strnstr")) {
		CASE("empty needle returns haystack") {
			const char *h = "abc";
			CHECK(ft_strnstr(h, "", 3) == h, "should return haystack");
			CHECK(ft_strnstr(h, "", 0) == h, "len = 0, empty needle");
		}
		CASE("found, not found, needle longer than len") {
			const char *h = "lorem ipsum dolor sit amet";
			CHECK(ft_strnstr(h, "dolor", 30) == h + 12, "dolor");
			CHECK(ft_strnstr(h, "dolor", 15) == NULL, "needle crosses len");
			CHECK(ft_strnstr(h, "dolor", 17) == h + 12, "needle ends exactly at len");
			CHECK(ft_strnstr(h, "sit amet!", 100) == NULL, "partial match at end");
			CHECK(ft_strnstr(h, "lorem", 0) == NULL, "len = 0");
		}
		CASE("len bigger than haystack") {
			const char *h = "aaabcabcd";
			CHECK(ft_strnstr(h, "abcd", SIZE_MAX) == h + 5, "len = SIZE_MAX");
			CHECK(ft_strnstr(h, "cd", 8) == NULL, "needle ends one past len");
		}
		CASE(hm_fmt("fuzz: %d random cases vs reference (BSD)", FUZZ)) {
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				rand_str(a, hm_rand() % 40, "ab");
				rand_str(b, hm_rand() % 4, "ab");
				size_t n = hm_rand() % 45;
				CHECK(ft_strnstr(a, b, n) == ref_strnstr(a, b, n), "mismatch: %s in %s len=%zu", hm_repr(b), hm_repr(a), n);
			}
		}
		more_ft_strnstr();
	}
#endif
#ifdef HAS_ft_atoi
	if (hm_group("ft_atoi")) {
		CASE("classic, signs, whitespace, garbage") {
			const char *t[] = {"0", "42", "-42", "+42", "   42", "\t\n\v\f\r 42", "42abc", "  -0",
				"+-42", "-+42", "--42", "++42", "- 42", "abc", "", " ", "0000042", "-0000042",
				"2147483647", "-2147483648", "\x80" "42", "4 2", "\e42", "  +0012a"};
			for (size_t i = 0; i < sizeof t / sizeof *t; i++)
				CHECK(ft_atoi(t[i]) == atoi(t[i]), "ft_atoi(%s) = %d, expected %d", hm_repr(t[i]), ft_atoi(t[i]), atoi(t[i]));
		}
		CASE(hm_fmt("fuzz: %d random ints with random prefixes vs libc", FUZZ)) {
			const char *pre[] = {"", " ", "\t", "\n\r\v\f ", "+", "-", "  -", " +"};
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				int v = (int)hm_rand();
				snprintf(a, 64, "%s%u%s", pre[hm_rand() % 8], (unsigned)(v < 0 ? -(long)v : v) % 2147483647u, hm_rand() % 2 ? "xyz" : "");
				CHECK(ft_atoi(a) == atoi(a), "ft_atoi(%s) = %d, expected %d", hm_repr(a), ft_atoi(a), atoi(a));
			}
		}
		CASE("[UB] overflow, compared with libc for info") {
			const char *t[] = {"2147483648", "-2147483649", "9223372036854775807", "99999999999999999999"};
			for (int i = 0; i < 4; i++)
				WCHECK(ft_atoi(t[i]) == atoi(t[i]), "ft_atoi(%s) = %d, libc gives %d", hm_repr(t[i]), ft_atoi(t[i]), atoi(t[i]));
		}
		more_ft_atoi();
	}
#endif
}

/* -------------------------- Part 1 with malloc ------------------------ */

static void	part1_alloc(void)
{
#ifdef HAS_ft_calloc
	if (hm_group("ft_calloc")) {
		CASE("ft_calloc(10, 4): zeroed, exactly 40 bytes allocated") {
			unsigned char *p = ft_calloc(10, 4);
			CHECK(p != NULL, "returned NULL");
			if (p) {
				for (int i = 0; i < 40; i++)
					CHECK(p[i] == 0, "byte %d is not zero", i);
				CHECK(hm_size_of(p) == 40, "allocated %ld bytes instead of 40", hm_size_of(p));
			}
			free(p);
		}
		CASE("ft_calloc(0, 0), (0, 5), (5, 0) return a unique freeable pointer (subject)") {
			void *p1 = ft_calloc(0, 0), *p2 = ft_calloc(0, 5), *p3 = ft_calloc(5, 0);
			CHECK(p1 && p2 && p3, "returned NULL (subject: must return a unique pointer)");
			CHECK(!p1 || !p2 || p1 != p2, "pointers are not unique");
			free(p1); free(p2); free(p3);
		}
		CASE("big allocation (1 MB) is zeroed") {
			unsigned char *p = ft_calloc(1 << 18, 4);
			CHECK(p != NULL, "returned NULL");
			for (int i = 0; p && i < (1 << 20); i += 4093)
				CHECK(p[i] == 0, "byte %d is not zero", i);
			free(p);
		}
		CASE("[UB] overflow: count * size > SIZE_MAX returns NULL") {
			void *p = ft_calloc(SIZE_MAX / 2 + 2, 2);
			WCHECK(p == NULL, "ft_calloc(SIZE_MAX/2+2, 2) did not return NULL (multiplication wrapped to %zu bytes)", hm_last_request());
			free(p);
			p = ft_calloc(SIZE_MAX, SIZE_MAX);
			WCHECK(p == NULL, "ft_calloc(SIZE_MAX, SIZE_MAX) did not return NULL");
			free(p);
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_calloc(4, 4) == NULL, "did not return NULL when malloc failed");
		}
		more_ft_calloc();
	}
#endif
#ifdef HAS_ft_strdup
	if (hm_group("ft_strdup")) {
		CASE("copies, new pointer, exact allocation") {
			const char *t[] = {"", "a", "hello world", "lorem\tipsum\ndolor"};
			for (int i = 0; i < 4; i++) {
				char *d = ft_strdup(t[i]);
				CHECK(d && strcmp(d, t[i]) == 0, "ft_strdup(%s) = %s", hm_repr(t[i]), hm_repr(d));
				CHECK(d != t[i], "returned the same pointer");
				WCHECK(!d || hm_size_of(d) == (long)strlen(t[i]) + 1, "allocated %ld bytes for %s (needs %zu)", hm_size_of(d), hm_repr(t[i]), strlen(t[i]) + 1);
				free(d);
			}
		}
		CASE("100 KB string") {
			char *s = malloc(100001);
			memset(s, 'k', 100000); s[100000] = 0;
			char *d = ft_strdup(s);
			CHECK(d && strcmp(d, s) == 0, "wrong copy");
			free(d); free(s);
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_strdup("abc") == NULL, "did not return NULL when malloc failed");
		}
		more_ft_strdup();
	}
#endif
}

/* ------------------------------- Part 2 ------------------------------- */

static char	map_up_idx(unsigned int i, char c) { return ((char)(c + (char)(i % 3))); }
static unsigned	g_idx_seen[64];
static int		g_idx_n;
static void	iter_idx(unsigned int i, char *c) { if (g_idx_n < 64) g_idx_seen[g_idx_n++] = i; *c = (char)(*c + 1); }
static char	map_rec(unsigned int i, char c) { if (g_idx_n < 64) g_idx_seen[g_idx_n++] = i; return (c); }

static int	check_split(char **r, const char **want)
{
	int i = 0;
	if (!r)
		return (want == NULL);
	for (; want[i]; i++)
		if (!r[i] || strcmp(r[i], want[i]) != 0)
			return (0);
	return (r[i] == NULL);
}

static void	free_split(char **r)
{
	for (int i = 0; r && r[i]; i++)
		free(r[i]);
	free(r);
}

static const char	*split_repr(char **r)
{
	static char	o[400];
	size_t		k = 0;

	if (!r)
		return ("NULL");
	k += (size_t)snprintf(o + k, sizeof o - k, "[");
	for (int i = 0; r[i] && k < 300; i++)
		k += (size_t)snprintf(o + k, sizeof o - k, "%s%s", i ? ", " : "", hm_repr(r[i]));
	snprintf(o + k, sizeof o - k, "]");
	return (o);
}

static void	part2(void)
{
#ifdef HAS_ft_substr
	if (hm_group("ft_substr")) {
		CASE("classic substrings") {
			struct { const char *s; unsigned st; size_t l; const char *w; } t[] = {
				{"hello world", 0, 5, "hello"}, {"hello world", 6, 5, "world"},
				{"hello world", 6, 100, "world"}, {"hello", 0, 0, ""}, {"", 0, 5, ""},
				{"hello", 4, 1, "o"}, {"hello", 5, 2, ""}, {"hello", 400, 20, ""},
				{"hello", 0, SIZE_MAX, "hello"}, {"hello", UINT_MAX, 3, ""}};
			for (size_t i = 0; i < sizeof t / sizeof *t; i++) {
				char *r = ft_substr(t[i].s, t[i].st, t[i].l);
				CHECK(r && strcmp(r, t[i].w) == 0, "ft_substr(%s, %u, %zu) = %s, expected %s", hm_repr(t[i].s), t[i].st, t[i].l, hm_repr(r), hm_repr(t[i].w));
				free(r);
			}
		}
		CASE("allocates only what is needed") {
			char *r = ft_substr("hello", 1, 1000);
			WCHECK(!r || hm_size_of(r) == 5, "ft_substr(\"hello\", 1, 1000) allocated %ld bytes (needs 5)", hm_size_of(r));
			free(r);
			r = ft_substr("hello", 400, 20);
			WCHECK(!r || hm_size_of(r) == 1, "ft_substr(\"hello\", 400, 20) allocated %ld bytes (needs 1)", hm_size_of(r));
			free(r);
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_substr("hello", 1, 2) == NULL, "did not return NULL");
		}
		CASE("[UB] ft_substr(NULL, 0, 5) does not crash") {
			char *r = ft_substr(NULL, 0, 5);
			free(r);
		}
		more_ft_substr();
	}
#endif
#ifdef HAS_ft_strjoin
	if (hm_group("ft_strjoin")) {
		CASE("classic joins and exact allocation") {
			const char *t[][3] = {{"hello ", "world", "hello world"}, {"", "", ""}, {"abc", "", "abc"}, {"", "xyz", "xyz"}};
			for (int i = 0; i < 4; i++) {
				char *r = ft_strjoin(t[i][0], t[i][1]);
				CHECK(r && strcmp(r, t[i][2]) == 0, "ft_strjoin(%s, %s) = %s", hm_repr(t[i][0]), hm_repr(t[i][1]), hm_repr(r));
				WCHECK(!r || hm_size_of(r) == (long)strlen(t[i][2]) + 1, "allocated %ld bytes (needs %zu)", hm_size_of(r), strlen(t[i][2]) + 1);
				free(r);
			}
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_strjoin("a", "b") == NULL, "did not return NULL");
		}
		CASE("[UB] NULL arguments do not crash") {
			free(ft_strjoin(NULL, "abc"));
			free(ft_strjoin("abc", NULL));
			free(ft_strjoin(NULL, NULL));
		}
		more_ft_strjoin();
	}
#endif
#ifdef HAS_ft_strtrim
	if (hm_group("ft_strtrim")) {
		CASE("classic trims") {
			const char *t[][3] = {{"  hello  ", " ", "hello"}, {"xxhixx", "x", "hi"}, {"abcba", "ab", "c"},
				{"   ", " ", ""}, {"", "abc", ""}, {"hello", "", "hello"}, {" h e l l o ", " ", "h e l l o"},
				{"\t\n  lorem \n\t", " \n\t", "lorem"}, {"aaaa", "a", ""}, {"abc", "xyz", "abc"}};
			for (int i = 0; i < 10; i++) {
				char *r = ft_strtrim(t[i][0], t[i][1]);
				CHECK(r && strcmp(r, t[i][2]) == 0, "ft_strtrim(%s, %s) = %s, expected %s", hm_repr(t[i][0]), hm_repr(t[i][1]), hm_repr(r), hm_repr(t[i][2]));
				WCHECK(!r || hm_size_of(r) == (long)strlen(t[i][2]) + 1, "ft_strtrim(%s, %s) allocated %ld bytes (needs %zu)", hm_repr(t[i][0]), hm_repr(t[i][1]), hm_size_of(r), strlen(t[i][2]) + 1);
				free(r);
			}
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_strtrim("  ab  ", " ") == NULL, "did not return NULL");
		}
		CASE("[UB] NULL arguments do not crash") {
			free(ft_strtrim(NULL, " "));
			free(ft_strtrim("abc", NULL));
		}
		more_ft_strtrim();
	}
#endif
#ifdef HAS_ft_split
	if (hm_group("ft_split")) {
		CASE("classic splits") {
			struct { const char *s; char c; const char *w[8]; } t[] = {
				{"hello world", ' ', {"hello", "world", NULL}},
				{"  hello   world  ", ' ', {"hello", "world", NULL}},
				{"hello", ' ', {"hello", NULL}},
				{"", ' ', {NULL}},
				{"     ", ' ', {NULL}},
				{"a,b,,c,", ',', {"a", "b", "c", NULL}},
				{",,,a", ',', {"a", NULL}},
				{"hello world", '\0', {"hello world", NULL}},
				{"\0aaa", '\0', {NULL}},
				{"x", 'x', {NULL}},
				{"lorem ipsum dolor sit amet", 'i', {"lorem ", "psum dolor s", "t amet", NULL}}};
			for (size_t i = 0; i < sizeof t / sizeof *t && !hm_failed(); i++) {
				char **r = ft_split(t[i].s, t[i].c);
				CHECK(check_split(r, t[i].w), "ft_split(%s, '%c') = %s", hm_repr(t[i].s), t[i].c ? t[i].c : '0', split_repr(r));
				free_split(r);
			}
		}
		CASE("array allocation size is exactly (words + 1) pointers") {
			char **r = ft_split("a b c", ' ');
			WCHECK(!r || hm_size_of(r) == (long)(4 * sizeof(char *)), "array of %ld bytes for 3 words (needs %zu)", hm_size_of(r), 4 * sizeof(char *));
			free_split(r);
		}
		CASE("fuzz: 3000 random strings vs reference") {
			char s[200], *w[100], buf[200];
			for (int it = 0; it < 3000 && !hm_failed(); it++) {
				rand_str(s, hm_rand() % 150, "ab  ");
				int nw = 0; size_t k = 0;
				memcpy(buf, s, sizeof s);
				for (char *p = buf; *p; ) {
					while (*p == ' ') *p++ = 0;
					if (*p) { w[nw++] = p; while (*p && *p != ' ') p++; }
				}
				w[nw] = NULL; (void)k;
				char **r = ft_split(s, ' ');
				CHECK(check_split(r, (const char **)w), "ft_split(%s, ' ') = %s", hm_repr(s), split_repr(r));
				free_split(r);
			}
		}
		CASE("malloc failure at EVERY allocation: returns NULL and frees everything") {
			const char *s = "  lorem ipsum dolor   sit amet ";
			hm_reset();
			char **r = ft_split(s, ' ');
			size_t total = hm_alloc_calls();
			free_split(r);
			for (size_t k = 1; k <= total && !hm_failed(); k++) {
				hm_fail_at(k);
				r = ft_split(s, ' ');
				hm_fail_at(0);
				if (r != NULL) {
					hm_fail("allocation #%zu/%zu failed but ft_split did not return NULL", k, total);
					free_split(r);
				} else if (hm_live_count()) {
					hm_fail("allocation #%zu/%zu failed: %zu block(s) leaked (previous words not freed)", k, total, hm_live_count());
				}
			}
		}
		CASE("[UB] ft_split(NULL, ' ') does not crash") {
			free_split(ft_split(NULL, ' '));
		}
		more_ft_split();
	}
#endif
#ifdef HAS_ft_itoa
	if (hm_group("ft_itoa")) {
		CASE("0, -1, INT_MIN, INT_MAX, powers of 10") {
			int v[] = {0, -1, 1, 9, 10, -10, 100, -9999, INT_MIN, INT_MAX, INT_MIN + 1, 1000000000, -1000000000};
			char want[32];
			for (size_t i = 0; i < sizeof v / sizeof *v; i++) {
				char *r = ft_itoa(v[i]);
				snprintf(want, sizeof want, "%d", v[i]);
				CHECK(r && strcmp(r, want) == 0, "ft_itoa(%d) = %s", v[i], hm_repr(r));
				WCHECK(!r || hm_size_of(r) == (long)strlen(want) + 1, "ft_itoa(%d) allocated %ld bytes (needs %zu)", v[i], hm_size_of(r), strlen(want) + 1);
				free(r);
			}
		}
		CASE(hm_fmt("fuzz: %d random ints vs snprintf", FUZZ)) {
			char want[32];
			for (int i = 0; i < FUZZ && !hm_failed(); i++) {
				int v = (int)hm_rand();
				char *r = ft_itoa(v);
				snprintf(want, sizeof want, "%d", v);
				CHECK(r && strcmp(r, want) == 0, "ft_itoa(%d) = %s", v, hm_repr(r));
				free(r);
			}
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_itoa(-4242) == NULL, "did not return NULL");
		}
		more_ft_itoa();
	}
#endif
#ifdef HAS_ft_strmapi
	if (hm_group("ft_strmapi")) {
		CASE("applies f with the right index, new string") {
			const char *s = "aaaaaa";
			char *r = ft_strmapi(s, map_up_idx);
			CHECK(r && strcmp(r, "abcabc") == 0, "got %s, expected \"abcabc\"", hm_repr(r));
			CHECK(r != s, "returned the input pointer");
			free(r);
		}
		CASE("indices passed in order 0..n-1") {
			g_idx_n = 0;
			char *r = ft_strmapi("hello", map_rec);
			CHECK(g_idx_n == 5, "f called %d times, expected 5", g_idx_n);
			for (int i = 0; i < g_idx_n; i++)
				CHECK(g_idx_seen[i] == (unsigned)i, "call %d received index %u", i, g_idx_seen[i]);
			free(r);
		}
		CASE("empty string returns \"\"") {
			char *r = ft_strmapi("", map_up_idx);
			CHECK(r && r[0] == 0, "got %s", hm_repr(r));
			free(r);
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_strmapi("abc", map_up_idx) == NULL, "did not return NULL");
		}
		more_ft_strmapi();
	}
#endif
#ifdef HAS_ft_striteri
	if (hm_group("ft_striteri")) {
		CASE("modifies in place with the right index") {
			char s[] = "abcde";
			g_idx_n = 0;
			ft_striteri(s, iter_idx);
			CHECK(strcmp(s, "bcdef") == 0, "got %s", hm_repr(s));
			for (int i = 0; i < g_idx_n; i++)
				CHECK(g_idx_seen[i] == (unsigned)i, "call %d received index %u", i, g_idx_seen[i]);
			CHECK(g_idx_n == 5, "f called %d times", g_idx_n);
		}
		CASE("empty string: f never called") {
			char s[] = "";
			g_idx_n = 0;
			ft_striteri(s, iter_idx);
			CHECK(g_idx_n == 0, "f called on empty string");
		}
		more_ft_striteri();
	}
#endif
}

/* ---------------------------- output (_fd) ---------------------------- */

#define CAPTURE_FD(code, out, outn) do { \
	FILE *f__ = tmpfile(); \
	int fd__ = fileno(f__); \
	code; \
	lseek(fd__, 0, SEEK_SET); \
	ssize_t r__ = read(fd__, out, sizeof(out) - 1); \
	outn = r__ > 0 ? (size_t)r__ : 0; out[outn] = 0; \
	fclose(f__); } while (0)

static void	part2_fd(void)
{
	char	out[4096];
	size_t	n;
	int		fd;

	(void)fd;
#ifdef HAS_ft_putchar_fd
	if (hm_group("ft_putchar_fd")) {
		CASE("writes the char on the given fd (all 256 bytes)") {
			char want[256];
			for (int c = 0; c < 256; c++) want[c] = (char)c;
			CAPTURE_FD(for (int c = 0; c < 256; c++) ft_putchar_fd((char)c, fd__), out, n);
			CHECK(n == 256 && memcmp(out, want, 256) == 0, "wrote %zu bytes, content differs", n);
		}
		CASE("fd = -1 does not crash") { ft_putchar_fd('a', -1); }
		more_ft_putchar_fd();
	}
#endif
#ifdef HAS_ft_putstr_fd
	if (hm_group("ft_putstr_fd")) {
		CASE("writes the string") {
			CAPTURE_FD(ft_putstr_fd("hello\tworld\n", fd__); ft_putstr_fd("", fd__), out, n);
			CHECK(strcmp(out, "hello\tworld\n") == 0, "wrote %s", hm_repr(out));
		}
		CASE("[UB] fd = -1 and NULL string do not crash") {
			ft_putstr_fd("abc", -1);
			ft_putstr_fd(NULL, 1);
		}
		more_ft_putstr_fd();
	}
#endif
#ifdef HAS_ft_putendl_fd
	if (hm_group("ft_putendl_fd")) {
		CASE("writes the string followed by a newline") {
			CAPTURE_FD(ft_putendl_fd("hello", fd__); ft_putendl_fd("", fd__), out, n);
			CHECK(strcmp(out, "hello\n\n") == 0, "wrote %s", hm_repr(out));
		}
		CASE("[UB] fd = -1 and NULL string do not crash") {
			ft_putendl_fd("abc", -1);
			ft_putendl_fd(NULL, -1);
		}
		more_ft_putendl_fd();
	}
#endif
#ifdef HAS_ft_putnbr_fd
	if (hm_group("ft_putnbr_fd")) {
		CASE("0, negatives, INT_MIN, INT_MAX") {
			int v[] = {0, 1, -1, 42, -42, 10, -10, INT_MAX, INT_MIN, 1000000000};
			char want[32];
			for (int i = 0; i < 10; i++) {
				CAPTURE_FD(ft_putnbr_fd(v[i], fd__), out, n);
				snprintf(want, sizeof want, "%d", v[i]);
				CHECK(strcmp(out, want) == 0, "ft_putnbr_fd(%d) wrote %s", v[i], hm_repr(out));
			}
		}
		CASE("fuzz: 2000 random ints, one capture each") {
			char want[32];
			for (int i = 0; i < 2000 && !hm_failed(); i++) {
				int v = (int)hm_rand();
				CAPTURE_FD(ft_putnbr_fd(v, fd__), out, n);
				snprintf(want, sizeof want, "%d", v);
				CHECK(strcmp(out, want) == 0, "ft_putnbr_fd(%d) wrote %s", v, hm_repr(out));
			}
		}
		CASE("fd = -1 does not crash") { ft_putnbr_fd(INT_MIN, -1); }
		more_ft_putnbr_fd();
	}
#endif
}

/* ----------------------------- Part 3 lists ---------------------------- */

static int	g_del_calls;
static void	del_count(void *p) { g_del_calls++; free(p); }
static int	g_iter_sum;
static void	iter_sum(void *p) { g_iter_sum = g_iter_sum * 10 + *(int *)p; }
static void	*map_dup_x2(void *p)
{
	int *r = malloc(sizeof(int));
	if (r)
		*r = *(int *)p * 2;
	return (r);
}

static int	*new_int(int v)
{
	int *p = malloc(sizeof(int));
	*p = v;
	return (p);
}

static void	part3(void)
{
#if defined(HAS_ft_lstnew)
	if (hm_group("ft_lstnew")) {
		CASE("content set, next NULL, one node allocated") {
			int x = 42;
			t_list *n = ft_lstnew(&x);
			CHECK(n && n->content == &x && n->next == NULL, "bad node");
			WCHECK(!n || hm_size_of(n) == (long)sizeof(t_list), "allocated %ld bytes (sizeof(t_list) = %zu)", hm_size_of(n), sizeof(t_list));
			free(n);
		}
		CASE("NULL content is allowed") {
			t_list *n = ft_lstnew(NULL);
			CHECK(n && n->content == NULL && n->next == NULL, "bad node");
			free(n);
		}
		CASE("malloc failure returns NULL") {
			hm_fail_at(1);
			CHECK(ft_lstnew("x") == NULL, "did not return NULL");
		}
		more_ft_lstnew();
	}
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstadd_front) && defined(HAS_ft_lstsize) && defined(HAS_ft_lstlast) && defined(HAS_ft_lstadd_back)
	if (hm_group("ft_lstadd_front")) {
		CASE("empty list and non-empty list") {
			t_list *l = NULL, *a = ft_lstnew("a"), *b = ft_lstnew("b");
			ft_lstadd_front(&l, a);
			CHECK(l == a && a->next == NULL, "adding to an empty list");
			ft_lstadd_front(&l, b);
			CHECK(l == b && b->next == a, "adding in front of a node");
			free(a); free(b);
		}
		more_ft_lstadd_front();
	}
	if (hm_group("ft_lstsize")) {
		CASE("NULL, 1 node, 100000 nodes") {
			t_list *l = NULL;
			CHECK(ft_lstsize(NULL) == 0, "ft_lstsize(NULL) != 0");
			for (int i = 0; i < 100000; i++)
				ft_lstadd_front(&l, ft_lstnew(NULL));
			CHECK(ft_lstsize(l) == 100000, "got %ld for 100000 nodes", (long)ft_lstsize(l));
			while (l) { t_list *n = l->next; free(l); l = n; }
		}
		more_ft_lstsize();
	}
	if (hm_group("ft_lstlast")) {
		CASE("NULL returns NULL, finds the last node") {
			t_list *a = ft_lstnew("a"), *b = ft_lstnew("b"), *c = ft_lstnew("c");
			a->next = b; b->next = c;
			CHECK(ft_lstlast(NULL) == NULL, "ft_lstlast(NULL) must return NULL");
			CHECK(ft_lstlast(a) == c, "wrong last node");
			CHECK(ft_lstlast(c) == c, "single node");
			free(a); free(b); free(c);
		}
		more_ft_lstlast();
	}
	if (hm_group("ft_lstadd_back")) {
		CASE("empty list sets the head, then appends in order") {
			t_list *l = NULL, *a = ft_lstnew("a"), *b = ft_lstnew("b"), *c = ft_lstnew("c");
			ft_lstadd_back(&l, a);
			CHECK(l == a, "adding to an empty list must set *lst");
			ft_lstadd_back(&l, b);
			ft_lstadd_back(&l, c);
			CHECK(l == a && a->next == b && b->next == c && c->next == NULL, "wrong order");
			free(a); free(b); free(c);
		}
		CASE("appending NULL does not break the list") {
			t_list *l = ft_lstnew("a");
			ft_lstadd_back(&l, NULL);
			CHECK(l && l->next == NULL, "list corrupted");
			free(l);
		}
		more_ft_lstadd_back();
	}
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstdelone) && defined(HAS_ft_lstclear)
	if (hm_group("ft_lstdelone")) {
		CASE("calls del once on content and frees the node, not next") {
			t_list *a = ft_lstnew(new_int(1)), *b = ft_lstnew(new_int(2));
			a->next = b;
			g_del_calls = 0;
			ft_lstdelone(a, del_count);
			CHECK(g_del_calls == 1, "del called %d times", g_del_calls);
			CHECK(hm_size_of(b) > 0 && hm_size_of(b->content) > 0, "next node or its content was freed");
			free(b->content); free(b);
		}
		more_ft_lstdelone();
	}
	if (hm_group("ft_lstclear")) {
		CASE("frees every node and content, sets *lst to NULL") {
			t_list *l = NULL;
			for (int i = 0; i < 50; i++) {
				t_list *n = ft_lstnew(new_int(i));
				n->next = l; l = n;
			}
			g_del_calls = 0;
			ft_lstclear(&l, del_count);
			CHECK(l == NULL, "*lst is not NULL after ft_lstclear");
			CHECK(g_del_calls == 50, "del called %d times for 50 nodes", g_del_calls);
		}
		CASE("empty list does not crash") {
			t_list *l = NULL;
			ft_lstclear(&l, del_count);
			CHECK(l == NULL, "list not NULL");
		}
		CASE("100000 nodes (no stack overflow)") {
			t_list *l = NULL;
			for (int i = 0; i < 100000; i++) {
				t_list *n = ft_lstnew(NULL);
				n->next = l; l = n;
			}
			ft_lstclear(&l, free);
			CHECK(l == NULL, "list not NULL");
		}
		more_ft_lstclear();
	}
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstiter)
	if (hm_group("ft_lstiter")) {
		CASE("calls f on each content in order") {
			int v[3] = {1, 2, 3};
			t_list *a = ft_lstnew(&v[0]), *b = ft_lstnew(&v[1]), *c = ft_lstnew(&v[2]);
			a->next = b; b->next = c;
			g_iter_sum = 0;
			ft_lstiter(a, iter_sum);
			CHECK(g_iter_sum == 123, "order/calls wrong (got %d, expected 123)", g_iter_sum);
			ft_lstiter(NULL, iter_sum);
			free(a); free(b); free(c);
		}
		more_ft_lstiter();
	}
#endif
#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstmap) && defined(HAS_ft_lstclear)
	if (hm_group("ft_lstmap")) {
		CASE("new list with f applied, original untouched, del not called") {
			t_list *l = NULL;
			for (int i = 5; i > 0; i--) { t_list *n = ft_lstnew(new_int(i)); n->next = l; l = n; }
			g_del_calls = 0;
			t_list *m = ft_lstmap(l, map_dup_x2, del_count);
			int ok = 1, i = 1;
			for (t_list *p = m, *q = l; p; p = p->next, q = q->next, i++)
				if (!q || *(int *)p->content != i * 2 || *(int *)q->content != i || p == q) ok = 0;
			CHECK(m && ok && i == 6, "mapped list is wrong");
			CHECK(g_del_calls == 0, "del called on success");
			ft_lstclear(&m, free);
			ft_lstclear(&l, free);
		}
		CASE("NULL list returns NULL") {
			CHECK(ft_lstmap(NULL, map_dup_x2, free) == NULL, "should return NULL");
		}
		CASE("malloc failure at EVERY allocation: no leak, no crash") {
			t_list *l = NULL;
			for (int i = 4; i > 0; i--) { t_list *n = ft_lstnew(new_int(i)); n->next = l; l = n; }
			size_t base = hm_live_count();
			hm_fail_at(0);
			size_t before = hm_alloc_calls();
			t_list *m = ft_lstmap(l, map_dup_x2, free);
			size_t total = hm_alloc_calls() - before;
			ft_lstclear(&m, free);
			for (size_t k = 1; k <= total && !hm_failed(); k++) {
				hm_fail_at(k);
				m = ft_lstmap(l, map_dup_x2, free);
				hm_fail_at(0);
				if (m)
					ft_lstclear(&m, free);
				else if (hm_live_count() != base)
					hm_fail("allocation #%zu/%zu failed: %zu block(s) leaked", k, total, hm_live_count() - base);
			}
			ft_lstclear(&l, free);
		}
		more_ft_lstmap();
	}
#endif
}

#include "libft_more.inc"

int	main(int argc, char **argv)
{
	const char	*fz = getenv("HM_FUZZ");

	hm_init(argc, argv);
	if (fz && atoi(fz) > 0)
		g_fuzz = atoi(fz);
	part1_chars();
	part1_mem();
	part1_str();
	part1_alloc();
	part2();
	part2_fd();
	part3();
	return (hm_finish());
}
