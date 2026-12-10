#!/usr/bin/env bash
# Copy SHAMPLE's module, its patches to octabam and its remix into an octabam checkout.
#   scripts/install-into-octabam.sh /path/to/octabam
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
ob="${1:?usage: $0 /path/to/octabam}"
[ -f "$ob/tools/build/build_bus.py" ] || { echo "$ob is not an octabam checkout" >&2; exit 1; }
apply() {  # patch: applied once; a clash is reported, not forced
    if git -C "$ob" apply --check "$here/octabam/patches/$1.patch" 2>/dev/null; then
        git -C "$ob" apply "$here/octabam/patches/$1.patch" && echo "  patched: $1"
    else
        echo "  [!] $1.patch does not apply to this octabam checkout (made for octabam ad1523f2)" >&2; exit 1
    fi
}
mkdir -p "$ob/modules/shample" "$ob/remixes/shample-alone"
cp -R "$here/octabam/modules/shample/." "$ob/modules/shample/"
cp "$here/octabam/remixes/shample-alone/"* "$ob/remixes/shample-alone/"
# STEM REC's frame hook calls SHAMPLE's shp_frame and MASHUP's mu_frame when either is in the remix
# (the same patch in both repos: whichever is installed first applies it)
grep -q "#mu_frame" "$ob/modules/stems/stems.s" || apply stems-hooks
# STEM REC: SHAMPLE's folder, file name, wait for the bar and exact length
grep -q stems_shp_len "$ob/modules/stems/stems.s" || apply stems-shample
echo "SHAMPLE installed. Build: (cd \"$ob\" && make image REMIX=shample-alone BUILD=1 VERSION=SHAMPLE1)"
