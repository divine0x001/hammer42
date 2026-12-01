"""libft suite (42 Next subject: Part 1 libc, Part 2 additional, Part 3 lists)."""
import glob
import os
import re

from . import core
from .core import KO, OK, WARN, SKIP

NAME = "libft"
TITLE = "Libft"

PART1 = ["isalpha", "isdigit", "isalnum", "isascii", "isprint", "strlen", "memset", "bzero",
         "memcpy", "memmove", "strlcpy", "strlcat", "toupper", "tolower", "strchr", "strrchr",
         "strncmp", "memchr", "memcmp", "strnstr", "atoi", "calloc", "strdup"]
PART2 = ["substr", "strjoin", "strtrim", "split", "itoa", "strmapi", "striteri",
         "putchar_fd", "putstr_fd", "putendl_fd", "putnbr_fd"]
PART3 = ["lstnew", "lstadd_front", "lstsize", "lstlast", "lstadd_back", "lstdelone",
         "lstclear", "lstiter", "lstmap"]
FUNCS = ["ft_" + f for f in PART1 + PART2 + PART3]


def detect(path):
    return os.path.isfile(os.path.join(path, "libft.h"))


def plan(ctx):
    return ["Makefile", "Norminette", "README", "Symbols", "Compile"] + FUNCS


def run(ctx):
    proj = core.copy_project(ctx.project, ctx.path("proj"))

    ctx.section("Makefile")
    built = core.check_makefile(ctx, "Makefile", proj, "libft.a")
    with open(os.path.join(proj, "Makefile"), errors="replace") as f:
        mk = f.read()
    unused = [os.path.basename(p) for p in sorted(glob.glob(os.path.join(proj, "*.c")))
              if os.path.basename(p)[:-2] not in mk]
    if unused and "wildcard" not in mk:
        ctx.result("Makefile", "no unused files", WARN,
                   "not referenced in the Makefile (unused files are forbidden): " + ", ".join(unused))
    for f in ("libft.h", "Makefile"):
        if not os.path.isfile(os.path.join(proj, f)):
            ctx.result("Makefile", "file " + f, KO, "missing at the repository root")

    ctx.section("Norminette")
    core.check_norm(ctx, "Norminette", proj,
                    sorted(glob.glob(os.path.join(proj, "*.c")) + glob.glob(os.path.join(proj, "*.h"))))

    ctx.section("README")
    core.check_readme(ctx, "README", proj)

    ctx.section("Symbols")
    # compile each file on its own (no -Werror): independent of the Makefile's state
    objdir = ctx.path("objs")
    os.makedirs(objdir)
    objs = []
    for src in sorted(glob.glob(os.path.join(proj, "*.c"))):
        o = os.path.join(objdir, os.path.basename(src)[:-2] + ".o")
        if core.run([ctx.cc, "-c", src, "-o", o, "-I" + proj], timeout=60).rc == 0:
            objs.append(o)
    defined = core.check_symbols(ctx, "Symbols", objs, {"malloc", "free", "write"}) if objs else set()
    present = [f for f in FUNCS if f in defined]
    missing = [f for f in FUNCS if f not in defined]
    if missing:
        ctx.result("Symbols", "all mandatory functions", KO, "missing: " + ", ".join(missing))
    else:
        ctx.result("Symbols", "all mandatory functions", OK, "%d/%d present" % (len(FUNCS), len(FUNCS)))
    if "lstsize" not in "".join(missing):
        hdr = open(os.path.join(proj, "libft.h"), errors="replace").read() if os.path.isfile(
            os.path.join(proj, "libft.h")) else ""
        if re.search(r"\bint\s+ft_lstsize", hdr) and not re.search(r"unsigned\s+int\s+ft_lstsize", hdr):
            ctx.result("Symbols", "ft_lstsize prototype", WARN,
                       "42 Next subject: unsigned int ft_lstsize(t_list *lst);")

    ctx.section("Compile")
    for o in core.objects(proj):
        os.remove(o)
    sources = core.c_sources(proj)
    binary = ctx.path("libft_tests")
    defines = ["-DHAS_" + f for f in present]
    ok, asan, err = core.compile_instrumented(
        ctx, sources, os.path.join(core.C_DIR, "libft_tests.c"), binary,
        core.header_dirs(proj), defines)
    if not ok:
        ctx.result("Compile", "test build", KO, "could not build the tests:\n" + err[-1500:])
        for f in FUNCS:
            ctx.section(f)
            ctx.result(f, "tests", SKIP, "test build failed")
        return
    ctx.result("Compile", "test build", OK,
               "instrumented build%s" % (" + AddressSanitizer" if asan else " (no ASan available)"))

    for f in missing:
        ctx.section(f)
        ctx.result(f, "function present", KO, "%s not found in your objects" % f)

    current = None
    env = core.sanitizer_env({"HM_TIMEOUT": "15", "HM_FUZZ": "20000" if ctx.quick else "100000"})
    for line in core.stream_lines([binary], cwd=ctx.work, env=env, cancel=ctx.cancel):
        parts = line.split("\t")
        if len(parts) >= 3 and parts[0] == "R" and parts[2] != current:
            current = parts[2]
            ctx.section(current)
        core.parse_harness_line(ctx, line)
