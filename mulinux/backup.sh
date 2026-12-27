#!/bin/bash
# Runs in the "backup" container: copies of the database and of the server's data.
#   backup.sh                  one copy a day, for as long as it runs; keeps the last 14
#   backup.sh now              one more copy at once; keeps the last 10 of these
#   backup.sh restore <file>   puts the database and the data of a copy back
set -uo pipefail
umask 077
cd /backups || exit 1
sql=(-h mysql -u root)

# copy <kind>: prints the name of the copy, which appears only once it is whole.
copy() {
  local name work
  name="mu-$1-$(date +%Y-%m-%d-%H%M%S).tar"
  work=$(mktemp -d ./.part-XXXXXX) || return 1
  if mysqldump "${sql[@]}" --single-transaction --routines --triggers --set-gtid-purged=OFF \
      --databases MuOnline97 | gzip > "$work/database.sql.gz" \
    && [[ $(gzip -dc "$work/database.sql.gz" | tail -n 1) == *"Dump completed"* ]] \
    && tar -czf "$work/data.tar.gz" -C /data . \
    && tar -cf "$work/copy" -C "$work" database.sql.gz data.tar.gz && sync "$work/copy" \
    && mv "$work/copy" "$name"
  then rm -rf "$work"; echo "$name"
  else rm -rf "$work"; echo "The copy failed" >&2; return 1; fi
}

# keep <kind> <count>: deletes the oldest copies of a kind.
keep() {
  local old
  for old in $(ls -1 "mu-$1-"*.tar 2>/dev/null | sort -r | tail -n +$(($2 + 1))); do rm -f -- "$old"; done
}

restore() {
  local work status=1
  work=$(mktemp -d ./.part-XXXXXX) || return 1
  # Everything is checked before anything is changed.
  if [ -w /data ] && tar -xf "$1" -C "$work" && gzip -t "$work/database.sql.gz" && gzip -t "$work/data.tar.gz" \
    && gzip -dc "$work/database.sql.gz" | mysql "${sql[@]}" \
    && find /data -mindepth 1 -delete && tar -xzf "$work/data.tar.gz" -C /data
  then status=0; fi
  rm -rf "$work"; return $status
}

case "${1:-}" in
  now) copy now && keep now 10 ;;
  restore) restore "$2" ;;
  "")
    rm -rf ./.part-*   # of a copy that was cut short
    while true; do
      compgen -G "mu-daily-$(date +%Y-%m-%d)-*.tar" >/dev/null || { copy daily && keep daily 14; }
      sleep 600
    done ;;
  *) echo "Unknown command: $1" >&2; exit 2 ;;
esac
