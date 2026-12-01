"""hammer42 TUI: animated intro, player profile, game HUD with combos and particles,
achievements, end-of-run results screen. curses + stdlib only (macOS and Linux)."""
import curses
import glob
import locale
import math
import os
import random
import textwrap
import time

from . import app, profile
from .core import FAILS, INFO, OK, SKIP, WARN

locale.setlocale(locale.LC_ALL, "")
UTF8 = "UTF-8" in (locale.getpreferredencoding(False) or "").upper()
FRAME = 33          # ms per frame (~30 fps)


def u(fancy, plain):
    return fancy if UTF8 else plain


SPIN = u("⠋⠙⠹⠸⠼⠴⠦⠧⠇⠏", "|/-\\")
G = {"ok": u("✔", "+"), "fail": u("✘", "x"), "warn": u("▲", "!"), "skip": u("○", "-"),
     "todo": u("·", "."), "full": u("█", "#"), "empty": u("░", "."), "sep": u("│", "|"),
     "hsep": u("─", "-"), "arrow": u("▶", ">"), "star": u("★", "*"), "star0": u("☆", "."),
     "crown": u("♛", "W"), "bar": u("▌", "|"), "lock": u("✖", "x")}
SPARKS = u("✦✧·*+", "*+.")
CONF = u("▪▫•◆◇*", "*+o.")
BOX = u("╔╗╚╝═║", "++++=|")
RBOX = u("╭╮╰╯─│", "++++-|")

BANNER = [
    "██╗  ██╗ █████╗ ███╗   ███╗███╗   ███╗███████╗██████╗ ██╗  ██╗██████╗ ",
    "██║  ██║██╔══██╗████╗ ████║████╗ ████║██╔════╝██╔══██╗██║  ██║╚════██╗",
    "███████║███████║██╔████╔██║██╔████╔██║█████╗  ██████╔╝███████║ █████╔╝",
    "██╔══██║██╔══██║██║╚██╔╝██║██║╚██╔╝██║██╔══╝  ██╔══██╗╚════██║██╔═══╝ ",
    "██║  ██║██║  ██║██║ ╚═╝ ██║██║ ╚═╝ ██║███████╗██║  ██║     ██║███████╗",
    "╚═╝  ╚═╝╚═╝  ╚═╝╚═╝     ╚═╝╚═╝     ╚═╝╚══════╝╚═╝  ╚═╝     ╚═╝╚══════╝",
] if UTF8 else ["#   #  ###  #   # #   # ##### ####  #  #  ### ",
                "#   # #   # ## ## ## ## #     #   # #  # #   #",
                "##### ##### # # # # # # ####  ####  ####    # ",
                "#   # #   # #   # #   # #     #  #     #  #   ",
                "#   # #   # #   # #   # ##### #   #    # #####"]

FONT = {
    "S": ["▄█████▄", "██     ", "▀█████▄", "     ██", "▀█████▀"],
    "A": ["▄█████▄", "██   ██", "███████", "██   ██", "██   ██"],
    "B": ["██████▄", "██   ██", "██████ ", "██   ██", "██████▀"],
    "C": ["▄██████", "██     ", "██     ", "██     ", "▀██████"],
    "D": ["██████▄", "██   ██", "██   ██", "██   ██", "██████▀"],
    "F": ["███████", "██     ", "█████  ", "██     ", "██     "],
}
if not UTF8:
    FONT = {k: [l.replace("█", "#").replace("▄", "#").replace("▀", "#") for l in v] for k, v in FONT.items()}

SUITE_INFO = {
    "libft": ("§", "43 fonctions · fuzz contre la libc · malloc qui échoue partout · fuites"),
    "printf": ("%", "cspdiuxX% · ~4 800 cas contre le vrai printf · valeurs de retour"),
    "gnl": ("≡", "18 BUFFER_SIZE · 51 fichiers pièges · pipes · read et malloc qui échouent"),
    "push_swap": ("↕", "erreurs · toutes les permutations · notes 100/500 · fuites · checker"),
}

# 256-color palette (mapped down to 8 colors when needed)
K = dict(ok=46, ok2=35, fail=196, fail2=52, warn=214, info=51, dim=243, dim2=238, text=252,
         white=231, gold=220, silver=250, bronze=173, legend=201, accent=213, blue=39,
         sel=24, head=236, panel=235, black=16)
TIER_COL = {"bronze": 173, "silver": 250, "gold": 220, "legend": 201}
TIER_ICON = {"bronze": u("◆", "o"), "silver": u("◆", "o"), "gold": u("★", "*"), "legend": u("✦", "#")}
GRAD = [51, 45, 39, 33, 63, 99, 135, 171, 207, 213, 207, 171, 135, 99, 63, 33, 39, 45]
GREEN = [22, 28, 34, 40, 46, 82, 118, 154, 190]
FIRE = [196, 202, 208, 214, 220, 226, 227, 231]
CONFETTI = [196, 208, 226, 46, 51, 39, 201, 213, 231]
GRADE_COL = {"S": 220, "A": 46, "B": 51, "C": 214, "D": 208, "F": 196}
MILESTONES = [50, 100, 250, 500, 1000, 2500, 5000, 10000]


# ====================================================================== basics

class Palette(object):
    def __init__(self):
        self.on = curses.has_colors()
        self.rich = False
        self.bg = -1
        self.cache = {}
        self.n = 1
        if self.on:
            curses.start_color()
            try:
                curses.use_default_colors()
            except curses.error:
                self.bg = curses.COLOR_BLACK
            self.rich = curses.COLORS >= 256

    def basic(self, c):
        if c is None:
            return self.bg
        if self.rich or c < 8:
            return c
        if c < 16:
            return c - 8
        if c >= 232:
            return curses.COLOR_WHITE if c > 240 else curses.COLOR_BLACK
        c -= 16
        r, g, b = c // 36, (c // 6) % 6, c % 6
        top = max(r, g, b)
        if top == 0:
            return curses.COLOR_BLACK
        v = sum(bit for ch, bit in ((r, 1), (g, 2), (b, 4)) if ch >= max(1, top - 1))
        return v

    def __call__(self, fg, bg=None):
        if not self.on:
            return curses.A_REVERSE if bg is not None and bg not in (K["panel"], K["head"]) else 0
        key = (fg, bg)
        a = self.cache.get(key)
        if a is not None:
            return a
        attr = 0
        if self.n < curses.COLOR_PAIRS - 1:
            try:
                curses.init_pair(self.n, self.basic(fg), self.basic(bg))
                attr = curses.color_pair(self.n)
                self.n += 1
            except curses.error:
                attr = 0
        if not self.rich and 232 <= fg <= 245:
            attr |= curses.A_DIM
        self.cache[key] = attr
        return attr


def put(win, y, x, text, attr=0, width=None):
    h, w = win.getmaxyx()
    if y < 0 or y >= h or x >= w:
        return
    if x < 0:
        text, x = text[-x:], 0
    width = (w - x) if width is None else min(width, w - x)
    if width <= 0 or not text:
        return
    if y == h - 1 and x + min(len(text), width) >= w:
        width = w - x - 1                       # never write the last cell (curses error)
        if width <= 0:
            return
    try:
        win.addnstr(y, x, text, width, attr)
    except curses.error:
        pass


def fill(win, y, x, width, attr):
    put(win, y, x, " " * max(0, width), attr, width)


def center(win, y, text, attr=0, dx=0):
    w = win.getmaxyx()[1]
    put(win, y, max(0, (w - len(text)) // 2 + dx), text, attr)


def box(win, y, x, h, w, attr, style=BOX, inner=None):
    if h < 2 or w < 2:
        return
    tl, tr, bl, br, hz, vt = style
    put(win, y, x, tl + hz * (w - 2) + tr, attr)
    for i in range(1, h - 1):
        put(win, y + i, x, vt, attr)
        if inner is not None:
            fill(win, y + i, x + 1, w - 2, inner)
        put(win, y + i, x + w - 1, vt, attr)
    put(win, y + h - 1, x, bl + hz * (w - 2) + br, attr)


def clamp(v, a=0.0, b=1.0):
    return a if v < a else b if v > b else v


def ease_out(t):
    t = clamp(t)
    return 1 - (1 - t) ** 3


def ease_back(t):
    t = clamp(t)
    c = 1.7
    return 1 + (c + 1) * (t - 1) ** 3 + c * (t - 1) ** 2


def num(n):
    return "{:,}".format(int(n)).replace(",", u(" ", " "))


def shorten(path, width):
    home = os.path.expanduser("~")
    if path.startswith(home):
        path = "~" + path[len(home):]
    if len(path) <= width:
        return path
    return u("…", "...") + path[-(width - (1 if UTF8 else 3)):]


def status_col(status):
    if status == OK:
        return K["ok"]
    if status == INFO:
        return K["info"]
    if status in FAILS:
        return K["fail"]
    return K["warn"] if status == WARN else K["dim"]


def status_style(pal, status):
    if status == OK:
        return pal(K["ok"]), G["ok"]
    if status == INFO:
        return pal(K["info"]), G["ok"]
    if status in FAILS:
        return pal(K["fail"]) | curses.A_BOLD, G["fail"]
    if status == WARN:
        return pal(K["warn"]), G["warn"]
    return pal(K["dim"]), G["skip"]


def keybar(win, pal, y, keys, x=1):
    h, w = win.getmaxyx()
    fill(win, y, 0, w, pal(K["text"], K["head"]))
    for cap, label in keys:
        cap = " %s " % cap
        if x + len(cap) + len(label) + 2 >= w:
            break
        put(win, y, x, cap, pal(K["black"], K["silver"]) | curses.A_BOLD)
        put(win, y, x + len(cap) + 1, label, pal(K["text"], K["head"]))
        x += len(cap) + len(label) + 3
    return x


def bar(win, pal, y, x, width, frac, t, grad=GREEN, empty_col=None, shimmer=True):
    filled = int(round(width * clamp(frac)))
    band = (t * 30) % (width + 16) - 8
    for i in range(width):
        if i < filled:
            col = grad[min(len(grad) - 1, i * len(grad) // max(1, width))]
            if shimmer and abs(i - band) < 2:
                col = K["white"]
            put(win, y, x + i, G["full"], pal(col), 1)
        else:
            put(win, y, x + i, G["empty"], pal(empty_col or K["dim2"]), 1)
    return filled


# ====================================================================== effects

class Particles(object):
    def __init__(self, cap=260):
        self.items = []
        self.cap = cap

    def spawn(self, x, y, ch, col, vx=0.0, vy=-6.0, life=0.9, grav=0.0, bold=False):
        if len(self.items) < self.cap:
            self.items.append([float(x), float(y), vx, vy, ch, col, life, life, grav, bold])

    def burst(self, x, y, n, cols, chars=SPARKS, speed=8.0, life=0.8, grav=7.0):
        for _ in range(n):
            a = random.uniform(0, 2 * math.pi)
            s = random.uniform(0.3, 1.0) * speed
            self.spawn(x, y, random.choice(chars), random.choice(cols), math.cos(a) * s * 2,
                       math.sin(a) * s - 2, life * random.uniform(0.6, 1.2), grav)

    def update(self, dt):
        keep = []
        for p in self.items:
            p[6] -= dt
            if p[6] <= 0:
                continue
            p[3] += p[8] * dt
            p[0] += p[2] * dt
            p[1] += p[3] * dt
            keep.append(p)
        self.items = keep

    def draw(self, win, pal):
        h, w = win.getmaxyx()
        for x, y, vx, vy, ch, col, life, l0, g, bold in self.items:
            xi, yi = int(round(x)), int(round(y))
            if 0 <= yi < h and 0 <= xi < w - 1:
                attr = pal(col) | (curses.A_BOLD if bold or life > l0 * 0.5 else 0)
                if life < l0 * 0.3:
                    attr |= curses.A_DIM
                put(win, yi, xi, ch, attr, 1)


class Stars(object):
    def __init__(self, n=80):
        self.n, self.size, self.items = n, None, []

    def draw(self, win, pal, t):
        h, w = win.getmaxyx()
        if self.size != (h, w):
            self.size = (h, w)
            rnd = random.Random(7)
            self.items = [(rnd.randrange(max(1, w - 1)), rnd.randrange(max(1, h - 1)), rnd.uniform(0, 6.3),
                           rnd.uniform(0.5, 2.0)) for _ in range(min(self.n, h * w // 35))]
        for x, y, ph, sp in self.items:
            v = (math.sin(t * sp + ph) + 1) / 2
            if v < 0.4:
                continue
            ch = u("✦", "*") if v > 0.95 else u("✧", "+") if v > 0.8 else u("·", ".")
            put(win, y, x, ch, pal([236, 238, 241, 245, 250][min(4, int((v - 0.4) * 9))]), 1)


class Toasts(object):
    """Achievement pop-ups sliding in from the right."""

    def __init__(self):
        self.items = []

    def push(self, head, name, desc, col, xp=None, icon=None, dur=4.0):
        self.items.append(dict(head=head, name=name, desc=desc, col=col, xp=xp, icon=icon or G["star"],
                               dur=dur, t0=None))

    def draw(self, win, pal, now, parts):
        h, w = win.getmaxyx()
        bw = min(48, w - 4)
        y = 2
        for it in self.items[:2]:
            if it["t0"] is None:
                it["t0"] = now
                parts.burst(w - bw // 2 - 2, y + 2, 26, [it["col"], K["white"], K["gold"]], speed=9, life=1.0)
            age = now - it["t0"]
            if age < 0.4:
                x = int(w - (bw + 2) * ease_back(age / 0.4))
            elif age > it["dur"] - 0.35:
                x = int(w - bw - 2 + (bw + 2) * ease_out((age - it["dur"] + 0.35) / 0.35))
            else:
                x = w - bw - 2
            flick = age < 0.8 and int(age * 14) % 2
            battr = pal(K["white"] if flick else it["col"]) | curses.A_BOLD
            inner = pal(K["text"], K["panel"])
            box(win, y, x, 5, bw, battr, BOX, inner)
            put(win, y + 1, x + 2, "%s %s" % (G["crown"], it["head"]), pal(it["col"], K["panel"]) | curses.A_BOLD, bw - 4)
            if it["xp"]:
                xp = "+%d XP" % it["xp"]
                put(win, y + 1, x + bw - len(xp) - 2, xp, pal(K["gold"], K["panel"]) | curses.A_BOLD)
            put(win, y + 2, x + 2, "%s %s" % (it["icon"], it["name"]), pal(K["white"], K["panel"]) | curses.A_BOLD, bw - 4)
            put(win, y + 3, x + 4, it["desc"], pal(K["dim"] + 5, K["panel"]), bw - 6)
            y += 6
        self.items = [it for it in self.items if it["t0"] is None or now - it["t0"] <= it["dur"]]


def draw_banner(win, pal, y, t, reveal=1.0, flash=False, dx=0):
    h, w = win.getmaxyx()
    bw = len(BANNER[0])
    if w < bw + 2:
        txt = "H A M M E R 4 2"
        x0 = (w - len(txt)) // 2
        for j, ch in enumerate(txt[:int(len(txt) * reveal)]):
            put(win, y, x0 + j, ch, pal(GRAD[(j + int(t * 6)) % len(GRAD)]) | curses.A_BOLD, 1)
        return 1
    x0 = (w - bw) // 2 + dx
    shown = int(bw * reveal)
    band = (t * 45) % (bw + 60) - 30
    for i, line in enumerate(BANNER):
        for j, ch in enumerate(line[:shown]):
            if ch == " ":
                continue
            if flash or abs(j - band + i * 2) < 2.5:
                attr = pal(K["white"]) | curses.A_BOLD
            else:
                attr = pal(GRAD[(j // 4 + int(t * 5)) % len(GRAD)]) | curses.A_BOLD
            put(win, y + i, x0 + j, ch, attr, 1)
        if reveal < 1:
            put(win, y + i, x0 + shown, random.choice(u("▓▒░", "#=-")), pal(K["white"]) | curses.A_BOLD, 1)
    return len(BANNER)


def draw_player(win, pal, y, x, width, prof, t, xp=None):
    xp = prof["xp"] if xp is None else xp
    lvl, title, lo, hi = profile.level_of(int(xp))
    unlocked = len(prof["unlocked"])
    put(win, y, x, " %s NIV. %d " % (G["crown"], lvl), pal(K["black"], K["gold"]) | curses.A_BOLD)
    put(win, y, x + 11 + len(str(lvl)), title, pal(K["gold"]) | curses.A_BOLD)
    bw = max(10, min(30, width - 50))
    bx = x + width - bw - 18
    put(win, y, bx - 3, "XP", pal(K["dim"]))
    bar(win, pal, y, bx, bw, (xp - lo) / float(hi - lo), t, GRAD[:9])
    put(win, y, bx + bw + 1, "%s/%s" % (num(xp), num(hi)), pal(K["text"]))
    line = "%s Succès %d/%d    Runs %s    Tests réussis %s    Meilleur combo %s" % (
        G["star"], unlocked, len(profile.ACHIEVEMENTS), num(prof["runs"]), num(prof["tests_passed"]),
        num(prof.get("best_combo", 0)))
    put(win, y + 1, x + 1, line, pal(K["dim"] + 4), width - 2)


# ====================================================================== intro

def intro(scr, pal):
    stars, parts = Stars(), Particles()
    t0 = last = time.time()
    hit = False
    scr.timeout(FRAME)
    sub = "le testeur 42 qui tape fort"
    while True:
        now = time.time()
        t, dt = now - t0, now - last
        last = now
        if t > 2.3:
            return
        scr.erase()
        h, w = scr.getmaxyx()
        stars.draw(scr, pal, t)
        by = max(1, h // 2 - 5)
        reveal = clamp(t / 0.9)
        flash = 0.9 <= t < 1.05
        shake = random.choice((-1, 0, 1)) if 0.9 <= t < 1.25 else 0
        if t >= 0.9 and not hit:
            hit = True
            bw = len(BANNER[0])
            for _ in range(5):
                parts.burst(random.randint(max(0, (w - bw) // 2), min(w - 1, (w + bw) // 2)), by + 3, 12,
                            [K["white"], K["gold"], K["accent"], K["info"]], speed=11, life=1.1)
            try:
                curses.flash()
            except curses.error:
                pass
        n = draw_banner(scr, pal, by, t, reveal, flash, shake)
        if t > 1.15:
            k = int((t - 1.15) * 30)
            center(scr, by + n + 1, sub[:k] + ("_" if k < len(sub) and int(t * 8) % 2 else " "),
                   pal(K["accent"]) | curses.A_BOLD)
        if t > 1.7:
            center(scr, by + n + 3, app.platform_label() + "  ·  appuie sur une touche", pal(K["dim"]))
        parts.update(dt)
        parts.draw(scr, pal)
        scr.refresh()
        if scr.getch() != -1:
            return


# ====================================================================== menu

class Menu(object):
    def __init__(self, scr, pal, start_path, quick=False, updater=None):
        self.scr, self.pal = scr, pal
        self.updater = updater
        self.path = start_path
        det = app.detect(start_path)
        self.sel = app.SUITES.index(det) if det else 0
        self.quick = quick
        self.msg = ""
        self.stars, self.parts = Stars(), Particles()
        self.prof = profile.load()

    def loop(self):
        self.scr.timeout(FRAME)
        t0 = last = time.time()
        while True:
            now = time.time()
            t, dt = now - t0, now - last
            last = now
            self.parts.update(dt)
            self.draw(t)
            k = self.scr.getch()
            if k == -1:
                continue
            self.msg = ""
            if k in (ord("q"), 27):
                return None
            if k in (curses.KEY_UP, ord("k")):
                self.sel = (self.sel - 1) % len(app.SUITES)
            elif k in (curses.KEY_DOWN, ord("j"), 9):
                self.sel = (self.sel + 1) % len(app.SUITES)
            elif k in (ord("m"), curses.KEY_LEFT, curses.KEY_RIGHT):
                self.quick = not self.quick
            elif k in (ord("a"), ord("A")):
                Trophies(self.scr, self.pal).loop()
                self.scr.timeout(FRAME)
            elif k in (ord("p"), ord("e")):
                p = self.edit_path()
                if p:
                    self.path = p
                    det = app.detect(p)
                    if det:
                        self.sel = app.SUITES.index(det)
            elif k == ord("?"):
                show_help(self.scr, self.pal)
                self.scr.timeout(FRAME)
            elif k in (10, 13, curses.KEY_ENTER, ord(" ")):
                suite = app.SUITES[self.sel]
                if not os.path.isdir(self.path):
                    self.msg = "dossier introuvable : " + self.path
                    continue
                if not suite.detect(self.path):
                    if not self.confirm("%s ne ressemble pas à un projet %s. Lancer quand même ? [o/N]"
                                        % (shorten(self.path, 36), suite.TITLE)):
                        continue
                self.launch_fx()
                return suite, self.path, self.quick

    def launch_fx(self):
        t0 = last = time.time()
        while time.time() - t0 < 0.45:
            now = time.time()
            self.parts.update(now - last)
            last = now
            self.draw(now - t0 + 100, flash=now - t0 < 0.12)
            self.scr.getch()

    def draw(self, t, flash=False):
        s, pal = self.scr, self.pal
        s.erase()
        h, w = s.getmaxyx()
        if h < 18 or w < 64:
            put(s, 0, 0, "terminal trop petit (min 64x18)", pal(K["fail"]))
            s.refresh()
            return
        self.stars.draw(s, pal, t)
        y = 1
        if h >= 31 and w >= 74:
            y += draw_banner(s, pal, y, t, flash=flash)
            center(s, y, "le testeur 42 qui tape fort  ·  %s" % app.platform_label(), pal(K["dim"]))
            y += 2
        else:
            center(s, y, "H A M M E R 4 2", pal(GRAD[int(t * 6) % len(GRAD)]) | curses.A_BOLD)
            y += 2
        cw = min(w - 4, 100)
        cx = (w - cw) // 2
        box(s, y, cx, 4, cw, pal(K["gold"] if not flash else K["white"]), RBOX, 0)
        draw_player(s, pal, y + 1, cx + 2, cw - 4, self.prof, t)
        y += 5

        det = app.detect(self.path)
        put(s, y, cx + 1, "PROJET ", pal(K["dim"]) | curses.A_BOLD)
        put(s, y, cx + 8, shorten(self.path, cw - 40), pal(K["accent"]))
        badge = (" %s %s détecté " % (G["ok"], det.TITLE)) if det else " aucun projet détecté ici (P pour changer) "
        put(s, y, cx + cw - len(badge) - 1, badge,
            pal(K["black"], K["ok"] if det else K["warn"]) | curses.A_BOLD)
        y += 2
        put(s, y, cx + 1, "CHOISIS TA CIBLE", pal(K["text"]) | curses.A_BOLD)
        y += 1
        tall = h - y >= 4 * 3 + 5
        for i, suite in enumerate(app.SUITES):
            self.draw_card(i, suite, y, cx, cw, t, tall)
            y += 3 if tall else 1
        y += 1
        put(s, y, cx + 1, "MODE ", pal(K["dim"]) | curses.A_BOLD)
        for j, (label, on) in enumerate(((" RAPIDE ", self.quick), (" COMPLET ", not self.quick))):
            xx = cx + 7 + j * 11
            put(s, y, xx, label, (pal(K["black"], K["warn"] if j == 0 else K["ok"]) | curses.A_BOLD) if on
                else pal(K["dim"]))
        put(s, y, cx + 30, "moins de tirages aléatoires, plus court" if self.quick else "tous les tests, le vrai défi",
            pal(K["dim"]))
        if self.msg:
            put(s, y + 2, cx + 1, self.msg, pal(K["fail"]) | curses.A_BOLD)
        up = self.updater
        if up is not None and up.state == "available":
            txt = " %s Nouvelle version %s disponible : elle s'installe toute seule quand tu quittes " % (
                G["star"], up.new_version or "")
            put(s, h - 2, max(0, (w - len(txt)) // 2), txt, pal(K["black"], GRAD[int(t * 4) % 9]) | curses.A_BOLD)
        self.parts.draw(s, pal)
        keybar(s, pal, h - 1, [(u("⏎", "Entrée"), "Lancer"), (u("↑↓", "Haut/Bas"), "Cible"), ("M", "Mode"),
                               ("P", "Dossier"), ("A", "Succès"), ("?", "Aide"), ("Q", "Quitter")])
        s.refresh()

    def draw_card(self, i, suite, y, cx, cw, t, tall):
        s, pal = self.scr, self.pal
        sel = i == self.sel
        icon, desc = SUITE_INFO.get(suite.NAME, ("?", ""))
        st = self.prof["suites"].get(suite.NAME)
        stars = 0
        if st:
            stars = 1 + (st.get("last_fail") == 0 or st.get("best_grade", "Z") <= "A") + (st.get("best_grade") == "S")
        rank = G["star"] * stars + G["star0"] * (3 - stars)
        if not st:
            last, lcol = "jamais lancé", K["dim"]
        elif st.get("last_fail"):
            last, lcol = "%s %d échec%s" % (G["fail"], st["last_fail"], "s" if st["last_fail"] > 1 else ""), K["fail"]
        else:
            last, lcol = "%s 0 échec · note %s" % (G["ok"], st.get("best_grade", "?")), K["ok"]
        bg = K["sel"] if sel else None
        base = pal(K["text"], bg) if sel else pal(K["text"])
        rows = 2 if tall else 1
        if sel:
            for r in range(rows):
                fill(s, y + r, cx, cw, base)
            glow = GRAD[int(t * 8) % len(GRAD)]
            for r in range(rows):
                put(s, y + r, cx, G["bar"], pal(glow, bg) | curses.A_BOLD, 1)
            bounce = int((math.sin(t * 7) + 1) * 0.9)
            put(s, y, cx + 1 + bounce, G["arrow"], pal(K["white"], bg) | curses.A_BOLD, 1)
        put(s, y, cx + 4, "%s %s" % (icon, suite.TITLE.upper()), (pal(K["white"], bg) if sel else pal(K["text"])) | curses.A_BOLD)
        put(s, y, cx + 24, rank, pal(K["gold"], bg) | curses.A_BOLD)
        put(s, y, cx + cw - len(last) - 2, last, pal(lcol, bg) | (curses.A_BOLD if sel else 0))
        if tall:
            put(s, y + 1, cx + 6, desc, pal(K["silver"] if sel else K["dim"], bg), cw - 8)

    def confirm(self, question):
        h, w = self.scr.getmaxyx()
        self.scr.timeout(-1)
        fill(self.scr, h - 3, 0, w, self.pal(K["black"], K["warn"]))
        put(self.scr, h - 3, 2, question, self.pal(K["black"], K["warn"]) | curses.A_BOLD)
        self.scr.refresh()
        ok = self.scr.getch() in (ord("o"), ord("O"), ord("y"), ord("Y"))
        self.scr.timeout(FRAME)
        return ok

    def edit_path(self):
        """One-line editor with Tab completion of folders."""
        buf = list(self.path)
        pos = len(buf)
        curses.curs_set(1)
        self.scr.timeout(-1)
        try:
            while True:
                h, w = self.scr.getmaxyx()
                text = "".join(buf)
                attr = self.pal(K["white"], K["sel"])
                fill(self.scr, h - 3, 0, w, attr)
                label = " dossier : "
                view = text[max(0, pos - (w - len(label) - 3)):]
                put(self.scr, h - 3, 0, label + view, attr)
                put(self.scr, h - 2, 1, "Tab complète · Entrée valide · Échap annule", self.pal(K["dim"]))
                self.scr.move(h - 3, min(w - 1, len(label) + min(pos, w - len(label) - 3)))
                self.scr.refresh()
                k = self.scr.get_wch() if hasattr(self.scr, "get_wch") else self.scr.getch()
                if k in ("\n", "\r", 10, 13, curses.KEY_ENTER):
                    return os.path.abspath(os.path.expanduser("".join(buf).strip()))
                if k in ("\x1b", 27):
                    return None
                if k in (curses.KEY_BACKSPACE, "\x7f", "\b", 127, 8):
                    if pos:
                        del buf[pos - 1]
                        pos -= 1
                elif k == curses.KEY_LEFT:
                    pos = max(0, pos - 1)
                elif k == curses.KEY_RIGHT:
                    pos = min(len(buf), pos + 1)
                elif k in ("\t", 9):
                    done = complete_dir("".join(buf))
                    buf, pos = list(done), len(done)
                elif k == "\x15":
                    buf, pos = [], 0
                elif isinstance(k, str) and k.isprintable():
                    buf.insert(pos, k)
                    pos += 1
        finally:
            curses.curs_set(0)
            self.scr.timeout(FRAME)


def complete_dir(text):
    exp = os.path.expanduser(text)
    matches = sorted(p for p in glob.glob(exp + "*") if os.path.isdir(p))
    if not matches:
        return text
    common = os.path.commonprefix(matches)
    if len(matches) == 1:
        common = matches[0].rstrip("/") + "/"
    if text.startswith("~"):
        home = os.path.expanduser("~")
        if common.startswith(home):
            common = "~" + common[len(home):]
    return common if len(common) >= len(text) else text


# ====================================================================== runner (game HUD)

class Runner(object):
    def __init__(self, scr, pal, suite, path, quick):
        self.scr, self.pal = scr, pal
        self.suite, self.path, self.quick = suite, path, quick
        self.st = app.start(suite, path, quick)
        self.prof = profile.load()
        self.focus, self.sec_i, self.res_i = 0, 0, 0
        self.follow, self.only_bad = True, False
        self.parts, self.toasts = Particles(), Toasts()
        self.combo = self.best_combo = 0
        self.seen = 0
        self.milestone = 0
        self.live_unlocked = set()
        self.fail_flash = self.break_t = -9
        self.broken_at = 0
        self.banner = None              # (text, start, color ramp)
        self.cleared = {}               # section -> time it was cleared
        self.sec_rows = {}
        self.viewed = False
        self.done_t = None
        self.bar_geom = (3, 0, 10)
        self.t0 = time.time()

    def snapshot(self):
        with self.st.lock:
            secs = [(s.name, list(s.results), s.started) for s in self.st.sections]
            return secs, self.st.current, self.st.done, self.st.order[self.seen:]

    # ------------------------------------------------------------------ game logic
    def feed(self, new, now):
        y, bx, bw = self.bar_geom
        frac = self.st.progress()
        spawned = 0
        for r in new:
            if r.status in (OK, INFO):
                self.combo += 1
                self.best_combo = max(self.best_combo, self.combo)
                if spawned < 4:
                    self.parts.spawn(bx + int(bw * frac) + random.uniform(-2, 1), y - 0.5, random.choice(SPARKS),
                                     random.choice(GREEN[3:]), random.uniform(-3, 3), random.uniform(-9, -4), 0.7)
                    spawned += 1
                nxt = [m for m in MILESTONES if m > self.milestone and self.combo >= m]
                if nxt:
                    self.milestone = nxt[-1]
                    self.banner = ("COMBO x%s !" % num(self.milestone), now, FIRE)
                    h, w = self.scr.getmaxyx()
                    self.parts.burst(w // 2 + 10, h // 2, 40, FIRE, speed=12, life=1.1)
                for aid, thr in profile.COMBO_LIVE:
                    if self.combo >= thr and aid not in self.prof["unlocked"] and aid not in self.live_unlocked:
                        self.live_unlocked.add(aid)
                        a = profile.BY_ID[aid]
                        self.toasts.push("SUCCÈS DÉBLOQUÉ", a.name, a.desc, TIER_COL[a.tier], a.xp, TIER_ICON[a.tier])
            elif r.status != SKIP:
                if self.combo >= 20:
                    self.break_t, self.broken_at = now, self.combo
                self.combo = 0
                self.milestone = 0
                if r.status in FAILS:
                    self.fail_flash = now
                    self.parts.spawn(bx + int(bw * frac), y - 0.5, G["fail"], K["fail"],
                                     random.uniform(-4, 4), random.uniform(-7, -3), 0.9, 10, True)
        self.seen += len(new)

    def check_clears(self, secs, current, done, now):
        for name, res, started in secs:
            if name in self.cleared or not res or (name == current and not done):
                continue
            if all(r.status in (OK, INFO) for r in res) and len(res) >= 1:
                self.cleared[name] = now
                yy = self.sec_rows.get(name)
                if yy is not None:
                    self.parts.burst(12, yy, 14, GREEN[3:] + [K["white"]], speed=6, life=0.7, grav=3)

    # ------------------------------------------------------------------ loop
    def loop(self, browse=False):
        self.scr.timeout(FRAME)
        last = time.time()
        if browse:
            self.follow = False
        while True:
            now = time.time()
            dt, last = now - last, now
            secs, current, done, new = self.snapshot()
            if new:
                self.feed(new, now)
            self.check_clears(secs, current, done, now)
            if done and self.done_t is None:
                self.done_t = now
                for i, (n, res, _) in enumerate(secs):
                    if any(r.status in FAILS for r in res):
                        self.sec_i, self.res_i = i, 0
                        break
                self.follow = False
            if self.follow and not done:
                names = [x[0] for x in secs]
                if current in names:
                    self.sec_i = names.index(current)
                    self.res_i = 10 ** 9
            self.sec_i = max(0, min(self.sec_i, len(secs) - 1))
            self.parts.update(dt)
            self.draw(secs, current, done, now)
            if done and not browse and now - self.done_t > 0.9 and not self.toasts.items:
                return "results"
            k = self.scr.getch()
            if k == -1:
                continue
            if k in (ord("q"), 27):
                if not done:
                    self.st.ctx.cancel.set()
                    self.st.thread.join(5)
                return "quit"
            if done and k == ord("r"):
                return "rerun"
            if done and k == ord("b"):
                return "back"
            if done and k in (ord("s"), ord("S")):
                return "results"
            if k in (ord("a"), ord("A")):
                Trophies(self.scr, self.pal).loop()
                self.scr.timeout(FRAME)
            elif k in (9, curses.KEY_LEFT, curses.KEY_RIGHT, ord("h"), ord("l")):
                self.focus = 0 if k in (curses.KEY_LEFT, ord("h")) else 1 if k in (curses.KEY_RIGHT, ord("l")) else self.focus ^ 1
            elif k in (curses.KEY_UP, ord("k"), curses.KEY_DOWN, ord("j"), curses.KEY_PPAGE,
                       curses.KEY_NPAGE, curses.KEY_HOME, curses.KEY_END, ord("g"), ord("G")):
                step = {curses.KEY_UP: -1, ord("k"): -1, curses.KEY_DOWN: 1, ord("j"): 1,
                        curses.KEY_PPAGE: -10, curses.KEY_NPAGE: 10, curses.KEY_HOME: -10 ** 6,
                        ord("g"): -10 ** 6, curses.KEY_END: 10 ** 6, ord("G"): 10 ** 6}[k]
                if self.focus == 0:
                    self.follow = False
                    self.sec_i = max(0, min(len(secs) - 1, self.sec_i + step))
                    self.res_i = 0
                else:
                    self.res_i = max(0, self.res_i + step) if self.res_i < 10 ** 8 else max(0, step)
            elif k == ord("n"):
                self.jump_fail(secs, 1)
            elif k == ord("N"):
                self.jump_fail(secs, -1)
            elif k == ord("f"):
                self.only_bad = not self.only_bad
                self.res_i = 0
            elif k == ord("L"):
                self.follow = True
            elif k in (10, 13, curses.KEY_ENTER, ord(" ")):
                res = self.visible(secs)
                if res:
                    r = res[min(self.res_i, len(res) - 1)]
                    if r.status not in (OK, INFO):
                        self.viewed = True
                    viewer(self.scr, self.pal, r)
                    self.scr.timeout(FRAME)
            elif k == ord("?"):
                show_help(self.scr, self.pal)
                self.scr.timeout(FRAME)

    def visible(self, secs):
        if not secs:
            return []
        res = secs[self.sec_i][1]
        if self.only_bad:
            res = [r for r in res if r.status not in (OK, INFO)]
        return res

    def jump_fail(self, secs, direction):
        flat = []
        for si, (_, res, _) in enumerate(secs):
            vis = [r for r in res if r.status not in (OK, INFO)] if self.only_bad else res
            flat += [(si, ri, r) for ri, r in enumerate(vis)]
        bad = [(si, ri) for si, ri, r in flat if r.status in FAILS or r.status == WARN]
        if not bad:
            return
        cur = (self.sec_i, min(self.res_i, 10 ** 6))
        nxt = next((b for b in bad if b > cur), bad[0]) if direction > 0 else \
            next((b for b in reversed(bad) if b < cur), bad[-1])
        self.follow = False
        self.sec_i, self.res_i = nxt
        self.focus = 1

    # ------------------------------------------------------------------ drawing
    def draw(self, secs, current, done, now):
        s, pal = self.scr, self.pal
        s.erase()
        h, w = s.getmaxyx()
        if h < 16 or w < 64:
            put(s, 0, 0, "terminal trop petit (min 64x16)", pal(K["fail"]))
            s.refresh()
            return
        t = self.st.totals()
        tt = now - self.t0

        # header (turns red for a moment on each failure)
        hot = now - self.fail_flash < 0.22
        hbg = K["fail2"] if hot else K["head"]
        fill(s, 0, 0, w, pal(K["text"], hbg))
        put(s, 0, 1, "%s HAMMER42" % G["crown"], pal(GRAD[int(tt * 6) % len(GRAD)], hbg) | curses.A_BOLD)
        lvl, title, _, _ = profile.level_of(self.prof["xp"])
        right = "Niv.%d %s  ·  %s  ·  %s " % (lvl, title, "RAPIDE" if self.quick else "COMPLET", app.platform_label())
        mid = "%s %s  %s " % (G["arrow"], self.suite.TITLE, G["arrow"])
        room = w - 13 - len(mid) - len(right) - 3
        put(s, 0, 13, mid + (shorten(self.path, room) if room > 8 else ""), pal(K["text"], hbg))
        put(s, 0, w - len(right) - 1, right, pal(K["gold"], hbg))

        top, bot = 1, h - 6
        lw = min(36, max(26, w // 3))
        self.draw_sections(secs, current, done, top, bot, lw, now)
        for y in range(top, bot + 1):
            put(s, y, lw, G["sep"], pal(K["dim2"]))
        self.draw_results(secs, top, bot, lw + 1, w - lw - 1)

        # detail
        dy = h - 5
        put(s, dy, 0, G["hsep"] * w, pal(K["dim2"]))
        res = self.visible(secs)
        if res:
            r = res[min(self.res_i, len(res) - 1)]
            attr, icon = status_style(pal, r.status)
            put(s, dy + 1, 1, "%s %s" % (icon, r.status), attr)
            put(s, dy + 1, 11, r.name, pal(K["white"]) | curses.A_BOLD, w - 12)
            det = r.detail or ("réussi" if r.status == OK else "")
            lines = []
            for para in det.splitlines() or [""]:
                lines += textwrap.wrap(para, w - 4) or [""]
            for i, line in enumerate(lines[:2]):
                put(s, dy + 2 + i, 3, line, pal(K["dim"]) if r.status in (OK, INFO) else pal(K["text"]))
            if len(lines) > 2:
                put(s, dy + 3, w - 20, u(" ⏎ détail complet ", " Entree: detail "), pal(K["accent"]))

        # HUD
        py = h - 2
        frac = self.st.progress()
        bw = max(12, w // 4)
        self.bar_geom = (py, 3, bw)
        if not done:
            put(s, py, 1, SPIN[int(tt * 12) % len(SPIN)], pal(K["info"]) | curses.A_BOLD)
        else:
            put(s, py, 1, G["ok"] if not t["fail"] else G["fail"], pal(K["ok"] if not t["fail"] else K["fail"]) | curses.A_BOLD)
        bar(s, pal, py, 3, bw, frac, tt, GREEN if not t["fail"] else [94, 130, 166, 202, 208, 214])
        x = 4 + bw
        put(s, py, x, "%3d%%" % int(frac * 100), pal(K["white"]) | curses.A_BOLD)
        x += 6
        for key, col, icon in (("ok", K["ok"], G["ok"]), ("fail", K["fail"], G["fail"]),
                               ("warn", K["warn"], G["warn"])):
            txt = "%s %s" % (icon, num(t[key]))
            put(s, py, x, txt, pal(col) | (curses.A_BOLD if key == "fail" and t[key] else 0))
            x += len(txt) + 2
        x += 1
        if now - self.break_t < 1.3:
            txt = " COMBO BRISÉ (x%s) " % num(self.broken_at)
            put(s, py, x, txt, pal(K["white"], K["fail"]) | curses.A_BOLD)
        elif self.combo >= 5:
            heat = FIRE[min(len(FIRE) - 1, int(math.log10(self.combo + 1) * 2))]
            pulse = curses.A_BOLD if int(tt * 6) % 2 or self.combo < 100 else curses.A_BOLD | curses.A_REVERSE
            txt = "COMBO x%s" % num(self.combo)
            put(s, py, x, txt, pal(heat) | pulse)
            if self.combo >= 100:
                put(s, py, x + len(txt) + 1, u("♨", "~") * min(3, int(math.log10(self.combo))), pal(FIRE[int(tt * 10) % 5]))
        el = "%.1fs" % self.st.elapsed()
        put(s, py, w - len(el) - 2, el, pal(K["dim"]))

        # combo milestone banner
        if self.banner and now - self.banner[1] < 1.3:
            txt, t1, ramp = self.banner
            age = now - t1
            grow = ease_back(age / 0.3)
            bwid = max(4, int((len(txt) + 8) * grow))
            bx = lw + 1 + (w - lw - 1 - bwid) // 2
            by = (top + bot) // 2 - 1
            box(s, by, bx, 3, bwid, pal(ramp[int(age * 20) % len(ramp)]) | curses.A_BOLD, BOX, pal(K["white"], K["panel"]))
            if grow > 0.9:
                for j, ch in enumerate(txt):
                    put(s, by + 1, bx + (bwid - len(txt)) // 2 + j, ch,
                        pal(ramp[(j + int(age * 25)) % len(ramp)], K["panel"]) | curses.A_BOLD, 1)

        self.parts.draw(s, pal)
        self.toasts.draw(s, pal, now, self.parts)
        if done:
            keys = [(u("⏎", "Entree"), "Détail"), ("n/N", "Échec suivant"), ("f", "Problèmes"), ("S", "Score"),
                    ("R", "Rejouer"), ("B", "Menu"), ("A", "Succès"), ("Q", "Quitter")]
        else:
            keys = [(u("↑↓", "Haut/Bas"), "Naviguer"), (u("⇥", "Tab"), "Panneau"), (u("⏎", "Entree"), "Détail"),
                    ("f", "Problèmes"), ("L", "Suivre"), ("Q", "Stop")]
        keybar(s, pal, h - 1, keys)
        s.refresh()

    def draw_sections(self, secs, current, done, top, bot, width, now):
        s, pal = self.scr, self.pal
        put(s, top, 1, " SECTIONS ", (pal(K["info"]) if self.focus == 0 else pal(K["dim"])) | curses.A_BOLD)
        rows = bot - top
        first = max(0, min(self.sec_i - rows // 2, len(secs) - rows))
        self.sec_rows = {}
        for i in range(first, min(len(secs), first + rows)):
            name, res, started = secs[i]
            y = top + 1 + i - first
            self.sec_rows[name] = y
            sel = i == self.sec_i
            worst = None
            for r in res:
                if worst is None or app.RANK[r.status] > app.RANK[worst]:
                    worst = r.status
            running = name == current and not done
            if running:
                icon, attr = SPIN[int(now * 12) % len(SPIN)], pal(K["info"]) | curses.A_BOLD
            elif worst is None:
                icon, attr = G["todo"], pal(K["dim2"])
            else:
                attr, icon = status_style(pal, worst)
            good = sum(1 for r in res if r.status in (OK, INFO))
            cnt = ("%d/%d" % (good, len(res))) if res else ""
            bg = K["sel"] if sel and self.focus == 0 else (K["panel"] if sel else None)
            la = pal(K["white"], bg) if bg else 0
            if bg:
                fill(s, y, 0, width, la)
            cl = self.cleared.get(name)
            if cl is not None and now - cl < 1.0:
                attr = pal(K["white"] if int((now - cl) * 10) % 2 else K["ok"], bg) | curses.A_BOLD
                icon = G["star"]
            if bg and not (cl is not None and now - cl < 1.0):
                attr = pal(K["info"] if running else status_col(worst) if worst else K["dim"], bg) | curses.A_BOLD
            put(s, y, 1, icon, attr)
            put(s, y, 3, name, (la or pal(K["text"] if res or running else K["dim"])) | (curses.A_BOLD if running else 0),
                width - 4 - len(cnt))
            put(s, y, width - len(cnt) - 1, cnt, pal(K["dim"], bg))

    def draw_results(self, secs, top, bot, x0, width):
        s, pal = self.scr, self.pal
        if not secs:
            put(s, top + 1, x0 + 2, u("échauffement…", "echauffement..."), pal(K["dim"]))
            return
        name = secs[self.sec_i][0]
        res = self.visible(secs)
        hdr = " %s%s " % (name, "  (problèmes seulement)" if self.only_bad else "")
        put(s, top, x0 + 1, hdr, (pal(K["info"]) if self.focus == 1 else pal(K["dim"])) | curses.A_BOLD, width - 2)
        rows = bot - top
        if not res:
            put(s, top + 2, x0 + 2, "rien pour l'instant" if not self.only_bad else "aucun problème ici " + G["ok"],
                pal(K["dim"] if not self.only_bad else K["ok"]))
            return
        self.res_i = min(self.res_i, len(res) - 1)
        first = max(0, min(self.res_i - rows // 2, len(res) - rows))
        for i in range(first, min(len(res), first + rows)):
            r = res[i]
            y = top + 1 + i - first
            sel = i == self.res_i
            attr, icon = status_style(pal, r.status)
            bg = K["sel"] if sel and self.focus == 1 else (K["panel"] if sel else None)
            if bg:
                fill(s, y, x0, width, pal(K["white"], bg))
                attr = pal(status_col(r.status), bg) | curses.A_BOLD
            put(s, y, x0 + 1, icon, attr)
            put(s, y, x0 + 3, "%-7s" % r.status, attr)
            put(s, y, x0 + 11, r.name, pal(K["white"], bg) if bg else pal(K["text"]), width - 12)


# ====================================================================== results screen

class Results(object):
    def __init__(self, scr, pal, summary):
        self.scr, self.pal, self.sm = scr, pal, summary
        self.parts, self.stars = Particles(cap=200), Stars(40)
        self.back = Particles(cap=140)          # confetti / embers, drawn behind the text
        self.t0 = time.time()
        self.revealed = 0
        self.landed = False
        self.lvl_up_fx = False

    def loop(self):
        self.scr.timeout(FRAME)
        last = time.time()
        while True:
            now = time.time()
            dt, last = now - last, now
            self.parts.update(dt)
            self.back.update(dt)
            self.draw(now - self.t0)
            k = self.scr.getch()
            if k == -1:
                continue
            if now - self.t0 < 3.5 and k not in (ord("q"), 27):
                self.t0 -= 10                    # first key: skip the animation
                continue
            if k in (10, 13, curses.KEY_ENTER, ord(" ")):
                return "browse"
            if k in (ord("r"), ord("R")):
                return "rerun"
            if k in (ord("b"), ord("B")):
                return "back"
            if k in (ord("a"), ord("A")):
                Trophies(self.scr, self.pal).loop()
                self.scr.timeout(FRAME)
            if k in (ord("q"), 27):
                return "quit"

    def draw(self, t):
        s, pal, sm = self.scr, self.pal, self.sm
        s.erase()
        h, w = s.getmaxyx()
        if h < 20 or w < 64:
            put(s, 0, 0, "terminal trop petit (min 64x20)", pal(K["fail"]))
            s.refresh()
            return
        run = sm["run"]
        grade = sm["grade"]
        gcol = GRADE_COL[grade]
        title = dict(profile.GRADES)[grade]
        if not sm["counted"]:
            title = "RUN INTERROMPU"
        win = grade in ("S", "A")
        self.stars.draw(s, pal, t)

        # confetti for a win, embers for a loss
        rate = 0.9 if t < 4 else 0.35
        if win and random.random() < rate:
            self.back.spawn(random.randrange(w - 1), -1, random.choice(CONF), random.choice(CONFETTI),
                            random.uniform(-2, 2), random.uniform(3, 7), random.uniform(2, 4), 0.5)
        elif grade in ("D", "F") and random.random() < 0.3:
            self.back.spawn(random.randrange(w - 1), h, u("·", "."), random.choice([52, 88, 124, 160, 196]),
                            random.uniform(-1, 1), random.uniform(-5, -2), 2.5)
        self.back.draw(s, pal)

        # title
        y = 1
        spaced = " ".join(title)
        tw = len(spaced) + 8
        bx = (w - tw) // 2
        box(s, y, bx, 3, tw, pal(gcol) | curses.A_BOLD, BOX)
        shown = int(len(spaced) * clamp(t / 0.6))
        for j, ch in enumerate(spaced[:shown]):
            col = gcol if not win else GRAD[(j + int(t * 10)) % len(GRAD)] if grade == "S" else gcol
            if grade == "F" and random.random() < 0.04:
                ch = random.choice("#%&@")
            put(s, y + 1, bx + 4 + j, ch, pal(col) | curses.A_BOLD, 1)
        sub = "%s  ·  %s" % (self.sm["run"]["suite"], "rapide" if run["quick"] else "complet")
        center(s, y + 3, sub, pal(K["dim"]))

        # big grade letter (slot machine, then lands)
        gy, gx = 6, max(2, w // 2 - 34)
        if t < 0.9:
            letter = random.choice("SABCDF")
            col = K["dim"]
        else:
            letter, col = grade, gcol
            if not self.landed:
                self.landed = True
                self.parts.burst(gx + 9, gy + 2, 50, [gcol, K["white"], K["gold"]], speed=12, life=1.2)
                try:
                    curses.flash() if grade == "F" else None
                except curses.error:
                    pass
        box(s, gy - 1, gx, 8, 19, pal(col) | curses.A_BOLD, RBOX)
        put(s, gy - 1, gx + 2, " NOTE ", pal(col) | curses.A_BOLD)
        flash = 0.9 <= t < 1.05
        for i, line in enumerate(FONT[letter]):
            put(s, gy + 1 + i - 1, gx + 6, line, pal(K["white"] if flash else col) | curses.A_BOLD)

        # stats count-up
        sx = gx + 23
        k = ease_out((t - 0.5) / 1.0)
        stats = [("Tests réussis", run["ok"], K["ok"]), ("Échecs", run["fail"], K["fail"] if run["fail"] else K["dim"]),
                 ("Warnings", run["warn"], K["warn"] if run["warn"] else K["dim"]),
                 ("Meilleur combo", run["combo"], K["accent"])]
        for i, (label, val, col) in enumerate(stats):
            put(s, gy - 1 + i, sx, label, pal(K["dim"]))
            put(s, gy - 1 + i, sx + 18, num(val * k), pal(col) | curses.A_BOLD)
        put(s, gy + 3, sx, "Temps", pal(K["dim"]))
        put(s, gy + 3, sx + 18, "%.1fs" % (run["elapsed"] * k), pal(K["text"]) | curses.A_BOLD)
        if run.get("fixed"):
            put(s, gy + 4, sx, "Tests réparés", pal(K["dim"]))
            put(s, gy + 4, sx + 18, num(run["fixed"]), pal(K["ok"]) | curses.A_BOLD)

        # XP bar
        y = gy + 8
        a = ease_out((t - 1.4) / 1.4)
        xp = sm["xp_before"] + (sm["xp_after"] - sm["xp_before"]) * a
        lvl0 = profile.level_of(sm["xp_before"])[0]
        lvl, ltitle, lo, hi = profile.level_of(int(xp))
        cw = min(w - 4, 96)
        cx = (w - cw) // 2
        put(s, y, cx, " %s NIV. %d " % (G["crown"], lvl), pal(K["black"], K["gold"]) | curses.A_BOLD)
        put(s, y, cx + 11 + len(str(lvl)), ltitle, pal(K["gold"]) | curses.A_BOLD)
        gain = "+%s XP" % num((sm["xp_after"] - sm["xp_before"]) * a)
        put(s, y, cx + cw - len(gain), gain, pal(K["gold"]) | curses.A_BOLD)
        bar(s, pal, y + 1, cx, cw, (xp - lo) / float(hi - lo), t, GRAD[:9])
        if lvl > lvl0:
            if not self.lvl_up_fx:
                self.lvl_up_fx = True
                self.parts.burst(w // 2, y + 1, 60, [K["gold"], K["white"], K["accent"]], speed=14, life=1.3)
            txt = " %s NIVEAU SUPÉRIEUR ! %s " % (G["star"], G["star"])
            center(s, y + 2, txt, pal(K["black"], FIRE[int(t * 10) % len(FIRE)]) | curses.A_BOLD)
        gains = "  ·  ".join("%s +%d" % (g, x) for g, x in sm["gains"] if not g.startswith("Succès"))
        put(s, y + 3, cx, gains, pal(K["dim"]), cw)

        # achievements unlocked, one by one
        y += 5
        new = sm["new"]
        if new:
            put(s, y, cx, "SUCCÈS DÉBLOQUÉS", pal(K["gold"]) | curses.A_BOLD)
            want = int(max(0, (t - 2.6) / 0.4)) + 1 if t > 2.6 else 0
            while self.revealed < min(want, len(new)):
                self.parts.burst(cx + 3, y + 1 + self.revealed, 18, [TIER_COL[new[self.revealed].tier], K["white"]],
                                 speed=7, life=0.8, grav=3)
                self.revealed += 1
            room = max(1, h - y - 3)
            for i, a in enumerate(new[:min(self.revealed, room)]):
                col = TIER_COL[a.tier]
                put(s, y + 1 + i, cx + 1, TIER_ICON[a.tier], pal(col) | curses.A_BOLD)
                put(s, y + 1 + i, cx + 3, a.name, pal(K["white"]) | curses.A_BOLD)
                put(s, y + 1 + i, cx + 30, a.desc, pal(K["dim"]), cw - 42)
                xp_t = "+%d XP" % a.xp
                put(s, y + 1 + i, cx + cw - len(xp_t), xp_t, pal(col))
            if len(new) > room and self.revealed >= room:
                put(s, y + 1 + room, cx + 3, "+ %d autres (A pour tout voir)" % (len(new) - room), pal(K["dim"]))
        elif sm["counted"]:
            put(s, y, cx, "Aucun nouveau succès cette fois. Appuie sur A pour voir ceux qui restent.", pal(K["dim"]))

        self.parts.draw(s, pal)
        keybar(s, pal, h - 1, [(u("⏎", "Entree"), "Voir les tests"), ("R", "Rejouer"), ("B", "Menu"),
                               ("A", "Succès"), ("Q", "Quitter")])
        s.refresh()


# ====================================================================== achievements screen

class Trophies(object):
    def __init__(self, scr, pal):
        self.scr, self.pal = scr, pal
        self.prof = profile.load()
        self.sel = 0
        self.stars = Stars(40)

    def loop(self):
        self.scr.timeout(FRAME)
        t0 = time.time()
        n = len(profile.ACHIEVEMENTS)
        while True:
            self.draw(time.time() - t0)
            k = self.scr.getch()
            if k in (ord("q"), 27, ord("a"), ord("A"), 10, 13, curses.KEY_ENTER, ord("b")):
                return
            if k in (curses.KEY_UP, ord("k")):
                self.sel = (self.sel - 1) % n
            elif k in (curses.KEY_DOWN, ord("j")):
                self.sel = (self.sel + 1) % n
            elif k == curses.KEY_NPAGE:
                self.sel = min(n - 1, self.sel + 10)
            elif k == curses.KEY_PPAGE:
                self.sel = max(0, self.sel - 10)

    def draw(self, t):
        s, pal, prof = self.scr, self.pal, self.prof
        s.erase()
        h, w = s.getmaxyx()
        self.stars.draw(s, pal, t)
        achs = profile.ACHIEVEMENTS
        got = prof["unlocked"]
        cw = min(w - 2, 104)
        cx = (w - cw) // 2
        fill(s, 0, 0, w, pal(K["text"], K["head"]))
        put(s, 0, 1, "%s SALLE DES TROPHÉES" % G["crown"], pal(K["gold"], K["head"]) | curses.A_BOLD)
        pct = len(got) / float(len(achs))
        right = "%d/%d débloqués  %d%%" % (len(got), len(achs), pct * 100)
        put(s, 0, w - len(right) - 2, right, pal(K["text"], K["head"]))
        draw_player(s, pal, 2, cx + 1, cw - 2, prof, t)
        put(s, 4, cx + 1, "Progression", pal(K["dim"]))
        bar(s, pal, 4, cx + 14, cw - 16, pct, t, [173, 179, 185, 220, 226, 201])
        top, rows = 6, h - 8
        first = max(0, min(self.sel - rows // 2, len(achs) - rows))
        for i in range(first, min(len(achs), first + rows)):
            a = achs[i]
            y = top + i - first
            sel = i == self.sel
            unlocked = a.id in got
            bg = K["sel"] if sel else None
            if sel:
                fill(s, y, cx, cw, pal(K["white"], bg))
            col = TIER_COL[a.tier]
            if unlocked:
                shimmer = int(t * 3 + i) % 12 == 0
                put(s, y, cx + 1, TIER_ICON[a.tier], pal(K["white"] if shimmer else col, bg) | curses.A_BOLD)
                put(s, y, cx + 3, a.name, pal(K["white"], bg) | curses.A_BOLD, 26)
                put(s, y, cx + 30, profile.TIERS[a.tier][0], pal(col, bg), 10)
                put(s, y, cx + 41, a.desc, pal(K["silver"] if sel else K["dim"] + 6, bg), cw - 58)
                when = time.strftime("%d/%m/%Y", time.localtime(got[a.id]))
                put(s, y, cx + cw - len(when) - 1, when, pal(K["ok"], bg))
            elif a.secret:
                put(s, y, cx + 1, "?", pal(K["dim"], bg) | curses.A_BOLD)
                put(s, y, cx + 3, "? ? ?", pal(K["dim"], bg), 26)
                put(s, y, cx + 30, "Secret", pal(K["dim"], bg))
                put(s, y, cx + 41, "Continue à jouer pour le découvrir", pal(K["dim2"] + 2, bg), cw - 58)
            else:
                put(s, y, cx + 1, G["lock"], pal(K["dim2"] + 2, bg))
                put(s, y, cx + 3, a.name, pal(K["dim"] + 4, bg), 26)
                put(s, y, cx + 30, profile.TIERS[a.tier][0], pal(K["dim"], bg), 10)
                put(s, y, cx + 41, a.desc, pal(K["dim"], bg), cw - 41 - (24 if a.progress else 12))
                if a.progress:
                    cur, goal = a.progress(prof)
                    pw = 8
                    px = cx + cw - pw - 13
                    bar(s, pal, y, px, pw, cur / float(goal), t, [col], shimmer=False)
                    put(s, y, px + pw + 1, "%s/%s" % (num(min(cur, goal)), num(goal)), pal(K["dim"], bg))
                else:
                    put(s, y, cx + cw - 9, "verrouillé", pal(K["dim2"] + 2, bg))
        keybar(s, pal, h - 1, [(u("↑↓", "Haut/Bas"), "Parcourir"), ("Q", "Retour")])
        s.refresh()


# ====================================================================== viewer & help

def viewer(scr, pal, r, title=None):
    top = 0
    scr.timeout(-1)
    while True:
        h, w = scr.getmaxyx()
        lines = []
        for para in (r.name if title else "Test : " + r.name).splitlines():
            lines += textwrap.wrap(para, w - 4) or [""]
        lines.append("")
        for para in (r.detail or "(pas de détail)").splitlines():
            lines += textwrap.wrap(para, w - 4, replace_whitespace=False) or [""]
        scr.erase()
        attr, icon = status_style(pal, r.status)
        fill(scr, 0, 0, w, pal(K["text"], K["head"]))
        head = title or " %s %s  %s " % (icon, r.status, r.section)
        put(scr, 0, 1, head, pal(K["gold"] if title else K["white"], K["head"]) | curses.A_BOLD)
        for i, line in enumerate(lines[top:top + h - 2]):
            put(scr, 1 + i, 2, line, (pal(K["white"]) | curses.A_BOLD) if i + top == 0 else pal(K["text"]))
        keybar(scr, pal, h - 1, [(u("↑↓", "Haut/Bas"), "Défiler"), ("Q", "Fermer")])
        scr.refresh()
        k = scr.getch()
        if k in (ord("q"), 27, 10, 13, curses.KEY_ENTER, ord(" ")):
            return
        if k in (curses.KEY_DOWN, ord("j")):
            top = min(max(0, len(lines) - (h - 2)), top + 1)
        elif k in (curses.KEY_UP, ord("k")):
            top = max(0, top - 1)
        elif k == curses.KEY_NPAGE:
            top = min(max(0, len(lines) - (h - 2)), top + h - 3)
        elif k == curses.KEY_PPAGE:
            top = max(0, top - (h - 3))


def show_help(scr, pal):
    text = [
        "Pendant un run",
        "  ↑↓ / j k        se déplacer dans le panneau actif",
        "  Tab / ← →       passer des sections aux résultats",
        "  Entrée          détail complet du test sélectionné",
        "  n / N           échec ou warning suivant / précédent",
        "  f               n'afficher que les problèmes",
        "  L               suivre la section en cours",
        "  S               écran de score (à la fin)",
        "  R / B           rejouer / revenir au menu (à la fin)",
        "  A               salle des trophées",
        "  Q / Échap       arrêter / quitter",
        "",
        "Le jeu",
        "  Chaque test réussi d'affilée fait monter le COMBO ; un échec le brise.",
        "  À la fin : une note (S, A, B, C, D, F), de l'XP, et des succès à débloquer.",
        "  S = 0 échec et 0 warning · A = 0 échec · B = moins de 2 % d'échecs ...",
        "  Le profil est gardé dans ~/.cache/hammer42/profile.json.",
        "",
        "Statuts",
        "  OK       réussi",
        "  KO       mauvais résultat",
        "  LEAK     mémoire jamais libérée",
        "  CRASH    segfault, abort, erreur AddressSanitizer, exit()",
        "  TIMEOUT  boucle infinie ou beaucoup trop lent",
        "  WARN     non noté : comportement indéfini, style, bonus",
        "  SKIP     impossible à lancer (outil ou fichier manquant)",
    ]
    r = type("R", (), {})()
    r.name, r.status, r.section, r.detail = "Aide", "INFO", "aide", "\n".join(text)
    viewer(scr, pal, r, title=" %s AIDE " % G["crown"])


# ====================================================================== main

def main(suite=None, path=None, quick=False, updater=None):
    def body(scr):
        curses.curs_set(0)
        scr.keypad(True)
        pal = Palette()
        intro(scr, pal)
        cur_suite, cur_path, cur_quick = suite, path or os.getcwd(), quick
        need_pick = cur_suite is None
        last = None
        while True:
            if need_pick:
                picked = Menu(scr, pal, cur_path, cur_quick, updater).loop()
                if not picked:
                    return last
                cur_suite, cur_path, cur_quick = picked
            runner = Runner(scr, pal, cur_suite, cur_path, cur_quick)
            action = runner.loop()
            last = runner.st
            summary = None
            while True:
                if action == "results":
                    if summary is None:
                        summary = profile.record_run(runner.st, runner.viewed, runner.live_unlocked)
                    action = Results(scr, pal, summary).loop()
                    if action == "browse":
                        action = runner.loop(browse=True)
                    continue
                break
            if summary is None and runner.st.done:
                profile.record_run(runner.st, runner.viewed, runner.live_unlocked)
            if action == "quit":
                return last
            need_pick = action == "back"

    os.environ.setdefault("ESCDELAY", "25")
    return curses.wrapper(body)
