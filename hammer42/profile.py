"""Player profile: XP, levels, achievements. Stored in ~/.cache/hammer42/profile.json."""
import json
import os
import time

from . import app
from .core import CRASH, FAILS, INFO, LEAK, OK, SKIP, TIMEOUT, WARN

LEVELS = [(0, "Piscineux"), (150, "Novice"), (400, "Cadet"), (800, "Apprenti"), (1400, "Codeur"),
          (2200, "Hacker"), (3300, "Dompteur de pointeurs"), (4700, "Chasseur de leaks"),
          (6500, "Maître de la Norme"), (8800, "Légende de 42"), (12000, "Trou noir")]

TIERS = {"bronze": ("Bronze", 50), "silver": ("Argent", 100), "gold": ("Or", 250),
         "legend": ("Légendaire", 500)}

GRADES = [("S", "PARFAIT !"), ("A", "VICTOIRE !"), ("B", "PRESQUE !"), ("C", "ÇA PROGRESSE"),
          ("D", "AÏE..."), ("F", "DÉFAITE")]


def level_of(xp):
    """(level number, title, xp at the start of the level, xp of the next level)."""
    for i in range(len(LEVELS) - 1, -1, -1):
        if xp >= LEVELS[i][0]:
            break
    if i == len(LEVELS) - 1:
        extra = (xp - LEVELS[-1][0]) // 4000
        start = LEVELS[-1][0] + extra * 4000
        title = LEVELS[-1][1] + ("" if not extra else " " + "I" * min(extra + 1, 5))
        return i + 1 + extra, title, start, start + 4000
    return i + 1, LEVELS[i][1], LEVELS[i][0], LEVELS[i + 1][0]


def grade_of(t):
    total = t["ok"] + t["fail"] + t["warn"] + t["skip"]
    if not total:
        return "F"
    ratio = t["fail"] / float(total)
    if not t["fail"]:
        return "S" if not t["warn"] else "A"
    return "B" if ratio <= 0.02 else "C" if ratio <= 0.10 else "D" if ratio <= 0.30 else "F"


# ------------------------------------------------------------------ achievements

class Ach(object):
    def __init__(self, id, icon, name, desc, tier, check, secret=False, progress=None):
        self.id, self.icon, self.name, self.desc, self.tier = id, icon, name, desc, tier
        self.check, self.secret, self.progress = check, secret, progress

    @property
    def xp(self):
        return TIERS[self.tier][1]


def _sec_all_ok(run, pred):
    secs = [s for s in run["sections"] if pred(s)]
    return bool(secs) and all(run["sections"][s][0] == run["sections"][s][1] > 0 for s in secs)


def _ps_master(run):
    if run["suite"] != "push_swap":
        return False
    names = run["status"]
    return all(names.get((sec, "score on the worst case: 5/5")) == OK for sec in ("100 numbers", "500 numbers"))


ACHIEVEMENTS = [
    Ach("first_run", "♪", "Premier coup de marteau", "Terminer un premier run", "bronze", lambda r, p: True),
    Ach("all_good", "✔", "Sans faute", "Un run sans aucun échec", "silver", lambda r, p: r["fail"] == 0 and r["total"] > 0),
    Ach("perfect", "★", "Perfection", "Un run sans échec ni warning", "gold",
        lambda r, p: r["fail"] == 0 and r["warn"] == 0 and r["total"] > 0),
    Ach("combo_100", "»", "Combo x100", "100 tests réussis d'affilée", "bronze", lambda r, p: r["combo"] >= 100),
    Ach("combo_1000", "»", "Combo x1000", "1 000 tests réussis d'affilée", "silver", lambda r, p: r["combo"] >= 1000),
    Ach("combo_4000", "»", "Inarrêtable", "4 000 tests réussis d'affilée", "gold", lambda r, p: r["combo"] >= 4000),
    Ach("no_crash", "■", "Incassable", "Aucun crash ni timeout sur un run", "bronze",
        lambda r, p: r["crash"] == 0 and r["total"] > 0),
    Ach("no_leak", "○", "Zéro fuite", "Aucune fuite mémoire sur un run", "bronze",
        lambda r, p: r["leak"] == 0 and r["total"] > 0),
    Ach("norm", "≡", "Ami de la Norminette", "Norminette entièrement validée", "bronze",
        lambda r, p: _sec_all_ok(r, lambda s: s == "Norminette")),
    Ach("speed", "≈", "Speedrun", "Finir une suite en moins de 10 secondes", "bronze",
        lambda r, p: r["elapsed"] < 10 and r["total"] > 0),
    Ach("marathon", "∞", "Marathonien", "Un run complet (pas rapide) sans échec", "silver",
        lambda r, p: not r["quick"] and r["fail"] == 0 and r["total"] > 0),
    Ach("all_suites", "♣", "Collectionneur", "Lancer les 4 suites", "silver",
        lambda r, p: len(p["suites"]) >= 4, progress=lambda p: (len(p["suites"]), 4)),
    Ach("grand_slam", "✦", "Grand chelem", "Les 4 suites sans échec (dernier run de chacune)", "legend",
        lambda r, p: len(p["suites"]) >= 4 and all(s.get("last_fail") == 0 for s in p["suites"].values()),
        progress=lambda p: (sum(1 for s in p["suites"].values() if s.get("last_fail") == 0), 4)),
    Ach("fixer", "+", "Réparateur", "Faire passer un test qui échouait au run précédent", "silver",
        lambda r, p: r["fixed"] > 0),
    Ach("redemption", "↑", "Rédemption", "Tout réussir après un run raté sur la même suite", "gold",
        lambda r, p: r["prev_fail"] > 0 and r["fail"] == 0),
    Ach("curious", "?", "Curieux", "Ouvrir le détail d'un test", "bronze", lambda r, p: r["viewed"]),
    Ach("libft_all", "§", "Bibliothécaire", "libft sans aucun échec", "gold",
        lambda r, p: r["suite"] == "libft" and r["fail"] == 0 and r["total"] > 0),
    Ach("printf_all", "%", "Imprimeur", "ft_printf sans aucun échec", "silver",
        lambda r, p: r["suite"] == "printf" and r["fail"] == 0 and r["total"] > 0),
    Ach("gnl_buffers", "≡", "Tous les buffers", "Chaque BUFFER_SIZE de get_next_line validé", "silver",
        lambda r, p: r["suite"] == "gnl" and _sec_all_ok(r, lambda s: "BUFFER_SIZE" in s)),
    Ach("ps_perm", "↕", "Chirurgien", "Toutes les permutations de 3, 4 et 5 nombres", "silver",
        lambda r, p: r["suite"] == "push_swap" and _sec_all_ok(r, lambda s: s in ("3 numbers", "4 numbers", "5 numbers"))),
    Ach("ps_master", "♛", "Maître du tri", "push_swap : 5/5 sur 100 et sur 500 nombres", "gold",
        lambda r, p: _ps_master(r)),
    Ach("runs_10", "•", "Persévérant", "Faire 10 runs", "bronze", lambda r, p: p["runs"] >= 10,
        progress=lambda p: (p["runs"], 10)),
    Ach("runs_50", "•", "Acharné", "Faire 50 runs", "silver", lambda r, p: p["runs"] >= 50,
        progress=lambda p: (p["runs"], 50)),
    Ach("tests_10k", "#", "10 000 coups", "10 000 tests réussis au total", "bronze",
        lambda r, p: p["tests_passed"] >= 10000, progress=lambda p: (p["tests_passed"], 10000)),
    Ach("tests_100k", "#", "100 000 coups", "100 000 tests réussis au total", "silver",
        lambda r, p: p["tests_passed"] >= 100000, progress=lambda p: (p["tests_passed"], 100000)),
    Ach("tests_1m", "#", "Un million", "1 000 000 de tests réussis au total", "gold",
        lambda r, p: p["tests_passed"] >= 1000000, progress=lambda p: (p["tests_passed"], 1000000)),
    Ach("night", "☾", "Oiseau de nuit", "Lancer un run entre minuit et 5 h", "bronze",
        lambda r, p: r["hour"] < 5, secret=True),
    Ach("weekend", "☼", "Pas de repos", "Lancer un run le week-end", "bronze",
        lambda r, p: r["weekday"] >= 5, secret=True),
    Ach("ouch", "!", "Ça pique", "Un run avec au moins 100 échecs. On apprend !", "bronze",
        lambda r, p: r["fail"] >= 100, secret=True),
]
BY_ID = {a.id: a for a in ACHIEVEMENTS}
COMBO_LIVE = [("combo_100", 100), ("combo_1000", 1000), ("combo_4000", 4000)]


# ------------------------------------------------------------------ storage

def path():
    d = app.report_dir()
    return os.path.join(d, "profile.json") if d else None


def empty():
    return {"xp": 0, "runs": 0, "tests_passed": 0, "best_combo": 0, "suites": {}, "unlocked": {},
            "created": time.time()}


def load():
    p = path()
    prof = empty()
    if p and os.path.isfile(p):
        try:
            with open(p) as f:
                data = json.load(f)
            if isinstance(data, dict):
                prof.update(data)
        except (OSError, ValueError):
            pass
    return prof


def save(prof):
    p = path()
    if not p:
        return
    tmp = p + ".tmp"
    try:
        with open(tmp, "w") as f:
            json.dump(prof, f, ensure_ascii=False)
        os.replace(tmp, p)
    except OSError:
        pass


def max_combo(results):
    best = cur = 0
    for r in results:
        if r.status in (OK, INFO):
            cur += 1
            best = max(best, cur)
        elif r.status != SKIP:
            cur = 0
    return best


def summarize(st, viewed=False):
    with st.lock:
        order = list(st.order)
        sections = {s.name: s.counts() for s in st.sections}
    t = st.totals()
    status = {(r.section, r.name): r.status for r in order}
    now = time.localtime()
    return {
        "suite": st.suite.NAME, "quick": st.quick, "elapsed": st.elapsed(),
        "ok": t["ok"], "fail": t["fail"], "warn": t["warn"], "skip": t["skip"],
        "total": sum(t.values()), "leak": sum(1 for r in order if r.status == LEAK),
        "crash": sum(1 for r in order if r.status in (CRASH, TIMEOUT)),
        "combo": max_combo(order), "sections": sections, "status": status,
        "hour": now.tm_hour, "weekday": now.tm_wday, "viewed": viewed,
        "fixed": 0, "prev_fail": 0, "cancelled": st.error == "cancelled",
    }


def record_run(st, viewed=False, live_unlocked=()):
    """Update the profile with a finished run. Returns a summary for the results screen."""
    prof = load()
    run = summarize(st, viewed)
    xp_before = prof["xp"]
    if run["cancelled"] or not run["total"]:
        return dict(run=run, xp_before=xp_before, xp_after=xp_before, gains=[], new=[],
                    grade=grade_of(run), prof=prof, counted=False)
    suite = prof["suites"].setdefault(run["suite"], {"runs": 0})
    prev_fails = set(tuple(k) for k in suite.get("fails", []))
    run["prev_fail"] = suite.get("last_fail", 0) if suite.get("runs") else 0
    run["fixed"] = sum(1 for k in prev_fails if run["status"].get(k) in (OK, INFO))

    prof["runs"] += 1
    prof["tests_passed"] += run["ok"]
    prof["best_combo"] = max(prof.get("best_combo", 0), run["combo"])
    suite["runs"] = suite.get("runs", 0) + 1
    suite["last_fail"] = run["fail"]
    suite["last_warn"] = run["warn"]
    suite["last_total"] = run["total"]
    suite["last_date"] = time.time()
    suite["best_grade"] = min(suite.get("best_grade", "Z"), grade_of(run))
    if not run["quick"] and run["fail"] == 0:
        suite["best_time"] = min(suite.get("best_time", 1e9), run["elapsed"])
    suite["fails"] = [list(k) for k, s in run["status"].items() if s in FAILS][:3000]

    gains = [("Participation", 25), ("Précision", int(round(100.0 * run["ok"] / run["total"])))]
    clears = sum(1 for good, total in run["sections"].values() if total and good == total)
    if clears:
        gains.append(("Sections validées x%d" % clears, clears * 5))
    if run["fail"] == 0:
        gains.append(("Sans faute", 100))
    if run["fail"] == 0 and run["warn"] == 0:
        gains.append(("Perfection", 100))
    if run["combo"] >= 100:
        gains.append(("Combo x%d" % run["combo"], min(200, run["combo"] // 100 * 10)))
    if run["fixed"]:
        gains.append(("Tests réparés x%d" % run["fixed"], min(150, run["fixed"] * 5)))

    new = []
    for a in ACHIEVEMENTS:
        if a.id in prof["unlocked"]:
            continue
        try:
            ok = a.check(run, prof)
        except Exception:
            ok = False
        if ok or a.id in live_unlocked:
            prof["unlocked"][a.id] = time.time()
            new.append(a)
    for a in new:
        gains.append(("Succès : " + a.name, a.xp))
    prof["xp"] += sum(x for _, x in gains)
    save(prof)
    return dict(run=run, xp_before=xp_before, xp_after=prof["xp"], gains=gains, new=new,
                grade=grade_of(run), prof=prof, counted=True)
