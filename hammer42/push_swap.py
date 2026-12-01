"""push_swap suite: error handling, correctness (built-in checker), op counts, leaks, bonus checker."""
import itertools
import os
import re
import random
import shutil
from collections import deque
from concurrent.futures import ThreadPoolExecutor

from . import core
from .core import KO, OK, WARN, SKIP, INFO, CRASH, TIMEOUT, LEAK

NAME = "push_swap"
TITLE = "push_swap"

OPS = {"sa", "sb", "ss", "pa", "pb", "ra", "rb", "rr", "rra", "rrb", "rrr"}
INT_MIN, INT_MAX = -2 ** 31, 2 ** 31 - 1
# classic evaluation scale: (max ops, points)
SCALE_100 = [(700, 5), (900, 4), (1100, 3), (1300, 2), (1500, 1)]
SCALE_500 = [(5500, 5), (7000, 4), (8500, 3), (10000, 2), (11500, 1)]
JOBS = max(4, min(12, os.cpu_count() or 4))

ERRORS = [
    (["a"], "non numeric"), (["abc"], "word"), (["1", "b", "3"], "letter in the middle"),
    (["1a"], "digit then letter"), (["a1"], "letter then digit"), (["1", "2", "3a"], "trailing garbage"),
    (["1", "2", "1"], "duplicate"), (["1", "1"], "two identical"), (["5", "4", "3", "2", "1", "5"], "duplicate at the end"),
    (["0", "-0"], "0 and -0 are duplicates"), (["+0", "-0"], "+0 and -0 are duplicates"),
    (["+1", "1"], "+1 and 1 are duplicates"), (["007", "7"], "007 and 7 are duplicates"),
    (["-007", "-7"], "-007 and -7 are duplicates"), (["2147483647", "+2147483647"], "INT_MAX twice"),
    (["-2147483648", "-2147483648"], "INT_MIN twice"),
    (["2147483648"], "INT_MAX + 1"), (["-2147483649"], "INT_MIN - 1"), (["4294967296"], "2^32 (wraps to 0 if read as int)"),
    (["4294967295"], "UINT_MAX"), (["9223372036854775807"], "LONG_MAX"), (["9223372036854775808"], "LONG_MAX + 1"),
    (["-9223372036854775809"], "LONG_MIN - 1"), (["18446744073709551616"], "2^64 (wraps to 0 if read as long)"),
    (["99999999999999999999"], "huge number"), (["00000000000000000000002147483648"], "INT_MAX + 1 with leading zeros"),
    (["-0000000000002147483649"], "INT_MIN - 1 with leading zeros"), (["1", "2", "3", "2147483648"], "overflow at the end"),
    (["1", "+"], "lone +"), (["-"], "lone -"), (["--1"], "double minus"), (["++1"], "double plus"),
    (["+-1"], "+-1"), (["-+1"], "-+1"), (["1-"], "trailing minus"), (["1+"], "trailing plus"),
    (["1-2"], "1-2"), (["1+2"], "1+2"), (["1", ""], "empty argument"), ([""], "only an empty argument"),
    ([" "], "only a space"), (["1.5"], "decimal"), ([".5"], "leading dot"), (["5."], "trailing dot"),
    (["1,2"], "comma"), (["0x10"], "hexadecimal"), (["1e3"], "exponent"), (["\t"], "backslash t"),
    (["\u0661"], "unicode escape text"), (["١"], "arabic-indic digit one"), (["one"], "number in letters"),
    (["*"], "asterisk"), (["1", "2", "3", "4", "5", "6", "7", "8", "9", "a"], "letter after 9 valid numbers"),
]

VALID = [
    (["+5", "003", "-2", "-0010"], "leading + and zeros are valid numbers"),
    (["-0", "1"], "-0 alone is 0"), (["+0", "-1"], "+0 alone is 0"),
    (["0000000000000000000002147483647", "1"], "INT_MAX with many leading zeros"),
    (["-0000000000000000000002147483648", "1"], "INT_MIN with many leading zeros"),
    (["2147483647", "-2147483648"], "INT_MAX INT_MIN"), (["-2147483648", "2147483647", "0"], "INT_MIN INT_MAX 0"),
    (["+2147483647", "-1"], "+INT_MAX"), (["3", "-3", "+2", "-2", "1", "-1", "0"], "mixed signs"),
]



def detect(path):
    mk = os.path.join(path, "Makefile")
    if os.path.isfile(mk) and "push_swap" in open(mk, errors="replace").read():
        return True
    return os.path.isfile(os.path.join(path, "push_swap.h"))


def plan(ctx):
    return ["Makefile", "Norminette", "README", "Symbols", "Errors", "Valid inputs", "Nothing to do",
            "3 numbers", "4 numbers", "5 numbers", "6 numbers", "Small sizes", "100 numbers", "500 numbers",
            "Extremes", "Leaks", "Bonus checker"]


# ------------------------------------------------------------------ built-in checker

def simulate(nums, ops):
    """Return (sorted_ok, error_message)."""
    a, b = deque(nums), deque()
    for i, op in enumerate(ops):
        if op not in OPS:
            return False, "line %d: %r is not an instruction" % (i + 1, op[:30])
        if op in ("sa", "ss") and len(a) > 1:
            a[0], a[1] = a[1], a[0]
        if op in ("sb", "ss") and len(b) > 1:
            b[0], b[1] = b[1], b[0]
        if op == "pa" and b:
            a.appendleft(b.popleft())
        if op == "pb" and a:
            b.appendleft(a.popleft())
        if op in ("ra", "rr") and a:
            a.rotate(-1)
        if op in ("rb", "rr") and b:
            b.rotate(-1)
        if op in ("rra", "rrr") and a:
            a.rotate(1)
        if op in ("rrb", "rrr") and b:
            b.rotate(1)
    if b:
        return False, "stack b is not empty at the end (%d elements)" % len(b)
    if list(a) != sorted(nums):
        return False, "stack a is not sorted at the end"
    return True, ""


def grade(n, scale):
    for limit, pts in scale:
        if n < limit:
            return pts
    return 0


# ------------------------------------------------------------------ suite

def run(ctx):
    proj = core.copy_project(ctx.project, ctx.path("proj"))
    ctx.section("Makefile")
    built = core.check_makefile(ctx, "Makefile", proj, "push_swap")
    exe = os.path.join(proj, "push_swap")

    ctx.section("Norminette")
    core.check_norm(ctx, "Norminette", proj)
    ctx.section("README")
    core.check_readme(ctx, "README", proj)

    ctx.section("Symbols")
    objs = core.objects(proj)
    if objs:
        core.check_symbols(ctx, "Symbols", objs, {"read", "write", "malloc", "free", "exit"})
    else:
        ctx.result("Symbols", "objects", SKIP, "no object files to inspect")
    if not built or not os.path.isfile(exe):
        ctx.result("Symbols", "push_swap binary", KO, "push_swap was not built: nothing else can be tested")
        return

    def ps(args, timeout=10, stdin_data=None):
        return core.run([exe] + [str(a) for a in args], cwd=ctx.work, timeout=timeout,
                        stdin_data=stdin_data)

    def verdict(args):
        """Run push_swap on args and check the result. Returns (status, detail, nops)."""
        r = ps(args, timeout=12 if len(args) > 200 else 6)
        if r.timeout or r.crashed():
            return (TIMEOUT if r.timeout else CRASH), r.describe(), None
        if r.etext.strip():
            return KO, "unexpected stderr: %r" % r.etext[:80], None
        ops = r.text.split("\n")
        if ops and ops[-1] == "":
            ops.pop()
        ok, why = simulate([int(a) for a in args], ops)
        if not ok:
            return KO, why, len(ops)
        return OK, "%d ops" % len(ops), len(ops)

    # ---- errors
    ctx.section("Errors")
    rnd0 = random.Random(5)
    big = [str(x) for x in rnd0.sample(range(-100000, 100000), 499)]
    errors = ERRORS + [(big + [big[3]], "500 numbers, one duplicate far apart"),
                       (big[:99] + ["x"], "garbage after 99 valid numbers")]

    def err_case(item):
        args, label = item
        return args, label, ps(args)

    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for args, label, r in pool.map(err_case, errors):
            shown = " ".join(repr(a) if (" " in a or not a) else a for a in args[:6]) + (" ..." if len(args) > 6 else "")
            name = "%s: %s" % (label, shown)
            if r.timeout or r.crashed():
                ctx.result("Errors", name, TIMEOUT if r.timeout else CRASH, r.describe())
            elif r.etext != "Error\n":
                ctx.result("Errors", name, KO, "stderr should be \"Error\\n\", got %r" % r.etext[:60])
            elif r.text:
                ctx.result("Errors", name, KO, "nothing must be printed on stdout, got %r" % r.text[:60])
            else:
                ctx.result("Errors", name, OK, "Error on stderr")
    r = ps(["3 2 1"])
    if r.etext == "Error\n":
        ctx.result("Errors", "one quoted argument \"3 2 1\"", INFO, "rejected (allowed: the subject leaves it open)")
    else:
        ok, _ = simulate([3, 2, 1], [l for l in r.text.split("\n") if l])
        ctx.result("Errors", "one quoted argument \"3 2 1\"", OK if ok else WARN,
                   "accepted and sorted" if ok else "accepted but not sorted correctly")

    # ---- valid but tricky inputs
    ctx.section("Valid inputs")
    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for (args, label), (st, detail, _) in zip(VALID, pool.map(lambda v: verdict(v[0]), VALID)):
            ctx.result("Valid inputs", label + ": " + " ".join(args), st,
                       detail if st != KO or "Error" not in detail else "valid input rejected: " + detail)

    # ---- nothing to do
    ctx.section("Nothing to do")
    r = ps([])
    ctx.result("Nothing to do", "no arguments: prints nothing", OK if not r.out and not r.err and not r.crashed() else KO,
               "" if not r.out and not r.err else "stdout=%r stderr=%r" % (r.text[:40], r.etext[:40]))
    sorted_cases = [([42], "single number"), ([0], "single 0"), ([INT_MIN], "single INT_MIN"),
                    ([INT_MAX], "single INT_MAX"), ([-5, 0, 5, 10], "already sorted, negatives"),
                    ([INT_MIN, 0, INT_MAX], "INT_MIN 0 INT_MAX"), ([INT_MIN, INT_MIN + 1, INT_MAX - 1, INT_MAX], "near the limits")]
    sorted_cases += [(list(range(1, n + 1)), "1..%d sorted" % n) for n in list(range(2, 11)) + [20, 50, 100, 500]]
    sorted_cases += [(sorted(random.Random(n).sample(range(INT_MIN, INT_MAX), n)), "%d random numbers, sorted" % n)
                     for n in (3, 5, 100, 500)]

    def nothing(item):
        return item, ps(item[0])

    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for (args, label), r in pool.map(nothing, sorted_cases):
            ok = not r.out and not r.err and not r.crashed() and not r.timeout
            ctx.result("Nothing to do", label + ": 0 instructions", OK if ok else KO,
                       "" if ok else (r.describe() if r.crashed() or r.timeout else
                                      "printed %d line(s)%s" % (len(r.text.split()), ", stderr %r" % r.etext[:30] if r.err else "")))

    # ---- every permutation of 3, 4, 5 (one result each) and of 6 (one result)
    def perm_block(section, n, limit, individual):
        ctx.section(section)
        perms = list(itertools.permutations(range(1, n + 1)))
        with ThreadPoolExecutor(max_workers=JOBS) as pool:
            res = list(zip(perms, pool.map(lambda p: verdict(list(p)), perms)))
        worst, bad = 0, []
        for p, (st, detail, nops) in res:
            if st == OK and limit and nops > limit:
                st, detail = KO, "%d ops (max %d)" % (nops, limit)
            if st != OK:
                bad.append((p, st, detail))
            if nops:
                worst = max(worst, nops)
            if individual:
                ctx.result(section, " ".join(map(str, p)), st, detail)
        title = "all %d permutations%s" % (len(perms), " (max %d ops)" % limit if limit else "")
        if bad:
            p, st, detail = bad[0]
            ctx.result(section, title, st, "%d failing, first: %s -> %s" % (len(bad), " ".join(map(str, p)), detail))
        else:
            ctx.result(section, title, OK, "worst case %d ops" % worst)

    perm_block("3 numbers", 3, 3, True)
    perm_block("4 numbers", 4, None, True)
    perm_block("5 numbers", 5, 12, True)
    perm_block("6 numbers", 6, None, False)

    # ---- small random sizes
    ctx.section("Small sizes")
    rnd = random.Random(42)
    for n in list(range(2, 21)) + [25, 30, 40, 50, 75]:
        runs = 10 if ctx.quick else 40
        results = random_runs(rnd, n, runs, verdict)
        report_runs(ctx, "Small sizes", n, results, None)

    # ---- 100 / 500
    for n, scale, sec in ((100, SCALE_100, "100 numbers"), (500, SCALE_500, "500 numbers")):
        ctx.section(sec)
        runs = (10 if ctx.quick else 100) if n == 100 else (5 if ctx.quick else 50)
        results = random_runs(rnd, n, runs, verdict)
        for k, (nums, (st, detail, nops)) in enumerate(results):
            if st == OK:
                detail = "%d ops -> %d/5" % (nops, grade(nops, scale))
            ctx.result(sec, "random set #%d of %d" % (k + 1, n), st, detail)
        report_runs(ctx, sec, n, results, scale)

    # ---- extremes
    ctx.section("Extremes")
    ext = [
        ([INT_MAX, INT_MIN, 0, -1, 1], "INT_MAX INT_MIN 0 -1 1"),
        ([INT_MAX - i for i in range(100)], "100 numbers near INT_MAX, reversed"),
        ([INT_MIN + i for i in range(100)][::-1], "100 numbers near INT_MIN, reversed"),
        (list(range(100, 0, -1)), "100 to 1 (reverse sorted)"),
        (list(range(2, 101)) + [1], "2..100 then 1 (one rotation)"),
        ([rnd.randint(INT_MIN, INT_MAX) for _ in range(100)], "100 random over the whole int range"),
        ([INT_MAX - i for i in range(500)], "500 numbers near INT_MAX, reversed"),
        (list(range(500, 0, -1)), "500 to 1 (reverse sorted)"),
        (list(range(2, 501)) + [1], "2..500 then 1 (one rotation)"),
        ([500] + list(range(1, 500)), "500 then 1..499"),
        ([2, 1] + list(range(3, 101)), "first two swapped, 100 numbers"),
        (list(range(1, 99)) + [100, 99], "last two swapped, 100 numbers"),
        ([x * (-1) ** x for x in range(1, 101)], "alternating signs, 100 numbers"),
        ([x * 1000003 % 2000003 - 1000001 for x in range(1, 101)], "spread values, 100 numbers"),
        ([1, 3, 2], "1 3 2"), ([2, 1], "2 1"), ([INT_MAX, INT_MIN], "INT_MAX INT_MIN"),
    ]
    ext = [e for e in ext if len(set(int(a) for a in e[0])) == len(e[0])]
    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for (args, label), (st, detail, _) in zip(ext, pool.map(lambda e: verdict(e[0]), ext)):
            ctx.result("Extremes", label, st, detail)

    # ---- leaks
    ctx.section("Leaks")
    leak_tool(ctx, proj, exe, [
        ([2, 1], "normal run, 2 numbers"),
        ([3, 1, 2], "normal run, 3 numbers"),
        ([5, 2, 4, 1, 3], "normal run, 5 numbers"),
        (rnd.sample(range(-1000, 1000), 100), "100 random numbers"),
        (rnd.sample(range(-100000, 100000), 500), "500 random numbers"),
        ([1, 2, 3, 4, 5], "already sorted"),
        ([42], "single number"),
        (["1", "2", "1"], "error path (duplicate)"),
        (["1", "abc"], "error path (non numeric)"),
        (["1", "2", "2147483648"], "error path (overflow at the end)"),
        (["1", ""], "error path (empty argument)"),
        (["3", "2", "-"], "error path (lone minus)"),
        ([], "no arguments"),
    ])

    # ---- bonus checker
    ctx.section("Bonus checker")
    bonus_checker(ctx, proj, exe)


def random_runs(rnd, n, runs, verdict):
    sets = [rnd.sample(range(-5 * n - 1000, 5 * n + 1000), n) for _ in range(runs)]
    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        return list(zip(sets, pool.map(verdict, sets)))


def report_runs(ctx, sec, n, results, scale):
    bad = [(s, v) for s, v in results if v[0] != OK]
    counts = [v[2] for _, v in results if v[0] == OK]
    name = "%d random sets of %d" % (len(results), n)
    if bad:
        s, (st, detail, _) = bad[0]
        short = " ".join(map(str, s[:12])) + (" ..." if len(s) > 12 else "")
        ctx.result(sec, name, st, "%d/%d wrong; first: [%s] -> %s" % (len(bad), len(results), short, detail))
        return
    mx, avg, mn = max(counts), sum(counts) / len(counts), min(counts)
    if scale is None:
        ctx.result(sec, name, OK, "sorted every time; ops min %d / avg %.0f / max %d" % (mn, avg, mx))
        return
    pts = grade(mx, scale)
    ctx.result(sec, name, OK, "sorted every time; ops min %d / avg %.0f / max %d" % (mn, avg, mx))
    status = OK if pts == 5 else (WARN if pts >= 1 else KO)
    limits = ", ".join("<%d=%d" % (l, p) for l, p in scale)
    ctx.result(sec, "score on the worst case: %d/5" % pts, status,
               "worst %d ops (%s); average alone would give %d/5" % (mx, limits, grade(int(avg), scale)))


def program_sources(ctx, proj, target):
    """The .c files `make` compiles for target (from `make -n -w -B`), else a heuristic."""
    r = core.run(["make", "-n", "-w", "-B", "-C", proj, target], timeout=60)
    dirs, srcs = [proj], []
    for line in r.text.splitlines():
        m = re.search(r"Entering directory [`'\"](.+?)['\"]", line)
        if m:
            dirs.append(m.group(1))
            continue
        if re.search(r"Leaving directory", line) and len(dirs) > 1:
            dirs.pop()
            continue
        if re.search(r"\s-c\s", line):
            for tok in line.split():
                if tok.endswith(".c"):
                    path = os.path.normpath(os.path.join(dirs[-1], tok))
                    if os.path.isfile(path) and path not in srcs:
                        srcs.append(path)
    if srcs:
        return srcs
    out = []
    for path in core.c_sources(proj, exclude_main=False):
        low = path.lower()
        if "bonus" in low or "checker" in os.path.basename(low):
            continue
        out.append(path)
    return out


def leak_tool(ctx, proj, exe, cases):
    """Leaks with the hammer42 tracker (same on macOS and Linux) + valgrind when installed."""
    srcs = program_sources(ctx, proj, "push_swap")
    inst = ctx.path("push_swap_tracked")
    ok, asan, err = core.compile_instrumented(
        ctx, srcs, os.path.join(core.C_DIR, "prog_main.c"), inst, core.header_dirs(proj),
        ["-Dmain=hm_student_main"])
    if not ok:
        ctx.result("Leaks", "tracked build", SKIP, "could not rebuild push_swap with the tracker:\n" + err[-800:])
    else:
        stats = ctx.path("ps_stats.txt")
        for args, label in cases:
            if os.path.exists(stats):
                os.remove(stats)
            r = core.run([inst] + [str(a) for a in args], cwd=ctx.work, timeout=30,
                         env=core.sanitizer_env({"HM_STATS": stats}))
            if r.timeout or r.crashed() or core.asan_line(r.etext):
                ctx.result("Leaks", label, TIMEOUT if r.timeout else CRASH, r.describe())
                continue
            try:
                how, *kv = open(stats).read().split()
                info = dict(x.split("=") for x in kv)
            except (OSError, ValueError):
                ctx.result("Leaks", label, SKIP, "no tracker report")
                continue
            live, nbytes, bad = int(info["live"]), int(info["bytes"]), int(info["badfree"])
            if bad:
                ctx.result("Leaks", label, KO, "invalid or double free")
            elif live and how == "return":
                ctx.result("Leaks", label, LEAK, "%d block(s), %d byte(s) not freed when main() returns" % (live, nbytes))
            elif live:
                ctx.result("Leaks", label, WARN, "%d block(s) still allocated when exit() is called "
                           "(still reachable: usually tolerated, cleaner to free)" % live)
            else:
                ctx.result("Leaks", label, OK, "everything freed (%s)" % ("main returned" if how == "return" else "exit()"))
    if shutil.which("valgrind"):
        for args, label in cases:
            r = core.run(["valgrind", "--leak-check=full", "--errors-for-leak-kinds=definite,indirect",
                          "--error-exitcode=42", exe] + [str(a) for a in args], cwd=ctx.work, timeout=120)
            if r.timeout:
                ctx.result("Leaks", "valgrind: " + label, TIMEOUT, "valgrind timed out")
            elif r.rc == 42:
                m = re.search(r"definitely lost: ([\d,]+) bytes", r.etext)
                bad = "Invalid" in r.etext
                ctx.result("Leaks", "valgrind: " + label, KO if bad else LEAK,
                           ("invalid read/write. " if bad else "") + ("definitely lost: %s bytes" % m.group(1) if m else ""))
            else:
                ctx.result("Leaks", "valgrind: " + label, OK, "no definite leak, no memory error")


def bonus_checker(ctx, proj, exe):
    with open(os.path.join(proj, "Makefile"), errors="replace") as f:
        mk = f.read()
    if not re.search(r"^bonus\s*:", mk, re.M):
        ctx.result("Bonus checker", "make bonus", SKIP, "no bonus rule")
        return
    r = core.run(["make", "-C", proj, "bonus"], timeout=300)
    chk = os.path.join(proj, "checker")
    if r.rc != 0 or not os.path.isfile(chk):
        ctx.result("Bonus checker", "make bonus", KO, "did not produce ./checker: " + (r.etext or r.text)[-400:])
        return
    ctx.result("Bonus checker", "make bonus", OK, "checker built")

    def ck(args, ops):
        return core.run([chk] + [str(a) for a in args], cwd=ctx.work, timeout=10,
                        stdin_data=("".join(o + "\n" for o in ops)).encode())

    cases = [
        ([3, 2, 1], ["sa", "rra"], "OK\n", "valid solution"),
        ([3, 2, 1], ["sa"], "KO\n", "not sorted"),
        ([1, 2, 3], [], "OK\n", "already sorted, no instruction"),
        ([2, 1], ["pb"], "KO\n", "b not empty"),
        ([2, 1, 3], ["sa", "pb", "pa"], "OK\n", "push and back"),
        ([1, 2, 3], ["pb", "pb", "pb", "pa", "pa", "pa"], "OK\n", "all to b and back"),
        ([1, 2, 3], ["ra", "ra", "ra"], "OK\n", "full rotation"),
        ([1, 2, 3], ["rra", "rra", "rra"], "OK\n", "full reverse rotation"),
        ([1, 2, 3], ["pb", "pb", "ss", "ss", "pa", "pa"], "OK\n", "ss twice is a no-op"),
        ([1, 2, 3], ["pb", "pb", "rr", "rrr", "pa", "pa"], "OK\n", "rr then rrr is a no-op"),
        ([1, 2, 3, 4], ["pb", "pb", "rb", "rrb", "sb", "sb", "pa", "pa"], "OK\n", "b operations are no-ops in pairs"),
        ([1, 2, 3], ["sb", "rb", "rrb", "pa"], "OK\n", "operations on an empty b do nothing"),
        ([2, 1], ["sa", "sa"], "KO\n", "double swap undoes the sort"),
        ([1, 2, 3], ["ra"], "KO\n", "rotation breaks a sorted stack"),
        ([1, 2, 3], ["pb", "pb", "pb"], "KO\n", "everything left in b"),
        ([42], [], "OK\n", "single number, no instruction"),
        ([42], ["sa", "ra", "rra"], "OK\n", "single number, operations do nothing"),
    ]
    for args, ops, want, label in cases:
        r = ck(args, ops)
        if r.timeout or r.crashed():
            ctx.result("Bonus checker", label, CRASH, r.describe())
        else:
            ctx.result("Bonus checker", label, OK if r.text == want else KO,
                       "" if r.text == want else "printed %r, expected %r" % (r.text, want))
    for args, ops, label in [([3, 2, 1], ["sa", "foo"], "unknown instruction"),
                             ([3, 2, 1], [" sa"], "instruction with a leading space"),
                             (["1", "1"], [], "duplicate arguments"), (["x"], [], "non numeric argument")]:
        r = ck(args, ops)
        ok = r.etext == "Error\n" and not r.text
        ctx.result("Bonus checker", label, OK if ok else KO,
                   "Error on stderr" if ok else "stdout=%r stderr=%r" % (r.text[:30], r.etext[:30]))
    r = core.run([chk], cwd=ctx.work, timeout=5, stdin_data=b"")
    ctx.result("Bonus checker", "no arguments: prints nothing", OK if not r.out and not r.err else KO)
    for args, ops, label in [(["1", "2147483648"], [], "overflowing argument"), (["1", ""], [], "empty argument"),
                             ([3, 2, 1], ["SA"], "uppercase instruction"), ([3, 2, 1], ["sa "], "instruction with a trailing space"),
                             ([3, 2, 1], ["s a"], "space inside an instruction"), ([3, 2, 1], [""], "empty line"),
                             ([3, 2, 1], ["rrrr"], "rrrr")]:
        r = ck(args, ops)
        ok = r.etext == "Error\n" and not r.text
        ctx.result("Bonus checker", label, OK if ok else KO,
                   "Error on stderr" if ok else "stdout=%r stderr=%r" % (r.text[:30], r.etext[:30]))
    rnd = random.Random(1)
    for n in (3, 5, 100, 500):
        nums = rnd.sample(range(-1000, 1000), n)
        out = core.run([exe] + [str(x) for x in nums], timeout=20)
        r = core.run([chk] + [str(x) for x in nums], timeout=20, stdin_data=out.out)
        ctx.result("Bonus checker", "push_swap %d | checker" % n, OK if r.text == "OK\n" else KO,
                   "" if r.text == "OK\n" else "checker printed %r" % r.text[:20])
    nums = rnd.sample(range(-1000, 1000), 100)
    out = core.run([exe] + [str(x) for x in nums], timeout=20)
    lines = out.text.split("\n")
    if len(lines) > 3:
        broken = ("\n".join(lines[:-3] + [lines[-2]]) + "\n").encode()
        r = core.run([chk] + [str(x) for x in nums], timeout=20, stdin_data=broken)
        ctx.result("Bonus checker", "push_swap 100 with one instruction removed | checker", OK if r.text == "KO\n" else KO,
                   "" if r.text == "KO\n" else "checker printed %r (expected KO)" % r.text[:20])
