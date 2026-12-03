# The renderer a build uses (EXP-0099), sourced by build.sh.
# render_default GAME RENDER prints native or emulated: RENDER when given,
# else native for sor2 (its Saturn renderer) and emulated for the others.
# Anything else, or native for a game other than sor2, is an error.
render_default() {
    _r=${2:-}
    if [ -z "$_r" ]; then
        if [ "$1" = sor2 ]; then _r=native; else _r=emulated; fi
    fi
    case "$_r" in
        emulated) ;;
        native) [ "$1" = sor2 ] || _r=invalid ;;
        *) _r=invalid ;;
    esac
    if [ "$_r" = invalid ]; then
        printf 'RENDER must be native or emulated (native: sor2 only)\n' >&2
        return 1
    fi
    printf '%s\n' "$_r"
}
