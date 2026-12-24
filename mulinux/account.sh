#!/usr/bin/env bash
# Make a game account on the Mu-Linux test, or change its password.
#   account.sh [name] [password]      default: test test
set -euo pipefail
docker exec -w /app mulinux-test-mu-web-1 node -e '
const [u, p] = process.argv.slice(1), e = process.env, url = "http://127.0.0.1:8080";
const post = (path, body) => fetch(url + path, { method: "POST", redirect: "manual", body: new URLSearchParams(body) });
(async () => {
  if (!/^[a-zA-Z0-9]{4,10}$/.test(u) || !/^[a-zA-Z0-9]{4,10}$/.test(p)) throw new Error("name and password: 4-10 letters or digits");
  // The site wants 6 characters, so it makes the account and the password is set after.
  await post("/register", { account: u, password: "temporary1", confirm: "temporary1", email: u + "@example.com", name: u });
  const db = await require("mysql2/promise").createConnection({ host: e.DB_HOST, user: e.DB_USER, password: e.DB_PASS, database: e.DB_NAME });
  const hash = await require("./lib/account-password").make(p, true);
  await db.query("UPDATE MEMB_INFO SET memb__pwd = " + hash.sql + " WHERE memb___id = ?", [hash.value, u]);
  await db.end();
  if ((await post("/login", { account: u, password: p })).status !== 302) throw new Error("the account was not made");
  console.log("OK  account: " + u + "  password: " + p);
})().catch((x) => { console.error("ERROR: " + x.message); process.exit(1); });
' "${1:-test}" "${2:-test}"
