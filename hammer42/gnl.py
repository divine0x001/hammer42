"""get_next_line suite (42 Next subject: mandatory only, no bonus)."""
import os
import random
import re
import subprocess
import threading
import time
from concurrent.futures import ThreadPoolExecutor

from . import core
from .core import KO, OK, WARN, SKIP, LEAK, CRASH, TIMEOUT

NAME = "gnl"
TITLE = "get_next_line"

FILES = ["get_next_line.c", "get_next_line_utils.c", "get_next_line.h"]
SIZES_FULL = [1, 2, 3, 4, 5, 7, 8, 13, 16, 32, 42, 64, 100, 1024, 4096, 9999, 10000000]
SIZES_QUICK = [1, 5, 42, 9999, 10000000]
JOBS = max(4, min(12, os.cpu_count() or 4))
HUGE = 1000000
SLOW_HUGE = ("too slow with BUFFER_SIZE=%d (still running after the time limit). Usually a malloc of "
             "BUFFER_SIZE bytes on every call: allowed by the subject, but slow on big files")


def run_timeout(bs):
    return 30 if bs == 1 else 60 if bs >= HUGE else 15


def detect(path):
    return os.path.isfile(os.path.join(path, "get_next_line.c"))


def sizes(ctx):
    return SIZES_QUICK if ctx.quick else SIZES_FULL


def plan(ctx):
    return (["Files", "Norminette", "README", "Symbols", "Compile"] +
            ["BUFFER_SIZE=%d" % n for n in sizes(ctx)] + ["no -D BUFFER_SIZE"] +
            ["Memory at EOF", "Reuse after EOF", "stdin & pipes", "Invalid fd", "Read error", "Malloc failure",
             "Read as little as possible", "Performance", "Multiple fd (extra)"])


# ------------------------------------------------------------------ test data

def make_files(d):
    rnd = random.Random(42)
    words = "lorem ipsum dolor sit amet consectetur adipiscing elit sed do eiusmod tempor".split()

    def lorem(n):
        return " ".join(rnd.choice(words) for _ in range(n))

    files = {
        "empty": b"",
        "one newline": b"\n",
        "only newlines": b"\n" * 12,
        "one char": b"a",
        "one char + newline": b"a\n",
        "one line": b"Hello, 42!\n",
        "no final newline": b"first line\nsecond line\nlast line without newline",
        "empty lines between": b"a\n\nb\n\n\nc\n\n",
        "lines of length 0..80": b"".join(b"x" * i + b"\n" for i in range(81)),
        "200 random lines": "".join(lorem(rnd.randint(0, 40)) + "\n" for _ in range(200)).encode(),
        "long line 20k + short": b"L" * 20000 + b"\nshort\n",
        "15k without newline": b"N" * 15000,
        "utf-8": "héllo wörld 😀\n日本語のテキスト\nçà et là\n".encode("utf-8"),
        "tabs and spaces": b"\t\t  \n   \t\nend\t\n",
        "crlf": b"windows\r\nline\r\n",
        "41/42/43 chars": b"a" * 41 + b"\n" + b"b" * 42 + b"\n" + b"c" * 43 + b"\n" + b"d" * 42,
        "10k chars then one newline": b"q" * 10000 + b"\n",
        "starts with a newline": b"\nabc\ndef\n",
        "ends with 3 newlines": b"abc\n\n\n",
        "two empty lines only": b"\n\n",
        "1000 empty lines": b"\n" * 1000,
        "10000 one-char lines": b"x\n" * 10000,
        "every byte 1..255 on one line": bytes(b for b in range(1, 256) if b != 10) + b"\n",
        "random bytes 1..255 with newlines": bytes(rnd.choice(range(1, 256)) for _ in range(6000)),
        "huge and tiny lines alternating": (b"H" * 5000 + b"\nt\n") * 5,
        "only spaces, no newline": b" " * 300,
        "4096 chars, no newline": b"w" * 4096,
        "4096 chars + newline": b"w" * 4095 + b"\n",
        "\\0-free punctuation soup": bytes(rnd.choice(b"!@#$%^&*()_+-={}[]|:;'<>,.?/~`\n") for _ in range(3000)),
    }
    # lines just below / at / above each common BUFFER_SIZE (newline included or not)
    for b in (1, 2, 4, 8, 16, 32, 42, 64, 100, 1024, 4096, 9999):
        lens = [n for n in (b - 2, b - 1, b, b + 1, b + 2) if n >= 0]
        body = b"".join(bytes([97 + i % 26]) * n + b"\n" for i, n in enumerate(lens))
        files["around %d: lines of %d..%d chars" % (b, lens[0], lens[-1])] = body + b"z" * b
    # random files: short and long lines, final newline or not
    for seed in range(12):
        r = random.Random(1000 + seed)
        lines = []
        for _ in range(r.randint(0, 300)):
            n = r.choice([0, 1, 2, r.randint(0, 80), r.randint(0, 80), r.randint(80, 3000)])
            lines.append(bytes(r.choice(b"abcdefghijklmnopqrstuvwxyz0123456789 \t.,") for _ in range(n)))
        data = b"\n".join(lines)
        if lines and r.random() < 0.5:
            data += b"\n"
        files["random file #%d (%d lines)" % (seed + 1, len(lines))] = data
    paths = {}
    for name, data in files.items():
        p = os.path.join(d, re.sub(r"[^a-z0-9]+", "_", name.lower()) + ".txt")
        with open(p, "wb") as f:
            f.write(data)
        paths[name] = (p, data)
    return paths


def split_lines(data):
    out, start = [], 0
    while start < len(data):
        i = data.find(b"\n", start)
        if i < 0:
            out.append(data[start:])
            break
        out.append(data[start:i + 1])
        start = i + 1
    return out


# ------------------------------------------------------------------ output parsing

class Output(object):
    def __init__(self, proc):
        self.proc = proc
        self.lines, self.flines, self.extra, self.nulls = [], [], 0, 0
        self.stats = {}
        self.garbled = False
        data = proc.out or b""
        i = 0
        while i < len(data):
            j = data.find(b"\n", i)
            if j < 0:
                self.garbled = True
                break
            head = data[i:j].decode("latin1").split()
            if not head:
                i = j + 1
                continue
            tag = head[0]
            try:
                if tag in ("L", "A"):
                    n = int(head[1])
                    body = data[j + 1:j + 1 + n]
                    (self.lines if tag == "L" else self.flines).append(body)
                    i = j + 1 + n + 1
                    continue
                if tag == "F":
                    n = int(head[2])
                    self.flines.append((int(head[1]), data[j + 1:j + 1 + n]))
                    i = j + 1 + n + 1
                    continue
                if tag == "EXTRA":
                    self.extra += 1
                elif tag == "N":
                    self.nulls += 1
                elif tag in ("S", "C"):
                    for kv in head[1:]:
                        if "=" in kv:
                            k, v = kv.split("=", 1)
                            self.stats[k] = int(v)
                        else:
                            self.stats["count"] = int(kv)
            except (ValueError, IndexError):
                self.garbled = True
                break
            i = j + 1

    def problem(self, check_leaks=True):
        """Crash / timeout / leak / bad free, or None."""
        p = self.proc
        if p.timeout:
            return TIMEOUT, "timeout: infinite loop or way too slow"
        if p.rc is not None and p.rc != 0:
            msg = p.describe()
            if "stack-overflow" in msg:
                msg += " (a BUFFER_SIZE array on the stack?)"
            return CRASH, msg
        if "live" not in self.stats:
            return CRASH, "the driver did not finish (exit() inside get_next_line?)"
        if self.stats.get("badfree"):
            return KO, "invalid or double free detected"
        live = self.stats.get("live", 0)
        lost = live - self.stats.get("reach", 0)
        if check_leaks and lost > 0:
            return LEAK, "memory leak: %d block(s) lost after reaching EOF (no pointer to them anymore)%s" % (
                lost, "" if lost == live else "; %d more still held by a static variable" % (live - lost))
        return None

    def held(self):
        """Blocks still pointed to by a static variable at the end ('still reachable')."""
        live = self.stats.get("live", 0)
        if live and live == self.stats.get("reach", 0):
            return live, self.stats.get("reachbytes", 0)
        return None


def show(b):
    s = repr(bytes(b[:60]))[2:-1]
    return '"%s%s"' % (s, "..." if len(b) > 60 else "")


def compare_lines(got, want):
    for i, w in enumerate(want):
        if i >= len(got):
            return "call #%d returned NULL, expected %s" % (i + 1, show(w))
        if got[i] != w:
            return "call #%d returned %s, expected %s" % (i + 1, show(got[i]), show(w))
    if len(got) > len(want):
        return "call #%d returned %s, expected NULL (EOF)" % (len(want) + 1, show(got[len(want)]))
    return None


# ------------------------------------------------------------------ suite

def run(ctx):
    proj = core.copy_project(ctx.project, ctx.path("proj"))
    env = core.sanitizer_env({"GNL_MAX_LINES": "100000"})   # stops a GNL that never reaches EOF

    ctx.section("Files")
    missing = [f for f in FILES if not os.path.isfile(os.path.join(proj, f))]
    for f in FILES:
        ctx.result("Files", f, KO if f in missing else OK, "missing at the repository root" if f in missing else "")
    if "get_next_line.c" in missing:
        return
    hdr = open(os.path.join(proj, "get_next_line.h"), errors="replace").read() if \
        "get_next_line.h" not in missing else ""
    if hdr and not re.search(r"char\s*\*\s*get_next_line\s*\(\s*int\s+\w*\s*\)", hdr):
        ctx.result("Files", "prototype", KO, "get_next_line.h must declare char *get_next_line(int fd);")
    srcs = [os.path.join(proj, f) for f in FILES[:2] if f not in missing]

    ctx.section("Norminette")
    core.check_norm(ctx, "Norminette", proj, [os.path.join(proj, f) for f in FILES if f not in missing])

    ctx.section("README")
    core.check_readme(ctx, "README", proj)

    ctx.section("Symbols")
    objdir = ctx.path("objs")
    os.makedirs(objdir)
    objs = []
    for s in srcs:
        o = os.path.join(objdir, os.path.basename(s)[:-2] + ".o")
        r = core.run([ctx.cc, "-Wall", "-Wextra", "-Werror", "-DBUFFER_SIZE=42", "-c", s, "-o", o,
                      "-I" + proj], timeout=60)
        if r.rc == 0:
            objs.append(o)
    if objs:
        core.check_symbols(ctx, "Symbols", objs, {"read", "malloc", "free"})
    src_text = "".join(core.strip_comments(open(s, errors="replace").read()) for s in srcs)
    if re.search(r"\blseek\s*\(", src_text):
        ctx.result("Symbols", "lseek", KO, "lseek() is forbidden")
    if re.search(r'#\s*include\s*[<"][^>"]*libft', src_text + hdr):
        ctx.result("Symbols", "no libft", KO, "using your libft is forbidden in this project")

    ctx.section("Compile")
    for flags, label in ((["-DBUFFER_SIZE=1"], "-D BUFFER_SIZE=1"), (["-DBUFFER_SIZE=10000000"], "-D BUFFER_SIZE=10000000"),
                         ([], "without -D BUFFER_SIZE")):
        r = core.run([ctx.cc, "-Wall", "-Wextra", "-Werror"] + flags + ["-c"] + srcs + ["-I" + proj],
                     cwd=objdir, timeout=60)
        ctx.result("Compile", "cc -Wall -Wextra -Werror " + label, OK if r.rc == 0 else KO,
                   "" if r.rc == 0 else r.etext[-1000:])
    driver = os.path.join(core.C_DIR, "gnl_main.c")
    bins = {}

    def build(bs):
        out = ctx.path("gnl_%s" % (bs if bs else "default"))
        defines = ["-DBUFFER_SIZE=%d" % bs] if bs else []
        ok, asan, err = core.compile_instrumented(ctx, srcs, driver, out, [proj], defines, wrap_read=True)
        return bs, (out if ok else None), asan, err

    all_sizes = sizes(ctx) + [0]
    with ThreadPoolExecutor(max_workers=4) as pool:
        for bs, out, asan, err in pool.map(build, all_sizes):
            bins[bs] = out
            if not out:
                ctx.result("Compile", "test driver BUFFER_SIZE=%s" % (bs or "default"), KO, err[-1200:])
    if any(bins.values()):
        ctx.result("Compile", "instrumented drivers", OK,
                   "%d builds%s" % (len([b for b in bins.values() if b]),
                                    " + AddressSanitizer" if ctx.asan_flags() else ""))
    os.makedirs(ctx.path("files"))
    files = make_files(ctx.path("files"))

    def drive(bs, *args, **kw):
        exe = bins.get(bs)
        timeout = kw.pop("timeout", 20)
        return Output(core.run([exe] + list(args), cwd=ctx.work, env=env, timeout=timeout, **kw))

    held = []                          # (bs, file, blocks, bytes) still reachable after EOF

    # ---- every file with every BUFFER_SIZE
    for bs in all_sizes:
        sec = "BUFFER_SIZE=%d" % bs if bs else "no -D BUFFER_SIZE"
        ctx.section(sec)
        if not bins.get(bs):
            ctx.result(sec, "all files", SKIP, "driver did not compile")
            continue

        def one(item):
            name, (path, data) = item
            return name, data, drive(bs, "run", path, timeout=run_timeout(bs))

        with ThreadPoolExecutor(max_workers=JOBS) as pool:
            for name, data, o in pool.map(one, list(files.items())):
                ctx.check_cancel()
                pb = o.problem()
                diff = compare_lines(o.lines, split_lines(data))
                if pb and pb[0] == TIMEOUT and bs >= HUGE:
                    ctx.result(sec, name, WARN, SLOW_HUGE % bs)
                elif pb and pb[0] in (CRASH, TIMEOUT):
                    ctx.result(sec, name, pb[0], pb[1])
                elif diff:
                    ctx.result(sec, name, KO, diff)
                elif o.extra:
                    ctx.result(sec, name, KO, "returned a line again after returning NULL at EOF")
                elif pb:
                    ctx.result(sec, name, pb[0], pb[1])
                else:
                    h = o.held()
                    if h:
                        held.append((bs, name) + h)
                    ctx.result(sec, name, OK, "%d line(s)" % len(o.lines) +
                               (" (%d block still held by a static after EOF)" % h[0] if h else ""))

    ctx.section("Memory at EOF")
    if held:
        bs, name, blocks, nbytes = max(held, key=lambda x: x[3])
        ctx.result("Memory at EOF", "nothing left allocated after the last NULL", WARN,
                   "in %d run(s), get_next_line still holds memory in a static variable after returning NULL "
                   "(up to %d block(s), %d byte(s): e.g. %r with BUFFER_SIZE=%s). valgrind calls this "
                   "\"still reachable\", not a leak, and most correctors accept it; cleaner: free it and "
                   "set the pointer to NULL when you return NULL at EOF."
                   % (len(held), blocks, nbytes, name, bs or "default"))
    else:
        ctx.result("Memory at EOF", "nothing left allocated after the last NULL", OK,
                   "the static buffer is freed at EOF")

    base = 42 if bins.get(42) else next((b for b in all_sizes if bins.get(b)), None)
    if base is None:
        return
    p200, d200 = files["200 random lines"]

    # ---- every file, one after the other, in ONE process: the static buffer
    # must be clean after each EOF
    ctx.section("Reuse after EOF")
    order = [(n, v) for n, v in files.items() if len(v[1]) <= 7000]

    def seq(bs):
        return bs, drive(bs, "seq", *[p for _, (p, _) in order], timeout=240 if bs >= HUGE else 120)

    want_seq = [(i, ln) for i, (_, (_, d)) in enumerate(order) for ln in split_lines(d)]
    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for bs, o in pool.map(seq, [b for b in all_sizes if bins.get(b)]):
            name = "%d files read to EOF one after another (BUFFER_SIZE=%s)" % (len(order), bs or "default")
            pb = o.problem()
            if pb and pb[0] == TIMEOUT and bs >= HUGE:
                ctx.result("Reuse after EOF", name, WARN, SLOW_HUGE % bs)
                continue
            if pb:
                ctx.result("Reuse after EOF", name, pb[0], pb[1])
                continue
            bad = next((k for k, (a, b) in enumerate(zip(o.flines, want_seq)) if a != b), None)
            if bad is None and len(o.flines) != len(want_seq):
                bad = min(len(o.flines), len(want_seq))
            if bad is None:
                ctx.result("Reuse after EOF", name, OK, "%d lines" % len(want_seq))
            else:
                fi = want_seq[bad][0] if bad < len(want_seq) else o.flines[bad][0]
                ctx.result("Reuse after EOF", name, KO,
                           "wrong line #%d while reading %r (file #%d): leftover data from the previous file?"
                           % (bad + 1, order[fi][0], fi + 1))

    # ---- stdin, pipes, slow writer
    ctx.section("stdin & pipes")
    def pipe_jobs():
        for bs in [b for b in all_sizes if bins.get(b)]:
            yield ("file", bs, None)
            yield ("pipe", bs, None)
        for bs in [b for b in (1, base) if bins.get(b)]:
            for w in writers:
                yield ("slow", bs, w)

    def pipe_run(job):
        kind, bs, w = job
        if kind == "file":
            with open(p200, "rb") as fh:
                return job, Output(core.run([bins[bs], "run", "-"], cwd=ctx.work, env=env, timeout=20, stdin=fh)), d200
        if kind == "pipe":
            return job, drive(bs, "run", "-", stdin_data=d200), d200
        return job, slow_pipe(bins[bs], w[1], env, ctx.work), b"".join(w[1])

    writers = [
        ("pieces cut in the middle of lines", [b"hel", b"lo wo", b"rld\nsec", b"ond", b" line\n", b"\n", b"no newline at the end"]),
        ("one byte at a time", [bytes([c]) for c in b"ab\ncd\n\nef"]),
        ("newline alone in each piece", [b"line one", b"\n", b"line two", b"\n", b"\n"]),
        ("several lines per piece", [b"a\nb\nc", b"\nd\ne\n", b"f"]),
        ("long pauses between lines", [b"first\n", b"second", b"\n"]),
    ]
    labels = {"file": "fd 0 redirected from a file", "pipe": "fd 0 is a pipe"}
    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for (kind, bs, w), o, data in pool.map(pipe_run, list(pipe_jobs())):
            pb = o.problem()
            diff = compare_lines(o.lines, split_lines(data))
            name = "%s (BUFFER_SIZE=%s)" % (labels.get(kind) or "slow writer, " + w[0], bs or "default")
            ctx.result("stdin & pipes", name, pb[0] if pb else (KO if diff else OK),
                       pb[1] if pb else (diff or ("read() returning partial data is handled" if kind == "slow" else "")))

    # ---- invalid fds
    ctx.section("Invalid fd")
    for bs in [b for b in all_sizes if bins.get(b)]:
        o = drive(bs, "invalid", p200)
        pb = o.problem()
        if pb:
            ctx.result("Invalid fd", "fd -1, -42, 4242, closed fd (BUFFER_SIZE=%s)" % (bs or "default"), pb[0], pb[1])
        else:
            ok = o.nulls == 4 and not o.lines
            ctx.result("Invalid fd", "fd -1, -42, 4242, closed fd (BUFFER_SIZE=%s)" % (bs or "default"), OK if ok else KO,
                       "all return NULL" if ok else "%d/4 returned NULL" % o.nulls)

    # ---- read() failing in the middle
    ctx.section("Read error")
    pmulti, dmulti = files["lines of length 0..80"]
    jobs = []
    for bs in [b for b in (1, 7, base, 4096, 10000000) if bins.get(b)]:
        nreads = drive(bs, "count", pmulti).stats.get("reads", 0)
        ks = {1, 2, 3, 4, 5, 6, 8, 13, 21, 34, 55, 89, 144, 233, 377, nreads - 1, nreads}
        jobs += [(bs, k, nreads) for k in sorted(k for k in ks if 1 <= k <= nreads)]

    def readerr(job):
        bs, k, nreads = job
        return job, drive(bs, "readerr", pmulti, str(k))

    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for (bs, k, nreads), o in pool.map(readerr, jobs):
            pb = o.problem()
            name = "read() call #%d of %d returns -1, file reopened (BUFFER_SIZE=%d)" % (k, nreads, bs)
            if pb and pb[0] in (CRASH, TIMEOUT):
                ctx.result("Read error", name, pb[0], pb[1])
                continue
            diff = compare_lines(o.lines, split_lines(dmulti))
            if diff:
                ctx.result("Read error", name, KO, "after the error, the static buffer was not reset: " + diff)
            elif pb:
                ctx.result("Read error", name, pb[0], pb[1])
            else:
                ctx.result("Read error", name, OK, "returned NULL, freed everything, restarted cleanly")

    # ---- malloc failing at every allocation
    ctx.section("Malloc failure")
    targets = [(n, files[n][0]) for n in ("empty lines between", "no final newline", "one char", "41/42/43 chars")]
    combos = [(t, b) for t in targets for b in (1, 3, base, 10000000) if bins.get(b)]

    def count(combo):
        (fname, path), bs = combo
        cnt = drive(bs, "count", path).stats.get("count", 0)
        return combo, cnt, min(cnt, 25 if ctx.quick else 80)

    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        counted = list(pool.map(count, combos))

    def try_fail(job):
        ci, (fname, path), bs, k = job
        return ci, k, drive(bs, "mallocfail", path, str(k), timeout=15)

    jobs = [(ci, combo[0], combo[1], k) for ci, (combo, cnt, limit) in enumerate(counted)
            for k in range(1, limit + 1)]
    bad = {}
    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for ci, k, o in pool.map(try_fail, jobs):
            pb = o.problem()
            if pb and ci not in bad:
                bad[ci] = (k, pb)
    for ci, (((fname, _), bs), cnt, limit) in enumerate(counted):
        name = "%s: allocation #1..#%d of %d fails (BUFFER_SIZE=%d)" % (fname, limit, cnt, bs)
        if cnt == 0:
            ctx.result("Malloc failure", name, WARN, "no allocation observed")
        elif ci in bad:
            k, pb = bad[ci]
            ctx.result("Malloc failure", name, pb[0], "allocation #%d failed -> %s" % (k, pb[1]))
        else:
            ctx.result("Malloc failure", name, OK, "NULL returned, no crash, no leak (%d scenarios)" % limit)

    # ---- read as little as possible
    ctx.section("Read as little as possible")
    big = ctx.path("files", "first_line_then_1MB.txt")
    with open(big, "wb") as f:
        f.write(b"short first line\n" + (b"y" * 99 + b"\n") * 10000)
    def first(bs):
        return bs, drive(bs, "firstcall", big)

    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        for bs, o in pool.map(first, [b for b in (1, 2, 5, 13, base, 100, 1024, 4096) if bins.get(b)]):
            pb = o.problem(check_leaks=False)
            limit = 17 + bs
            name = "first call on a 1 MB file reads at most line + BUFFER_SIZE (BUFFER_SIZE=%d)" % bs
            if pb:
                ctx.result("Read as little as possible", name, pb[0], pb[1])
            else:
                got = o.stats.get("readbytes", 0)
                ctx.result("Read as little as possible", name, OK if got <= limit else KO,
                           "read %d bytes for a 17-byte line" % got +
                           ("" if got <= limit else " (subject: do not read the whole file first)"))

    # ---- performance
    ctx.section("Performance")
    perf = ctx.path("files", "perf.txt")
    rnd = random.Random(7)
    with open(perf, "wb") as f:
        for _ in range(20000 if not ctx.quick else 8000):
            f.write(b"z" * rnd.randint(0, 120) + b"\n")
    pdata = open(perf, "rb").read()
    def perf_run(job):
        bs, limit = job
        # timing without AddressSanitizer, which makes huge allocations very slow
        fast = ctx.path("gnl_fast_%d" % bs)
        ok, _, _ = core.compile_instrumented(ctx, srcs, driver, fast, [proj], ["-DBUFFER_SIZE=%d" % bs],
                                             wrap_read=True, asan=False)
        exe = fast if ok else bins[bs]
        return job, Output(core.run([exe, "run", perf], cwd=ctx.work, env=env, timeout=limit))

    with ThreadPoolExecutor(max_workers=3) as pool:
        for (bs, limit), o in pool.map(perf_run, [j for j in [(1, 30), (base, 10), (10000000, 10)] if bins.get(j[0])]):
            pb = o.problem()
            name = "%.1f MB, %d lines (BUFFER_SIZE=%d)" % (len(pdata) / 1e6, pdata.count(b"\n"), bs)
            if pb and pb[0] == TIMEOUT:
                ctx.result("Performance", name, WARN,
                           "not finished after %ds: each call copies the whole rest of the buffer "
                           "(quadratic). Usually accepted, but slow on big files" % limit)
            elif pb:
                ctx.result("Performance", name, pb[0], pb[1])
            elif compare_lines(o.lines, split_lines(pdata)):
                ctx.result("Performance", name, KO, compare_lines(o.lines, split_lines(pdata)))
            else:
                secs = o.proc.elapsed
                ctx.result("Performance", name, OK if secs < limit / 3 else WARN,
                           "%.2fs%s" % (secs, "" if secs < limit / 3 else " (slow: quadratic copying?)"))

    # ---- several fds at once (not required by 42 Next: informational)
    ctx.section("Multiple fd (extra)")
    trio = [files["no final newline"], files["lines of length 0..80"], files["one line"]]
    for bs in [b for b in (1, base) if bins.get(b)]:
        o = drive(bs, "multi", *[p for p, _ in trio])
        want, queues = [], [split_lines(d) for _, d in trio]
        while any(queues):
            for i, q in enumerate(queues):
                if q:
                    want.append((i, q.pop(0)))
        pb = o.problem()
        name = "3 files read in turn (BUFFER_SIZE=%d)" % bs
        if pb:
            ctx.result("Multiple fd (extra)", name, WARN, "not required by the subject: " + pb[1])
        elif o.flines != want:
            ctx.result("Multiple fd (extra)", name, WARN,
                       "not required by the 42 Next subject: lines get mixed between fds")
        else:
            ctx.result("Multiple fd (extra)", name, OK, "handles several fds")


def slow_pipe(exe, chunks, env, cwd, timeout=15):
    """Feed stdin through a pipe in delayed pieces."""
    import tempfile
    errf = tempfile.TemporaryFile()
    p = subprocess.Popen([exe, "run", "-"], cwd=cwd, env=env, stdin=subprocess.PIPE,
                         stdout=subprocess.PIPE, stderr=errf, start_new_session=True)
    timed_out = []

    def feed():
        try:
            for c in chunks:
                p.stdin.write(c)
                p.stdin.flush()
                time.sleep(0.08)
            p.stdin.close()
        except (BrokenPipeError, OSError):
            pass

    def kill():
        timed_out.append(True)
        core._kill(p)

    feeder = threading.Thread(target=feed)
    killer = threading.Timer(timeout, kill)
    feeder.start()
    killer.start()
    start = time.time()
    out = p.stdout.read()
    p.wait()
    killer.cancel()
    feeder.join()
    errf.seek(0)
    err = errf.read()
    errf.close()
    return Output(core.Proc(None if timed_out else p.returncode, out, err, bool(timed_out),
                            time.time() - start))
