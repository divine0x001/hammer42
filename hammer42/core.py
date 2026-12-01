"""Shared plumbing: results, process running, project copy, common checks."""
import glob
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time

IS_MAC = sys.platform == "darwin"
C_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "c")

# Status ordering, worst last. LEAK/CRASH/TIMEOUT/KO count as failures.
OK, INFO, SKIP, WARN, LEAK, KO, CRASH, TIMEOUT = (
    "OK", "INFO", "SKIP", "WARN", "LEAK", "KO", "CRASH", "TIMEOUT")
FAILS = (LEAK, KO, CRASH, TIMEOUT)
RANK = {OK: 0, INFO: 0, SKIP: 1, WARN: 2, LEAK: 3, KO: 4, CRASH: 5, TIMEOUT: 5}


class Result(object):
    __slots__ = ("section", "name", "status", "detail")

    def __init__(self, section, name, status, detail=""):
        self.section, self.name, self.status, self.detail = section, name, status, detail


class Cancelled(Exception):
    pass


class Context(object):
    """Everything a suite needs: paths, options, an event sink."""

    def __init__(self, project, emit, quick=False, cc=None):
        self.project = os.path.abspath(project)
        self.emit = emit                 # emit(kind, payload)
        self.quick = quick
        self.cc = cc or os.environ.get("CC", "cc")
        self.cancel = threading.Event()
        self.work = tempfile.mkdtemp(prefix="hammer42-")
        self.asan = None                 # resolved lazily

    # -- events -------------------------------------------------------
    def section(self, name):
        self.check_cancel()
        self.emit("section", name)

    def result(self, section, name, status, detail=""):
        self.emit("result", Result(section, name, status, detail))

    def log(self, text):
        self.emit("log", text)

    def check_cancel(self):
        if self.cancel.is_set():
            raise Cancelled()

    def cleanup(self):
        shutil.rmtree(self.work, ignore_errors=True)

    # -- helpers ------------------------------------------------------
    def path(self, *parts):
        return os.path.join(self.work, *parts)

    def asan_flags(self):
        """-fsanitize=address if the toolchain supports it, else nothing."""
        if self.asan is None:
            src = self.path("asan_probe.c")
            with open(src, "w") as f:
                f.write("int main(void){return 0;}\n")
            r = run([self.cc, "-fsanitize=address", src, "-o", self.path("asan_probe")],
                    timeout=60)
            ok = r.rc == 0 and run([self.path("asan_probe")], timeout=20,
                                   env=sanitizer_env()).rc == 0
            self.asan = ["-fsanitize=address"] if ok else []
        return list(self.asan)


class Proc(object):
    __slots__ = ("rc", "out", "err", "timeout", "elapsed")

    def __init__(self, rc, out, err, timed_out, elapsed):
        self.rc, self.out, self.err, self.timeout, self.elapsed = rc, out, err, timed_out, elapsed

    @property
    def text(self):
        return (self.out or b"").decode("utf-8", "replace")

    @property
    def etext(self):
        return (self.err or b"").decode("utf-8", "replace")

    def crashed(self):
        return self.rc is not None and self.rc < 0

    def describe(self):
        if self.timeout:
            return "timeout (infinite loop or too slow)"
        if self.rc is not None and self.rc < 0:
            try:
                name = signal.Signals(-self.rc).name
            except ValueError:
                name = "signal %d" % -self.rc
            return "crashed: %s" % name
        asan = asan_line(self.etext)
        if asan:
            return asan
        return "exit code %s" % self.rc


def sanitizer_env(extra=None):
    env = dict(os.environ)
    env["ASAN_OPTIONS"] = "detect_leaks=0:abort_on_error=0:allocator_may_return_null=1"
    env["MallocNanoZone"] = "0"   # silences a macOS ASan warning
    if extra:
        env.update(extra)
    return env


def asan_line(text):
    m = re.search(r"ERROR: AddressSanitizer: ([^\n]*)", text)
    return ("AddressSanitizer: " + m.group(1)) if m else ""


def run(cmd, cwd=None, timeout=30, stdin_data=None, env=None, stdin=None):
    """Run a command in its own process group; kill the whole group on timeout."""
    start = time.time()
    try:
        p = subprocess.Popen(cmd, cwd=cwd, env=env,
                             stdin=stdin if stdin is not None else (
                                 subprocess.PIPE if stdin_data is not None else subprocess.DEVNULL),
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                             start_new_session=True)
    except OSError as e:
        return Proc(127, b"", str(e).encode(), False, 0.0)
    try:
        out, err = p.communicate(stdin_data, timeout=timeout)
        return Proc(p.returncode, out, err, False, time.time() - start)
    except subprocess.TimeoutExpired:
        try:
            os.killpg(p.pid, signal.SIGKILL)
        except OSError:
            pass
        out, err = p.communicate()
        return Proc(None, out, err, True, time.time() - start)


def stream_lines(cmd, cwd=None, env=None, timeout=900, cancel=None):
    """Yield stdout lines of a long-running command as they arrive."""
    p = subprocess.Popen(cmd, cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                         stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                         start_new_session=True)
    deadline = time.time() + timeout
    killer = threading.Timer(timeout, lambda: _kill(p))
    killer.start()
    try:
        for raw in p.stdout:
            if cancel is not None and cancel.is_set():
                _kill(p)
                raise Cancelled()
            yield raw.decode("utf-8", "replace").rstrip("\n")
        p.wait()
    finally:
        killer.cancel()
        if p.poll() is None:
            _kill(p)
    if time.time() > deadline:
        yield "R\tTIMEOUT\t?\twhole test binary\tkilled after %ds" % timeout


def _kill(p):
    try:
        os.killpg(p.pid, signal.SIGKILL)
    except OSError:
        pass


def copy_project(src, dst):
    """Work on a copy: the student's folder is never modified."""
    shutil.copytree(src, dst, symlinks=True,
                    ignore=shutil.ignore_patterns(".git", "*.o", "*.a", "*.dSYM", ".DS_Store"))
    return dst


def c_sources(root, exclude_main=True):
    """All .c files under root (recursively), skipping files that define main()."""
    out = []
    for path in sorted(glob.glob(os.path.join(root, "**", "*.c"), recursive=True)):
        if exclude_main:
            try:
                with open(path, "r", errors="replace") as f:
                    txt = strip_comments(f.read())
            except OSError:
                continue
            if re.search(r"\bint\s+main\s*\(", txt):
                continue
        out.append(path)
    return out


def strip_comments(src):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", src, flags=re.S)


# ---------------------------------------------------------------- nm checks

_ALWAYS_OK = {
    "dyld_stub_binder", "__stack_chk_fail", "__stack_chk_guard", "_GLOBAL_OFFSET_TABLE_",
    "__asan_init", "__memcpy_chk", "__memset_chk", "__memmove_chk", "__strcpy_chk",
    "__strlcpy_chk", "__strlcat_chk",
}


def nm_symbols(obj):
    r = run(["nm", obj], timeout=30)
    syms = []
    for line in r.text.splitlines():
        parts = line.split()
        if len(parts) == 2:
            typ, name = parts
        elif len(parts) >= 3:
            typ, name = parts[-2], parts[-1]
        else:
            continue
        if IS_MAC and name.startswith("_"):
            name = name[1:]
        syms.append((typ, name))
    return syms


def check_symbols(ctx, section, objs, allowed, own_prefixes=("ft_",)):
    """Forbidden external functions + global variables, from the built objects."""
    defined, undefined, globals_ = set(), set(), set()
    for o in objs:
        for typ, name in nm_symbols(o):
            if typ == "U":
                undefined.add(name)
            elif typ in ("T", "t"):
                defined.add(name)
            elif typ in ("D", "B", "C", "S") and not name.startswith(("l_", "L", ".")):
                globals_.add(name)
    external = sorted(s for s in undefined - defined
                      if s not in _ALWAYS_OK and s not in allowed
                      and not s.startswith(("__asan", "__ubsan", "___")))
    if external:
        ctx.result(section, "forbidden functions", KO,
                   "calls not allowed by the subject: " + ", ".join(external))
    else:
        ctx.result(section, "forbidden functions", OK,
                   "only uses: " + (", ".join(sorted((undefined - defined) & set(allowed))) or "nothing"))
    if globals_:
        ctx.result(section, "global variables", KO, "global variables are forbidden: " +
                   ", ".join(sorted(globals_)))
    else:
        ctx.result(section, "global variables", OK, "none")
    return defined


# ---------------------------------------------------------------- norminette

def check_norm(ctx, section, root, files=None):
    if os.environ.get("HAMMER42_NO_NORM"):
        ctx.result(section, "norminette", SKIP, "disabled (--no-norm)")
        return
    exe = shutil.which("norminette")
    if not exe:
        ctx.result(section, "norminette", SKIP, "norminette not installed (pip install norminette)")
        return
    targets = files or [p for p in glob.glob(os.path.join(root, "**", "*"), recursive=True)
                        if p.endswith((".c", ".h"))]
    if not targets:
        ctx.result(section, "norminette", SKIP, "no .c/.h files")
        return
    r = run([exe] + targets, cwd=root, timeout=180)
    text = re.sub(r"\x1b\[[0-9;]*m", "", r.text)
    bad = {}
    current = None
    for line in text.splitlines():
        m = re.match(r"(.+?): (OK|Error)!", line)
        if m:
            current = os.path.relpath(m.group(1), root) if os.path.isabs(m.group(1)) else m.group(1)
            if m.group(2) == "Error":
                bad[current] = []
            continue
        if current in bad and line.strip().startswith("Error"):
            bad[current].append(line.strip())
    if bad:
        for f, errs in sorted(bad.items()):
            ctx.result(section, "norme: " + f, KO, " | ".join(errs[:6]) +
                       (" | ... (+%d)" % (len(errs) - 6) if len(errs) > 6 else ""))
    elif r.rc not in (0, None) and "Error" in r.text:
        ctx.result(section, "norminette", KO, r.text.strip()[-400:])
    else:
        ctx.result(section, "norminette", OK, "%d file(s) checked" % len(targets))


# ---------------------------------------------------------------- README (42 Next)

def check_readme(ctx, section, root):
    path = None
    for name in ("README.md", "readme.md", "Readme.md"):
        if os.path.isfile(os.path.join(root, name)):
            path = os.path.join(root, name)
    if not path:
        ctx.result(section, "README.md", KO, "README.md missing at the repository root")
        return
    with open(path, errors="replace") as f:
        txt = f.read()
    lines = [l for l in txt.splitlines() if l.strip()]
    first = lines[0].strip() if lines else ""
    pat = r"^([*_])This activity has been created as part of the 42 curriculum by [^*_]+\1$"
    if re.match(pat, first):
        ctx.result(section, "README first line", OK, first)
    else:
        ctx.result(section, "README first line", KO,
                   "first line must be italic: *This activity has been created as part of "
                   "the 42 curriculum by <login>*  (found: %s)" % (first[:80] or "empty"))
    for sec in ("Description", "Instructions", "Resources"):
        if re.search(r"^#+\s*%s\b" % sec, txt, re.M | re.I):
            ctx.result(section, "README section " + sec, OK)
        else:
            ctx.result(section, "README section " + sec, KO, "missing a '%s' section" % sec)
    if re.search(r"\bAI\b|\bIA\b|ChatGPT|Claude|Copilot|LLM", txt):
        ctx.result(section, "README AI usage", OK, "AI usage described")
    else:
        ctx.result(section, "README AI usage", WARN,
                   "Resources must describe how AI was used (or that it was not)")


# ---------------------------------------------------------------- Makefile

def check_makefile(ctx, section, root, target, rules=("all", "clean", "fclean", "re")):
    """Build, relink, flags, clean/fclean/re. Leaves `target` built. Returns success."""
    mk = os.path.join(root, "Makefile")
    if not os.path.isfile(mk):
        ctx.result(section, "Makefile", KO, "no Makefile")
        return False
    with open(mk, errors="replace") as f:
        mtxt = f.read()
    missing = [r for r in rules if not re.search(r"^%s\s*:" % re.escape(r), mtxt, re.M)]
    if not re.search(r"^\$\(NAME\)\s*:", mtxt, re.M) and not re.search(
            r"^%s\s*:" % re.escape(target), mtxt, re.M):
        missing.insert(0, "$(NAME)")
    ctx.result(section, "required rules", KO if missing else OK,
               ("missing: " + ", ".join(missing)) if missing else "$(NAME) " + " ".join(rules))
    if "libtool" in mtxt:
        ctx.result(section, "uses ar (not libtool)", KO, "libtool is forbidden")

    out = os.path.join(root, target)
    r = run(["make", "-C", root], timeout=300)
    if r.rc != 0 or not os.path.exists(out):
        ctx.result(section, "make", KO, "build failed:\n" + (r.etext or r.text)[-1500:])
        return False
    ctx.result(section, "make", OK, "%s built in %.1fs" % (target, r.elapsed))

    compiles = [l for l in r.text.splitlines() if re.search(r"\s-c\s", l) or l.strip().startswith(("cc ", "gcc ", "clang "))]
    if compiles:
        missing_flags = [f for f in ("-Wall", "-Wextra", "-Werror")
                         if not all(f in l for l in compiles)]
        ctx.result(section, "flags -Wall -Wextra -Werror", KO if missing_flags else OK,
                   ("not used on every compile: " + " ".join(missing_flags)) if missing_flags
                   else "on every compile line")
        if not any(re.match(r"\s*(cc|\S*/cc)\s", l) for l in compiles):
            ctx.result(section, "compiler is cc", WARN, "subject requires cc: " + compiles[0][:80])
    else:
        flags_ok = all(f in mtxt for f in ("-Wall", "-Wextra", "-Werror"))
        ctx.result(section, "flags -Wall -Wextra -Werror", OK if flags_ok else KO,
                   "found in Makefile" if flags_ok else "flags missing from the Makefile")

    mtime = os.path.getmtime(out)
    r2 = run(["make", "-C", root], timeout=120)
    relinked = os.path.getmtime(out) != mtime or re.search(
        r"(^|\s)(cc|gcc|clang|ar)\s", r2.text)
    ctx.result(section, "no relink", KO if relinked else OK,
               "second `make` rebuilt things:\n" + r2.text[-600:] if relinked else "second make does nothing")

    r3 = run(["make", "-C", root, "clean"], timeout=120)
    left = glob.glob(os.path.join(root, "**", "*.o"), recursive=True)
    ok = r3.rc == 0 and not left and os.path.exists(out)
    ctx.result(section, "make clean", OK if ok else KO,
               "objects removed, %s kept" % target if ok else
               ("objects left: %s" % ", ".join(os.path.relpath(p, root) for p in left[:5]) if left
                else "clean failed or removed %s" % target))

    r4 = run(["make", "-C", root, "fclean"], timeout=120)
    ok = r4.rc == 0 and not os.path.exists(out)
    ctx.result(section, "make fclean", OK if ok else KO, "%s removed" % target if ok else "%s still there" % target)

    r5 = run(["make", "-C", root, "re"], timeout=300)
    ok = r5.rc == 0 and os.path.exists(out)
    ctx.result(section, "make re", OK if ok else KO, "rebuilt" if ok else (r5.etext or r5.text)[-600:])
    if not ok:
        run(["make", "-C", root], timeout=300)
    return os.path.exists(out)


def build_runtime(ctx, flags):
    """Compile the tracker/harness (hm.c) once per flag set."""
    obj = ctx.path("hm%s.o" % ("_asan" if flags else ""))
    if not os.path.exists(obj):
        r = run([ctx.cc, "-g", "-O0", "-w", "-c", os.path.join(C_DIR, "hm.c"), "-o", obj] + flags,
                timeout=120)
        if r.rc != 0:
            raise RuntimeError("cannot compile the hammer42 runtime:\n" + r.etext[-800:])
    return obj


def compile_instrumented(ctx, sources, test_src, out, includes, defines=(), wrap_read=False, asan=True):
    """Student sources + test file, every malloc/free (and read) routed to the tracker.
    Tries with AddressSanitizer first, then without. Returns (ok, used_asan, error_text)."""
    attempts = [ctx.asan_flags(), []] if asan and ctx.asan_flags() else [[]]
    err = ""
    for flags in attempts:
        rt = build_runtime(ctx, flags)
        cmd = [ctx.cc, "-g", "-O0", "-w", "-fno-builtin", "-include",
               os.path.join(C_DIR, "hm_alloc.h"), "-I" + C_DIR]
        cmd += ["-I" + d for d in includes]
        cmd += list(defines) + (["-DHM_WRAP_READ"] if wrap_read else [])
        cmd += list(sources) + [test_src, rt, "-o", out] + flags
        r = run(cmd, timeout=300)
        if r.rc == 0:
            return True, bool(flags), ""
        err = r.etext or r.text
    return False, False, err


def header_dirs(root):
    dirs = {root}
    for h in glob.glob(os.path.join(root, "**", "*.h"), recursive=True):
        dirs.add(os.path.dirname(h))
    return sorted(dirs)


def objects(root):
    return sorted(glob.glob(os.path.join(root, "**", "*.o"), recursive=True))


def parse_harness_line(ctx, line, default_section=None):
    """R<TAB>STATUS<TAB>group<TAB>title<TAB>detail -> ctx.result. [UB] cases are capped at WARN."""
    if not line.startswith("R\t"):
        return False
    parts = line.split("\t", 4)
    while len(parts) < 5:
        parts.append("")
    _, status, group, title, detail = parts
    if title.startswith("[UB]") and status not in (OK,):
        detail = "undefined behavior (not graded): " + (detail or status)
        status = WARN
    ctx.result(default_section or group, title, status, detail)
    return True
