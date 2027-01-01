#!/usr/bin/env bash
# Mu-Linux 0.97k test on a Linux server with Docker. Installs into ~/mulinux-test
# and touches nothing else but the command "mu", which later updates it (see mu.sh).
# Run it again to update or to see the address again.
#
#   bash install.sh          install or update, then print the address
#   bash install.sh url      print the current address
#   bash install.sh address  give it a permanent address (needs ports 80 and 443)
#   bash install.sh address name.duckdns.org 9090
#                            the same on another port (asks for the DuckDNS token)
#   bash install.sh dragons on
#                            add a trader with new dragon sets ("off", as it is from the start,
#                            takes him away: the game's own items only)
#   bash install.sh christmas off
#                            end the Christmas event of Lorencia: Santa Claus, the gnome hats of the
#                            monsters, the lights ("on", as it is from the start, brings it back)
#   bash install.sh backup   copy the accounts, characters and server data now (a copy is also
#                            made every day and before every update, in ~/mulinux-test/backups)
#   bash install.sh restore [file]
#                            go back to a copy; without a file it lists them
#   bash install.sh stop     stop it (accounts and characters are kept)
#   bash install.sh remove   delete it, with its accounts and characters (the copies stay)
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
setting() { sed -n "s/^$1=//p" "$DIR/.env" 2>/dev/null | tail -1; }
compose() {
  local files=(-f "$DIR/docker-compose.yml")
  if [ -n "$(setting PORT)" ]; then files+=(-f "$DIR/docker-compose.port.yml")
  elif [ -n "$(setting ADDRESS)" ]; then files+=(-f "$DIR/docker-compose.address.yml"); fi
  docker compose --project-directory "$DIR" "${files[@]}" "$@"
}
start() {
  if [ -n "$(setting ADDRESS)" ]; then
    compose up -d --scale tunnel=0
    compose restart caddy >/dev/null 2>&1   # reads a changed Caddyfile
  else compose up -d; fi
}

running() { [ -n "$(compose ps -q --status running "$1" 2>/dev/null)" ]; }
# The players leave first, so that the game server saves them.
players_out() { if running mu-web; then compose stop mu-web >/dev/null 2>&1 && sleep 5; fi; }
# Prints the path of the new copy. A container of its own, so that it also works
# while an older installation without the backup service is being updated.
backup() {
  local name
  mkdir -p "$DIR/backups" && chmod 700 "$DIR/backups"
  name=$(COMPOSE_PROGRESS=quiet compose run --rm -T --no-deps backup now) && [ -n "$name" ] && echo "$DIR/backups/$name"
}
restore() {
  local file=${1##*/} before
  [ -f "$DIR/backups/$file" ] || die "There is no $DIR/backups/$file"
  running mysql || die "The database is not running. Start it first: bash $DIR/install.sh"
  players_out
  before=$(backup) || { compose start mu-web >/dev/null 2>&1; die "Nothing was changed: the present state could not be copied first"; }
  compose stop mu-server >/dev/null 2>&1
  if ! COMPOSE_PROGRESS=quiet compose run --rm -T --no-deps backup restore "$file"; then
    start >/dev/null 2>&1 || true
    die "The copy was not put back whole. The state before it is in $before"
  fi
  start && server_ready || die "The game server did not start. The state before is in $before"
  echo "Back to $file. The state before that is in $before"
}

# Who listens on the given TCP ports, if anyone.
users_of() {
  local p
  for p in "$@"; do
    docker ps --filter "publish=$p" --format "  port $p: container {{.Names}}"
    ss -ltnp 2>/dev/null | grep -E ":$p " | grep -v docker-proxy | sed "s/^/  /" || true
  done
}

# A permanent address: a name that points at this server, and Caddy for HTTPS.
set_address() {
  local name=${1:-} port=${2:-} token="" ip busy
  local ports=(80 443)
  [ -f "$DIR/docker-compose.port.yml" ] || die "Update first: run the newest install.sh"
  if [ -z "$name" ]; then
    ip=$(python3 -c 'import ipaddress,socket
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.connect(("1.1.1.1", 53)); a = s.getsockname()[0]
print(a if ipaddress.ip_address(a).is_global else "")')
    [ -n "$ip" ] || die "This server does not know its public address. Give a name: install.sh address name.duckdns.org 9090"
    name="${ip//./-}.sslip.io"
  fi
  [[ "$name" == *.* ]] || name="$name.duckdns.org"
  [[ "$name" =~ ^[A-Za-z0-9.-]+$ ]] || die "Give only the name, such as mymu.duckdns.org"
  if [ -n "$port" ]; then
    [[ "$port" =~ ^[0-9]+$ ]] || die "The port must be a number"
    [[ "$name" == *.duckdns.org ]] || die "Another port needs a duckdns.org name"
    ports=("$port")
  fi

  # Our own Caddy may hold the ports already; it is put back if this fails.
  busy=$(users_of "${ports[@]}" | grep -v ' mulinux-test-caddy-1$' || true)
  [ -z "$busy" ] || die "Nothing was changed: port ${ports[*]} must be free, but this uses it:
$busy"

  if [[ "$name" == *.duckdns.org ]]; then
    token=${DUCKDNS_TOKEN:-$(setting DUCKDNS_TOKEN)}
    [ -n "$token" ] || { read -rsp "Paste the token from duckdns.org (it stays hidden) and press Enter: " token; echo; }
    token=${token//[[:space:]]/}
    [[ "$token" =~ ^[0-9a-fA-F-]{36}$ ]] || die "That is not a DuckDNS token (36 characters, like 1234abcd-12ab-...)"
    # Through stdin, so that the token is not in the process list.
    [ "$(printf 'url = "https://www.duckdns.org/update?domains=%s&token=%s&ip="\n' "${name%.duckdns.org}" "$token" | curl -fsS -K -)" = OK ] \
      || die "DuckDNS did not accept the name or the token"
  fi
  if [ -n "$port" ] && [ ! -x "$DIR/caddy" ]; then
    curl -fsSL "$FILES/caddy.gz" | gunzip > "$DIR/caddy.new"; chmod 755 "$DIR/caddy.new"; mv "$DIR/caddy.new" "$DIR/caddy"
  fi

  cp -p "$DIR/.env" "$DIR/.env.old"
  sed -i '/^\(ADDRESS\|PORT\|DUCKDNS_TOKEN\)=/d' "$DIR/.env"
  echo "ADDRESS=$name${port:+:$port}" >> "$DIR/.env"
  [ -z "$port" ] || echo "PORT=$port" >> "$DIR/.env"
  [ -z "$token" ] || echo "DUCKDNS_TOKEN=$token" >> "$DIR/.env"
  name=$(setting ADDRESS)
  say "Getting a certificate for $name (up to 5 minutes)"
  # The temporary address keeps working until the new one does.
  compose up -d caddy && compose restart caddy >/dev/null 2>&1 || true
  for _ in $(seq 1 100); do
    [ -n "$(compose ps -q --status running caddy)" ] || break
    if curl -fsS -m 10 -o /dev/null "https://$name/jugar/" 2>/dev/null; then
      rm -f "$DIR/.env.old"
      compose stop tunnel >/dev/null 2>&1; show_url; return
    fi
    sleep 3
  done
  compose logs --no-log-prefix --tail 15 caddy | grep -iE 'error|problem' | tail -4 >&2 || true
  compose rm -sf caddy >/dev/null 2>&1; mv "$DIR/.env.old" "$DIR/.env"; start >/dev/null 2>&1 || true
  die "https://$name did not start, so the old address stays. Is port ${ports[*]} open from the internet?"
}

show_url() {
  local url="" since
  if [ -n "$(setting ADDRESS)" ]; then
    print_url "https://$(setting ADDRESS)" "This address is permanent."
    return
  fi
  since=$(docker inspect -f '{{.State.StartedAt}}' "$(compose ps -aq tunnel)")
  for _ in $(seq 1 30); do
    url=$(compose logs --no-log-prefix --since "$since" tunnel 2>&1 | grep -oE 'https://[a-z0-9-]+\.trycloudflare\.com' | grep -v '//api\.' | tail -1 || true)
    [ -n "$url" ] && break
    sleep 2
  done
  [ -n "$url" ] || die "No address yet. See: docker compose -p mulinux-test logs tunnel"
  print_url "$url" "The address changes when the tunnel restarts; \"bash $DIR/install.sh url\" shows the new one."
}

print_url() {
  local url=$1
  cat <<TXT

Open on the phone (Chrome):  $url
  1. Create an account:      $url/register
  2. Play:                   $url/jugar/
Admin page:                  $url/admin   (admin / $(setting ADMIN_PASS))
$2
TXT
}

# 55901 (DA5D): the game; 55990 and 55980 (DAB6, DAAC): accounts and characters,
# which open only when the database works.
server_ready() {
  local open
  for _ in $(seq 1 45); do
    open=$(compose exec -T mu-server sh -c 'grep " 0A " /proc/net/tcp' 2>/dev/null || true)
    case $open in *:DAB6*) case $open in *:DAAC*) case $open in *:DA5D*) return 0 ;; esac ;; esac ;; esac
    sleep 2
  done
  return 1
}

# The dragon sets are new rows in the data of the server, beside the game's own.
# "on" or "off" is about the trader who sells them; sets already bought stay.
# Where they never were, "off" leaves the data of the server as it is.
# The files as they were before the first time are kept in dragons-before.tar.
# Restarts the server only when something changed. Without -e here (it runs in
# an "if"), so each step says what happens when it fails.
dragons() {
  local work="$DIR/build/data" data=/opt/mu/Data changed file
  local files=(Item/Item.txt Items/12-wings.toml Monster/Monster.txt Maps/00-Lorencia/Spawns.toml ShopManager.txt)
  local shop="Shop/040 - Dragon Trader.txt"
  rm -rf "$work"; mkdir -p "$work/Shop" || return 1
  compose exec -T mu-server tar -c -C $data "${files[@]}" > "$work.tar" && tar -x -C "$work" -f "$work.tar" || return 1
  compose exec -T mu-server cat "$data/$shop" > "$work/$shop" 2>/dev/null || rm -f "$work/$shop"
  python3 "$DIR/build/dragon-items.py" "$work" "$1" > "$work.changed" || return 1
  [ -s "$work.changed" ] || return 0
  [ -f "$DIR/dragons-before.tar" ] || cp "$work.tar" "$DIR/dragons-before.tar" || return 1
  changed=("${files[@]}")
  if [ -f "$work/$shop" ]; then changed+=("$shop")
  else compose exec -T mu-server rm -f "$data/$shop" || return 1; fi
  if ! tar -c --owner=0 --group=0 -C "$work" "${changed[@]}" | compose exec -T mu-server tar -x -C $data \
    || ! compose exec -T mu-server mu-data validate $data > "$work.log" 2>&1; then
    compose exec -T mu-server tar -x -C $data < "$work.tar"
    compose exec -T mu-server rm -f "$data/$shop"
    grep -vE '^ *(OK|mapa) ' "$work.log" 2>/dev/null | tail -5 >&2
    return 1
  fi
  players_out
  compose restart mu-server >/dev/null 2>&1; compose start mu-web >/dev/null 2>&1
  server_ready
}

# The Christmas event: christmas on|off. Works like dragons() above; the files
# as they were are kept in christmas-before.tar.
christmas() {
  local work="$DIR/build/christmas-data" data=/opt/mu/Data changed file
  local files=(Item/Item.txt Items/14-potions.toml Monster/Monster.txt Custom/Encoder/CustomMonster.txt
    Maps/00-Lorencia/Spawns.toml ChaosMix/Npcs.toml ChaosMix/Recipes.toml)
  local drops=Maps/00-Lorencia/Drops.toml had=
  rm -rf "$work"; mkdir -p "$work" || return 1
  if compose exec -T mu-server test -f "$data/$drops"; then had=1; files+=("$drops"); fi
  compose exec -T mu-server tar -c -C $data "${files[@]}" > "$work.tar" && tar -x -C "$work" -f "$work.tar" || return 1
  python3 "$DIR/build/christmas.py" "$work" "$1" > "$work.changed" || return 1
  [ -s "$work.changed" ] || return 0
  [ -f "$DIR/christmas-before.tar" ] || cp "$work.tar" "$DIR/christmas-before.tar" || return 1
  changed=()
  for file in "${files[@]}"; do [ ! -f "$work/$file" ] || changed+=("$file"); done
  if [ -z "$had" ] && [ -f "$work/$drops" ]; then changed+=("$drops"); fi
  if [ ! -f "$work/$drops" ]; then compose exec -T mu-server rm -f "$data/$drops" || return 1; fi
  if ! tar -c --owner=0 --group=0 -C "$work" "${changed[@]}" | compose exec -T mu-server tar -x -C $data \
    || ! compose exec -T mu-server mu-data validate $data > "$work.log" 2>&1; then
    [ -n "$had" ] || compose exec -T mu-server rm -f "$data/$drops"
    compose exec -T mu-server tar -x -C $data < "$work.tar"
    grep -vE '^ *(OK|mapa) ' "$work.log" 2>/dev/null | tail -5 >&2
    return 1
  fi
  players_out
  compose restart mu-server >/dev/null 2>&1; compose start mu-web >/dev/null 2>&1
  server_ready
}
# The setting is "off" or the year the event was turned on. The page knows it too: with
# a new year there, winter in Lorencia comes on by itself once, and goes with the event.
season() {
  local year=$1
  [ "$year" != off ] || year=0
  sed -i -E "s#(<script id=\"?christmas\"? type=\"?application/json\"?>)[0-9]*<#\1$year<#" "$DIR/web-client/main.html"
}

# Latvian and Russian texts of the server, and the quests with their two captains.
# Works like dragons() above; the files as they were are kept in languages-before.tar.
languages() {
  local work="$DIR/build/lang-data" data=/opt/mu/Data
  local files=(Quest Monster/Monster.txt Maps/00-Lorencia/Spawns.toml Maps/02-Devias/Spawns.toml
    Items/14-potions.toml Message_Spn.txt Message_Por.txt Text)
  rm -rf "$work" "$work.old"; mkdir -p "$work" "$work.old" || return 1
  compose exec -T mu-server tar -c -C $data "${files[@]}" > "$work.tar" \
    && tar -x -C "$work" -f "$work.tar" && tar -x -C "$work.old" -f "$work.tar" || return 1
  python3 "$DIR/build/lang.py" server "$work" || return 1
  ! diff -rq "$work.old" "$work" >/dev/null || return 0
  [ -f "$DIR/languages-before.tar" ] || cp "$work.tar" "$DIR/languages-before.tar" || return 1
  if ! tar -c --owner=0 --group=0 -C "$work" "${files[@]}" | compose exec -T mu-server tar -x -C $data \
    || ! compose exec -T mu-server mu-data validate $data > "$work.log" 2>&1; then
    compose exec -T mu-server tar -x -C $data < "$work.tar"
    grep -vE '^ *(OK|mapa) ' "$work.log" 2>/dev/null | tail -5 >&2
    return 1
  fi
  players_out
  compose restart mu-server >/dev/null 2>&1; compose start mu-web >/dev/null 2>&1
  server_ready
}

# The command "mu": for everyone if that folder can be written, else for this user.
# A "mu" that is not ours stays as it is.
MU_MARK='The command "mu" of the Mu-Linux test server'
mu_command() {
  local bin=/usr/local/bin other
  [ -w "$bin" ] || { bin=$HOME/.local/bin; mkdir -p "$bin" || return 1; }
  other=$(type -P mu || true)
  [ -n "$other" ] || other=$bin/mu
  if [ -e "$other" ] && ! grep -qF "$MU_MARK" "$other"; then
    echo "Another program is already called mu ($other), so the short command was not added." >&2; return
  fi
  sed "s|@DIR@|$DIR|" "$DIR/build/mu.sh" > "$bin/.mu.new" && chmod 755 "$bin/.mu.new" && mv "$bin/.mu.new" "$bin/mu" || return 1
  echo
  case ":$PATH:" in
    *":$bin:"*) echo "From now on, to update, type only:  mu" ;;
    *) echo "From now on, to update, type only:  $bin/mu   (after the next login just: mu)" ;;
  esac
}

command -v docker >/dev/null || die "Docker is not installed"
docker compose version >/dev/null 2>&1 || die "The docker compose plugin is missing"

case "${1:-install}" in
  install) ;;
  url|stop|remove|address|dragons|christmas|backup|restore) [ -f "$DIR/docker-compose.yml" ] || die "Nothing is installed in $DIR" ;;&
  url) show_url; exit ;;
  address) set_address "${2:-}" "${3:-}"; exit ;;
  dragons)
    case "${2:-}" in on|off) ;; *) die "Say: install.sh dragons on, or: install.sh dragons off" ;; esac
    [ -f "$DIR/build/dragon-items.py" ] || die "Update first: run the newest install.sh"
    if dragons "$2"; then
      sed -i '/^DRAGONS=/d' "$DIR/.env"; echo "DRAGONS=$2" >> "$DIR/.env"
      echo "The dragon trader is $2."
    else die "The dragon trader was not changed"; fi
    exit ;;
  christmas)
    case "${2:-}" in on) year=$(setting CHRISTMAS); case $year in ''|off) year=$(date +%Y) ;; esac ;;
      off) year=off ;; *) die "Say: install.sh christmas on, or: install.sh christmas off" ;; esac
    [ -f "$DIR/build/christmas.py" ] || die "Update first: run the newest install.sh"
    if christmas "$2"; then
      sed -i '/^CHRISTMAS=/d' "$DIR/.env"; echo "CHRISTMAS=$year" >> "$DIR/.env"
      season "$year"
      echo "The Christmas event is $2."
    else die "The Christmas event was not changed"; fi
    exit ;;
  backup) name=$(backup) || die "The copy was not made"; echo "$name"; exit ;;
  restore)
    if [ -n "${2:-}" ]; then restore "$2"
    else ls -lh "$DIR/backups" 2>/dev/null | awk '/\.tar$/ {print "  " $NF "  " $5}'
         echo "To go back to one: bash $DIR/install.sh restore <file>"; fi
    exit ;;
  stop) compose stop; exit ;;
  remove) compose down -v; rm -rf "$DIR/web-client" "$DIR/site" "$DIR/build" "$DIR/source" "$DIR/.env" "$DIR/docker-compose.yml" \
            "$DIR/docker-compose.address.yml" "$DIR/Caddyfile" \
            "$DIR/docker-compose.port.yml" "$DIR/Caddyfile.port" "$DIR/caddy" \
            "$DIR/dragons-before.tar" "$DIR/languages-before.tar" "$DIR/christmas-before.tar" "$DIR/backup.sh" "$DIR/.env.old" "$DIR/.release"
          for file in /usr/local/bin/mu "$HOME/.local/bin/mu"; do
            if grep -qsF "DIR='$DIR'" "$file"; then rm -f "$file"; fi
          done
          echo "Removed. The copies of the accounts stay in $DIR/backups."; exit ;;
  *) die "Unknown command: $1 (install, url, address, dragons, christmas, backup, restore, stop, remove)" ;;
esac

for tool in git curl tar python3 openssl; do command -v "$tool" >/dev/null || die "Missing tool: $tool"; done
mkdir -p "$DIR"
free=$(df -Pm "$DIR" | awk 'NR==2{print $4}')
[ -d "$DIR/web-client/game" ] || [ "$free" -ge 5000 ] || die "Needs about 5 GB of free disk, there are $free MB"

say "Downloading the client"
# The old one goes only when the new one is here whole.
rm -rf "$DIR/build.new"; mkdir -p "$DIR/build.new"
curl -fsSL "$FILES/mulinux-web.tar.gz" | tar -xz -C "$DIR/build.new"
rm -rf "$DIR/build"; mv "$DIR/build.new" "$DIR/build"
cp "$DIR/build/docker-compose.yml" "$DIR/build/backup.sh" "$DIR/build/docker-compose."{address,port}.yml "$DIR/build/"Caddyfile{,.port} "$DIR/"
mkdir -p "$DIR/site"; cp "$DIR/build/site/"* "$DIR/site/"
mv "$DIR/build/install.sh" "$DIR/install.sh"   # not cp: this may be the script that is running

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
fi
if [ -f "$DIR/.env" ] && running mysql; then
  say "Copying the accounts and characters"
  players_out
  backup || { compose start mu-web >/dev/null 2>&1; die "The copy was not made, so nothing was updated"; }
fi
# The client build, the dragon interface and the phone icon.
python3 "$DIR/build/stage-build.py" "$DIR/build/web" "$DIR/web-client"
python3 "$DIR/build/stage-ui.py" "$DIR/build/ui" "$DIR/web-client"
mkdir -p "$DIR/web-client/app"; cp "$DIR/build/app/"* "$DIR/web-client/app/"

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
mkdir -p "$DIR/backups"; chmod 700 "$DIR/backups"
start
for _ in $(seq 1 60); do
  compose exec -T mu-web wget -q -O /dev/null http://127.0.0.1:8080/jugar/ 2>/dev/null && ok=1 && break
  sleep 2
done
[ "${ok:-}" = 1 ] || die "The web page did not start. See: docker compose -p mulinux-test logs mu-web"
server_ready || die "The game server did not start. See: docker compose -p mulinux-test exec mu-server sh -c 'tail /opt/mu/GameServer/LOG/*/*.txt'"
# The site starts in Spanish. English, unless its settings were already chosen on the admin page.
# shellcheck disable=SC2016   # the password is known inside the container
compose exec -T mysql sh -c 'MYSQL_PWD=$MYSQL_ROOT_PASSWORD mysql -u root MuOnline97 -e "UPDATE web_site_settings SET language = \"en\" WHERE setup_complete = 0"' \
  || echo "The language of the site was not changed; everything else works." >&2
dragons=$(setting DRAGONS)
if ! dragons "${dragons:-off}"; then echo "The dragon trader was not changed; the game works all the same." >&2
elif [ "$dragons" = on ]; then echo "The dragon trader is on."; fi
year=$(setting CHRISTMAS)
[ -n "$year" ] || { year=$(date +%Y); echo "CHRISTMAS=$year" >> "$DIR/.env"; }
if [ "$year" = off ]; then event=off; else event=on; fi
if ! christmas $event; then echo "The Christmas event was not changed; the game works all the same." >&2
else
  season "$year"
  [ "$event" = off ] || echo "The Christmas event is on. To end it: bash $DIR/install.sh christmas off"
fi
languages || echo "The quests and the Latvian and Russian texts of the server were not added; the game works all the same." >&2
echo "$RELEASE" > "$DIR/.release"
mu_command || echo "The short command mu was not added; the game works all the same." >&2
show_url
