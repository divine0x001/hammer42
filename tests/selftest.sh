#!/bin/sh
# hammer42 self-test (CI and local): reference projects must pass with zero failures,
# deliberately broken copies must be caught.   usage: sh tests/selftest.sh [--full]
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
F="$ROOT/tests/fixtures"
MODE="--quick"
[ "${1:-}" = "--full" ] && MODE=""
WORK=$(mktemp -d)
export XDG_CACHE_HOME="$WORK/cache" HAMMER42_NO_UPDATE=1
status=0

check() {   # check <expected exit code> <label> <suite> <dir>
	want=$1 label=$2 suite=$3 dir=$4
	[ -n "${GITHUB_ACTIONS:-}" ] && echo "::group::$label"
	"$ROOT/hammer" "$suite" "$dir" --no-tui --no-norm $MODE
	rc=$?
	[ -n "${GITHUB_ACTIONS:-}" ] && echo "::endgroup::"
	if [ "$rc" -eq "$want" ]; then
		printf '\033[1;32m✔\033[0m %s\n' "$label"
	else
		printf '\033[1;31m✘ %s: exit code %s, expected %s\033[0m\n' "$label" "$rc" "$want"
		status=1
	fi
}

mutant() {  # mutant <name> <fixture> <file> <sed expression>: broken copy of a fixture
	rm -rf "$WORK/$1"
	cp -R "$F/$2" "$WORK/$1"
	sed "$4" "$WORK/$1/$3" > "$WORK/$1/$3.tmp" && mv "$WORK/$1/$3.tmp" "$WORK/$1/$3"
	if cmp -s "$F/$2/$3" "$WORK/$1/$3"; then
		echo "mutant $1: sed expression did not change anything"; status=1
	fi
}

check 0 "libft reference passes" libft "$F/libft"
check 0 "ft_printf reference passes" printf "$F/printf"
check 0 "get_next_line reference passes" gnl "$F/gnl"
check 0 "push_swap reference passes" push_swap "$F/push_swap"

# same libft, rearranged as srcs/ + includes/ (a very common layout)
mkdir -p "$WORK/libft_dirs/srcs" "$WORK/libft_dirs/includes"
cp "$F"/libft/*.c "$WORK/libft_dirs/srcs/"
cp "$F/libft/libft.h" "$WORK/libft_dirs/includes/"
cp "$F/libft/README.md" "$WORK/libft_dirs/"
sed -e 's/^SRCS\t= /SRCS\t= $(addprefix srcs\/, /' -e 's/ft_lst.c$/ft_lst.c)/' \
	-e 's/%.o: %.c libft.h/%.o: %.c includes\/libft.h/' -e 's/-c $< -o $@/-Iincludes -c $< -o $@/' \
	"$F/libft/Makefile" > "$WORK/libft_dirs/Makefile"
check 0 "libft in srcs/ + includes/ passes" libft "$WORK/libft_dirs"

mutant libft_strlen libft ft_str.c 's/^	return (i);$/	return (i + (i > 7));/'
check 1 "libft: off-by-one strlen is caught" libft "$WORK/libft_strlen"
mutant libft_leak libft ft_alloc.c 's/^			return (free(r), NULL);$/			return (NULL);/'
check 1 "libft: ft_split leak on malloc failure is caught" libft "$WORK/libft_leak"
mutant printf_hex printf ft_printf.c 's/"0123456789ABCDEF"/"0123456789abcdef"/'
check 1 "ft_printf: lowercase %X is caught" printf "$WORK/printf_hex"
mutant printf_ret printf ft_printf.c 's/^	return (o.count);$/	return (o.count + 1);/'
check 1 "ft_printf: wrong return value is caught" printf "$WORK/printf_ret"
mutant gnl_nl gnl get_next_line.c 's/ - stash) + 1;$/ - stash);/'
check 1 "get_next_line: missing newline is caught" gnl "$WORK/gnl_nl"
mutant gnl_reset gnl get_next_line.c 's/^	\*stash = NULL;$/	(void)stash;/'
check 1 "get_next_line: stale static buffer is caught" gnl "$WORK/gnl_reset"
mutant gnl_leak gnl get_next_line.c 's/^	free(stash);$/	(void)0;/'
check 1 "get_next_line: real leak (old stash lost on every line) is caught" gnl "$WORK/gnl_leak"

# NOT a failure: memory kept in the static variable after EOF ("still reachable" for valgrind)
mutant gnl_reachable gnl get_next_line.c 's/^	if (!stash || !\*stash)$/	if (!stash)\
		stash = gnl_sub("", 0, 0);\
	if (stash \&\& !*stash)\
		return (NULL);\
	if (!stash || !*stash)/'
check 0 "get_next_line: static kept after EOF is only a warning" gnl "$WORK/gnl_reachable"

mutant ps_dup push_swap push_swap.c 's/if (s.a\[j\] == s.a\[i\])/if (0)/'
check 1 "push_swap: missing duplicate check is caught" push_swap "$WORK/ps_dup"

rm -rf "$WORK"
[ $status -eq 0 ] && printf '\n\033[1;32mself-test passed\033[0m\n' || printf '\n\033[1;31mself-test FAILED\033[0m\n'
exit $status
