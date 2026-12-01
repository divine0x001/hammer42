"""Automatic updates for git installs (the one-line installer clones into ~/.hammer42).

At start-up a background thread runs `git fetch` (at most every 6 hours, never blocking the
start). If a newer version exists, it is fast-forwarded when hammer42 exits, so the next launch
uses it. Nothing happens for manual copies, local modifications or diverged branches.
Disable with HAMMER42_NO_UPDATE=1.
"""
import os
import re
import subprocess
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INTERVAL = 6 * 3600
BRANCH = "origin/main"


def _git(*args, **kw):
    env = dict(os.environ, GIT_TERMINAL_PROMPT="0", GIT_ASKPASS="true", LC_ALL="C")
    try:
        r = subprocess.run(["git", "-C", ROOT] + list(args), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           universal_newlines=True, env=env, timeout=kw.get("timeout", 10))
        return r.returncode, r.stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return 1, ""


def _stamp_path():
    from . import app
    d = app.report_dir()
    return os.path.join(d, "update-check") if d else None


def version_at(ref):
    rc, txt = _git("show", "%s:hammer42/__init__.py" % ref)
    m = re.search(r'__version__\s*=\s*"([^"]+)"', txt) if rc == 0 else None
    return m.group(1) if m else None


class Updater(object):
    def __init__(self):
        self.state = "disabled"         # disabled | checking | uptodate | available | updated | error
        self.new_version = None
        self.message = ""
        self._thread = None

    def enabled(self):
        return (not os.environ.get("HAMMER42_NO_UPDATE") and os.path.isdir(os.path.join(ROOT, ".git")))

    def start(self):
        if not self.enabled():
            return self
        self.state = "checking"
        self._thread = threading.Thread(target=self._check, name="hammer42-update")
        self._thread.daemon = True
        self._thread.start()
        return self

    def _check(self):
        stamp = _stamp_path()
        recent = False
        try:
            recent = stamp and time.time() - os.path.getmtime(stamp) < INTERVAL
        except OSError:
            pass
        if not recent:
            rc, _ = _git("fetch", "--quiet", "origin", "main", timeout=20)
            if rc != 0:
                self.state = "error"        # offline, no access...: try again next time
                return
            try:
                with open(stamp, "w") as f:
                    f.write(str(time.time()))
            except (OSError, TypeError):
                pass
        rc, behind = _git("rev-list", "--count", "HEAD..%s" % BRANCH)
        if rc != 0 or not behind.isdigit() or int(behind) == 0:
            self.state = "uptodate"
            return
        rc, _ = _git("merge-base", "--is-ancestor", "HEAD", BRANCH)
        if rc != 0:
            self.state = "uptodate"         # diverged (someone's own commits): leave it alone
            return
        self.new_version = version_at(BRANCH)
        self.state = "available"

    def finish(self, wait=3.0):
        """Apply a pending update (call when hammer42 exits). Returns a message or ''."""
        if self._thread is not None:
            self._thread.join(wait)
        if self.state != "available":
            return ""
        rc, dirty = _git("status", "--porcelain", "--untracked-files=no")
        if rc != 0 or dirty:
            self.message = "nouvelle version disponible, mais %s a des modifications locales : " \
                           "mets à jour à la main (git pull)" % ROOT
            return self.message
        from . import __version__
        rc, _ = _git("merge", "--ff-only", "--quiet", BRANCH)
        if rc != 0:
            return ""
        self.state = "updated"
        self.message = "hammer42 mis à jour : %s -> %s (actif au prochain lancement)" % (
            __version__, self.new_version or "dernière version")
        return self.message


def update_now():
    """`hammer42 --update`: fetch and fast-forward right away."""
    if not os.path.isdir(os.path.join(ROOT, ".git")):
        return None
    rc, before = _git("rev-parse", "--short", "HEAD")
    rc, _ = _git("fetch", "--quiet", "origin", "main", timeout=60)
    if rc != 0:
        return "impossible de joindre GitHub (pas de réseau ?)"
    rc, _ = _git("merge", "--ff-only", "--quiet", BRANCH)
    if rc != 0:
        return "mise à jour impossible (modifications locales dans %s ?)" % ROOT
    stamp = _stamp_path()
    try:
        with open(stamp, "w") as f:
            f.write(str(time.time()))
    except (OSError, TypeError):
        pass
    rc, after = _git("rev-parse", "--short", "HEAD")
    return "déjà à jour (%s)" % after if before == after else "mis à jour : %s -> %s (%s)" % (
        before, after, version_at("HEAD") or "?")
