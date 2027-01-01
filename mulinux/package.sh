#!/usr/bin/env bash
# package.sh <client/bin/Web> <release tag> <Mu-Linux commit> <output folder> <ui-art.py output>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
web=$1 tag=$2 commit=$3 out=$4 ui=$5
tmp=$(mktemp -d); mkdir -p "$tmp/web" "$out"
for f in main.html main.js main.wasm main-asyncify.js main-asyncify.wasm; do cp "$web/$f" "$tmp/web/"; done
cp -r "$here/docker-compose.yml" "$here/backup.sh" "$here/mu.sh" "$here/docker-compose."{address,port}.yml "$here/"Caddyfile{,.port} "$here/stage-build.py" "$here/stage-ui.py" "$here/dragon-items.py" "$here/christmas.py" "$here/lang.py" "$here/lang" "$here/site" "$here/app" "$tmp/"
python3 "$here/lang.py" web "$tmp/site"; rm -rf "$tmp/lang/__pycache__"
python3 "$here/lang.py" release "${tag##*-}" "$tmp/web/main.html" "$tmp/site/home.ejs"
cp -r "$ui" "$tmp/ui"
cp "$here"/icons/*.png "$here"/skills/*.png "$tmp/ui/touch/"
sed -e "s/@RELEASE@/$tag/" -e "s/@COMMIT@/$commit/" "$here/install.sh" > "$tmp/install.sh"
cp "$tmp/install.sh" "$out/install.sh"
tar -czf "$out/mulinux-web.tar.gz" -C "$tmp" .
rm -rf "$tmp"
