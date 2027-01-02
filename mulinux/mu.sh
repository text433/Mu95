#!/usr/bin/env bash
# The command "mu" of the Mu-Linux test server. install.sh puts it in place.
#
#   mu            update to the newest version, or say that this is the newest
#   mu help       the other commands
#
# Everything else goes to install.sh of the installation: mu url, mu backup, mu stop ...
# The update itself is here and not there, so that it also works after a version
# that was made without it.
set -euo pipefail

DIR='@DIR@'
REPO=text433/mu95

die() { printf '\nERROR: %s\n' "$*" >&2; exit 1; }

# Everything in a function: bash has then read it whole when an update replaces this file.
main() {
  local list newest now url
  case "${1:-update}" in
    update) ;;
    help|-h|--help)
      cat <<'TXT'
mu                   update to the newest version
mu url               show the address and the admin password
mu backup            copy the accounts and characters now
mu restore [file]    go back to a copy; without a file it lists them
mu christmas on|off  the Christmas event
mu dragons on|off    the trader with the dragon sets
mu stop              stop the game ("mu" starts it again)
TXT
      return ;;
    *) exec bash "$DIR/install.sh" "$@" ;;
  esac

  # Only what is published and has all its files: a build can fail half way, and the
  # files of a new version arrive one after another.
  list=$(curl -fsSL -m 30 "https://api.github.com/repos/$REPO/releases?per_page=30") \
    || die "GitHub did not answer, so nothing was changed. Try again in a few minutes."
  newest=$(python3 -c '
import json, re, sys
need = {"install.sh", "mulinux-web.tar.gz", "caddy.gz"}
print(max((int(r["tag_name"][8:]) for r in json.load(sys.stdin)
           if not r["draft"] and re.fullmatch("mulinux-[0-9]+", r["tag_name"])
           and need <= {a["name"] for a in r["assets"] if a["state"] == "uploaded"}), default=""))' <<<"$list") \
    || die "The answer of GitHub was not understood, so nothing was changed."
  [ -n "$newest" ] || die "No published version was found, so nothing was changed."

  # Written only when an installation has ended well, so a broken one is repeated.
  now=$(sed -n 's/^mulinux-\([0-9]\{1,\}\)$/\1/p' "$DIR/.release" 2>/dev/null || true)
  if [ -n "$now" ] && [ "$now" -ge "$newest" ] && working; then
    echo "This is the newest version: $now."
    exec bash "$DIR/install.sh" url
  fi

  if [ "$now" = "$newest" ]; then echo "Starting version $now again"
  else echo "Updating: version ${now:-unknown} -> $newest"; fi
  url="https://github.com/$REPO/releases/download/mulinux-$newest/install.sh"
  curl -fsSL "$url" -o "$DIR/install.new.sh" || die "Version $newest was not downloaded, so nothing was changed."
  # In the folder of the installation, so that it works on this one.
  if bash "$DIR/install.new.sh"; then
    rm -f "$DIR/install.new.sh"
    echo "mulinux-$newest" > "$DIR/.release"
    printf '\nDone: version %s.\n' "$newest"
  else
    rm -f "$DIR/install.new.sh"
    die "Version $newest was not installed whole. What went wrong is above; \"mu\" tries again."
  fi
}

# Is the game running, or was it stopped?
working() {
  local service
  for service in mysql mu-server mu-web; do
    [ -n "$(docker ps -q --filter label=com.docker.compose.project=mulinux-test --filter "label=com.docker.compose.service=$service" 2>/dev/null)" ] || return 1
  done
}

main "$@"; exit
