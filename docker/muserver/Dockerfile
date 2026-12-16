# MU 0.97d server (GDAcode MuServer: DataServer, JoinServer, GameServer) under 32-bit Wine.
# The database driver "SQL Server" that the EMU asks ODBC for is FreeTDS here.
ARG BASE=ubuntu:24.04
FROM ${BASE}
ENV DEBIAN_FRONTEND=noninteractive WINEPREFIX=/wine WINEARCH=win32 WINEDEBUG=-all DISPLAY=:99 TDSPORT=1433
COPY overrides.reg /
# One layer: packages, Wine prefix, then the prefix DLLs (copies of Wine's own) become hard links
# to /usr/lib/wine, which keeps the image about 1 GB smaller.
RUN dpkg --add-architecture i386 && apt-get update && \
    apt-get install -y --no-install-recommends wine wine32:i386 unixodbc:i386 tdsodbc:i386 xvfb xauth && \
    rm -rf /var/lib/apt/lists/* /usr/share/doc /usr/share/man && \
    printf '[SQL Server]\nDescription=FreeTDS\nDriver=/usr/lib/i386-linux-gnu/odbc/libtdsodbc.so\n' > /etc/odbcinst.ini && \
    printf '[global]\n\ttds version = 7.4\n\tport = 1433\n\tclient charset = UTF-8\n' > /etc/freetds/freetds.conf && \
    (Xvfb :99 >/dev/null 2>&1 &) && sleep 2 && wineboot -i && wine regedit /S 'Z:\overrides.reg' && \
    wineserver -w && test -d /wine/dosdevices && rm -f /tmp/.X99-lock && \
    W=/usr/lib/i386-linux-gnu/wine/i386-windows && \
    find /wine/drive_c/windows -type f | while read -r f; do \
      s="$W/$(basename "$f")"; [ -f "$s" ] && cmp -s "$f" "$s" && ln -f "$s" "$f"; done; \
    du -sh /wine
COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh
EXPOSE 55901
ENTRYPOINT ["/entrypoint.sh"]
