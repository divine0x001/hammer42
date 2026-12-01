"""Non-interactive output (pipes, CI, --no-tui). Exit code 1 if anything failed."""
import sys
import threading

from . import app
from .core import FAILS, OK, INFO, WARN, SKIP

USE_COLOR = sys.stdout.isatty()
COL = {"OK": "32", "INFO": "36", "SKIP": "90", "WARN": "33", "LEAK": "35", "KO": "31",
       "CRASH": "31;1", "TIMEOUT": "31;1"}


def c(code, text):
    return "\033[%sm%s\033[0m" % (code, text) if USE_COLOR else text


def run(suite, project, quick, verbose=False):
    done = threading.Event()
    printed = {"section": None}
    lock = threading.Lock()

    def on_event(kind, payload):
        with lock:
            if kind == "section":
                if payload != printed["section"]:
                    printed["section"] = payload
                    sys.stdout.write("\n" + c("1;36", "▸ " + payload) + "\n")
            elif kind == "result":
                r = payload
                if r.section != printed["section"]:
                    printed["section"] = r.section
                    sys.stdout.write("\n" + c("1;36", "▸ " + r.section) + "\n")
                if r.status in (OK, INFO) and not verbose:
                    sys.stdout.write(c("32", "✔"))
                else:
                    tag = c(COL.get(r.status, "0"), "[%s]" % r.status)
                    sys.stdout.write("\n  %s %s\n" % (tag, r.name))
                    if r.detail and r.status != OK:
                        for line in r.detail.splitlines()[:12]:
                            sys.stdout.write("        %s\n" % c("90", line))
            elif kind == "done":
                done.set()
            sys.stdout.flush()

    print(c("1", "hammer42 · %s · %s · %s" % (suite.TITLE, project, app.platform_label())))
    st = app.start(suite, project, quick, listener=on_event)
    try:
        while not done.wait(0.2):
            pass
    except KeyboardInterrupt:
        st.ctx.cancel.set()
        done.wait(10)
    t = st.totals()
    print("\n")
    verdict = c("1;32", "ALL GOOD") if not t["fail"] else c("1;31", "%d FAILURE(S)" % t["fail"])
    print("%s   ✔ %d  ✘ %d  ▲ %d  ○ %d   (%.1fs)" % (verdict, t["ok"], t["fail"], t["warn"], t["skip"], st.elapsed()))
    if st.report:
        print("report: %s" % st.report)
    from . import profile
    sm = profile.record_run(st)
    if sm["counted"]:
        lvl, title, _, _ = profile.level_of(sm["xp_after"])
        print("note %s  ·  +%d XP  ·  niveau %d (%s)" % (sm["grade"], sm["xp_after"] - sm["xp_before"], lvl, title))
        for a in sm["new"]:
            print(c("1;33", "★ succès débloqué : %s" % a.name) + " — %s" % a.desc)
    return 1 if t["fail"] else 0
