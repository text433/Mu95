#!/usr/bin/env bash
# Mu-Linux 0.97k test on a Linux server with Docker. Installs into ~/mulinux-test
# and touches nothing else. Run it again to update or to see the address again.
#
#   bash install.sh          install or update, then print the address
#   bash install.sh url      print the current address
#   bash install.sh stop     stop it (accounts and characters are kept)
#   bash install.sh remove   delete it, with its accounts and characters
set -euo pipefail

RELEASE=${MULINUX_RELEASE:-@RELEASE@}
COMMIT=@COMMIT@
SOURCE=https://github.com/EmanuelCatania/Mu-Linux
FILES=${MULINUX_FILES:-https://github.com/text433/mu95/releases/download/$RELEASE}
here=$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")" && pwd)
# The copy inside an installation always works on that installation.
if [ -f "$here/.env" ] && [ -f "$here/docker-compose.yml" ]; then DIR=$here
else DIR=${MULINUX_DIR:-$HOME/mulinux-test}; fi

say() { printf '\n== %s\n' "$*"; }
die() { printf '\nERROR: %s\n' "$*" >&2; exit 1; }
compose() { docker compose --project-directory "$DIR" -f "$DIR/docker-compose.yml" "$@"; }

show_url() {
  local url="" since
  since=$(docker inspect -f '{{.State.StartedAt}}' "$(compose ps -aq tunnel)")
  for _ in $(seq 1 30); do
    url=$(compose logs --no-log-prefix --since "$since" tunnel 2>&1 | grep -oE 'https://[a-z0-9-]+\.trycloudflare\.com' | grep -v '//api\.' | tail -1 || true)
    [ -n "$url" ] && break
    sleep 2
  done
  [ -n "$url" ] || die "No address yet. See: docker compose -p mulinux-test logs tunnel"
  cat <<TXT

Open on the phone (Chrome):  $url
  1. Create an account:      $url/register
  2. Play:                   $url/jugar/
Admin page:                  $url/admin   (admin / $(sed -n 's/^ADMIN_PASS=//p' "$DIR/.env"))
The address changes when the tunnel restarts; "bash $DIR/install.sh url" shows the new one.
TXT
}

command -v docker >/dev/null || die "Docker is not installed"
docker compose version >/dev/null 2>&1 || die "The docker compose plugin is missing"

case "${1:-install}" in
  install) ;;
  url|stop|remove) [ -f "$DIR/docker-compose.yml" ] || die "Nothing is installed in $DIR" ;;&
  url) show_url; exit ;;
  stop) compose stop; exit ;;
  remove) compose down -v; rm -rf "$DIR/web-client" "$DIR/build" "$DIR/source" "$DIR/.env" "$DIR/docker-compose.yml"
          echo "Removed."; exit ;;
  *) die "Unknown command: $1 (install, url, stop, remove)" ;;
esac

for tool in git curl tar python3 openssl; do command -v "$tool" >/dev/null || die "Missing tool: $tool"; done
mkdir -p "$DIR"
free=$(df -Pm "$DIR" | awk 'NR==2{print $4}')
[ -d "$DIR/web-client/game" ] || [ "$free" -ge 5000 ] || die "Needs about 5 GB of free disk, there are $free MB"

say "Downloading the client"
rm -rf "$DIR/build"; mkdir -p "$DIR/build"
curl -fsSL "$FILES/mulinux-web.tar.gz" | tar -xz -C "$DIR/build"
cp "$DIR/build/docker-compose.yml" "$DIR/docker-compose.yml"
cp "$DIR/build/install.sh" "$DIR/install.sh"

if [ "$(cat "$DIR/web-client/.commit" 2>/dev/null)" != "$COMMIT" ]; then
  say "Downloading the game files (about 400 MB)"
  rm -rf "$DIR/source"; git init -q "$DIR/source"
  git -C "$DIR/source" remote add origin "$SOURCE"
  git -C "$DIR/source" config core.sparseCheckout true
  printf '%s\n' /client/bin/Client/ /client/tools/web/ /client/src/platform/Web/touch/ > "$DIR/source/.git/info/sparse-checkout"
  git -C "$DIR/source" fetch -q --depth 1 --filter=blob:none origin "$COMMIT"
  git -C "$DIR/source" checkout -q FETCH_HEAD
  python3 "$DIR/source/client/tools/web/stage-site.py" "$DIR/build/web" "$DIR/source/client/bin/Client" "$DIR/web-client"
  rm -rf "$DIR/source"
  echo "$COMMIT" > "$DIR/web-client/.commit"
else
  # Same game files: only the client itself changed.
  python3 "$DIR/build/stage-build.py" "$DIR/build/web" "$DIR/web-client"
fi

if [ ! -f "$DIR/.env" ]; then
  ! docker volume inspect mulinux-test_mysql >/dev/null 2>&1 \
    || die "An older database exists, but its passwords ($DIR/.env) are gone. To start over: docker compose -p mulinux-test down -v"
  ( umask 077
    { echo "MYSQL_ROOT_PASSWORD=$(openssl rand -hex 16)"
      echo "DB_PASS=$(openssl rand -hex 8)"   # the server cuts passwords at 31 characters
      echo "SESSION_SECRET=$(openssl rand -hex 32)"
      echo "ADMIN_PASS=$(openssl rand -hex 6)"
      echo "MU_WEB_GATEWAY_KEY=$(openssl rand -hex 24)"; } > "$DIR/.env" )
fi

say "Starting"
compose pull -q
compose up -d
for _ in $(seq 1 60); do
  compose exec -T mu-web wget -q -O /dev/null http://127.0.0.1:8080/jugar/ 2>/dev/null && ok=1 && break
  sleep 2
done
[ "${ok:-}" = 1 ] || die "The web page did not start. See: docker compose -p mulinux-test logs mu-web"
# 55901 (DA5D): the game; 55990 and 55980 (DAB6, DAAC): accounts and characters,
# which open only when the database works.
ok=
for _ in $(seq 1 45); do
  open=$(compose exec -T mu-server sh -c 'grep " 0A " /proc/net/tcp' 2>/dev/null || true)
  case $open in *:DAB6*) case $open in *:DAAC*) case $open in *:DA5D*) ok=1; break ;; esac ;; esac ;; esac
  sleep 2
done
[ "$ok" = 1 ] || die "The game server did not start. See: docker compose -p mulinux-test exec mu-server sh -c 'tail /opt/mu/GameServer/LOG/*/*.txt'"
show_url
