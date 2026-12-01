"""Suite registry, live run state shared by the TUI and the plain output, reports."""
import os
import platform
import threading
import time
import traceback

from . import core, gnl, libft, printf, push_swap
from .core import FAILS, RANK, OK, WARN, SKIP, INFO

SUITES = [libft, printf, gnl, push_swap]
BY_NAME = {s.NAME: s for s in SUITES}
ALIASES = {"ft_printf": "printf", "get_next_line": "gnl", "pushswap": "push_swap", "ps": "push_swap"}


def find_suite(name):
    return BY_NAME.get(ALIASES.get(name, name))


def detect(path):
    for s in SUITES:
        try:
            if s.detect(path):
                return s
        except OSError:
            pass
    return None


def platform_label():
    return "%s %s" % ("macOS" if core.IS_MAC else platform.system(), platform.machine())


class Section(object):
    __slots__ = ("name", "results", "started")

    def __init__(self, name):
        self.name, self.results, self.started = name, [], False

    def worst(self):
        w = None
        for r in self.results:
            if w is None or RANK[r.status] > RANK[w]:
                w = r.status
        return w

    def counts(self):
        good = sum(1 for r in self.results if r.status in (OK, INFO))
        return good, len(self.results)


class RunState(object):
    """Mutable state of one run; every method is thread-safe."""

    def __init__(self, suite, project, quick):
        self.suite, self.project, self.quick = suite, os.path.abspath(project), quick
        self.lock = threading.Lock()
        self.sections = []
        self.order = []           # every result, in arrival order
        self.by_name = {}
        self.current = None
        self.done = False
        self.error = None
        self.started = time.time()
        self.finished = None
        self.report = None
        self.ctx = None
        self.version = 0          # bumped on every change (cheap redraw check)
        self.listeners = []

    # -- events from the suite thread
    def emit(self, kind, payload):
        with self.lock:
            if kind == "section":
                self._section(payload).started = True
                self.current = payload
            elif kind == "result":
                sec = self._section(payload.section)
                sec.started = True
                sec.results.append(payload)
                self.order.append(payload)
            self.version += 1
        for fn in self.listeners:
            fn(kind, payload)

    def _section(self, name):
        sec = self.by_name.get(name)
        if sec is None:
            sec = Section(name)
            self.by_name[name] = sec
            self.sections.append(sec)
        return sec

    def preload(self, names):
        with self.lock:
            for n in names:
                self._section(n)

    # -- totals
    def totals(self):
        with self.lock:
            t = {"ok": 0, "fail": 0, "warn": 0, "skip": 0}
            for s in self.sections:
                for r in s.results:
                    if r.status in FAILS:
                        t["fail"] += 1
                    elif r.status == WARN:
                        t["warn"] += 1
                    elif r.status == SKIP:
                        t["skip"] += 1
                    else:
                        t["ok"] += 1
            return t

    def progress(self):
        with self.lock:
            if self.done:
                return 1.0
            started = sum(1 for s in self.sections if s.started)
            return max(0.0, (started - 1) / float(max(1, len(self.sections))))

    def elapsed(self):
        return (self.finished or time.time()) - self.started


def start(suite, project, quick, listener=None):
    """Run a suite in a background thread. Returns the RunState."""
    st = RunState(suite, project, quick)
    if listener:
        st.listeners.append(listener)
    ctx = core.Context(project, st.emit, quick=quick)
    st.ctx = ctx
    try:
        st.preload(suite.plan(ctx))
    except Exception:
        pass

    def body():
        try:
            suite.run(ctx)
        except core.Cancelled:
            st.error = "cancelled"
        except Exception as e:  # report, never crash the UI
            st.error = "%s: %s" % (type(e).__name__, e)
            st.emit("result", core.Result("hammer42", "internal error", core.CRASH,
                                          traceback.format_exc()[-1500:]))
        finally:
            with st.lock:
                # sections announced in the plan but never reached
                st.sections = [s for s in st.sections if s.results or s.started]
                st.done = True
                st.finished = time.time()
                st.version += 1
            st.report = write_report(st)
            ctx.cleanup()
            for fn in st.listeners:
                fn("done", st)

    t = threading.Thread(target=body, name="hammer42-suite")
    t.daemon = True
    t.start()
    st.thread = t
    return st


ICON_TXT = {"OK": "OK", "INFO": "INFO", "SKIP": "SKIP", "WARN": "WARN", "LEAK": "LEAK",
            "KO": "KO", "CRASH": "CRASH", "TIMEOUT": "TIMEOUT"}


def report_dir():
    base = os.environ.get("XDG_CACHE_HOME") or os.path.join(os.path.expanduser("~"), ".cache")
    d = os.path.join(base, "hammer42")
    try:
        os.makedirs(d, exist_ok=True)
    except OSError:
        return None
    return d


def write_report(st):
    d = report_dir()
    if not d:
        return None
    path = os.path.join(d, "%s-%s.log" % (st.suite.NAME, time.strftime("%Y%m%d-%H%M%S")))
    t = st.totals()
    lines = ["hammer42 report: %s" % st.suite.TITLE, "project : %s" % st.project,
             "platform: %s" % platform_label(), "date    : %s" % time.strftime("%Y-%m-%d %H:%M:%S"),
             "result  : %d ok, %d failed, %d warnings, %d skipped (%.1fs)" % (
                 t["ok"], t["fail"], t["warn"], t["skip"], st.elapsed()), ""]
    for s in st.sections:
        good, total = s.counts()
        lines.append("== %s  (%d/%d)" % (s.name, good, total))
        for r in s.results:
            lines.append("  [%-7s] %s" % (ICON_TXT.get(r.status, r.status), r.name))
            if r.detail and r.status != OK:
                for dl in r.detail.splitlines():
                    lines.append("            " + dl)
        lines.append("")
    try:
        with open(path, "w") as f:
            f.write("\n".join(lines))
    except OSError:
        return None
    return path
