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


def find_header(root):
    """libft.h at the root, else in a sub-folder (include/, includes/, inc/...)."""
    if os.path.isfile(os.path.join(root, "libft.h")):
        return os.path.join(root, "libft.h")
    found = sorted(glob.glob(os.path.join(root, "**", "libft.h"), recursive=True), key=len)
    return found[0] if found else None


def detect(path):
    if os.path.isfile(os.path.join(path, "libft.h")):
        return True
    return any(os.path.isfile(os.path.join(path, d, "libft.h")) for d in ("include", "includes", "inc", "headers"))


def plan(ctx):
    return ["Makefile", "Norminette", "README", "Symbols", "Compile"] + FUNCS


def run(ctx):
    proj = core.copy_project(ctx.project, ctx.path("proj"))

    ctx.section("Makefile")
    built = core.check_makefile(ctx, "Makefile", proj, "libft.a")
    with open(os.path.join(proj, "Makefile"), errors="replace") as f:
        mk = f.read()
    srcs_all = core.c_sources(proj)              # recursive: srcs/, src/... layouts too
    unused = [os.path.relpath(p, proj) for p in srcs_all if os.path.basename(p)[:-2] not in mk]
    if unused and "wildcard" not in mk:
        ctx.result("Makefile", "no unused files", WARN,
                   "not referenced in the Makefile (unused files are forbidden): " + ", ".join(unused))
    hdr_path = find_header(proj)
    if not os.path.isfile(os.path.join(proj, "Makefile")):
        ctx.result("Makefile", "file Makefile", KO, "missing at the repository root")
    if not hdr_path:
        ctx.result("Makefile", "file libft.h", KO, "libft.h not found")
    elif os.path.dirname(hdr_path) != proj:
        ctx.result("Makefile", "file libft.h", WARN, "libft.h is in %s/ (the subject expects it at the root)"
                   % os.path.relpath(os.path.dirname(hdr_path), proj))

    ctx.section("Norminette")
    core.check_norm(ctx, "Norminette", proj, core.c_sources(proj, exclude_main=False) +
                    sorted(glob.glob(os.path.join(proj, "**", "*.h"), recursive=True)))

    ctx.section("README")
    core.check_readme(ctx, "README", proj)

    ctx.section("Symbols")
    # compile each file on its own (no -Werror): independent of the Makefile's state
    objdir = ctx.path("objs")
    os.makedirs(objdir)
    objs = []
    incs = ["-I" + d for d in core.header_dirs(proj)]
    for i, src in enumerate(srcs_all):
        o = os.path.join(objdir, "%03d_%s.o" % (i, os.path.basename(src)[:-2]))
        if core.run([ctx.cc, "-c", src, "-o", o] + incs, timeout=60).rc == 0:
            objs.append(o)
    defined = core.check_symbols(ctx, "Symbols", objs, {"malloc", "free", "write"}) if objs else set()
    present = [f for f in FUNCS if f in defined]
    missing = [f for f in FUNCS if f not in defined]
    if missing:
        ctx.result("Symbols", "all mandatory functions", KO, "missing: " + ", ".join(missing))
    else:
        ctx.result("Symbols", "all mandatory functions", OK, "%d/%d present" % (len(FUNCS), len(FUNCS)))
    if "lstsize" not in "".join(missing):
        hdr = open(hdr_path, errors="replace").read() if hdr_path else ""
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
    env = core.sanitizer_env({"HM_TIMEOUT": "30", "HM_FUZZ": "20000" if ctx.quick else "100000"})
    for line in core.stream_lines([binary], cwd=ctx.work, env=env, cancel=ctx.cancel):
        parts = line.split("\t")
        if len(parts) >= 3 and parts[0] == "R" and parts[2] != current:
            current = parts[2]
            ctx.section(current)
        core.parse_harness_line(ctx, line)
