# MU 0.97d server (GDAcode MuServer: DataServer, JoinServer, GameServer) under Wine.
# The database driver "SQL Server" that the EMU asks ODBC for is FreeTDS here.
ARG BASE=ubuntu:24.04
FROM ${BASE}
ENV DEBIAN_FRONTEND=noninteractive
RUN dpkg --add-architecture i386 && apt-get update && \
    apt-get install -y --no-install-recommends wine wine32:i386 wine64 unixodbc:i386 tdsodbc:i386 xvfb xauth && \
    rm -rf /var/lib/apt/lists/*
RUN printf '[SQL Server]\nDescription=FreeTDS\nDriver=/usr/lib/i386-linux-gnu/odbc/libtdsodbc.so\n' > /etc/odbcinst.ini && \
    printf '[global]\n\ttds version = 7.4\n\tport = 1433\n\tclient charset = UTF-8\n' > /etc/freetds/freetds.conf
ENV WINEPREFIX=/wine WINEDEBUG=-all WINEARCH=win64 DISPLAY=:99 TDSPORT=1433
COPY overrides.reg /overrides.reg
# Wine's own zlib1.dll replaces the one next to the EMU exes and libxml2 crashes reading config.xml: use theirs.
RUN (Xvfb :99 >/dev/null 2>&1 &) && sleep 2 && wineboot -i && wine regedit /S 'Z:\overrides.reg' && \
    wineserver -w && test -d /wine/dosdevices && rm -f /tmp/.X99-lock
COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh
EXPOSE 55901
ENTRYPOINT ["/entrypoint.sh"]
