#!/bin/bash
# Creates the MU database once (runs in the mssql image, which has sqlcmd).
S="/opt/mssql-tools18/bin/sqlcmd -S mssql -U sa -P $SA_PASS -C"
for i in $(seq 1 60); do $S -Q "select 1" >/dev/null 2>&1 && break; echo "waiting for SQL Server..."; sleep 3; done
if $S -h -1 -Q "set nocount on; select name from sys.databases where name='MuOnline_GS09640'" | grep -q MuOnline; then
  echo "database already exists"; exit 0
fi
D=/db
sed "s/CHANGE_ME/$DB_PASS/g" $D/create_database.sql > /tmp/create_database.sql
$S -i /tmp/create_database.sql && \
$S -d MuOnline_GS09640 -i $D/schema.sql && \
$S -d MuOnline_GS09640 -i $D/events.sql && \
$S -i $D/create_account.sql && echo "database created (account test / test)"
