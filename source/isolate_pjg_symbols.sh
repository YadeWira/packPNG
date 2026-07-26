#!/usr/bin/env bash
# isolate_pjg_symbols.sh — renames every global symbol from the vendored
# packJPG objects (TCIJ/JNG backend) with a ppng_pjg_ prefix, and patches the
# matching call sites in packPNG's own object so they stay in sync. Purely a
# post-compile, pre-archive step — no source file is touched.
#
# Why: libpackpng is a fat archive that bundles a compiled copy of packJPG
# (aricoder/bitops/packjpg) for the JNG backend. Without this, a consumer
# that links libpackpng alongside a *standalone* packJPG library gets
# "multiple definition" errors (or worse: silent duplicate weak/COMDAT
# symbols resolving to whichever copy the linker happens to pick, which can
# differ subtly between packJPG versions/compilers and cause runtime
# corruption that looks like a codec bug, not a link bug). Found via
# cross-project collaboration with packMP3, which hit this from the other
# side (renaming packPNG's symbols downstream) — see git log for credit.
#
# Usage: isolate_pjg_symbols.sh <nm> <objcopy> <pjg-object>... -- <object-to-patch>...
#   <nm>/<objcopy>       the (possibly cross-)toolchain binaries to use
#   <pjg-object>...      objects whose GLOBAL symbols get the ppng_pjg_ prefix
#                        (i.e. the compiled packJPG sources: packjpg/aricoder/bitops)
#   <object-to-patch>... every object that needs those renames applied —
#                        the pjg-objects themselves (defs) AND packpng's own
#                        object (call sites) — order doesn't matter, same map.
set -euo pipefail

NM="$1"; OBJCOPY="$2"; shift 2

PJG_OBJS=()
while [ "$1" != "--" ]; do
    PJG_OBJS+=("$1")
    shift
done
shift  # drop the --
PATCH_OBJS=("$@")

MAPFILE=$(mktemp)
trap 'rm -f "$MAPFILE"' EXIT

# Uppercase letter in nm's type column = global (external) symbol, lowercase
# = local (file-scope static) — only globals can collide across objects, so
# only those need renaming. DW.ref.* are compiler-generated exception-handling
# personality/typeinfo references; renaming those breaks unwinding, and they
# aren't really "packJPG symbols" in any meaningful sense — excluded.
"$NM" --defined-only "${PJG_OBJS[@]}" 2>/dev/null \
    | awk '$2 ~ /^[A-Z]$/ {print $3}' \
    | grep -v '^DW\.ref' \
    | sort -u \
    | awk '{print $1, "ppng_pjg_" $1}' > "$MAPFILE"

if [ ! -s "$MAPFILE" ]; then
    echo "isolate_pjg_symbols.sh: empty symbol map, refusing to silently no-op" >&2
    exit 1
fi

for o in "${PATCH_OBJS[@]}"; do
    "$OBJCOPY" --redefine-syms="$MAPFILE" "$o"
done
