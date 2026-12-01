"""ft_printf suite (42 Next subject: mandatory cspdiuxX%, compared to the system printf)."""
import glob
import os
import random
import re

from . import core
from .core import KO, OK, WARN, SKIP

NAME = "printf"
TITLE = "ft_printf"

GROUPS = ["%c", "%s", "%p", "%d", "%i", "%u", "%x", "%X", "%%", "mixed", "fuzz", "edge"]

CHARS = ["'a'", "'Z'", "'0'", "' '", "'\\n'", "'\\t'", "'%'", "'\\\\'", "'~'", "'\\x7f'",
         "0", "255", "-1", "256 + 'a'", "'\\x80'"]
STRS = ['""', '"a"', '"hello"', '"hello world"', '"%d %s %%"', '"\\t\\n\\v\\f\\r"',
        '"\\x01\\x7f\\x80\\xff"', '"(null)"', '"a\\0b"', "BIG", "(char *)NULL", '"0123456789"',
        '"\\\\"', '" "', '"   "', '"\\n"', '"null"', '"(nil)"', '"%"', '"%%"', '"%s"', "BIG + 5990",
        "&BIG[3000]", '"\\xe2\\x82\\xac"', '"caf\\xc3\\xa9"', '"\\x1b[31mred\\x1b[0m"']
PTRS = ["(void *)0", "(void *)1", "(void *)-1", "(void *)15", "(void *)16", "(void *)LONG_MIN",
        "(void *)LONG_MAX", "(void *)ULONG_MAX", "(void *)0xdeadbeef", "(void *)BIG",
        "(void *)&BIG[1]", "(void *)0x7ffeefbff5c8", "(void *)0x1000", "(void *)0xffffffff",
        "(void *)0x100000000", "(void *)&BIG[5999]"] + \
       ["(void *)0x%xul" % (1 << (4 * k)) for k in range(16)] + \
       ["(void *)0x%xul" % ((1 << (4 * k)) - 1) for k in range(2, 16)]

TEMPLATE = r"""
#include "ft_printf.h"
#include "hm.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static char W[1 << 17], G[1 << 17], BIG[6001];

static void	pf_check(int wr, int gr, size_t gn)
{
	int	same = gn == (size_t)wr && memcmp(W, G, gn) == 0;

	if (!same && hm_nil_equiv(G, gn, W, (size_t)wr) && gr - wr == (int)gn - wr)
		hm_warn("NULL %%p printed as %s here: both \"(nil)\" (Linux) and \"0x0\" (macOS) match a real printf; the one that counts is the evaluation machine's", strstr(G, "(nil)") ? "(nil)" : "0x0");
	else if (!same)
		hm_fail("printed %s (%zu bytes), expected %s (%d bytes)", hm_reprn(G, gn), gn, hm_reprn(W, (size_t)wr), wr);
	else if (gr != wr)
		hm_fail("output is right but returned %d instead of %d", gr, wr);
}

#define RUN(...) do { \
	int wr__ = snprintf(W, sizeof W, __VA_ARGS__); \
	int tk__ = hm_capture_begin(1); \
	int gr__ = ft_printf(__VA_ARGS__); \
	size_t gn__ = hm_capture_end(tk__, G, sizeof G); \
	pf_check(wr__, gr__, gn__); } while (0)
#define T(title, ...) CASE(title) RUN(__VA_ARGS__)
#define LOOP(tab) for (size_t i_ = 0; i_ < sizeof tab / sizeof *tab; i_++) T(tab[i_].t, tab[i_].f, tab[i_].v)

typedef struct { const char *f; int v; const char *t; } t_ti;
typedef struct { const char *f; unsigned v; const char *t; } t_tu;
typedef struct { const char *f; const char *v; const char *t; } t_ts;
typedef struct { const char *f; void *v; const char *t; } t_tp;

@TABLES@

int	main(int argc, char **argv)
{
	hm_init(argc, argv);
	for (int i = 0; i < 6000; i++)
		BIG[i] = (char)('a' + i % 26);
	BIG[6000] = 0;
@BODY@
	if (hm_group("write error")) {
		CASE("stdout closed: returns -1 like printf") {
			int saved = dup(1);
			close(1);
			int r = ft_printf("hello %d", 42);
			dup2(saved, 1);
			close(saved);
			WCHECK(r == -1, "returned %d (printf returns -1 when write fails)", r);
		}
		CASE("stdout closed, no conversion: returns -1") {
			int saved = dup(1);
			close(1);
			int r = ft_printf("plain text");
			dup2(saved, 1);
			close(saved);
			WCHECK(r == -1, "returned %d (printf returns -1 when write fails)", r);
		}
	}
	return (hm_finish());
}
"""


def c_str(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def c_fmt(s):
    """Format strings in the case tables are already C-escaped (\\n means newline)."""
    return '"' + s.replace('"', '\\"') + '"'


def int_values(rnd):
    vals = {0, 42, -42, 255, 256, -255, -256, 123456789, -987654321, 0xDEAD, 0xBEEF, 7, -7}
    for k in range(32):
        for d in (-1, 0, 1):
            for sg in (1, -1):
                vals.add(sg * ((1 << k) + d))
    p = 1
    while p < 2 ** 31:
        for d in (-1, 0, 1):
            for sg in (1, -1):
                vals.add(sg * (p + d))
        p *= 10
    vals.add(-2 ** 31)
    vals.update(rnd.randint(-2 ** 31, 2 ** 31 - 1) for _ in range(60))
    return sorted(v for v in vals if -2 ** 31 <= v < 2 ** 31)


def c_int(v):
    return "(-2147483647 - 1)" if v == -2 ** 31 else str(v)


def show_int(v):
    return "INT_MIN" if v == -2 ** 31 else str(v)


def gen_cases(quick):
    """Returns ({group: [table rows (kind, C row)]}, {group: [macro arg lists]})."""
    rnd = random.Random(4242)
    rows = {g: [] for g in GROUPS}
    cases = {g: [] for g in GROUPS}

    def row(group, kind, fmt, cval, shown):
        title = "ft_printf(%s, %s)" % (c_fmt(fmt), shown)
        rows[group].append((kind, "{%s, %s, %s}" % (c_fmt(fmt), cval, c_str(title))))

    def add(group, fmt, *args):
        cases[group].append(", ".join([c_fmt(fmt)] + list(args)))

    ints = int_values(rnd)

    # %c: every byte, plus out-of-range ints
    for v in range(256):
        row("%c", "i", "%c", str(v), str(v))
    for v in CHARS:
        row("%c", "i", "[%c]", v, v)
    for v in (-1, -128, 256 + 97, 512 + 65, 2 ** 31 - 1):
        row("%c", "i", "%c", str(v), str(v))
    add("%c", "%c%c%c", "'a'", "'\\0'", "'b'")
    add("%c", " %c %c %c ", "'0'", "0", "'1'")
    add("%c", "%c%c%c%c%c%c%c%c%c%c", *["'%s'" % ch for ch in "0123456789"])
    add("%c", "%c", "'\\0'")

    # %s
    for v in STRS:
        row("%s", "s", "%s", v, v)
        row("%s", "s", "[%s]", v, v)
    for b in range(1, 256):
        row("%s", "s", "%s", '"\\x%02x"' % b, '"\\x%02x"' % b)
    for n in list(range(1, 65)) + [100, 255, 256, 1000, 4096]:
        row("%s", "s", "%s", '"%s"' % ("x" * n), '"%s"' % ("x" * min(n, 20) + ("..." if n > 20 else "")))
    add("%s", "%s%s%s", '"a"', '""', '"c"')
    add("%s", " NULL %s NULL ", "(char *)NULL")
    add("%s", "%s%s", "(char *)NULL", "(char *)NULL")

    # %p
    for v in PTRS:
        row("%p", "p", "%p", v, v)
        row("%p", "p", "[%p]", v, v)
    add("%p", "%p %p", "(void *)0", "(void *)0")
    add("%p", "%p%p%p", "(void *)BIG", "(void *)0", "(void *)-1")

    # %d %i %u %x %X over the full value sweep
    for conv, tpls in (("d", ("%d", " %d ")), ("i", ("%i", "[%i]"))):
        for v in ints:
            for t in tpls:
                row("%" + conv, "i", t, c_int(v), show_int(v))
        add("%" + conv, " %" + conv + " %" + conv + " %" + conv + " ", "INT_MIN", "0", "INT_MAX")
    for conv in ("u", "x", "X"):
        for v in ints:
            row("%" + conv, "u", "%" + conv, "%uu" % (v & 0xffffffff), str(v & 0xffffffff))
        for v in ints[::4]:
            row("%" + conv, "u", "<%" + conv + ">", "%uu" % (v & 0xffffffff), str(v & 0xffffffff))
        add("%" + conv, "%" + conv + "%" + conv, "0", "UINT_MAX")

    for fmt in ("%%", "%%%%", " %% ", "100%%", "%%c", "%%d%%", "%%%%%%", "a%%b%%c", "%%s%%p",
                "[%%]", "%%%%%%%%%%%%%%%%"):
        add("%%", fmt)
    add("%%", "%%%c", "'x'")
    add("%%", "%c%%", "'x'")
    add("%%", "%d%%%d", "1", "2")

    # mixed: every pair of conversions, every triple of c s p d x
    sample = {"c": "'Z'", "s": '"pair"', "p": "(void *)0x1234", "d": "-77", "i": "88", "u": "99u",
              "x": "0xabcu", "X": "0xabcu"}
    convs = "cspdiuxX%"
    for a in convs:
        for b in convs:
            fmt = "%" + a + " %" + b
            add("mixed", fmt, *[sample[k] for k in (a, b) if k != "%"])
    for a in "cspdx":
        for b in "cspdx":
            for c in "cspdx":
                add("mixed", "%" + a + "|%" + b + "|%" + c, sample[a], sample[b], sample[c])
    add("mixed", "%c|%s|%p|%d|%i|%u|%x|%X|%%", "'A'", '"str"', "(void *)0x42", "-42", "42",
        "4242u", "255", "255")
    add("mixed", "Le %s a %d ans et %u%% de %c, adresse %p, hex %x/%X", '"chat"', "7",
        "100u", "'z'", "(void *)BIG", "3054", "3054")
    add("mixed", "%d%d%d%d%d%d%d%d%d%d", *[str(i) for i in range(10)])
    add("mixed", "%s%s%s%s%s", '"1"', '"2"', '"3"', '"4"', '"5"')
    add("mixed", "%d %s %d %s", "1", "(char *)NULL", "-1", '""')

    add("edge", "")
    add("edge", "no conversion at all")
    add("edge", "\\n\\t\\x01")
    add("edge", "%s", "BIG")
    add("edge", "%s%s", "BIG", "BIG")
    add("edge", "%s%s%s%s%s%s%s%s%s%s", *(["BIG"] * 10))
    add("edge", "%c", "'\\0'")
    add("edge", "%c%c", "'\\0'", "'\\0'")
    add("edge", "%s", "\"\\x80\\x81\\xfe\\xff\"")
    add("edge", "a" * 3000 + "%d", "42")
    add("edge", "b" * 10000)
    add("edge", "%d" * 40, *(["INT_MIN"] * 40))
    add("edge", "%x" * 40, *(["UINT_MAX"] * 40))
    add("edge", "%p" * 30, *(["(void *)ULONG_MAX"] * 30))
    add("edge", "%c" * 60, *(["'\\0'"] * 60))
    add("edge", "%%" * 200)

    # fuzz: random mixes of text and conversions
    pools = {"c": CHARS + [str(rnd.randint(0, 255)) for _ in range(20)],
             "s": [s for s in STRS if "BIG" not in s] + ["BIG"],
             "p": PTRS, "d": [c_int(v) for v in ints], "i": [c_int(v) for v in ints],
             "u": ["%uu" % (v & 0xffffffff) for v in ints],
             "x": ["%uu" % (v & 0xffffffff) for v in ints],
             "X": ["%uu" % (v & 0xffffffff) for v in ints]}
    words = ["", " ", "abc", "-", "[", "]", "\\n", "42", ":", "{x}", "  ", "\\t", "0x", "%%", "\\x7f"]
    for _ in range(200 if quick else 1500):
        fmt, args = "", []
        for _ in range(rnd.randint(1, 10)):
            fmt += rnd.choice(words)
            conv = rnd.choice("cspdiuxX%")
            if conv == "%":
                fmt += "%%"
            else:
                fmt += "%" + conv
                args.append(rnd.choice(pools[conv]))
        fmt += rnd.choice(words)
        add("fuzz", fmt, *args)
    return rows, cases


KINDS = {"i": "t_ti", "u": "t_tu", "s": "t_ts", "p": "t_tp"}


def generate(ctx, quick):
    rows, cases = gen_cases(quick)
    tables, body = [], []
    for gi, g in enumerate(GROUPS):
        body.append('\tif (hm_group(%s)) {' % c_str(g))
        for kind, typ in KINDS.items():
            items = [r for k, r in rows[g] if k == kind]
            if not items:
                continue
            name = "TAB_%d_%s" % (gi, kind)
            tables.append("static const %s %s[] = {\n\t%s};" % (typ, name, ",\n\t".join(items)))
            body.append("\t\tLOOP(%s);" % name)
        for args in cases[g]:
            title = "ft_printf(" + args + ")"
            if len(title) > 160:
                title = title[:157] + "..."
            body.append("\t\tT(%s, %s);" % (c_str(title), args))
        body.append("\t}")
    path = ctx.path("printf_tests.c")
    with open(path, "w") as f:
        f.write(TEMPLATE.replace("@TABLES@", "\n".join(tables)).replace("@BODY@", "\n".join(body)))
    n = sum(len(v) for v in cases.values()) + sum(len(v) for v in rows.values()) + 2
    return path, n


def detect(path):
    return os.path.isfile(os.path.join(path, "ft_printf.h"))


def plan(ctx):
    return ["Makefile", "Norminette", "README", "Symbols", "Compile"] + GROUPS + ["write error"]


def run(ctx):
    proj = core.copy_project(ctx.project, ctx.path("proj"))

    ctx.section("Makefile")
    built = core.check_makefile(ctx, "Makefile", proj, "libftprintf.a")
    hdr = os.path.join(proj, "ft_printf.h")
    if not os.path.isfile(hdr):
        ctx.result("Makefile", "ft_printf.h", KO, "header must be named ft_printf.h")
    elif not re.search(r"int\s+ft_printf\s*\(\s*const\s+char\s*\*", open(hdr, errors="replace").read()):
        ctx.result("Makefile", "ft_printf.h prototype", KO, "missing: int ft_printf(const char *, ...);")
    else:
        ctx.result("Makefile", "ft_printf.h prototype", OK)
    if built and os.path.isdir(os.path.join(proj, "libft")):
        ok = os.path.isfile(os.path.join(proj, "libft", "Makefile"))
        ctx.result("Makefile", "libft folder", OK if ok else KO,
                   "libft built with its own Makefile" if ok else "libft/ has no Makefile")

    ctx.section("Norminette")
    core.check_norm(ctx, "Norminette", proj)

    ctx.section("README")
    core.check_readme(ctx, "README", proj)

    ctx.section("Symbols")
    if not built:
        built = core.run(["make", "-C", proj], timeout=300).rc == 0
    objs = core.objects(proj)
    if objs:
        defined = core.check_symbols(ctx, "Symbols", objs, {"malloc", "free", "write"})
        ctx.result("Symbols", "ft_printf defined", OK if "ft_printf" in defined else KO,
                   "" if "ft_printf" in defined else "no ft_printf symbol in your objects")
    else:
        ctx.result("Symbols", "objects", SKIP, "nothing was built")

    ctx.section("Compile")
    for o in core.objects(proj):
        os.remove(o)
    test_src, n = generate(ctx, ctx.quick)
    binary = ctx.path("printf_tests")
    ok, asan, err = core.compile_instrumented(ctx, core.c_sources(proj), test_src, binary,
                                              core.header_dirs(proj))
    if not ok:
        ctx.result("Compile", "test build", KO, "could not build the tests:\n" + err[-1500:])
        return
    ctx.result("Compile", "test build", OK, "%d generated cases%s" % (n, " + AddressSanitizer" if asan else ""))

    current = None
    for line in core.stream_lines([binary], cwd=ctx.work, env=core.sanitizer_env({"HM_TIMEOUT": "10"}),
                                  cancel=ctx.cancel):
        parts = line.split("\t")
        if len(parts) >= 3 and parts[0] == "R" and parts[2] != current:
            current = parts[2]
            ctx.section(current)
        core.parse_harness_line(ctx, line)
