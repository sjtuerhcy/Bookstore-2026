#!/usr/bin/env bash
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cmake -S "$root" -B "$root/build-gui" -DBUILD_GUI=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build "$root/build-gui" --target bookstore_gui_smoke -j
temp="$(mktemp -d)"
trap 'rm -rf -- "$temp"' EXIT
cd -- "$temp"
"$root/build-gui/bookstore_gui_smoke"
