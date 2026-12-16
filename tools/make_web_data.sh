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
# The browser has no system fonts: the game text needs a TTF in data/font.ttf.
HERE="$(cd "$(dirname "$0")" && pwd)"
if [ ! -f "$OUT/data/font.ttf" ]; then
  for f in "$HERE/DejaVuSans.ttf" "$HERE/../third_party/fonts/DejaVuSans.ttf" /usr/share/fonts/dejavu/DejaVuSans.ttf /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf; do
    [ -f "$f" ] && { cp "$f" "$OUT/data/font.ttf"; break; }
  done
fi
[ -f "$OUT/data/font.ttf" ] || echo "warning: no font.ttf, the game text will be missing"
[ -f "$OUT/data/Settings.ini" ] || printf '[Server]\nIP=127.0.0.1\nPort=44405\n' > "$OUT/data/Settings.ini"
# Files of the login screen (boot.txt), then of the character screen and Lorencia (world.txt):
# downloaded 8 at a time when the page opens.
for name in boot world; do
  for b in "$HERE/$name.txt" "$HERE/../web/$name.txt"; do
    [ -f "$b" ] && { ( cd "$OUT/data" && while read -r f; do [ -f "$f" ] && echo "$f"; done < "$b" ) > "$OUT/data/$name.txt"; break; }
  done
done
( cd "$OUT/data" && find . -type f ! -name files.txt ! -name boot.txt ! -name world.txt | sed 's#^\./##' | LC_ALL=C sort > files.txt )
echo "$(wc -l < "$OUT/data/files.txt") files in $OUT/data"
