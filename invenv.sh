#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

# Git Bash does not inherit MSYS2 compiler paths. CLANG64 provides
# ASan and UBSan. Preserve explicit compiler choices and the parent PATH.
if [[ ${OS:-} == Windows_NT ]] && ! command -v clang >/dev/null 2>&1; then
    for tool_dir in /c/msys64/clang64/bin /c/msys64/ucrt64/bin; do
        if [[ -x "$tool_dir/clang.exe" ]]; then
            export PATH="$PATH:$tool_dir"
            break
        fi
    done
fi

if ! command -v uv >/dev/null 2>&1; then
    printf 'error: uv is required; run ./setup_venv.sh after installing uv\n' >&2
    exit 127
fi

if [[ $# -eq 0 ]]; then
    printf 'usage: %s COMMAND [ARG ...]\n' "$0" >&2
    exit 2
fi

exec uv run --project "$ROOT_DIR" --locked -- "$@"
