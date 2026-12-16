#!/bin/bash
# Starts DataServer, JoinServer and GameServer from /srv (the MuServer folder, mounted).
set -e
SRV=/srv
[ -f "$SRV/GameServer/GameServer.exe" ] || { echo "MuServer folder not mounted at /srv"; exit 1; }
# Database connection: the mssql container, with the password from the environment.
sed -i "s#<Host>.*</Host>#<Host>${DB_HOST:-mssql}</Host>#; s#<Pass>.*</Pass>#<Pass>${DB_PASS}</Pass>#" "$SRV/EMU/config.xml"
# The EMU internal ports listen on all interfaces inside the container only.
ln -sfn "$SRV/Data" "$WINEPREFIX/dosdevices/m:"
mkdir -p "$SRV/GameServer/log"
rm -f /tmp/.X99-lock; Xvfb :99 -screen 0 1280x1024x24 >/dev/null 2>&1 &
sleep 2
echo "waiting for the database..."
for i in $(seq 1 60); do (echo > /dev/tcp/${DB_HOST:-mssql}/1433) 2>/dev/null && break; sleep 2; done 2>/dev/null || true
sleep 5
cd "$SRV/EMU"
wine DataServer.exe & sleep 6
wine JoinServer.exe & sleep 6
cd "$SRV/GameServer"
wine GameServer.exe 127.0.0.1 44470 127.0.0.1 55960 55901 &
echo "MU servers started"
wait
