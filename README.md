<div align="center">

```
██╗  ██╗ █████╗ ███╗   ███╗███╗   ███╗███████╗██████╗ ██╗  ██╗██████╗
██║  ██║██╔══██╗████╗ ████║████╗ ████║██╔════╝██╔══██╗██║  ██║╚════██╗
███████║███████║██╔████╔██║██╔████╔██║█████╗  ██████╔╝███████║ █████╔╝
██╔══██║██╔══██║██║╚██╔╝██║██║╚██╔╝██║██╔══╝  ██╔══██╗╚════██║██╔═══╝
██║  ██║██║  ██║██║ ╚═╝ ██║██║ ╚═╝ ██║███████╗██║  ██║     ██║███████╗
╚═╝  ╚═╝╚═╝  ╚═╝╚═╝     ╚═╝╚═╝     ╚═╝╚══════╝╚═╝  ╚═╝     ╚═╝╚══════╝
```

### Le testeur 42 qui tape fort.

**libft · ft_printf · get_next_line · push_swap**
Environ 7 000 tests, une interface façon jeu dans le terminal, des succès à débloquer.

![macOS](https://img.shields.io/badge/macOS-supporté-000?logo=apple)
![Linux](https://img.shields.io/badge/Linux-supporté-FCC624?logo=linux&logoColor=black)
![Python](https://img.shields.io/badge/python-3.6+-3776AB?logo=python&logoColor=white)
![Dépendances](https://img.shields.io/badge/dépendances-aucune-brightgreen)
![Licence](https://img.shields.io/badge/licence-MIT-blue)
[![self-test](https://github.com/divine0x001/hammer42/actions/workflows/selftest.yml/badge.svg)](https://github.com/divine0x001/hammer42/actions/workflows/selftest.yml)

</div>

---

## Installation (10 secondes)

```bash
curl -fsSL https://raw.githubusercontent.com/divine0x001/hammer42/main/install.sh | sh
```

C'est tout. Tu n'as besoin ni de `sudo` ni de `pip` : il faut seulement `python3` et `cc`, qui sont déjà sur les Mac et
les postes Linux de 42.

Le script :
- met le code dans `~/.hammer42` ;
- crée la commande `hammer42` dans `~/.local/bin` ;
- ajoute ce dossier à ton `PATH` s'il n'y est pas déjà (zsh, bash ou fish).

**Mises à jour automatiques** : hammer42 vérifie en arrière-plan, au plus toutes les 6 h, s'il existe une nouvelle
version. Si oui, il l'installe quand tu quittes. Il ne ralentit jamais le démarrage, et rien ne se passe sans réseau ou
si tu as modifié le code. Pour couper : `export HAMMER42_NO_UPDATE=1`.

| | |
|---|---|
| Mettre à jour tout de suite | `hammer42 --update` |
| Désinstaller | `hammer42 --uninstall` |

## Utilisation

```bash
cd ~/libft
hammer42
```

Le menu détecte tout seul le projet du dossier où tu es. Tu peux aussi lancer une suite directement :

```bash
hammer42 libft ~/chemin/vers/libft
hammer42 printf .               # ft_printf
hammer42 gnl . --quick          # get_next_line, version rapide
hammer42 push_swap . --no-tui   # sortie texte (CI, scripts) : code retour 1 si échec
hammer42 libft . --no-norm      # sans la norminette (pratique en plein dev)
```

> **Ton projet n'est jamais modifié** : tout se passe dans une copie temporaire. Un rapport complet est écrit dans
> `~/.cache/hammer42/`.

## À quoi ça ressemble

**Le menu, avec ton profil de joueur**

```
   ╭──────────────────────────────────────────────────────────────────────────────────────────╮
   │  ♛ NIV. 4   Apprenti                          XP ████████████████████░░░░░░░░ 1 200/1 400  │
   │  ★ Succès 10/29    Runs 12    Tests réussis 54 210    Meilleur combo 2 602                 │
   ╰──────────────────────────────────────────────────────────────────────────────────────────╯
    PROJET ~/libft                                                             ✔ Libft détecté

    CHOISIS TA CIBLE
   ▌ ▶ § LIBFT             ★★☆                                                 ✘ 10 échecs
   ▌     43 fonctions · fuzz contre la libc · malloc qui échoue partout · fuites
       % FT_PRINTF         ★★★                                          ✔ 0 échec · note S
       ≡ GET_NEXT_LINE     ★★☆                                          ✔ 0 échec · note A
       ↕ PUSH_SWAP         ☆☆☆                                                jamais lancé

    MODE   RAPIDE   COMPLET    tous les tests, le vrai défi
```

**Pendant le run** : combo, particules, notifications de succès

```
 ♛ HAMMER42  ▶ ft_printf  ▶ ~/ft_printf               Niv.4 Apprenti  ·  COMPLET  ·  macOS arm64
  SECTIONS                          │  %d
 ✔ Makefile                     9/9 │ ✔ OK      ft_printf("%d", -2147483648)  ╔═════════════════════════════════╗
 ✔ Norminette                   1/1 │ ✔ OK      ft_printf(" %d ", INT_MIN)    ║ ♛ SUCCÈS DÉBLOQUÉ       +100 XP ║
 ✔ %c                       280/280 │ ✔ OK      ft_printf("%d", -1073741825)  ║ ◆ Combo x1000                   ║
 ✔ %s                       379/379 │ ✔ OK      ft_printf("%d", -1073741824)  ║   1 000 tests réussis d'affilée ║
 ▲ %p                         90/94 │ ✔ OK      ft_printf("%d", -1073741823)  ╚═════════════════════════════════╝
 ⠼ %d                       412/601 │ ✔ OK      ft_printf("%d", -987654321)
 · %i                               │ ✔ OK      ft_printf(" %d ", -987654321)
──────────────────────────────────────────────────────────────────────────────────────────────────────────
 ⠙ █████████████████░░░░░░░░░░░░░  58%  ✔ 1 384  ✘ 0  ▲ 4   COMBO x1 024 ♨♨♨                          3.1s
```

**L'écran de fin** : note, XP, succès débloqués

```
                                ╔═══════════════════════════╗
                                ║   V I C T O I R E   !     ║
                                ╚═══════════════════════════╝
                                       printf  ·  complet
             ╭─ NOTE ──────────╮    Tests réussis     4 824
             │     ▄█████▄     │    Échecs                0
             │     ██   ██     │    Warnings             21
             │     ███████     │    Meilleur combo    2 602
             │     ██   ██     │    Temps              7.3s
             │     ██   ██     │
             ╰─────────────────╯
   ♛ NIV. 4   Apprenti                                                          +1 200 XP
   ████████████████████████████████████████████████████████████████░░░░░░░░░░░░░░░░░░░░░
                               ★ NIVEAU SUPÉRIEUR ! ★
   SUCCÈS DÉBLOQUÉS
    ◆ Premier coup de marteau    Terminer un premier run                           +50 XP
    ◆ Sans faute                 Un run sans aucun échec                          +100 XP
    ◆ Combo x1000                1 000 tests réussis d'affilée                    +100 XP
```

En vrai, c'est animé : logo d'intro, note qui défile comme une machine à sous, confettis, barres qui se remplissent…

## Ce qui est testé

| Projet | Tests | Points forts |
|---|---:|---|
| **libft** | ~720 | 43 fonctions, balayages exhaustifs, 100 000 tirages aléatoires par fonction, malloc qui échoue à **chaque** allocation, lectures ou écritures d'un octet de trop détectées |
| **ft_printf** | ~4 850 | chaque octet en `%c` et `%s`, ~270 entiers aux limites en `%d %i %u %x %X`, toutes les paires de conversions, 1 500 formats aléatoires. Sortie **et** valeur de retour comparées au vrai `printf` |
| **get_next_line** | ~1 130 | 51 fichiers pièges × 18 BUFFER_SIZE (1 → 10 000 000), stdin, pipes, écrivains lents, `read()` et malloc qui échouent à chaque position, buffer statique propre après EOF |
| **push_swap** | ~460 | 56 cas d'erreur, **chaque** permutation de 3, 4, 5 (et 6), 100 tirages de 100 et 50 de 500 notés selon le barème, fuites, checker bonus |

<details>
<summary><b>Le détail, projet par projet</b></summary>

**Commun à tous** : Makefile (règles, `-Wall -Wextra -Werror`, pas de relink, clean/fclean/re), norminette,
README 42 Next (première ligne en italique, sections Description, Instructions et Resources), fonctions interdites et
variables globales (via `nm`).

**libft**
- `is*` / `to*` testés sur chaque plage de caractères ; les `is*` doivent renvoyer exactement 1 ou 0 (42 Next).
- `strncmp` / `memcmp` : toutes les paires de chaînes courtes. `strnstr` : toutes les meules de foin de longueur ≤ 7.
- `atoi` : tous les entiers de -200 000 à 200 000, chaque octet devant, au milieu ou après le nombre.
- `itoa` : tous les entiers de -100 000 à 100 000, plus les puissances de 2 et de 10, et les bornes.
- `mem*` : chaque décalage de 0 à 15 combiné à chaque longueur (alignement).
- Tableaux de taille exacte : AddressSanitizer attrape la moindre lecture ou écriture de trop.
- Taille exacte de chaque allocation, `calloc(0)`, et échec de malloc à chaque allocation (NULL, sans fuite).
- Entrées de 1 à 16 Mo, listes de 100 000 nœuds.

**ft_printf** (partie obligatoire `cspdiuxX%`) : environ 4 800 cas générés. Le cas `%p` NULL accepte `(nil)` (Linux)
comme `0x0` (macOS), avec un avertissement.

**get_next_line** (sans bonus, comme le sujet 42 Next)
- Lignes juste avant, sur et après chaque BUFFER_SIZE courant ; octets 1 à 255 ; fichiers aléatoires.
- Tous les fichiers lus à la suite dans le même processus.
- « Lit le moins possible », performance, plusieurs fd (avertissement seulement : pas demandé).

**push_swap** : checker intégré (pas besoin de `checker_linux`), barème classique (≤ 3 coups pour 3, ≤ 12 pour 5,
< 700 pour 100 et < 5 500 pour 500 = 5/5), entrées valides piégeuses (`-0`, `+5`, zéros en tête).

</details>

## Le mode jeu

- **COMBO** : chaque test réussi d'affilée le fait monter, le premier échec le brise. Une bannière s'affiche à x50,
  x100, x250…
- **XP et niveaux** : de *Piscineux* à *Trou noir*. L'XP vient de la précision, des sections validées, des combos et
  des succès.
- **Note de fin** :

  | S | A | B | C | D | F |
  |---|---|---|---|---|---|
  | 0 échec, 0 warning | 0 échec | ≤ 2 % d'échecs | ≤ 10 % | ≤ 30 % | au-delà |

- **29 succès**, du bronze au légendaire, dont 3 secrets. Touche `A` pour la salle des trophées.

<details>
<summary><b>Quelques succès</b> (sans spoiler les secrets)</summary>

| | Succès | Comment l'avoir |
|---|---|---|
| ◆ | Premier coup de marteau | Terminer un premier run |
| ★ | Perfection | Un run sans échec ni warning |
| ★ | Inarrêtable | 4 000 tests réussis d'affilée |
| ★ | Rédemption | Tout réussir après un run raté sur la même suite |
| ★ | Maître du tri | push_swap : 5/5 sur 100 et sur 500 nombres |
| ✦ | Grand chelem | Les 4 suites sans aucun échec |
| ? | ? ? ? | … |

</details>

Le profil est enregistré dans `~/.cache/hammer42/profile.json`. Vous pouvez comparer vos niveaux entre potes.

## Touches

| Touche | Action |
|---|---|
| `⏎` | lancer / voir le détail d'un test |
| `↑ ↓` · `⇥` | naviguer · changer de panneau |
| `n` / `N` | échec suivant / précédent |
| `f` | afficher seulement les problèmes |
| `S` · `R` · `B` | écran de score · rejouer · retour au menu |
| `A` | salle des trophées |
| `M` · `P` | mode rapide ou complet · changer de dossier |
| `?` · `Q` | aide · quitter |

## Les statuts

| | |
|---|---|
| `OK` | réussi |
| `KO` | mauvais résultat |
| `LEAK` | mémoire jamais libérée |
| `CRASH` | segfault, abort, erreur AddressSanitizer, `exit()` |
| `TIMEOUT` | boucle infinie ou beaucoup trop lent |
| `WARN` | non noté : comportement indéfini (NULL en argument…), style, bonus |
| `SKIP` | impossible à lancer (outil manquant) |

## Comment ça marche

- Tes sources sont recompilées avec `-include hm_alloc.h` : chaque `malloc`, `free` et `read` passe par un **trackeur**
  maison. Il détecte les fuites, les doubles free et les écritures après la fin d'un bloc. Il peut aussi faire échouer la
  N-ième allocation ou le N-ième `read`. Il marche pareil sur Mac et Linux, sans valgrind.
- **AddressSanitizer** est ajouté automatiquement si ton compilateur le supporte.
- Un superviseur lance un worker qui enchaîne les tests. Si un test crashe ou boucle, il est noté sur ce test précis et
  un nouveau worker reprend juste après : un segfault ne fait jamais tomber tout le run.
- Les cas marqués `[UB]` testent des comportements indéfinis : au pire un avertissement, jamais un échec.

## FAQ

<details>
<summary><b>Ça touche à mon projet ?</b></summary>

Non. hammer42 copie ton dossier dans un répertoire temporaire et ne travaille que sur la copie.
</details>

<details>
<summary><b>La norminette n'est pas installée</b></summary>

Les checks de norme sont alors simplement marqués `SKIP`. Pour les avoir :
`python3 -m pip install --user norminette`.
</details>

<details>
<summary><b>« commande introuvable » après l'installation</b></summary>

Ouvre un nouveau terminal : l'installeur a ajouté `~/.local/bin` à ton `PATH`, mais seuls les nouveaux terminaux le
voient. Sinon, lance `export PATH="$HOME/.local/bin:$PATH"`.
</details>

<details>
<summary><b>LEAK ou « still reachable » ?</b></summary>

Comme valgrind, hammer42 distingue deux cas :
- **LEAK** : un bloc que plus rien ne pointe. C'est une vraie fuite, comptée comme échec.
- **still reachable** : un bloc encore pointé par une variable `static`, par exemple le `stash` d'un get_next_line
  gardé après le dernier `NULL`. Ce n'est pas une fuite : un seul avertissement, avec une explication.
</details>

<details>
<summary><b>Ma libft est rangée en <code>srcs/</code> et <code>includes/</code></b></summary>

Pas de souci : hammer42 cherche tes fichiers dans tout le projet. Il signale juste, en avertissement, que le sujet
attend `libft.h` à la racine.
</details>

<details>
<summary><b>Je pense avoir trouvé un faux positif</b></summary>

Ouvre une issue avec le nom du test et le détail affiché (touche `⏎`). Les sujets ciblés sont ceux de **42 Next**
(2026). Pour push_swap, c'est le barème classique.
</details>

<details>
<summary><b>Ça remplace la correction ?</b></summary>

Non. C'est un outil pour trouver tes bugs **avant** la correction. Comprends ce qui casse, corrige-le toi-même. Un
testeur au vert ne garantit pas la note.
</details>

## Fiabilité

À chaque modification, une CI GitHub Actions lance hammer42 sous **Ubuntu** et **macOS** :
- sur des projets de référence corrects (`tests/fixtures/`), qui doivent obtenir **0 échec** : ça vérifie qu'il n'y a
  pas de faux positif ;
- sur des copies cassées exprès (strlen décalé d'un, fuite dans `ft_split`, `%X` en minuscules, mauvaise valeur de
  retour, ligne sans `\n`, buffer statique pas remis à zéro, doublons acceptés par push_swap), qui doivent toutes être
  attrapées.

En local : `sh tests/selftest.sh`.

## Licence

MIT. Fais-en ce que tu veux, partage-le à toute ta promo.
