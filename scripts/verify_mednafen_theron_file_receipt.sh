#!/bin/sh
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
source_root=${1:?pass the Mednafen 1.32.1 source root}
compile=${2:-}
case "$compile" in ''|--compile) ;; *) echo 'Expected --compile or no second argument' >&2; exit 2;; esac
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/src/pce"
cp "$source_root/src/pce/huc6280.cpp" "$tmp/src/pce/"
verify_sha256() {
    actual=$(shasum -a 256 "$1" | awk '{print $1}')
    if test "$actual" != "$2"; then
        echo "Unexpected SHA-256 for $1" >&2
        exit 1
    fi
}
verify_sha256 "$tmp/src/pce/huc6280.cpp" 81d10f6f9c222fc9615441e16503a8b0bf4b134ce8c1359927a01c80bbdd97d6
patch -d "$tmp" -p1 < "$here/mednafen_1.32.1_theron_file_receipt.patch"
verify_sha256 "$tmp/src/pce/huc6280.cpp" 8a3430fd9d0ddef114597e76b94b6e383b36b67348dffd2c4a528ef975988af6
if test "$compile" = --compile; then
    cd "$source_root/src"
    c++ -std=gnu++11 -O2 -fno-pie -DHAVE_CONFIG_H -I../include -I../intl \
        -iquote pce -iquote . -fsyntax-only -x c++ - < "$tmp/src/pce/huc6280.cpp"
fi
echo 'PASS: original source and receipt patch verified'
