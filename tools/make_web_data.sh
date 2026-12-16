#!/bin/sh
# Builds the web client's data folder: copies the game data and writes the manifest
# (data/files.txt) that the client uses to download files on demand.
#   tools/make_web_data.sh <client folder with Data/ and main.exe> <web folder>
set -e
SRC="$1"; OUT="$2"
[ -d "$SRC/Data" ] || { echo "usage: $0 <client dir with Data/> <web dir>"; exit 1; }
mkdir -p "$OUT/data"
cp -r "$SRC/Data" "$OUT/data/"
for f in main.exe Settings.ini; do [ -f "$SRC/$f" ] && cp "$SRC/$f" "$OUT/data/"; done
[ -f "$OUT/data/Settings.ini" ] || printf '[Server]\nIP=127.0.0.1\nPort=44405\n' > "$OUT/data/Settings.ini"
( cd "$OUT/data" && find . -type f ! -name files.txt | sed 's#^\./##' | LC_ALL=C sort > files.txt )
echo "$(wc -l < "$OUT/data/files.txt") files in $OUT/data"
