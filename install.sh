#!/bin/sh
# hammer42 installer: macOS and Linux, no sudo, nothing else to install.
#
#   curl -fsSL https://raw.githubusercontent.com/divine0x001/hammer42/main/install.sh | sh
#
# Puts the code in ~/.hammer42 (or $HAMMER42_HOME) and the `hammer42` command in ~/.local/bin.
# Run it again at any time to update.
set -e

REPO="https://github.com/divine0x001/hammer42"
DEST="${HAMMER42_HOME:-$HOME/.hammer42}"
BIN="$HOME/.local/bin"

say()  { printf '\033[1;36m›\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33m!\033[0m %s\n' "$*"; }
die()  { printf '\033[1;31m✘\033[0m %s\n' "$*" >&2; exit 1; }

# ---- requirements
command -v python3 >/dev/null 2>&1 || die "python3 est requis (il est installé par défaut sur macOS et sur les postes 42)"
python3 -c 'import sys; sys.exit(sys.version_info < (3, 6))' || die "python 3.6 ou plus est requis"
command -v cc >/dev/null 2>&1 || command -v gcc >/dev/null 2>&1 || command -v clang >/dev/null 2>&1 \
	|| die "un compilateur C est requis (cc, gcc ou clang)"
python3 -c 'import curses' 2>/dev/null || warn "module curses absent : seul le mode texte (--no-tui) marchera"

# ---- get the code: from this clone, or download / update ~/.hammer42
SELF=""
if [ -f "$0" ]; then
	SELF=$(cd "$(dirname "$0")" && pwd -P)
fi
if [ -n "$SELF" ] && [ -f "$SELF/hammer" ] && [ -d "$SELF/hammer42" ]; then
	SRC="$SELF"
	say "installation depuis $SRC"
else
	if [ -d "$DEST/.git" ]; then
		say "mise à jour de $DEST"
		git -C "$DEST" pull --ff-only --quiet || die "mise à jour impossible (modifs locales dans $DEST ?)"
	else
		if [ -e "$DEST" ]; then
			[ -f "$DEST/hammer" ] || die "$DEST existe déjà et ne ressemble pas à hammer42 : choisis un autre dossier avec HAMMER42_HOME=..."
			rm -rf "$DEST"
		fi
		if command -v git >/dev/null 2>&1; then
			say "téléchargement dans $DEST"
			git clone --depth 1 --quiet "$REPO.git" "$DEST"
		else
			say "téléchargement de l'archive dans $DEST"
			tmp=$(mktemp -d)
			curl -fsSL "$REPO/archive/refs/heads/main.tar.gz" | tar xz -C "$tmp"
			mv "$tmp"/hammer42-main "$DEST"
			rm -rf "$tmp"
		fi
	fi
	SRC="$DEST"
fi
chmod +x "$SRC/hammer"

# ---- the command
mkdir -p "$BIN"
ln -sf "$SRC/hammer" "$BIN/hammer42"
say "commande installée : $BIN/hammer42"

# ---- make sure ~/.local/bin is in the PATH
case ":$PATH:" in
	*":$BIN:"*) ;;
	*)
		LINE='export PATH="$HOME/.local/bin:$PATH"  # hammer42'
		case "$(basename "${SHELL:-sh}")" in
			zsh)  RCS="$HOME/.zshrc" ;;
			bash) RCS="$HOME/.bashrc"; [ "$(uname)" = "Darwin" ] && RCS="$RCS $HOME/.bash_profile" ;;
			fish) RCS="" ; fish -c 'fish_add_path -U ~/.local/bin' 2>/dev/null && say "~/.local/bin ajouté au PATH de fish" ;;
			*)    RCS="$HOME/.profile" ;;
		esac
		for rc in $RCS; do
			if ! grep -qs '.local/bin' "$rc"; then
				printf '\n%s\n' "$LINE" >> "$rc"
				say "~/.local/bin ajouté au PATH dans $rc"
			fi
		done
		warn "ouvre un nouveau terminal (ou lance : export PATH=\"\$HOME/.local/bin:\$PATH\")"
		;;
esac

# ---- optional tools
command -v norminette >/dev/null 2>&1 || warn "conseil : installe norminette pour les checks de norme (python3 -m pip install --user norminette)"
if [ "$(uname)" = "Linux" ]; then
	command -v valgrind >/dev/null 2>&1 || warn "conseil : valgrind ajoute un 2e détecteur de fuites pour push_swap (facultatif)"
fi

printf '\n\033[1;32m✔ hammer42 est prêt !\033[0m  Va dans ton projet et tape : \033[1mhammer42\033[0m\n'
printf '  mise à jour : hammer42 --update     désinstaller : hammer42 --uninstall\n\n'
