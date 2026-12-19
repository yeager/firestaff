#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
src=${1:?pass configured pristine Mednafen root}
archive=${2:?pass upstream 1.32.1 tar.xz}
work=${3:?pass private scratch directory}
test -d "$work"
tmp=$(mktemp -d "$work/verify-motion.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/src/pce_fast"
for file in huc6280.cpp huc.cpp; do
 tar -xJOf "$archive" "mednafen/src/pce_fast/$file" > "$tmp/src/pce_fast/$file"
done
echo "362dbafa3b655c863f9948eef709b351ab9d8fda60c26da6749d002c2f9c7ab3  $tmp/src/pce_fast/huc6280.cpp" | sha256sum -c -
echo "555207ca004229d6ef9f902865501a4355de1bd84429cd41f4e84c2ce0d93b74  $tmp/src/pce_fast/huc.cpp" | sha256sum -c -
patch -d "$tmp" -p1 < "$root/scripts/mednafen_1.32.1_theron_motion_receipt.patch"
echo "2fbbec14df969180ecc0a716af2c47cd8b0102c190236e7e073b50c1554035ab  $tmp/src/pce_fast/huc6280.cpp" | sha256sum -c -
echo "85df1820fa27a55eb48a74b22d066108fcb8fa99ed131918752aefbe861e89ff  $tmp/src/pce_fast/huc.cpp" | sha256sum -c -
cd "$src/src"
for file in huc6280.cpp huc.cpp; do
 nice -n 19 g++ -std=gnu++11 -O2 -fno-pie -DHAVE_CONFIG_H -I../include -I../intl -iquote pce_fast -iquote . -fsyntax-only -x c++ - < "$tmp/src/pce_fast/$file"
done
echo 'PASS: pristine source, patch, syntax'
