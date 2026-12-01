"""hammer42 [libft|printf|gnl|push_swap] [project folder] [--quick] [--no-tui] [-v]"""
import argparse
import os
import sys

from . import __version__, app


def main(argv=None):
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(errors="replace")
    p = argparse.ArgumentParser(
        prog="hammer42",
        description="Tester for libft, ft_printf, get_next_line and push_swap (macOS + Linux).")
    p.add_argument("project", nargs="?", help="libft | printf | gnl | push_swap (auto-detected if omitted)")
    p.add_argument("path", nargs="?", help="project folder (default: current folder)")
    p.add_argument("-q", "--quick", action="store_true", help="fewer random runs, faster")
    p.add_argument("--no-tui", action="store_true", help="plain output (automatic when not a terminal)")
    p.add_argument("-v", "--verbose", action="store_true", help="plain mode: list passing tests too")
    p.add_argument("--version", action="version", version="hammer42 " + __version__)
    p.add_argument("--update", action="store_true", help="update hammer42 to the latest version")
    p.add_argument("--uninstall", action="store_true", help="remove hammer42 from this computer")
    a = p.parse_args(argv)
    if a.update:
        return update()
    if a.uninstall:
        return uninstall()

    suite, path = None, None
    if a.project:
        suite = app.find_suite(a.project)
        if suite is None:
            if os.path.isdir(a.project) and not a.path:   # `hammer42 ~/libft`
                path = a.project
            else:
                p.error("unknown project %r (libft, printf, gnl, push_swap)" % a.project)
    path = os.path.abspath(os.path.expanduser(a.path or path or os.getcwd()))
    if not os.path.isdir(path):
        p.error("folder not found: " + path)

    interactive = sys.stdin.isatty() and sys.stdout.isatty() and not a.no_tui
    if not interactive:
        suite = suite or app.detect(path)
        if suite is None:
            p.error("could not detect the project in %s; pass libft, printf, gnl or push_swap" % path)
        from . import plain
        return plain.run(suite, path, a.quick, a.verbose)

    try:
        import curses  # noqa: F401
    except ImportError:
        print("curses is not available: falling back to plain output")
        from . import plain
        suite = suite or app.detect(path)
        if suite is None:
            p.error("could not detect the project; pass libft, printf, gnl or push_swap")
        return plain.run(suite, path, a.quick, a.verbose)
    from . import tui
    last = tui.main(suite, path if (suite or a.path or a.project) else os.getcwd(), a.quick)
    if last is None:
        return 0
    t = last.totals()
    print("hammer42 · %s · %s" % (last.suite.TITLE, last.project))
    print("%s   ok %d  failed %d  warnings %d  skipped %d  (%.1fs)" % (
        "ALL GOOD" if not t["fail"] else "%d FAILURE(S)" % t["fail"],
        t["ok"], t["fail"], t["warn"], t["skip"], last.elapsed()))
    if last.report:
        print("report: " + last.report)
    return 1 if t["fail"] else 0


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ONE_LINER = "curl -fsSL https://raw.githubusercontent.com/divine0x001/hammer42/main/install.sh | sh"


def update():
    import subprocess
    if not os.path.isdir(os.path.join(ROOT, ".git")):
        print("hammer42 n'a pas été installé avec git. Pour mettre à jour, relance :\n  " + ONE_LINER)
        return 1
    before = subprocess.run(["git", "-C", ROOT, "rev-parse", "--short", "HEAD"], stdout=subprocess.PIPE,
                            universal_newlines=True).stdout.strip()
    r = subprocess.run(["git", "-C", ROOT, "pull", "--ff-only", "--quiet"])
    if r.returncode:
        print("mise à jour impossible (modifications locales dans %s ?)" % ROOT)
        return 1
    after = subprocess.run(["git", "-C", ROOT, "rev-parse", "--short", "HEAD"], stdout=subprocess.PIPE,
                           universal_newlines=True).stdout.strip()
    print("déjà à jour (%s)" % after if before == after else "mis à jour : %s -> %s" % (before, after))
    return 0


def uninstall():
    import shutil
    link = os.path.join(os.path.expanduser("~"), ".local", "bin", "hammer42")
    home = os.environ.get("HAMMER42_HOME") or os.path.join(os.path.expanduser("~"), ".hammer42")
    targets = []
    if os.path.islink(link):
        targets.append(link)
    if os.path.realpath(ROOT) == os.path.realpath(home) and os.path.isfile(os.path.join(ROOT, "hammer")):
        targets.append(ROOT)
    if not targets:
        print("rien à désinstaller (installation manuelle ? supprime simplement le dossier %s)" % ROOT)
        return 0
    print("Va être supprimé :\n  " + "\n  ".join(targets))
    print("(ton profil et tes rapports restent dans ~/.cache/hammer42)")
    if input("Confirmer ? [o/N] ").strip().lower() not in ("o", "oui", "y", "yes"):
        print("annulé")
        return 1
    for t in targets:
        if os.path.islink(t) or os.path.isfile(t):
            os.remove(t)
        else:
            shutil.rmtree(t)
    print("hammer42 a été désinstallé. À bientôt !")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        print("\nhammer42: interrupted")
        sys.exit(130)
