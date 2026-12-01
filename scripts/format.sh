#!/usr/bin/env bash
# Reformat all game C under src/ and include/kf/ with uncrustify.
#   scripts/format.sh           rewrite files in place
#   scripts/format.sh --check   list files that would change; exit 1 if any
# Uses the flake's pinned nixpkgs, so the formatter version is reproducible.
# Typedef names from our headers and the Psy-Q headers are passed as types so
# `VECTOR *position` is not read as a multiplication.
set -euo pipefail
cd "$(dirname "$0")/.."
mapfile -t files < <(git ls-files 'src/*.c' 'src/*.h' 'src/*.inc' 'include/kf/*.h' 'include/kf/*.inc')
cfg=$(mktemp --suffix=.cfg)
trap 'rm -f "$cfg"' EXIT
{
    cat config/format/uncrustify.cfg
    printf 'type '
    git ls-files 'include/*.h' 'src/*' |
        xargs grep -hoE '}\s*[A-Za-z_]\w*\s*;|typedef\s+[^;(]*\s\**([A-Za-z_]\w*)\s*(\[[^]]*\])?\s*;' |
        grep -oE '[A-Za-z_]\w*\s*(\[[^]]*\])?\s*;$' | grep -oE '^[A-Za-z_]\w*' | sort -u | tr '\n' ' '
    printf '\n'
} >"$cfg"
run() {
    if command -v uncrustify >/dev/null; then
        uncrustify "$@"
    else
        nix shell --inputs-from . nixpkgs#uncrustify -c uncrustify "$@"
    fi
}
if [[ "${1:-}" == --check ]]; then
    run -c "$cfg" -q --check "${files[@]}"
else
    run -c "$cfg" -q --no-backup --replace "${files[@]}" || true
    # uncrustify leaves FILE.uncrustify behind for a file it cannot parse
    # (src/lib/movie_stream.inc is an #if fragment); that file stays as is.
    git ls-files -o --exclude-standard -- '*.uncrustify' | xargs -r rm -f
fi
