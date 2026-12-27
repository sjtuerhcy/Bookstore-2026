#!/usr/bin/env bash
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
binary="$root/build-gui/bookstore_gui"
if [[ ! -x "$binary" ]]; then
    printf '%s\n' 'GUI has not been built. Run CMake with -DBUILD_GUI=ON first.' >&2
    exit 1
fi
data="${BOOKSTORE_DATA_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/bookstore-2026}"
mkdir -p -- "$data"
cd -- "$data"
exec "$binary"
