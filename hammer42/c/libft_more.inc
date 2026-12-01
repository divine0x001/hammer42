/*
 * hammer42 - extra libft coverage (included at the end of libft_tests.c).
 * Every more_ft_xxx() runs inside the ft_xxx group, after the base cases:
 * exhaustive sweeps, alignment, exact-size arrays (AddressSanitizer catches
 * any read or write past them), malloc failure at every allocation, big inputs.
 */

/* Fail the 1st, 2nd, ... allocation made by EXPR: it must return NULL and
 * free everything it allocated before. R holds the result for FREE_STMT. */
#define EVERY_ALLOC(EXPR, FREE_STMT) do { \
	size_t	base__ = hm_live_count(); \
	void	*R; \
	hm_fail_at(0); \
	R = (void *)(EXPR); \
	size_t	tot__ = hm_alloc_calls(); \
	if (R) { FREE_STMT; } \
	for (size_t k__ = 1; k__ <= tot__ && !hm_failed(); k__++) { \
		hm_fail_at(k__); \
		R = (void *)(EXPR); \
		hm_fail_at(0); \
		if (R) { \
			hm_fail("allocation #%zu/%zu failed but the result is not NULL", k__, tot__); \
			FREE_STMT; \
		} else if (hm_live_count() != base__) \
			hm_fail("allocation #%zu/%zu failed: %zu block(s) leaked", k__, tot__, \
				hm_live_count() - base__); \
	} } while (0)

/* Same, but a non-NULL result is accepted (freed, no failure): only leaks count. */
#define EVERY_ALLOC_LAX(EXPR, FREE_STMT) do { \
	size_t	base__ = hm_live_count(); \
	void	*R; \
	hm_fail_at(0); \
	R = (void *)(EXPR); \
	size_t	tot__ = hm_alloc_calls(); \
	if (R) { FREE_STMT; } \
	for (size_t k__ = 1; k__ <= tot__ && !hm_failed(); k__++) { \
		hm_fail_at(k__); \
		R = (void *)(EXPR); \
		hm_fail_at(0); \
		if (R) { FREE_STMT; } \
		if (hm_live_count() != base__) \
			hm_fail("allocation #%zu/%zu failed: %zu block(s) leaked", k__, tot__, \
				hm_live_count() - base__); \
	} } while (0)

static char	g_big[1 << 21], g_want[1 << 21];

static int	enum_strs(char out[][9], const char *alpha, int maxlen)
{
	int n = 0, al = (int)strlen(alpha);
	for (int len = 0; len <= maxlen; len++) {
		int total = 1;
		for (int i = 0; i < len; i++) total *= al;
		for (int k = 0; k < total; k++) {
			int x = k;
			for (int i = 0; i < len; i++) { out[n][i] = alpha[x % al]; x /= al; }
			out[n][len] = 0;
			n++;
		}
	}
	return (n);
}

static size_t	cap_all(FILE *f, char *out, size_t cap)
{
	size_t n;
	fflush(f);
	rewind(f);
	n = fread(out, 1, cap - 1, f);
	out[n] = 0;
	return (n);
}

static const struct { const char *name; int lo; int hi; } g_rng[] = {
	{"EOF (-1)", -1, -1}, {"control chars 0..31", 0, 31}, {"space 32", 32, 32},
	{"punctuation 33..47", 33, 47}, {"digits 48..57", 48, 57}, {"punctuation 58..64", 58, 64},
	{"uppercase 65..90", 65, 90}, {"punctuation 91..96", 91, 96}, {"lowercase 97..122", 97, 122},
	{"punctuation 123..126", 123, 126}, {"DEL 127", 127, 127}, {"extended 128..255", 128, 255},
	{"[UB] negative -200..-2", -200, -2}};

#define RANGES(NAME, GOT, WANT) \
	for (size_t r_ = 0; r_ < sizeof g_rng / sizeof *g_rng; r_++) \
		CASE(g_rng[r_].name) \
			for (int c = g_rng[r_].lo; c <= g_rng[r_].hi; c++) \
				if ((GOT) != (WANT)) { \
					hm_fail("%s(%d) returned %d, expected %d", NAME, c, (GOT), (WANT)); \
					break; }

/* ---------------------- named classic cases (one result each) ---------------------- */

#ifdef HAS_ft_itoa
static void	named_ft_itoa(void)
{
	static const int v[] = {0, 1, -1, 2, -2, 5, 9, 10, 11, -9, -10, -11, 42, -42, 99, 100, 101, -99,
		-100, -101, 255, 256, -255, -256, 999, 1000, 1001, -999, -1000, -1001, 4096, 65535, 65536,
		-65536, 99999, 100000, -100000, 999999, 1000000, -1000000, 8388607, -8388608, 16777216,
		99999999, 100000000, -99999999, 123456789, -123456789, 999999999, 1000000000, -999999999,
		-1000000000, 2147483646, -2147483647, INT_MAX, INT_MIN, 1073741824, -1073741824, 1234567890,
		-1234567890};
	char want[16];

	for (size_t i = 0; i < sizeof v / sizeof *v; i++)
		CASE(hm_fmt("ft_itoa(%d)", v[i])) {
			snprintf(want, sizeof want, "%d", v[i]);
			char *r = ft_itoa(v[i]);
			CHECK(r && strcmp(r, want) == 0, "returned %s", hm_repr(r));
			WCHECK(!r || hm_size_of(r) == (long)strlen(want) + 1, "allocated %ld bytes (needs %zu)", hm_size_of(r), strlen(want) + 1);
			free(r);
		}
}
#endif

#ifdef HAS_ft_strncmp
static void	named_ft_strncmp(void)
{
	static const struct { const char *a; const char *b; size_t n; } t[] = {
		{"", "", 0}, {"", "", 1}, {"a", "", 1}, {"", "a", 1}, {"abc", "abc", 3}, {"abc", "abd", 3},
		{"abd", "abc", 3}, {"abc", "abd", 2}, {"abc", "ab", 3}, {"ab", "abc", 3}, {"abc", "ab", 2},
		{"test\200", "test\0", 6}, {"\200", "\0", 1}, {"\xff", "\x01", 1}, {"\x01", "\xff", 1},
		{"zyxbcdefgh", "abcdefgxyz", 0}, {"abcdefgh", "abcdwxyz", 4}, {"abcdefgh", "abcdwxyz", 5},
		{"1234", "1235", 3}, {"1234", "1235", 4}, {"1234", "1235", SIZE_MAX}, {"hello", "hellO", 5},
		{"Hello", "hello", 5}, {"a", "b", 0}, {"aaa\0bbb", "aaa\0ccc", 7},
		{"long string here", "long string HERE", 12}, {"long string here", "long string HERE", 13},
		{"\x7f", "\x80", 1}, {"\x80", "\x7f", 1}, {" ", "", 1}};

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_strncmp(%s, %s, %zu)", hm_repr(t[i].a), hm_repr(t[i].b), t[i].n)) {
			int got = ft_strncmp(t[i].a, t[i].b, t[i].n), want = strncmp(t[i].a, t[i].b, t[i].n);
			CHECK(SIGN(got) == SIGN(want), "returned %d, sign must match %d", got, want);
		}
}
#endif

#ifdef HAS_ft_memcmp
static void	named_ft_memcmp(void)
{
	static const struct { const char *a; const char *b; size_t n; } t[] = {
		{"\0\0\0", "\0\0\1", 3}, {"abc", "abc", 3}, {"abc", "abd", 3}, {"\xff", "\x00", 1},
		{"\x00", "\xff", 1}, {"\x80", "\x7f", 1}, {"ab\0cd", "ab\0ce", 5}, {"ab\0cd", "ab\0ce", 4},
		{"t\200", "t\0", 2}, {"zyx", "abc", 0}, {"hello", "hellO", 5}, {"0123456789", "0123456789", 10},
		{"aaaaaaaaab", "aaaaaaaaaa", 10}, {"aaaaaaaaab", "aaaaaaaaaa", 9}, {"\x01\x02", "\x01\x03", 2}};

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_memcmp(%s, %s, %zu)", hm_reprn(t[i].a, t[i].n), hm_reprn(t[i].b, t[i].n), t[i].n)) {
			int got = ft_memcmp(t[i].a, t[i].b, t[i].n), want = memcmp(t[i].a, t[i].b, t[i].n);
			CHECK(SIGN(got) == SIGN(want), "returned %d, sign must match %d", got, want);
		}
}
#endif

#ifdef HAS_ft_strnstr
static void	named_ft_strnstr(void)
{
	static const char *L = "lorem ipsum dolor sit amet", *A = "aaabcabcd", *M = "mississippi",
		*N = "needle in haystack";
	static const struct { const char **h; const char *hs; const char *n; size_t len; } t[] = {
		{&L, 0, "lorem", 15}, {&L, 0, "ipsum", 15}, {&L, 0, "dolor", 15}, {&L, 0, "dolor", 17},
		{&L, 0, "", 0}, {0, "", "", 0}, {0, "", "a", 1}, {0, "a", "a", 0}, {0, "a", "a", 1},
		{&A, 0, "aabc", 9}, {&A, 0, "abcd", 9}, {&A, 0, "abcd", 8}, {&A, 0, "cd", 8}, {&A, 0, "a", 1},
		{&A, 0, "aaabcabcd", 9}, {&A, 0, "aaabcabcde", SIZE_MAX}, {0, "abc", "abcd", 4},
		{0, "abcabc", "cab", 6}, {0, "abcabc", "cab", 4}, {0, "abcabc", "cab", 5}, {&M, 0, "issip", 11},
		{&M, 0, "issip", 10}, {&M, 0, "issipi", 11}, {0, "xxxxxxxxxxy", "xxy", 11},
		{0, "xxxxxxxxxxy", "xxy", 10}, {&N, 0, "haystack", SIZE_MAX}, {&N, 0, "in", 9}, {&N, 0, "in", 8},
		{0, "\xff\xfe", "\xfe", 2}, {0, "abc", "c", 2}};

	for (size_t i = 0; i < sizeof t / sizeof *t; i++) {
		const char *h = t[i].h ? *t[i].h : t[i].hs;
		CASE(hm_fmt("ft_strnstr(%s, %s, %zu)", hm_repr(h), hm_repr(t[i].n), t[i].len)) {
			const char *got = ft_strnstr(h, t[i].n, t[i].len), *want = ref_strnstr(h, t[i].n, t[i].len);
			CHECK(got == want, "returned %s, expected %s", got ? hm_fmt("haystack+%ld", (long)(got - h)) : "NULL",
				want ? hm_fmt("haystack+%ld", (long)(want - h)) : "NULL");
		}
	}
}
#endif

#ifdef HAS_ft_strlcpy
static void	named_ft_strlcpy(void)
{
	static const struct { const char *s; size_t n; } t[] = {
		{"", 0}, {"", 1}, {"a", 0}, {"a", 1}, {"a", 2}, {"hello", 0}, {"hello", 1}, {"hello", 4},
		{"hello", 5}, {"hello", 6}, {"hello", 7}, {"hello", 60}, {"lorem ipsum", 5}, {"\xff\x80", 3},
		{"tab\there", 9}, {"exact", 6}};
	char a[64], b[64];

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_strlcpy(dst, %s, %zu)", hm_repr(t[i].s), t[i].n)) {
			memset(a, 'X', 64); memset(b, 'X', 64);
			size_t r1 = ft_strlcpy(a, t[i].s, t[i].n), r2 = ref_strlcpy(b, t[i].s, t[i].n);
			CHECK(r1 == r2, "returned %zu, expected %zu", r1, r2);
			CHECK(memcmp(a, b, 64) == 0, "dst = %s, expected %s", hm_reprn(a, 16), hm_reprn(b, 16));
		}
}
#endif

#ifdef HAS_ft_strlcat
static void	named_ft_strlcat(void)
{
	static const struct { const char *d; const char *s; size_t n; } t[] = {
		{"", "", 0}, {"", "", 1}, {"", "abc", 0}, {"", "abc", 2}, {"", "abc", 4}, {"abc", "", 0},
		{"abc", "", 3}, {"abc", "", 4}, {"abc", "def", 0}, {"abc", "def", 3}, {"abc", "def", 4},
		{"abc", "def", 5}, {"abc", "def", 6}, {"abc", "def", 7}, {"abc", "def", 8}, {"abc", "def", 60},
		{"hello ", "world", 12}, {"hello ", "world", 11}, {"hello ", "world", 6}, {"hello ", "world", 1},
		{"rrrrrrrrrrrrrrr", "lorem ipsum", 15}, {"rrrrrrrrrrrrrrr", "lorem ipsum", 20},
		{"rrrrrrrrrrrrrrr", "lorem ipsum", 5}, {"x", "yyyyyyyyyy", 11}, {"x", "yyyyyyyyyy", 12}};
	char a[64], b[64];

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_strlcat(%s, %s, %zu)", hm_repr(t[i].d), hm_repr(t[i].s), t[i].n)) {
			memset(a, 'X', 64); memset(b, 'X', 64);
			strcpy(a, t[i].d); strcpy(b, t[i].d);
			size_t r1 = ft_strlcat(a, t[i].s, t[i].n), r2 = ref_strlcat(b, t[i].s, t[i].n);
			CHECK(r1 == r2, "returned %zu, expected %zu", r1, r2);
			CHECK(memcmp(a, b, 64) == 0, "dst = %s, expected %s", hm_reprn(a, 30), hm_reprn(b, 30));
		}
}
#endif

static const struct { const char *s; int c; } g_chr_cases[] = {
	{"teste", 'e'}, {"teste", 't'}, {"teste", '\0'}, {"teste", 'x'}, {"teste", 1024},
	{"teste", 't' + 256}, {"", '\0'}, {"", 'a'}, {"there is so much", 's'}, {"\xff\x80", -128},
	{"\xff\x80", 128}, {"\xff\x80", 255}, {"\xff\x80", -1}, {"caf\xc3\xa9", 0xc3}, {"a\tb", '\t'}};

#ifdef HAS_ft_strchr
static void	named_ft_strchr(void)
{
	for (size_t i = 0; i < sizeof g_chr_cases / sizeof *g_chr_cases; i++) {
		const char *s = g_chr_cases[i].s;
		int c = g_chr_cases[i].c;
		CASE(hm_fmt("ft_strchr(%s, %d)", hm_repr(s), c)) {
			const char *got = ft_strchr(s, c), *want = strchr(s, c);
			CHECK(got == want, "returned %s, expected %s", got ? hm_fmt("s+%ld", (long)(got - s)) : "NULL",
				want ? hm_fmt("s+%ld", (long)(want - s)) : "NULL");
		}
	}
}
#endif

#ifdef HAS_ft_strrchr
static void	named_ft_strrchr(void)
{
	for (size_t i = 0; i < sizeof g_chr_cases / sizeof *g_chr_cases; i++) {
		const char *s = g_chr_cases[i].s;
		int c = g_chr_cases[i].c;
		CASE(hm_fmt("ft_strrchr(%s, %d)", hm_repr(s), c)) {
			const char *got = ft_strrchr(s, c), *want = strrchr(s, c);
			CHECK(got == want, "returned %s, expected %s", got ? hm_fmt("s+%ld", (long)(got - s)) : "NULL",
				want ? hm_fmt("s+%ld", (long)(want - s)) : "NULL");
		}
	}
}
#endif

#ifdef HAS_ft_strjoin
static void	named_ft_strjoin(void)
{
	static const char *t[][2] = {{"", ""}, {"a", ""}, {"", "b"}, {"hello", " world"}, {"\xff", "\x80"},
		{"tab\t", "\n"}, {"42", "42"}, {" ", " "},
		{"lorem ipsum dolor sit amet, consectetur adipiscing elit", " sed do eiusmod tempor incididunt"},
		{"\x01", "\x7f"}, {"x", "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy"}, {"%s%d", "%%"}};
	char want[256];

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_strjoin(%s, %s)", hm_repr(t[i][0]), hm_repr(t[i][1]))) {
			snprintf(want, sizeof want, "%s%s", t[i][0], t[i][1]);
			char *r = ft_strjoin(t[i][0], t[i][1]);
			CHECK(r && strcmp(r, want) == 0, "returned %s", hm_repr(r));
			WCHECK(!r || hm_size_of(r) == (long)strlen(want) + 1, "allocated %ld bytes (needs %zu)", hm_size_of(r), strlen(want) + 1);
			free(r);
		}
}
#endif

/* ------------------------------ characters ----------------------------- */

#ifdef HAS_ft_isalpha
static void	more_ft_isalpha(void) { RANGES("ft_isalpha", ft_isalpha(c), c < -1 ? 0 : (isalpha(c) ? 1 : 0)) }
#endif
#ifdef HAS_ft_isdigit
static void	more_ft_isdigit(void) { RANGES("ft_isdigit", ft_isdigit(c), c < -1 ? 0 : (isdigit(c) ? 1 : 0)) }
#endif
#ifdef HAS_ft_isalnum
static void	more_ft_isalnum(void) { RANGES("ft_isalnum", ft_isalnum(c), c < -1 ? 0 : (isalnum(c) ? 1 : 0)) }
#endif
#ifdef HAS_ft_isascii
static void	more_ft_isascii(void) { RANGES("ft_isascii", ft_isascii(c), ref_isascii(c) ? 1 : 0) }
#endif
#ifdef HAS_ft_isprint
static void	more_ft_isprint(void) { RANGES("ft_isprint", ft_isprint(c), c < -1 ? 0 : (isprint(c) ? 1 : 0)) }
#endif
#ifdef HAS_ft_toupper
static void	more_ft_toupper(void) { RANGES("ft_toupper", ft_toupper(c), c < -1 ? c : toupper(c)) }
#endif
#ifdef HAS_ft_tolower
static void	more_ft_tolower(void) { RANGES("ft_tolower", ft_tolower(c), c < -1 ? c : tolower(c)) }
#endif

/* -------------------------------- memory ------------------------------- */

#ifdef HAS_ft_strlen
static void	more_ft_strlen(void)
{
	static char buf[256];

	CASE("alignment: every offset 0..15 x every length 0..120") {
		for (int off = 0; off < 16 && !hm_failed(); off++)
			for (int n = 0; n <= 120 && !hm_failed(); n++) {
				memset(buf, 'z', sizeof buf);
				buf[off + n] = 0;
				CHECK(ft_strlen(buf + off) == (size_t)n, "offset %d length %d: returned %zu", off, n, ft_strlen(buf + off));
			}
	}
	CASE("every byte 1..255 is a character") {
		char s[256];
		for (int i = 0; i < 255; i++) s[i] = (char)(i + 1);
		s[255] = 0;
		CHECK(ft_strlen(s) == 255, "returned %zu, expected 255", ft_strlen(s));
	}
	CASE("[ASan] stops at the terminator (array of exactly 6 bytes)") {
		char s[6] = "hello";
		CHECK(ft_strlen(s) == 5, "returned %zu", ft_strlen(s));
	}
	CASE("16 MB string") {
		char *s = malloc(16u << 20);
		memset(s, 'x', (16u << 20) - 1);
		s[(16u << 20) - 1] = 0;
		CHECK(ft_strlen(s) == (16u << 20) - 1, "returned %zu", ft_strlen(s));
		free(s);
	}
}
#endif

#ifdef HAS_ft_memset
static void	more_ft_memset(void)
{
	static unsigned char a[256], b[256];

	CASE("alignment: every offset 0..15 x every length 0..120 (return value + bytes)") {
		for (int off = 0; off < 16 && !hm_failed(); off++)
			for (int n = 0; n <= 120 && !hm_failed(); n++) {
				rand_bytes(a, 200); memcpy(b, a, 200);
				void *r = ft_memset(a + off, 'A' + n % 26, (size_t)n);
				memset(b + off, 'A' + n % 26, (size_t)n);
				CHECK(r == a + off, "offset %d length %d: wrong return value", off, n);
				CHECK(memcmp(a, b, 200) == 0, "offset %d length %d: bytes differ from memset", off, n);
			}
	}
	CASE("every c from -256 to 511 (converted to unsigned char)") {
		for (int c = -256; c <= 511 && !hm_failed(); c++) {
			memset(a, 0x55, 32); memset(b, 0x55, 32);
			ft_memset(a + 3, c, 17); memset(b + 3, c, 17);
			CHECK(memcmp(a, b, 32) == 0, "c = %d: wrong bytes", c);
		}
	}
	CASE("[ASan] writes exactly n bytes (array of exactly 13 bytes)") {
		char d[13];
		ft_memset(d, 'x', 13);
		CHECK(d[0] == 'x' && d[12] == 'x', "not filled");
	}
	CASE("16 MB buffer") {
		unsigned char *p = malloc(16u << 20);
		ft_memset(p, 0xAB, 16u << 20);
		for (size_t i = 0; i < (16u << 20) && !hm_failed(); i += 4099)
			CHECK(p[i] == 0xAB, "byte %zu not set", i);
		CHECK(p[(16u << 20) - 1] == 0xAB, "last byte not set");
		free(p);
	}
}
#endif

#ifdef HAS_ft_bzero
static void	more_ft_bzero(void)
{
	static unsigned char a[256], b[256];

	CASE("alignment: every offset 0..15 x every length 0..120") {
		for (int off = 0; off < 16 && !hm_failed(); off++)
			for (int n = 0; n <= 120 && !hm_failed(); n++) {
				rand_bytes(a, 200); memcpy(b, a, 200);
				ft_bzero(a + off, (size_t)n); memset(b + off, 0, (size_t)n);
				CHECK(memcmp(a, b, 200) == 0, "offset %d length %d: bytes differ", off, n);
			}
	}
	CASE("[ASan] writes exactly n bytes (array of exactly 9 bytes)") {
		char d[9];
		memset(d, 'x', 9);
		ft_bzero(d, 9);
		CHECK(d[0] == 0 && d[8] == 0, "not zeroed");
	}
	CASE("16 MB buffer") {
		unsigned char *p = malloc(16u << 20);
		memset(p, 0xAB, 16u << 20);
		ft_bzero(p, 16u << 20);
		for (size_t i = 0; i < (16u << 20) && !hm_failed(); i += 4099)
			CHECK(p[i] == 0, "byte %zu not zeroed", i);
		CHECK(p[(16u << 20) - 1] == 0, "last byte not zeroed");
		free(p);
	}
}
#endif

#ifdef HAS_ft_memcpy
static void	more_ft_memcpy(void)
{
	static unsigned char a[256], b[256], s[256];

	CASE("alignment: every src offset 0..15 x dst offset 0..15 x length 0..70") {
		rand_bytes(s, 256);
		for (int so = 0; so < 16 && !hm_failed(); so++)
			for (int dof = 0; dof < 16 && !hm_failed(); dof++)
				for (int n = 0; n <= 70 && !hm_failed(); n++) {
					memset(a, 0x11, 128); memset(b, 0x11, 128);
					void *r = ft_memcpy(a + dof, s + so, (size_t)n);
					memcpy(b + dof, s + so, (size_t)n);
					CHECK(r == a + dof, "wrong return value (dst+%d, src+%d, %d)", dof, so, n);
					CHECK(memcmp(a, b, 128) == 0, "bytes differ (dst+%d, src+%d, %d)", dof, so, n);
				}
	}
	CASE("every byte value 0..255 copied as is") {
		for (int i = 0; i < 256; i++) s[i] = (unsigned char)i;
		ft_memcpy(a, s, 256);
		CHECK(memcmp(a, s, 256) == 0, "bytes differ");
	}
	CASE("[ASan] reads n bytes of src, writes n bytes of dst (exact arrays)") {
		char src[11] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a'}, dst[11];
		ft_memcpy(dst, src, 11);
		CHECK(memcmp(dst, src, 11) == 0, "wrong copy");
	}
	CASE("16 MB copy") {
		unsigned char *x = malloc(16u << 20), *y = malloc(16u << 20);
		for (size_t i = 0; i < (16u << 20); i++) x[i] = (unsigned char)(i * 31 + 7);
		ft_memcpy(y, x, 16u << 20);
		CHECK(memcmp(x, y, 16u << 20) == 0, "copy differs");
		free(x); free(y);
	}
}
#endif

#ifdef HAS_ft_memmove
static void	more_ft_memmove(void)
{
	static unsigned char a[256], b[256];

	CASE("every overlap: offsets 0..40 x lengths 0..90 (wider sweep)") {
		for (int so = 0; so <= 40 && !hm_failed(); so += 1)
			for (int dof = 0; dof <= 40 && !hm_failed(); dof += 1)
				for (int n = 0; n <= 90 && !hm_failed(); n += 3) {
					for (int i = 0; i < 160; i++) a[i] = b[i] = (unsigned char)(i * 13 + 5);
					void *r = ft_memmove(a + dof, a + so, (size_t)n);
					memmove(b + dof, b + so, (size_t)n);
					CHECK(r == a + dof, "wrong return value (dst+%d, src+%d, %d)", dof, so, n);
					CHECK(memcmp(a, b, 160) == 0, "mismatch: dst=buf+%d src=buf+%d n=%d", dof, so, n);
				}
	}
	CASE("overlap by exactly one byte, both directions, every length 1..100") {
		for (int n = 1; n <= 100 && !hm_failed(); n++) {
			for (int i = 0; i < 160; i++) a[i] = b[i] = (unsigned char)i;
			ft_memmove(a + 1, a, (size_t)n); memmove(b + 1, b, (size_t)n);
			CHECK(memcmp(a, b, 160) == 0, "dst = src + 1, n = %d", n);
			ft_memmove(a, a + 1, (size_t)n); memmove(b, b + 1, (size_t)n);
			CHECK(memcmp(a, b, 160) == 0, "dst = src - 1, n = %d", n);
		}
	}
	CASE("[ASan] exact arrays, no overlap") {
		char src[7] = {'a', 'b', 'c', 'd', 'e', 'f', 'g'}, dst[7];
		ft_memmove(dst, src, 7);
		CHECK(memcmp(dst, src, 7) == 0, "wrong copy");
	}
	CASE("16 MB overlapping move, both directions") {
		unsigned char *x = malloc(16u << 20), *y = malloc(16u << 20);
		for (size_t i = 0; i < (16u << 20); i++) x[i] = y[i] = (unsigned char)(i * 7);
		ft_memmove(x + 4097, x, (16u << 20) - 4097); memmove(y + 4097, y, (16u << 20) - 4097);
		CHECK(memcmp(x, y, 16u << 20) == 0, "forward overlap differs");
		ft_memmove(x, x + 3, (16u << 20) - 3); memmove(y, y + 3, (16u << 20) - 3);
		CHECK(memcmp(x, y, 16u << 20) == 0, "backward overlap differs");
		free(x); free(y);
	}
}
#endif

#ifdef HAS_ft_memchr
static void	more_ft_memchr(void)
{
	static unsigned char a[512];

	CASE("target at every position 0..299 of a 300-byte buffer") {
		for (int p = 0; p < 300 && !hm_failed(); p++) {
			memset(a, 'a', 300);
			a[p] = 'X';
			CHECK(ft_memchr(a, 'X', 300) == a + p, "target at %d not found at the right place", p);
			CHECK(ft_memchr(a, 'X', (size_t)p) == NULL, "found the target at %d with n = %d", p, p);
		}
	}
	CASE("every c -300..300 in a buffer holding all 256 byte values") {
		for (int i = 0; i < 256; i++) a[i] = (unsigned char)(255 - i);
		for (int c = -300; c <= 300 && !hm_failed(); c++)
			CHECK(ft_memchr(a, c, 256) == memchr(a, c, 256), "c = %d (byte 0x%02x): wrong pointer", c, (unsigned char)c);
	}
	CASE("returns the FIRST of several occurrences") {
		const char s[] = "xxaxxaxxa";
		CHECK(ft_memchr(s, 'a', 9) == s + 2, "not the first occurrence");
	}
	CASE("[ASan] byte absent: reads exactly n bytes (array of exactly 9 bytes)") {
		char s[9] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i'};
		CHECK(ft_memchr(s, 'z', 9) == NULL, "found a missing byte");
		CHECK(ft_memchr(s, 'i', 9) == s + 8, "last byte not found");
	}
	CASE("16 MB buffer, byte at the very end") {
		unsigned char *p = malloc(16u << 20);
		memset(p, 'a', 16u << 20);
		p[(16u << 20) - 1] = 'b';
		CHECK(ft_memchr(p, 'b', 16u << 20) == p + (16u << 20) - 1, "not found");
		free(p);
	}
}
#endif

#ifdef HAS_ft_memcmp
static void	more_ft_memcmp(void)
{
	static unsigned char a[512], b[512];

	named_ft_memcmp();
	CASE("difference at every position 0..199, both signs, every n around it") {
		for (int p = 0; p < 200 && !hm_failed(); p++) {
			memset(a, 'm', 210); memset(b, 'm', 210);
			b[p] = 'n';
			CHECK(ft_memcmp(a, b, 210) < 0, "diff at %d: expected < 0", p);
			CHECK(ft_memcmp(b, a, 210) > 0, "diff at %d: expected > 0", p);
			CHECK(ft_memcmp(a, b, (size_t)p) == 0, "diff at %d but n = %d: expected 0", p, p);
			CHECK(ft_memcmp(a, b, (size_t)p + 1) < 0, "diff at %d, n = %d: expected < 0", p, p + 1);
		}
	}
	CASE("exhaustive: every pair of 3-byte buffers over {00,01,7f,80,ff}, n = 0..3") {
		const unsigned char al[5] = {0x00, 0x01, 0x7f, 0x80, 0xff};
		for (int x = 0; x < 125 && !hm_failed(); x++)
			for (int y = 0; y < 125 && !hm_failed(); y++) {
				unsigned char p[3] = {al[x % 5], al[x / 5 % 5], al[x / 25]};
				unsigned char q[3] = {al[y % 5], al[y / 5 % 5], al[y / 25]};
				for (size_t n = 0; n <= 3; n++)
					CHECK(SIGN(ft_memcmp(p, q, n)) == SIGN(memcmp(p, q, n)),
						"wrong sign for %02x%02x%02x vs %02x%02x%02x n=%zu", p[0], p[1], p[2], q[0], q[1], q[2], n);
			}
	}
	CASE("[ASan] reads exactly n bytes (arrays of exactly 5 bytes)") {
		char x[5] = {'a', 'b', 'c', 'd', 'e'}, y[5] = {'a', 'b', 'c', 'd', 'e'};
		CHECK(ft_memcmp(x, y, 5) == 0, "equal buffers");
	}
	CASE("16 MB, differ only in the last byte") {
		unsigned char *x = malloc(16u << 20), *y = malloc(16u << 20);
		memset(x, 7, 16u << 20); memset(y, 7, 16u << 20);
		CHECK(ft_memcmp(x, y, 16u << 20) == 0, "equal 16 MB buffers");
		y[(16u << 20) - 1] = 8;
		CHECK(ft_memcmp(x, y, 16u << 20) < 0, "last byte differs: expected < 0");
		free(x); free(y);
	}
}
#endif

/* -------------------------------- strings ------------------------------ */

#ifdef HAS_ft_strlcpy
static void	more_ft_strlcpy(void)
{
	static char a[256], b[256], s[256];

	named_ft_strlcpy();
	CASE("exhaustive: source length 0..40 x size 0..48") {
		for (int l = 0; l <= 40 && !hm_failed(); l++)
			for (size_t n = 0; n <= 48 && !hm_failed(); n++) {
				rand_str(s, (size_t)l, "abcdefghijklmnopqrstuvwxyz");
				memset(a, 'X', 80); memset(b, 'X', 80);
				size_t r1 = ft_strlcpy(a, s, n), r2 = ref_strlcpy(b, s, n);
				CHECK(r1 == r2, "len(src)=%d size=%zu: returned %zu, expected %zu", l, n, r1, r2);
				CHECK(memcmp(a, b, 80) == 0, "len(src)=%d size=%zu: dst = %s, expected %s", l, n, hm_reprn(a, 50), hm_reprn(b, 50));
			}
	}
	CASE("source with every byte 1..255") {
		for (int i = 0; i < 255; i++) s[i] = (char)(i + 1);
		s[255] = 0;
		size_t r = ft_strlcpy(a, s, 256);
		CHECK(r == 255 && memcmp(a, s, 256) == 0, "wrong copy or return (%zu)", r);
	}
	CASE("[ASan] never writes past size (dst array of exactly 5 bytes)") {
		char d[5];
		size_t r = ft_strlcpy(d, "hello world", 5);
		CHECK(r == 11 && strcmp(d, "hell") == 0, "returned %zu, dst = %s", r, hm_repr(d));
	}
	CASE("size = 1 writes only the terminator") {
		memset(a, 'X', 8);
		size_t r = ft_strlcpy(a, "abc", 1);
		CHECK(r == 3 && a[0] == 0 && a[1] == 'X', "returned %zu, dst = %s", r, hm_reprn(a, 4));
	}
	CASE("1 MB source, size 10: returns the full length") {
		char *src = malloc(1 << 20);
		memset(src, 'q', (1 << 20) - 1);
		src[(1 << 20) - 1] = 0;
		CHECK(ft_strlcpy(a, src, 10) == (1 << 20) - 1, "wrong return value");
		CHECK(strcmp(a, "qqqqqqqqq") == 0, "dst = %s", hm_repr(a));
		free(src);
	}
}
#endif

#ifdef HAS_ft_strlcat
static void	more_ft_strlcat(void)
{
	static char a[256], b[256], s[256];

	named_ft_strlcat();
	CASE("exhaustive: dst length 0..24 x src length 0..24 x size 0..52") {
		for (int dl = 0; dl <= 24 && !hm_failed(); dl++)
			for (int sl = 0; sl <= 24 && !hm_failed(); sl++)
				for (size_t n = 0; n <= 52 && !hm_failed(); n++) {
					rand_str(s, (size_t)sl, "0123456789");
					memset(a, 'X', 80); memset(b, 'X', 80);
					rand_str(a, (size_t)dl, "abcdef");
					memcpy(b, a, (size_t)dl + 1);
					size_t r1 = ft_strlcat(a, s, n), r2 = ref_strlcat(b, s, n);
					CHECK(r1 == r2, "dstlen=%d srclen=%d size=%zu: returned %zu, expected %zu", dl, sl, n, r1, r2);
					CHECK(memcmp(a, b, 80) == 0, "dstlen=%d srclen=%d size=%zu: dst = %s, expected %s", dl, sl, n, hm_reprn(a, 60), hm_reprn(b, 60));
				}
	}
	CASE("[ASan] never writes past size (dst array of exactly 8 bytes)") {
		char d[8] = "abc";
		size_t r = ft_strlcat(d, "defghijkl", 8);
		CHECK(r == 12 && strcmp(d, "abcdefg") == 0, "returned %zu, dst = %s", r, hm_repr(d));
	}
	CASE("size smaller than dst length, for every size: dst untouched") {
		for (size_t n = 0; n <= 10 && !hm_failed(); n++) {
			strcpy(a, "0123456789"); strcpy(b, a);
			size_t r = ft_strlcat(a, "abc", n);
			CHECK(r == n + 3 && strcmp(a, b) == 0, "size=%zu: returned %zu, dst = %s", n, r, hm_repr(a));
		}
	}
	CASE("1 MB source appended with size 20") {
		char *src = malloc(1 << 20);
		memset(src, 'z', (1 << 20) - 1);
		src[(1 << 20) - 1] = 0;
		strcpy(a, "head");
		CHECK(ft_strlcat(a, src, 20) == 4 + (1 << 20) - 1, "wrong return value");
		CHECK(strlen(a) == 19, "dst length %zu, expected 19", strlen(a));
		free(src);
	}
}
#endif

#ifdef HAS_ft_strchr
static void	more_ft_strchr(void)
{
	static char s[300];

	named_ft_strchr();
	CASE("every c -300..300 in a string of all bytes 1..255") {
		for (int i = 0; i < 255; i++) s[i] = (char)(255 - i);
		s[255] = 0;
		for (int c = -300; c <= 300 && !hm_failed(); c++)
			CHECK(ft_strchr(s, c) == strchr(s, c), "c = %d (byte 0x%02x): returned offset %ld, expected %ld", c, (unsigned char)c, ft_strchr(s, c) ? (long)(ft_strchr(s, c) - s) : -1L, strchr(s, c) ? (long)(strchr(s, c) - s) : -1L);
	}
	CASE("first of several occurrences, target at every position 0..199") {
		for (int p = 0; p < 200 && !hm_failed(); p++) {
			memset(s, 'a', 250); s[250] = 0;
			s[p] = 'X'; s[p + 30] = 'X';
			CHECK(ft_strchr(s, 'X') == s + p, "target at %d", p);
		}
	}
	CASE("[ASan] char absent: stops at '\\0' (array of exactly 4 bytes)") {
		char t[4] = "abc";
		CHECK(ft_strchr(t, 'z') == NULL, "found a missing char");
		CHECK(ft_strchr(t, 0) == t + 3, "'\\0' not found");
	}
	CASE("1 MB string, char at the end and absent") {
		char *p = malloc(1 << 20);
		memset(p, 'a', (1 << 20) - 1);
		p[(1 << 20) - 2] = 'b';
		p[(1 << 20) - 1] = 0;
		CHECK(ft_strchr(p, 'b') == p + (1 << 20) - 2, "not found");
		CHECK(ft_strchr(p, 'c') == NULL, "found a missing char");
		free(p);
	}
}
#endif

#ifdef HAS_ft_strrchr
static void	more_ft_strrchr(void)
{
	static char s[300];

	named_ft_strrchr();
	CASE("every c -300..300 in a string of all bytes 1..255") {
		for (int i = 0; i < 255; i++) s[i] = (char)(i + 1);
		s[255] = 0;
		for (int c = -300; c <= 300 && !hm_failed(); c++)
			CHECK(ft_strrchr(s, c) == strrchr(s, c), "c = %d (byte 0x%02x): returned offset %ld, expected %ld", c, (unsigned char)c, ft_strrchr(s, c) ? (long)(ft_strrchr(s, c) - s) : -1L, strrchr(s, c) ? (long)(strrchr(s, c) - s) : -1L);
	}
	CASE("last of several occurrences, target at every position 30..229") {
		for (int p = 30; p < 230 && !hm_failed(); p++) {
			memset(s, 'a', 250); s[250] = 0;
			s[p] = 'X'; s[p - 30] = 'X';
			CHECK(ft_strrchr(s, 'X') == s + p, "target at %d", p);
		}
	}
	CASE("[ASan] char absent (array of exactly 4 bytes)") {
		char t[4] = "abc";
		CHECK(ft_strrchr(t, 'z') == NULL, "found a missing char");
		CHECK(ft_strrchr(t, 'a') == t, "first char");
	}
	CASE("1 MB string") {
		char *p = malloc(1 << 20);
		memset(p, 'a', (1 << 20) - 1);
		p[0] = 'b';
		p[(1 << 20) - 1] = 0;
		CHECK(ft_strrchr(p, 'b') == p, "not found at index 0");
		CHECK(ft_strrchr(p, 'a') == p + (1 << 20) - 2, "last 'a' not found");
		free(p);
	}
}
#endif

#ifdef HAS_ft_strncmp
static void	more_ft_strncmp(void)
{
	static char st[100][9];

	named_ft_strncmp();
	CASE("exhaustive: every pair of strings over {a,01,80,ff} of length <= 3, n = 0..4") {
		int ns = enum_strs(st, "a\x01\x80\xff", 3);
		for (int x = 0; x < ns && !hm_failed(); x++)
			for (int y = 0; y < ns && !hm_failed(); y++)
				for (size_t n = 0; n <= 4; n++)
					CHECK(SIGN(ft_strncmp(st[x], st[y], n)) == SIGN(strncmp(st[x], st[y], n)),
						"wrong sign: %s vs %s n=%zu", hm_repr(st[x]), hm_repr(st[y]), n);
	}
	CASE("difference at every position 0..149") {
		char a[160], b[160];
		for (int p = 0; p < 150 && !hm_failed(); p++) {
			memset(a, 'k', 155); a[155] = 0; memcpy(b, a, 156);
			b[p] = 'l';
			CHECK(ft_strncmp(a, b, 200) < 0 && ft_strncmp(b, a, 200) > 0, "diff at %d: wrong sign", p);
			CHECK(ft_strncmp(a, b, (size_t)p) == 0, "diff at %d, n = %d: expected 0", p, p);
		}
	}
	CASE("[ASan] reads at most n bytes (arrays of exactly 3 bytes, no terminator)") {
		char x[3] = {'a', 'b', 'c'}, y[3] = {'a', 'b', 'c'};
		CHECK(ft_strncmp(x, y, 3) == 0, "equal");
	}
	CASE("one string is a prefix of the other, every n 0..10") {
		for (size_t n = 0; n <= 10 && !hm_failed(); n++) {
			CHECK(SIGN(ft_strncmp("abc", "abcdef", n)) == SIGN(strncmp("abc", "abcdef", n)), "n=%zu", n);
			CHECK(SIGN(ft_strncmp("abcdef", "abc", n)) == SIGN(strncmp("abcdef", "abc", n)), "n=%zu (reversed)", n);
		}
	}
	CASE("1 MB equal strings, n = SIZE_MAX") {
		char *x = malloc(1 << 20), *y = malloc(1 << 20);
		memset(x, 'e', (1 << 20) - 1); x[(1 << 20) - 1] = 0;
		memcpy(y, x, 1 << 20);
		CHECK(ft_strncmp(x, y, SIZE_MAX) == 0, "equal 1 MB strings");
		free(x); free(y);
	}
}
#endif

#ifdef HAS_ft_strnstr
static void	more_ft_strnstr(void)
{
	static char hs[300][9], nd[20][9];

	named_ft_strnstr();
	CASE("exhaustive: every haystack over {a,b} of length <= 7 x needle <= 3 x len 0..9") {
		int nh = enum_strs(hs, "ab", 7), nn = enum_strs(nd, "ab", 3);
		for (int h = 0; h < nh && !hm_failed(); h++)
			for (int k = 0; k < nn && !hm_failed(); k++)
				for (size_t len = 0; len <= 9; len++)
					CHECK(ft_strnstr(hs[h], nd[k], len) == ref_strnstr(hs[h], nd[k], len),
						"ft_strnstr(%s, %s, %zu) wrong", hm_repr(hs[h]), hm_repr(nd[k]), len);
	}
	CASE("needle at every position of a 100-char haystack, every len around it") {
		char h[120];
		for (int p = 0; p < 97 && !hm_failed(); p++) {
			memset(h, '.', 100); h[100] = 0;
			memcpy(h + p, "abc", 3);
			for (size_t len = (size_t)p; len <= (size_t)p + 4; len++)
				CHECK(ft_strnstr(h, "abc", len) == ref_strnstr(h, "abc", len), "needle at %d, len %zu", p, len);
		}
	}
	CASE("[UB] haystack array with no terminator, len = its size") {
		char h[6] = {'a', 'b', 'c', 'd', 'e', 'f'};
		CHECK(ft_strnstr(h, "ef", 6) == h + 4, "\"ef\" not found");
		CHECK(ft_strnstr(h, "fg", 6) == NULL, "\"fg\" found");
		CHECK(ft_strnstr(h, "abcdefg", 6) == NULL, "needle longer than len");
	}
	CASE("1 MB haystack, needle at the end") {
		char *p = malloc(1 << 20);
		memset(p, 'a', (1 << 20) - 1); p[(1 << 20) - 1] = 0;
		memcpy(p + (1 << 20) - 4, "xyz", 3);
		CHECK(ft_strnstr(p, "xyz", SIZE_MAX) == p + (1 << 20) - 4, "not found");
		CHECK(ft_strnstr(p, "xyz", (1 << 20) - 2) == NULL, "found past len");
		free(p);
	}
}
#endif

#ifdef HAS_ft_atoi
static void	more_ft_atoi(void)
{
	static const char *t[] = {"0", "-0", "+0", "1", "-1", "+1", "7", "-7", "10", "-10", "2147483647",
		"-2147483648", "2147483646", "-2147483647", "1000000000", "-1000000000", "999999999",
		"   42", "\t42", "\n42", "\v42", "\f42", "\r42", " \t\n\v\f\r-42", " \t\n\v\f\r+42", "42   ",
		"42abc", "42-42", "42+1", "4 2", "4\t2", "+-1", "-+1", "--1", "++1", "+ 1", "- 1", " + 1",
		"-", "+", "", "   ", "abc", "a42", "\x80" "42", "\xff" "42", "\x01" "42", "\b42", "\x1b" "42",
		"\x7f" "42", "0x42", "042", "00000000000000000000042", "-00000000000000000000042",
		"+00000000000000000000042", "1e5", "3.14", "-3.14", "1234567890", "-1234567890",
		"2147483647abc", "-2147483648 ", "\t\t\t\t+000123\t", " -9 ", "\n\n\n\n-2147483648",
		"0000000000000000000000000000000000000000000000000000000000000002147483647", "12\0" "34",
		"  \t -0000", "-a1", "+a1", "1-", "1+", "  12 34", " 0 ", "\v\f\r\n\t 2", "\xa0" "42", "\x85" "42"};

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_atoi(%s)", hm_repr(t[i])))
			CHECK(ft_atoi(t[i]) == atoi(t[i]), "returned %d, expected %d", ft_atoi(t[i]), atoi(t[i]));
	CASE("every byte 0..255 in front of \"42\" (which ones are whitespace)") {
		char s[8];
		for (int c = 0; c < 256 && !hm_failed(); c++) {
			s[0] = (char)c; strcpy(s + 1, "42");
			CHECK(ft_atoi(s) == atoi(s), "byte %d before \"42\": returned %d, expected %d", c, ft_atoi(s), atoi(s));
		}
	}
	CASE("every byte 0..255 between the sign and the digits") {
		char s[8];
		for (int c = 0; c < 256 && !hm_failed(); c++) {
			s[0] = '-'; s[1] = (char)c; strcpy(s + 2, "42");
			CHECK(ft_atoi(s) == atoi(s), "\"-\" + byte %d + \"42\": returned %d, expected %d", c, ft_atoi(s), atoi(s));
		}
	}
	CASE("every byte 0..255 after \"42\" stops the number") {
		char s[8];
		for (int c = 0; c < 256 && !hm_failed(); c++) {
			strcpy(s, "42"); s[2] = (char)c; strcpy(s + 3, "7");
			CHECK(ft_atoi(s) == atoi(s), "\"42\" + byte %d + \"7\": returned %d, expected %d", c, ft_atoi(s), atoi(s));
		}
	}
	CASE("exhaustive: every int from -200000 to 200000") {
		char s[32];
		for (int v = -200000; v <= 200000 && !hm_failed(); v++) {
			snprintf(s, sizeof s, "%d", v);
			CHECK(ft_atoi(s) == v, "ft_atoi(\"%s\") = %d", s, ft_atoi(s));
		}
	}
	CASE("boundaries: the 2000 ints closest to INT_MIN and INT_MAX") {
		char s[32];
		for (int k = 0; k < 1000 && !hm_failed(); k++) {
			snprintf(s, sizeof s, "%d", INT_MAX - k);
			CHECK(ft_atoi(s) == INT_MAX - k, "ft_atoi(\"%s\") = %d", s, ft_atoi(s));
			snprintf(s, sizeof s, "%d", INT_MIN + k);
			CHECK(ft_atoi(s) == INT_MIN + k, "ft_atoi(\"%s\") = %d", s, ft_atoi(s));
		}
	}
	CASE("every power of 10 and of 2 (+/- 1) with random whitespace and sign") {
		char s[64];
		const char *ws = " \t\n\v\f\r";
		for (long base = 1; base <= INT_MAX && !hm_failed(); base *= 2)
			for (int d = -1; d <= 1; d++) {
				long v = base + d;
				if (v > INT_MAX) continue;
				int k = 0, nw = (int)(hm_rand() % 4);
				for (int i = 0; i < nw; i++) s[k++] = ws[hm_rand() % 6];
				snprintf(s + k, sizeof s - (size_t)k, "%s%ld", hm_rand() % 2 ? "-" : (hm_rand() % 2 ? "+" : ""), v);
				CHECK(ft_atoi(s) == atoi(s), "ft_atoi(%s) = %d, expected %d", hm_repr(s), ft_atoi(s), atoi(s));
			}
		for (long base = 1; base <= INT_MAX && !hm_failed(); base *= 10)
			for (int d = -1; d <= 1; d++) {
				snprintf(s, sizeof s, "-%ld", base + d);
				CHECK(ft_atoi(s) == atoi(s), "ft_atoi(%s) = %d, expected %d", hm_repr(s), ft_atoi(s), atoi(s));
			}
	}
	CASE(hm_fmt("fuzz: %d strings with random whitespace / signs / zeros / garbage", FUZZ)) {
		const char *ws = " \t\n\v\f\r", *junk = "abc -+.x\t0";
		char s[128];
		for (int it = 0; it < FUZZ && !hm_failed(); it++) {
			int k = 0;
			for (int i = (int)(hm_rand() % 5); i > 0; i--) s[k++] = ws[hm_rand() % 6];
			int sg = (int)(hm_rand() % 6);
			if (sg == 0) s[k++] = '-';
			else if (sg == 1) s[k++] = '+';
			else if (sg == 2) { s[k++] = '-'; s[k++] = '+'; }
			for (int i = (int)(hm_rand() % 4); i > 0; i--) s[k++] = '0';
			k += snprintf(s + k, 20, "%u", hm_rand() % 2147483647u);
			for (int i = (int)(hm_rand() % 3); i > 0; i--) s[k++] = junk[hm_rand() % 10];
			s[k] = 0;
			CHECK(ft_atoi(s) == atoi(s), "ft_atoi(%s) = %d, expected %d", hm_repr(s), ft_atoi(s), atoi(s));
		}
	}
}
#endif

/* ------------------------------ allocation ------------------------------ */

#ifdef HAS_ft_calloc
static void	more_ft_calloc(void)
{
	static const size_t t[][2] = {{1, 1}, {1, 7}, {7, 1}, {3, 5}, {5, 3}, {1, 4096}, {4096, 1},
		{1000, 1000}, {1, 1 << 20}, {255, 255}, {2, 0x7fff}, {13, 17}, {sizeof(long), 9}};

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_calloc(%zu, %zu): zeroed, %zu bytes", t[i][0], t[i][1], t[i][0] * t[i][1])) {
			unsigned char *p = ft_calloc(t[i][0], t[i][1]);
			CHECK(p != NULL, "returned NULL");
			for (size_t k = 0; p && k < t[i][0] * t[i][1] && !hm_failed(); k++)
				CHECK(p[k] == 0, "byte %zu is not zero", k);
			WCHECK(!p || hm_size_of(p) == (long)(t[i][0] * t[i][1]), "allocated %ld bytes", hm_size_of(p));
			free(p);
		}
	CASE("every count 1..4 x size 1..300: zeroed and right size") {
		for (size_t c = 1; c <= 4 && !hm_failed(); c++)
			for (size_t s = 1; s <= 300 && !hm_failed(); s++) {
				unsigned char *p = ft_calloc(c, s);
				CHECK(p != NULL, "ft_calloc(%zu, %zu) returned NULL", c, s);
				for (size_t k = 0; p && k < c * s; k++)
					if (p[k]) { hm_fail("ft_calloc(%zu, %zu): byte %zu not zero", c, s, k); break; }
				CHECK(!p || hm_size_of(p) >= (long)(c * s), "ft_calloc(%zu, %zu) allocated only %ld bytes", c, s, hm_size_of(p));
				free(p);
			}
	}
	CASE("[UB] every overflowing product returns NULL") {
		static const size_t ov[][2] = {{SIZE_MAX, 2}, {2, SIZE_MAX}, {SIZE_MAX / 2 + 1, 2},
			{(size_t)1 << 33, (size_t)1 << 31}, {(size_t)1 << 32, (size_t)1 << 32}, {SIZE_MAX, SIZE_MAX}};
		for (int i = 0; i < 6; i++) {
			void *p = ft_calloc(ov[i][0], ov[i][1]);
			WCHECK(p == NULL, "ft_calloc(%zu, %zu) did not return NULL", ov[i][0], ov[i][1]);
			free(p);
		}
	}
	CASE("malloc failure: every allocation of ft_calloc(3, 5)") {
		EVERY_ALLOC(ft_calloc(3, 5), free(R));
	}
	CASE("1000 allocations are all distinct and freeable") {
		void *p[1000];
		for (int i = 0; i < 1000; i++) p[i] = ft_calloc(1, (size_t)i % 7);
		for (int i = 1; i < 1000 && !hm_failed(); i++)
			CHECK(p[i] && p[i] != p[i - 1], "allocation %d is NULL or reused", i);
		for (int i = 0; i < 1000; i++) free(p[i]);
	}
}
#endif

#ifdef HAS_ft_strdup
static void	more_ft_strdup(void)
{
	CASE("every length 0..400") {
		char s[401];
		for (int l = 0; l <= 400 && !hm_failed(); l++) {
			rand_str(s, (size_t)l, "abcdefghijklmnopqrstuvwxyz0123456789");
			char *d = ft_strdup(s);
			CHECK(d && strcmp(d, s) == 0, "length %d: wrong copy", l);
			WCHECK(!d || hm_size_of(d) == l + 1, "length %d: allocated %ld bytes", l, hm_size_of(d));
			free(d);
		}
	}
	CASE("every byte 1..255") {
		char s[256];
		for (int i = 0; i < 255; i++) s[i] = (char)(i + 1);
		s[255] = 0;
		char *d = ft_strdup(s);
		CHECK(d && memcmp(d, s, 256) == 0, "wrong copy");
		free(d);
	}
	CASE("copy is independent from the source") {
		char s[] = "change me";
		char *d = ft_strdup(s);
		s[0] = 'X';
		CHECK(d && d[0] == 'c', "copy follows the source");
		free(d);
	}
	CASE("malloc failure: every allocation") {
		EVERY_ALLOC(ft_strdup("lorem ipsum"), free(R));
		EVERY_ALLOC(ft_strdup(""), free(R));
	}
	CASE("4 MB string") {
		char *s = malloc(4u << 20);
		memset(s, 'd', (4u << 20) - 1); s[(4u << 20) - 1] = 0;
		char *d = ft_strdup(s);
		CHECK(d && memcmp(d, s, 4u << 20) == 0, "wrong copy");
		free(d); free(s);
	}
}
#endif

/* ------------------------------- Part 2 ------------------------------- */

static void	ref_substr(char *out, const char *s, unsigned st, size_t len)
{
	size_t sl = strlen(s), n;
	if (st >= sl) { out[0] = 0; return ; }
	n = sl - st;
	if (len < n) n = len;
	memcpy(out, s + st, n);
	out[n] = 0;
}

static void	ref_strtrim(char *out, const char *s, const char *set)
{
	size_t b = 0, e = strlen(s);
	while (b < e && strchr(set, s[b])) b++;
	while (e > b && strchr(set, s[e - 1])) e--;
	memcpy(out, s + b, e - b);
	out[e - b] = 0;
}

static int	ref_split(char *buf, char c, char **w)
{
	size_t len = strlen(buf), i = 0;
	int n = 0;
	while (i < len) {
		if (buf[i] == c) { buf[i++] = 0; continue ; }
		w[n++] = buf + i;
		while (i < len && buf[i] != c) i++;
	}
	w[n] = NULL;
	return (n);
}

#ifdef HAS_ft_substr
static void	more_ft_substr(void)
{
	static char want[512], s[512];

	CASE("exhaustive on \"hello world\": every start 0..15 x every len 0..15 (+ exact size)") {
		for (unsigned st = 0; st <= 15 && !hm_failed(); st++)
			for (size_t l = 0; l <= 15 && !hm_failed(); l++) {
				char *r = ft_substr("hello world", st, l);
				ref_substr(want, "hello world", st, l);
				CHECK(r && strcmp(r, want) == 0, "ft_substr(\"hello world\", %u, %zu) = %s, expected %s", st, l, hm_repr(r), hm_repr(want));
				WCHECK(!r || hm_size_of(r) == (long)strlen(want) + 1, "ft_substr(\"hello world\", %u, %zu) allocated %ld bytes (needs %zu)", st, l, hm_size_of(r), strlen(want) + 1);
				free(r);
			}
	}
	CASE(hm_fmt("fuzz: %d random strings / starts / lengths", FUZZ / 4)) {
		for (int it = 0; it < FUZZ / 4 && !hm_failed(); it++) {
			size_t sl = hm_rand() % 200;
			rand_str(s, sl, "abcdefgh");
			unsigned st = hm_rand() % 250;
			size_t l = hm_rand() % 8 == 0 ? SIZE_MAX : hm_rand() % 250;
			char *r = ft_substr(s, st, l);
			ref_substr(want, s, st, l);
			CHECK(r && strcmp(r, want) == 0, "ft_substr(<len %zu>, %u, %zu) = %s, expected %s", sl, st, l, hm_repr(r), hm_repr(want));
			free(r);
		}
	}
	CASE("result is always a new allocation (even when empty or whole)") {
		const char *s0 = "abc";
		char *r1 = ft_substr(s0, 0, 3), *r2 = ft_substr(s0, 10, 3);
		CHECK(r1 && r1 != s0 && hm_size_of(r1) > 0, "whole string: not a new allocation");
		CHECK(r2 && hm_size_of(r2) > 0, "empty result: not a freeable allocation");
		free(r1); free(r2);
	}
	CASE("malloc failure: every allocation, several inputs") {
		EVERY_ALLOC(ft_substr("hello world", 3, 4), free(R));
		EVERY_ALLOC(ft_substr("hello world", 30, 4), free(R));
		EVERY_ALLOC(ft_substr("", 0, 0), free(R));
	}
	CASE("4 MB string, middle slice of 1 MB") {
		char *big = malloc(4u << 20);
		for (size_t i = 0; i < (4u << 20) - 1; i++) big[i] = (char)('a' + i % 26);
		big[(4u << 20) - 1] = 0;
		char *r = ft_substr(big, 1u << 20, 1u << 20);
		CHECK(r && strlen(r) == (1u << 20) && memcmp(r, big + (1u << 20), 1u << 20) == 0, "wrong slice");
		free(r); free(big);
	}
}
#endif

#ifdef HAS_ft_strjoin
static void	more_ft_strjoin(void)
{
	static char x[600], y[600], want[1300];

	named_ft_strjoin();
	CASE("every length pair 0..30 x 0..30 (content + exact size)") {
		for (int a = 0; a <= 30 && !hm_failed(); a++)
			for (int b = 0; b <= 30 && !hm_failed(); b++) {
				rand_str(x, (size_t)a, "abc"); rand_str(y, (size_t)b, "xyz");
				char *r = ft_strjoin(x, y);
				snprintf(want, sizeof want, "%s%s", x, y);
				CHECK(r && strcmp(r, want) == 0, "lengths %d+%d: got %s", a, b, hm_repr(r));
				WCHECK(!r || hm_size_of(r) == a + b + 1, "lengths %d+%d: allocated %ld bytes", a, b, hm_size_of(r));
				free(r);
			}
	}
	CASE(hm_fmt("fuzz: %d random pairs with every byte 1..255", FUZZ / 4)) {
		for (int it = 0; it < FUZZ / 4 && !hm_failed(); it++) {
			size_t a = hm_rand() % 500, b = hm_rand() % 500;
			for (size_t i = 0; i < a; i++) x[i] = (char)(hm_rand() % 255 + 1);
			for (size_t i = 0; i < b; i++) y[i] = (char)(hm_rand() % 255 + 1);
			x[a] = 0; y[b] = 0;
			char *r = ft_strjoin(x, y);
			CHECK(r && memcmp(r, x, a) == 0 && memcmp(r + a, y, b + 1) == 0, "lengths %zu+%zu: wrong result", a, b);
			free(r);
		}
	}
	CASE("the result is a new string, inputs untouched") {
		char p[] = "abc", q[] = "def";
		char *r = ft_strjoin(p, q);
		CHECK(r && r != p && r != q && strcmp(p, "abc") == 0 && strcmp(q, "def") == 0, "inputs modified or reused");
		free(r);
	}
	CASE("malloc failure: every allocation") {
		EVERY_ALLOC(ft_strjoin("hello ", "world"), free(R));
		EVERY_ALLOC(ft_strjoin("", ""), free(R));
	}
	CASE("2 MB + 2 MB join") {
		char *p = malloc(2u << 20), *q = malloc(2u << 20);
		memset(p, 'p', (2u << 20) - 1); p[(2u << 20) - 1] = 0;
		memset(q, 'q', (2u << 20) - 1); q[(2u << 20) - 1] = 0;
		char *r = ft_strjoin(p, q);
		CHECK(r && strlen(r) == (4u << 20) - 2 && r[(2u << 20) - 2] == 'p' && r[(2u << 20) - 1] == 'q', "wrong result");
		free(r); free(p); free(q);
	}
}
#endif

#ifdef HAS_ft_strtrim
static void	more_ft_strtrim(void)
{
	static const char *t[][2] = {{"", ""}, {"a", "a"}, {"a", "b"}, {"ab", "a"}, {"ba", "a"},
		{"aba", "a"}, {"  \t\n hello \n\t  ", " \t\n"}, {"xxxyyyxxx", "xy"}, {"xyzzyx", "zyx"},
		{"   middle   spaces   ", " "}, {"-+-+-+", "+-"}, {"abcdef", "fedcba"}, {"abcdefg", "fedcba"},
		{"gabcdef", "fedcba"}, {"\x80\xff" "x\xff\x80", "\x80\xff"}, {"..a..b..", "."},
		{"trim nothing", "XYZ"}, {"  ", "  "}, {"aaaaaaaaaaaaaaaaaaaaaaaaaab", "a"},
		{"baaaaaaaaaaaaaaaaaaaaaaaaaa", "a"}, {"lorem ipsum dolor sit amet", "te"},
		{"lorem \n ipsum \t dolor \n sit \t amet", " "}, {"set with dups", "sssssss"}};

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_strtrim(%s, %s)", hm_repr(t[i][0]), hm_repr(t[i][1]))) {
			char want[64];
			ref_strtrim(want, t[i][0], t[i][1]);
			char *r = ft_strtrim(t[i][0], t[i][1]);
			CHECK(r && strcmp(r, want) == 0, "got %s, expected %s", hm_repr(r), hm_repr(want));
			WCHECK(!r || hm_size_of(r) == (long)strlen(want) + 1, "allocated %ld bytes (needs %zu)", hm_size_of(r), strlen(want) + 1);
			free(r);
		}
	CASE(hm_fmt("fuzz: %d random strings and sets", FUZZ / 4)) {
		char s[200], set[8], want[200];
		for (int it = 0; it < FUZZ / 4 && !hm_failed(); it++) {
			rand_str(s, hm_rand() % 150, "ab c.");
			rand_str(set, hm_rand() % 4, "ab c.");
			ref_strtrim(want, s, set);
			char *r = ft_strtrim(s, set);
			CHECK(r && strcmp(r, want) == 0, "ft_strtrim(%s, %s) = %s, expected %s", hm_repr(s), hm_repr(set), hm_repr(r), hm_repr(want));
			free(r);
		}
	}
	CASE("set holding every byte 1..255 trims everything") {
		char set[256];
		for (int i = 0; i < 255; i++) set[i] = (char)(i + 1);
		set[255] = 0;
		char *r = ft_strtrim("any string at all \xff", set);
		CHECK(r && r[0] == 0, "got %s", hm_repr(r));
		free(r);
	}
	CASE("malloc failure: every allocation, several inputs") {
		EVERY_ALLOC(ft_strtrim("  hello  ", " "), free(R));
		EVERY_ALLOC(ft_strtrim("    ", " "), free(R));
		EVERY_ALLOC(ft_strtrim("abc", ""), free(R));
	}
	CASE("1 MB of spaces around one word") {
		char *s = malloc((2u << 20) + 2);
		memset(s, ' ', (2u << 20) + 1);
		s[1u << 20] = 'W';
		s[(2u << 20) + 1] = 0;
		char *r = ft_strtrim(s, " ");
		CHECK(r && strcmp(r, "W") == 0, "got %s", hm_repr(r));
		free(r); free(s);
	}
}
#endif

#ifdef HAS_ft_split
static int	split_words_exact(char **r)
{
	for (int i = 0; r && r[i]; i++)
		if (hm_size_of(r[i]) != (long)strlen(r[i]) + 1)
			return (i);
	return (-1);
}

static void	more_ft_split(void)
{
	static const struct { const char *s; char c; } t[] = {
		{"a", 'a'}, {"aa", 'a'}, {"ab", 'a'}, {"ba", 'a'}, {"aba", 'a'}, {"bab", 'a'},
		{"\t\tword\t\t", '\t'}, {"one\ntwo\nthree\n", '\n'}, {"x-y-z", '-'}, {"--x--y--z--", '-'},
		{"no separator here", ','}, {"\xff" "a\xff" "b\xff", '\xff'}, {"\x01" "a\x01\x01" "b", '\x01'},
		{"    many    spaces    between    words    ", ' '}, {"split  ||this|for|me|||||!|", '|'},
		{"0 0 0 0 0 0 0 0 0 0 0 0", ' '}, {"lorem ipsum dolor sit amet, consectetur adipiscing elit", ' '},
		{"ccccccccccccccccccccc", 'c'}, {"cccccccccccccccccccca", 'c'}, {"acccccccccccccccccccc", 'c'},
		{"   ", '\0'}, {"", 'a'}, {"a b", 'b'}};

	for (size_t i = 0; i < sizeof t / sizeof *t; i++)
		CASE(hm_fmt("ft_split(%s, %s)", hm_repr(t[i].s), hm_reprn(&t[i].c, 1))) {
			char buf[128], *w[64];
			strcpy(buf, t[i].s);
			ref_split(buf, t[i].c, w);
			char **r = ft_split(t[i].s, t[i].c);
			CHECK(check_split(r, (const char **)w), "got %s", split_repr(r));
			int bad = split_words_exact(r);
			WCHECK(!r || bad < 0, "word %d allocated %ld bytes (needs %zu)", bad, bad >= 0 ? hm_size_of(r[bad]) : 0L, bad >= 0 ? strlen(r[bad]) + 1 : 0);
			free_split(r);
		}
	CASE(hm_fmt("fuzz: %d strings with random separators (including \\x01 and \\xff)", FUZZ / 4)) {
		char s[200], buf[200], *w[200];
		const char seps[] = {' ', 'a', '\x01', '\xff', 'b'};
		for (int it = 0; it < FUZZ / 4 && !hm_failed(); it++) {
			rand_str(s, hm_rand() % 120, "ab \x01\xff");
			char c = seps[hm_rand() % 5];
			strcpy(buf, s);
			ref_split(buf, c, w);
			char **r = ft_split(s, c);
			CHECK(check_split(r, (const char **)w), "ft_split(%s, %s) = %s", hm_repr(s), hm_reprn(&c, 1), split_repr(r));
			free_split(r);
		}
	}
	CASE("100000 words") {
		char *s = malloc(200001);
		for (int i = 0; i < 200000; i += 2) { s[i] = (char)('a' + i % 26); s[i + 1] = ' '; }
		s[200000] = 0;
		char **r = ft_split(s, ' ');
		int n = 0;
		while (r && r[n]) n++;
		CHECK(n == 100000, "got %d words", n);
		CHECK(!r || (r[0][0] == 'a' && r[0][1] == 0 && r[99999][0] == s[199998]), "wrong words");
		free_split(r); free(s);
	}
	CASE("one 2 MB word") {
		char *s = malloc((2u << 20) + 3);
		memset(s, 'w', (2u << 20) + 2);
		s[0] = ' '; s[(2u << 20) + 1] = ' '; s[(2u << 20) + 2] = 0;
		char **r = ft_split(s, ' ');
		CHECK(r && r[0] && strlen(r[0]) == (2u << 20) && r[1] == NULL, "wrong result");
		free_split(r); free(s);
	}
	CASE("malloc failure: every allocation, 6 different strings") {
		const char *ss[] = {"a", "a b", "  a  b  ", "", "    ", "one two three four five six seven"};
		for (int i = 0; i < 6 && !hm_failed(); i++)
			EVERY_ALLOC(ft_split(ss[i], ' '), free_split((char **)R));
	}
}
#endif

#ifdef HAS_ft_itoa
static void	more_ft_itoa(void)
{
	named_ft_itoa();
	CASE("exhaustive: every int from -100000 to 100000 (content + exact size)") {
		char want[32];
		int size_warned = 0;
		for (int v = -100000; v <= 100000 && !hm_failed(); v++) {
			char *r = ft_itoa(v);
			int wl = snprintf(want, sizeof want, "%d", v);
			CHECK(r && strcmp(r, want) == 0, "ft_itoa(%d) = %s", v, hm_repr(r));
			if (r && !size_warned && hm_size_of(r) != wl + 1) {
				hm_warn("ft_itoa(%d) allocated %ld bytes (needs %d)", v, hm_size_of(r), wl + 1);
				size_warned = 1;
			}
			free(r);
		}
	}
	CASE("every power of 10 and of 2, +/- 1, both signs") {
		char want[32];
		for (long b = 1; b <= INT_MAX && !hm_failed(); b *= 2)
			for (long d = -1; d <= 1; d++)
				for (int sg = -1; sg <= 1; sg += 2) {
					long v = sg * (b + d);
					if (v > INT_MAX || v < INT_MIN) continue;
					char *r = ft_itoa((int)v);
					snprintf(want, sizeof want, "%ld", v);
					CHECK(r && strcmp(r, want) == 0, "ft_itoa(%ld) = %s", v, hm_repr(r));
					free(r);
				}
		for (long b = 1; b <= INT_MAX && !hm_failed(); b *= 10)
			for (long d = -1; d <= 1; d++)
				for (int sg = -1; sg <= 1; sg += 2) {
					long v = sg * (b + d);
					if (v > INT_MAX || v < INT_MIN) continue;
					char *r = ft_itoa((int)v);
					snprintf(want, sizeof want, "%ld", v);
					CHECK(r && strcmp(r, want) == 0, "ft_itoa(%ld) = %s", v, hm_repr(r));
					free(r);
				}
	}
	CASE("the 2000 ints closest to INT_MIN and INT_MAX") {
		char want[32];
		for (int k = 0; k < 1000 && !hm_failed(); k++) {
			char *r = ft_itoa(INT_MIN + k);
			snprintf(want, sizeof want, "%d", INT_MIN + k);
			CHECK(r && strcmp(r, want) == 0, "ft_itoa(%d) = %s", INT_MIN + k, hm_repr(r));
			free(r);
			r = ft_itoa(INT_MAX - k);
			snprintf(want, sizeof want, "%d", INT_MAX - k);
			CHECK(r && strcmp(r, want) == 0, "ft_itoa(%d) = %s", INT_MAX - k, hm_repr(r));
			free(r);
		}
	}
	CASE("malloc failure: every allocation for 0, -42, INT_MIN, INT_MAX") {
		EVERY_ALLOC(ft_itoa(0), free(R));
		EVERY_ALLOC(ft_itoa(-42), free(R));
		EVERY_ALLOC(ft_itoa(INT_MIN), free(R));
		EVERY_ALLOC(ft_itoa(INT_MAX), free(R));
	}
}
#endif

#ifdef HAS_ft_strmapi
static char	map_shift(unsigned int i, char c) { return ((char)(c + (char)(i % 7))); }
static unsigned	g_seen_big[1100];
static int		g_seen_n;
static char	map_record(unsigned int i, char c)
{
	if (g_seen_n < 1100) g_seen_big[g_seen_n] = i;
	g_seen_n++;
	return (c);
}

static void	more_ft_strmapi(void)
{
	CASE(hm_fmt("fuzz: %d random strings, every char and every index checked", FUZZ / 20)) {
		char s[1001];
		for (int it = 0; it < FUZZ / 20 && !hm_failed(); it++) {
			size_t l = hm_rand() % 1000;
			rand_str(s, l, "abcdefghijklmnop");
			char *r = ft_strmapi(s, map_shift);
			CHECK(r != NULL && strlen(r) == l, "length %zu: wrong result length", l);
			for (size_t i = 0; r && i < l && !hm_failed(); i++)
				CHECK(r[i] == (char)(s[i] + (char)(i % 7)), "length %zu: char %zu wrong", l, i);
			free(r);
		}
	}
	CASE("f called exactly once per char with indices 0..999 in order") {
		char s[1001];
		memset(s, 'm', 1000); s[1000] = 0;
		g_seen_n = 0;
		char *r = ft_strmapi(s, map_record);
		CHECK(g_seen_n == 1000, "f called %d times", g_seen_n);
		for (int i = 0; i < 1000 && i < g_seen_n && !hm_failed(); i++)
			CHECK(g_seen_big[i] == (unsigned)i, "call %d received index %u", i, g_seen_big[i]);
		free(r);
	}
	CASE("exact allocation, input untouched") {
		char s[] = "untouched";
		char *r = ft_strmapi(s, map_shift);
		CHECK(strcmp(s, "untouched") == 0, "input modified");
		WCHECK(!r || hm_size_of(r) == 10, "allocated %ld bytes (needs 10)", hm_size_of(r));
		free(r);
	}
	CASE("malloc failure: every allocation") {
		EVERY_ALLOC(ft_strmapi("hello", map_shift), free(R));
		EVERY_ALLOC(ft_strmapi("", map_shift), free(R));
	}
	CASE("2 MB string") {
		char *s = malloc(2u << 20);
		memset(s, 'a', (2u << 20) - 1); s[(2u << 20) - 1] = 0;
		char *r = ft_strmapi(s, map_shift);
		CHECK(r && strlen(r) == (2u << 20) - 1 && r[13] == (char)('a' + 6), "wrong result");
		free(r); free(s);
	}
}
#endif

#ifdef HAS_ft_striteri
static unsigned	g_it_seen[1100];
static int		g_it_n;
static void	iter_record(unsigned int i, char *c)
{
	if (g_it_n < 1100) g_it_seen[g_it_n] = i;
	g_it_n++;
	*c = (char)(*c + (char)(i % 5));
}

static void	more_ft_striteri(void)
{
	CASE("every length 0..1000: chars modified in place, indices in order") {
		char s[1001], o[1001];
		for (int l = 0; l <= 1000 && !hm_failed(); l += 7) {
			rand_str(s, (size_t)l, "ABCDEFGH");
			memcpy(o, s, (size_t)l + 1);
			g_it_n = 0;
			ft_striteri(s, iter_record);
			CHECK(g_it_n == l, "length %d: f called %d times", l, g_it_n);
			for (int i = 0; i < l && !hm_failed(); i++) {
				CHECK(g_it_seen[i] == (unsigned)i, "length %d: call %d received index %u", l, i, g_it_seen[i]);
				CHECK(s[i] == (char)(o[i] + (char)(i % 5)), "length %d: char %d not modified in place", l, i);
			}
			CHECK(s[l] == 0, "terminator modified");
		}
	}
	CASE("f receives a pointer INTO the string (not a copy)") {
		char s[] = "abc";
		g_it_n = 0;
		ft_striteri(s, iter_record);
		CHECK(strcmp(s, "ace") == 0, "got %s", hm_repr(s));
	}
	CASE("2 MB string") {
		char *s = malloc(2u << 20);
		memset(s, 'a', (2u << 20) - 1); s[(2u << 20) - 1] = 0;
		g_it_n = 0;
		ft_striteri(s, iter_record);
		CHECK(g_it_n == (2 << 20) - 1 && s[4] == 'a' + 4, "wrong result");
		free(s);
	}
}
#endif

/* --------------------------------- _fd --------------------------------- */

#ifdef HAS_ft_putchar_fd
static void	more_ft_putchar_fd(void)
{
	CASE("10000 calls write exactly 10000 bytes") {
		FILE *f = tmpfile();
		for (int i = 0; i < 10000; i++) ft_putchar_fd((char)('a' + i % 26), fileno(f));
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == 10000, "wrote %zu bytes", n);
		for (size_t i = 0; i < n && !hm_failed(); i++)
			CHECK(g_big[i] == (char)('a' + i % 26), "byte %zu wrong", i);
		fclose(f);
	}
	CASE("writes on the fd it is given (pipe)") {
		int p[2];
		char c = 0;
		(void)!pipe(p);
		ft_putchar_fd('Z', p[1]);
		close(p[1]);
		CHECK(read(p[0], &c, 1) == 1 && c == 'Z', "nothing read from the pipe");
		close(p[0]);
	}
}
#endif

#ifdef HAS_ft_putstr_fd
static void	more_ft_putstr_fd(void)
{
	CASE("every byte 1..255") {
		char s[256];
		FILE *f = tmpfile();
		for (int i = 0; i < 255; i++) s[i] = (char)(i + 1);
		s[255] = 0;
		ft_putstr_fd(s, fileno(f));
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == 255 && memcmp(g_big, s, 255) == 0, "wrote %zu bytes, content differs", n);
		fclose(f);
	}
	CASE("1 MB string is written completely") {
		char *s = malloc(1 << 20);
		FILE *f = tmpfile();
		for (int i = 0; i < (1 << 20) - 1; i++) s[i] = (char)('A' + i % 26);
		s[(1 << 20) - 1] = 0;
		ft_putstr_fd(s, fileno(f));
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == (1 << 20) - 1 && memcmp(g_big, s, n) == 0, "wrote %zu bytes", n);
		free(s); fclose(f);
	}
	CASE("200 strings of every length 0..199 in a row") {
		char s[200];
		FILE *f = tmpfile();
		size_t k = 0;
		for (int l = 0; l < 200; l++) {
			rand_str(s, (size_t)l, "xyz");
			ft_putstr_fd(s, fileno(f));
			memcpy(g_want + k, s, (size_t)l); k += (size_t)l;
		}
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == k && memcmp(g_big, g_want, k) == 0, "wrote %zu bytes, expected %zu", n, k);
		fclose(f);
	}
}
#endif

#ifdef HAS_ft_putendl_fd
static void	more_ft_putendl_fd(void)
{
	CASE("every length 0..199: string then exactly one newline") {
		char s[200];
		FILE *f = tmpfile();
		size_t k = 0;
		for (int l = 0; l < 200; l++) {
			rand_str(s, (size_t)l, "abc");
			ft_putendl_fd(s, fileno(f));
			memcpy(g_want + k, s, (size_t)l); k += (size_t)l;
			g_want[k++] = '\n';
		}
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == k && memcmp(g_big, g_want, k) == 0, "wrote %zu bytes, expected %zu", n, k);
		fclose(f);
	}
	CASE("1 MB string + newline") {
		char *s = malloc(1 << 20);
		FILE *f = tmpfile();
		memset(s, 'e', (1 << 20) - 1); s[(1 << 20) - 1] = 0;
		ft_putendl_fd(s, fileno(f));
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == (1 << 20) && g_big[n - 1] == '\n' && g_big[n - 2] == 'e', "wrote %zu bytes", n);
		free(s); fclose(f);
	}
}
#endif

#ifdef HAS_ft_putnbr_fd
static void	more_ft_putnbr_fd(void)
{
	CASE("exhaustive: every int from -30000 to 30000") {
		FILE *f = tmpfile();
		size_t k = 0;
		for (int v = -30000; v <= 30000; v++) {
			ft_putnbr_fd(v, fileno(f));
			(void)!write(fileno(f), "\n", 1);
			k += (size_t)snprintf(g_want + k, 16, "%d\n", v);
		}
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == k && memcmp(g_big, g_want, k) == 0, "output differs (%zu bytes, expected %zu)", n, k);
		if (hm_failed())
			for (size_t i = 0; i < k; i++)
				if (g_big[i] != g_want[i]) {
					size_t s0 = i;
					while (s0 && g_want[s0 - 1] != '\n') s0--;
					hm_fail("first difference near %s", hm_reprn(g_want + s0, 14));
					break;
				}
		fclose(f);
	}
	CASE("every power of 10 and of 2, +/- 1, both signs, and the 1000 closest to INT_MIN/INT_MAX") {
		FILE *f = tmpfile();
		size_t k = 0;
		for (long b = 1; b <= INT_MAX; b *= 2)
			for (long d = -1; d <= 1; d++)
				for (int sg = -1; sg <= 1; sg += 2) {
					long v = sg * (b + d);
					if (v > INT_MAX || v < INT_MIN) continue;
					ft_putnbr_fd((int)v, fileno(f));
					(void)!write(fileno(f), " ", 1);
					k += (size_t)snprintf(g_want + k, 16, "%ld ", v);
				}
		for (int i = 0; i < 1000; i++) {
			ft_putnbr_fd(INT_MIN + i, fileno(f));
			ft_putnbr_fd(INT_MAX - i, fileno(f));
			k += (size_t)snprintf(g_want + k, 32, "%d%d", INT_MIN + i, INT_MAX - i);
		}
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == k && memcmp(g_big, g_want, k) == 0, "output differs (%zu bytes, expected %zu)", n, k);
		fclose(f);
	}
	CASE(hm_fmt("fuzz: %d random ints in one stream", FUZZ / 2)) {
		FILE *f = tmpfile();
		size_t k = 0;
		for (int i = 0; i < FUZZ / 2 && k < sizeof g_want - 32; i++) {
			int v = (int)hm_rand();
			ft_putnbr_fd(v, fileno(f));
			(void)!write(fileno(f), ",", 1);
			k += (size_t)snprintf(g_want + k, 16, "%d,", v);
		}
		size_t n = cap_all(f, g_big, sizeof g_big);
		CHECK(n == k && memcmp(g_big, g_want, k) == 0, "output differs (%zu bytes, expected %zu)", n, k);
		fclose(f);
	}
}
#endif

/* -------------------------------- lists -------------------------------- */

static void	*g_del_last;
static void	del_record(void *p) { g_del_calls++; g_del_last = p; free(p); }
static int	g_iter_calls;
static void	iter_inc(void *p) { g_iter_calls++; (*(int *)p)++; }

#if defined(HAS_ft_lstnew)
static void	more_ft_lstnew(void)
{
	CASE("1000 nodes: content kept as-is, next NULL, all distinct") {
		static char marks[1000];
		t_list *n[1000];
		for (int i = 0; i < 1000; i++) n[i] = ft_lstnew(&marks[i]);
		for (int i = 0; i < 1000 && !hm_failed(); i++) {
			CHECK(n[i] && n[i]->content == &marks[i] && n[i]->next == NULL, "node %d wrong", i);
			CHECK(i == 0 || n[i] != n[i - 1], "node %d reuses memory", i);
		}
		for (int i = 0; i < 1000; i++) free(n[i]);
	}
	CASE("content is NOT copied (same pointer, not a duplicate)") {
		char s[] = "abc";
		t_list *n = ft_lstnew(s);
		CHECK(n && n->content == s, "content pointer changed (copied?)");
		CHECK(hm_live_count() == 1, "%zu blocks allocated for one node", hm_live_count());
		free(n);
	}
	CASE("malloc failure: every allocation") {
		EVERY_ALLOC(ft_lstnew("x"), free(R));
	}
}
#endif

#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstadd_front) && defined(HAS_ft_lstsize) && defined(HAS_ft_lstlast) && defined(HAS_ft_lstadd_back)
static void	free_nodes(t_list *l) { while (l) { t_list *n = l->next; free(l); l = n; } }

static void	more_ft_lstadd_front(void)
{
	CASE("1000 nodes: head updated each time, order reversed") {
		static int v[1000];
		t_list *l = NULL;
		for (int i = 0; i < 1000; i++) {
			v[i] = i;
			t_list *n = ft_lstnew(&v[i]);
			ft_lstadd_front(&l, n);
			CHECK(l == n, "head not updated at node %d", i);
		}
		int i = 999;
		for (t_list *p = l; p && !hm_failed(); p = p->next, i--)
			CHECK(*(int *)p->content == i, "wrong order at %d", i);
		CHECK(i == -1, "list has the wrong length");
		free_nodes(l);
	}
	CASE("[UB] adding a NULL node leaves the list alone") {
		t_list *a = ft_lstnew("a"), *l = a;
		ft_lstadd_front(&l, NULL);
		WCHECK(l == a && a->next == NULL, "list changed");
		free(a);
	}
}

static void	more_ft_lstsize(void)
{
	CASE("every size 0..300 built one node at a time") {
		t_list *l = NULL;
		for (int i = 0; i <= 300 && !hm_failed(); i++) {
			CHECK(ft_lstsize(l) == i, "returned %ld for %d nodes", (long)ft_lstsize(l), i);
			ft_lstadd_front(&l, ft_lstnew(NULL));
		}
		free_nodes(l);
	}
	CASE("does not modify the list") {
		t_list *a = ft_lstnew("a"), *b = ft_lstnew("b");
		a->next = b;
		ft_lstsize(a);
		CHECK(a->next == b && b->next == NULL, "list modified");
		free(a); free(b);
	}
}

static void	more_ft_lstlast(void)
{
	CASE("every length 1..300: returns the node appended last") {
		t_list *l = NULL, *last = NULL;
		for (int i = 1; i <= 300 && !hm_failed(); i++) {
			t_list *n = ft_lstnew(NULL);
			if (last) last->next = n; else l = n;
			last = n;
			CHECK(ft_lstlast(l) == last, "length %d: wrong node", i);
		}
		free_nodes(l);
	}
}

static void	more_ft_lstadd_back(void)
{
	CASE("1000 nodes appended in order, head never changes") {
		static int v[1000];
		t_list *l = NULL, *head = NULL;
		for (int i = 0; i < 1000; i++) {
			v[i] = i;
			ft_lstadd_back(&l, ft_lstnew(&v[i]));
			if (i == 0) head = l;
			CHECK(l == head, "head changed at node %d", i);
		}
		int i = 0;
		for (t_list *p = l; p && !hm_failed(); p = p->next, i++)
			CHECK(*(int *)p->content == i, "wrong order at %d", i);
		CHECK(i == 1000, "list has %d nodes", i);
		free_nodes(l);
	}
	CASE("appending a whole list keeps its tail") {
		t_list *l = ft_lstnew("a"), *b = ft_lstnew("b"), *c = ft_lstnew("c");
		b->next = c;
		ft_lstadd_back(&l, b);
		CHECK(l->next == b && b->next == c && c->next == NULL, "tail lost");
		free_nodes(l);
	}
}
#endif

#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstdelone) && defined(HAS_ft_lstclear)
static void	more_ft_lstdelone(void)
{
	CASE("del receives the content pointer (not the node)") {
		int *c = new_int(7);
		t_list *n = ft_lstnew(c);
		g_del_calls = 0; g_del_last = NULL;
		ft_lstdelone(n, del_record);
		CHECK(g_del_calls == 1 && g_del_last == c, "del got %p instead of the content %p", g_del_last, (void *)c);
	}
	CASE("100 nodes deleted one by one: no leak") {
		for (int i = 0; i < 100; i++)
			ft_lstdelone(ft_lstnew(new_int(i)), free);
		CHECK(hm_live_count() == 0, "%zu blocks left", hm_live_count());
	}
	CASE("NULL content is passed to del as-is") {
		t_list *n = ft_lstnew(NULL);
		g_del_calls = 0; g_del_last = (void *)1;
		ft_lstdelone(n, del_record);
		CHECK(g_del_calls == 1 && g_del_last == NULL, "del not called with NULL");
	}
}

static void	more_ft_lstclear(void)
{
	CASE("clearing from the middle: earlier nodes stay, link set to NULL") {
		t_list *a = ft_lstnew(new_int(1)), *b = ft_lstnew(new_int(2)), *c = ft_lstnew(new_int(3));
		a->next = b; b->next = c;
		g_del_calls = 0;
		ft_lstclear(&a->next, del_count);
		CHECK(a->next == NULL, "a->next not set to NULL");
		CHECK(g_del_calls == 2, "del called %d times (expected 2)", g_del_calls);
		CHECK(hm_size_of(a) > 0 && *(int *)a->content == 1, "first node damaged");
		free(a->content); free(a);
	}
	CASE("every length 0..100: del called once per node, nothing left") {
		for (int len = 0; len <= 100 && !hm_failed(); len++) {
			t_list *l = NULL;
			for (int i = 0; i < len; i++) { t_list *n = ft_lstnew(new_int(i)); n->next = l; l = n; }
			g_del_calls = 0;
			ft_lstclear(&l, del_count);
			CHECK(l == NULL && g_del_calls == len, "length %d: del called %d times, list %s", len, g_del_calls, l ? "not NULL" : "NULL");
			CHECK(hm_live_count() == 0, "length %d: %zu blocks left", len, hm_live_count());
		}
	}
}
#endif

#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstiter)
static void	more_ft_lstiter(void)
{
	CASE("10000 nodes: f called once per node, can modify contents") {
		static int v[10000];
		static t_list *n[10000];
		for (int i = 0; i < 10000; i++) { v[i] = i; n[i] = ft_lstnew(&v[i]); if (i) n[i - 1]->next = n[i]; }
		g_iter_calls = 0;
		ft_lstiter(n[0], iter_inc);
		CHECK(g_iter_calls == 10000, "f called %d times", g_iter_calls);
		for (int i = 0; i < 10000 && !hm_failed(); i++)
			CHECK(v[i] == i + 1, "content %d not modified", i);
		for (int i = 0; i < 10000; i++) free(n[i]);
	}
	CASE("single node, list structure untouched") {
		int x = 0;
		t_list *a = ft_lstnew(&x);
		g_iter_calls = 0;
		ft_lstiter(a, iter_inc);
		CHECK(g_iter_calls == 1 && x == 1 && a->next == NULL, "wrong");
		free(a);
	}
}
#endif

#if defined(HAS_ft_lstnew) && defined(HAS_ft_lstmap) && defined(HAS_ft_lstclear)
static int	g_map_calls;
static void	clear_list(void *p) { t_list *m = p; ft_lstclear(&m, free); }
static void	*map_count(void *p) { g_map_calls++; return (map_dup_x2(p)); }

static void	more_ft_lstmap(void)
{
	CASE("1000 nodes: f once per node in order, values doubled, new nodes") {
		t_list *l = NULL;
		for (int i = 1000; i > 0; i--) { t_list *n = ft_lstnew(new_int(i)); n->next = l; l = n; }
		g_map_calls = 0;
		t_list *m = ft_lstmap(l, map_count, free);
		CHECK(g_map_calls == 1000, "f called %d times", g_map_calls);
		int i = 1;
		for (t_list *p = m, *q = l; p && !hm_failed(); p = p->next, q = q ? q->next : NULL, i++) {
			CHECK(*(int *)p->content == 2 * i, "node %d: content %d", i, *(int *)p->content);
			CHECK(p != q, "node %d reused from the original list", i);
		}
		CHECK(i == 1001, "mapped list has %d nodes", i - 1);
		ft_lstclear(&m, free);
		ft_lstclear(&l, free);
	}
	CASE("every length 1..40: same length as the original") {
		for (int len = 1; len <= 40 && !hm_failed(); len++) {
			t_list *l = NULL;
			for (int i = 0; i < len; i++) { t_list *n = ft_lstnew(new_int(i)); n->next = l; l = n; }
			t_list *m = ft_lstmap(l, map_dup_x2, free);
			int k = 0;
			for (t_list *p = m; p; p = p->next) k++;
			CHECK(k == len, "length %d: mapped list has %d nodes", len, k);
			ft_lstclear(&m, free);
			ft_lstclear(&l, free);
		}
	}
	CASE("malloc failure: every allocation on 1, 2 and 8 nodes (no leak, no crash)") {
		int lens[3] = {1, 2, 8};
		for (int L = 0; L < 3 && !hm_failed(); L++) {
			t_list *l = NULL;
			for (int i = 0; i < lens[L]; i++) { t_list *n = ft_lstnew(new_int(i)); n->next = l; l = n; }
			EVERY_ALLOC_LAX(ft_lstmap(l, map_dup_x2, free), clear_list(R));
			ft_lstclear(&l, free);
		}
	}
}
#endif
