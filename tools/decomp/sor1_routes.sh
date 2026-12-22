# shellcheck shell=sh
# The SoR1 routes (research/m3.1b-routes/) and how each one is replayed. Source this.

# Every route but 2p-souther-fault, which ends in the game's own crash.
sor1_routes() {
    for f in research/m3.1b-routes/*.txt; do
        f=$(basename "$f" .txt)
        [ "$f" = 2p-souther-fault ] || echo "$f"
    done
}

# The run_mdrt options of a route: the whole games and 2p-blaze-partner with the
# players' life held.
sor1_hold() {
    case ${1#jp-} in 1p-* | 2p-*-ending | 2p-blaze*) echo --hold-life ;; esac
}

sor1_console() {
    case $1 in jp-*) echo ntsc-j ;; *) echo ntsc-u ;; esac
}
