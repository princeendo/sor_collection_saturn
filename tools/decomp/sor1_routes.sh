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
# players' life held, and random games cut from them (tests/parity/sor1_random_routes.py).
sor1_hold() {
    case ${1#jp-} in 1p-* | 2p-*-ending* | 2p-blaze*) echo --hold-life ;; esac
}

# The ticks the reference loses in a route (D-140), given to the Saturn's check builds:
# research/m3.1b-sor1-census.md, "Lost ticks".
sor1_lost() {
    case $1 in
        *1p-axel) echo 134795 ;;
        *2p-good-ending | *2p-bad-ending) echo "25331 137147" ;;
        1p-adam*) echo "26591 160235" ;;
        1p-blaze) echo 41113 ;;
        2p-blaze) echo 155567 ;;
    esac
}

# What a report of tests/parity/sor1_native_run.sh stands for: the files it is built from, the packs' too.
sor1_native_source() {
    echo "source $(cat src/sor1/game/*.[ch] src/common/*.[ch] src/sor2/render/*.[ch] tools/host_ref/mdrt/*.[ch] \
        tools/pack/*.py tools/pack/*.json tests/parity/sor1_native_run.* tests/parity/sor1_pictures.h tests/parity/host_yaul/yaul.h tools/decomp/sor1_routes.sh research/m3.1b-routes/*.txt | shasum -a 256 | cut -c 1-64)"
}

sor1_console() {
    case $1 in jp-*) echo ntsc-j ;; *) echo ntsc-u ;; esac
}
