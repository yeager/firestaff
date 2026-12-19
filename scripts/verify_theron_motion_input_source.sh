#!/bin/sh
set -eu
d=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
src=${1:?pass configured Mednafen 1.32.1 root}
archive=${2:?pass upstream Mednafen 1.32.1 tar.xz}
scratch=${3:?pass private scratch directory}
echo "de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832  $archive" | sha256sum -c -
tmp=$(mktemp -d "$scratch/verify-motion-input.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/src/pce_fast"
for file in huc6280.cpp huc.cpp input.cpp; do
 tar -xJOf "$archive" "mednafen/src/pce_fast/$file" > "$tmp/src/pce_fast/$file"
done
check() {
 echo "$1  $tmp/src/pce_fast/$2" | sha256sum -c -
}
check 362dbafa3b655c863f9948eef709b351ab9d8fda60c26da6749d002c2f9c7ab3 huc6280.cpp
check 555207ca004229d6ef9f902865501a4355de1bd84429cd41f4e84c2ce0d93b74 huc.cpp
check ec8d3f5e8f8ddc7198c62f43df6c817e09cfdb7232e3852ccb848dcc608e3f09 input.cpp
patch --batch --forward --fuzz=0 -d "$tmp" -p1 < "$d/mednafen_1.32.1_theron_motion_receipt.patch"
patch --batch --forward --fuzz=0 -d "$tmp" -p1 < "$d/mednafen_1.32.1_theron_motion_input.patch"
check 82054f123f4d737561de8ef2e04b153195b21d93e8cde63d760188326fea564f huc6280.cpp
check 85df1820fa27a55eb48a74b22d066108fcb8fa99ed131918752aefbe861e89ff huc.cpp
check c89919a741be852c124f8dfbd1c63cd51f1b71cdb1d0d1e57ec75db633ec2d7f input.cpp
cd "$src/src"
for file in huc6280.cpp huc.cpp input.cpp; do
 nice -n 19 g++ -std=gnu++11 -O2 -fno-pie -DHAVE_CONFIG_H -I../include -I../intl -iquote pce_fast -iquote . -fsyntax-only -x c++ - < "$tmp/src/pce_fast/$file"
done
echo 'PASS: pristine source, patches, result hashes, syntax'
