// Game files for the browser build (platform/src/web_fs.cpp asks for them one by one).
// - Kept in IndexedDB: the next visit reads them from the phone instead of the network.
// - At page load the files the login screen needs (data/boot.txt) download 8 at a time,
//   then those of the character screen and Lorencia (data/world.txt).
// - A new data/files.txt on the server (other Last-Modified or size) drops the stored copies.
var MuData = (function () {
  var DB = 'mu95', ST = 'files', dbp = null, ver = '', pending = new Map();
  var prog = { done: 0, total: 0, bytes: 0, cached: 0 };
  function enc(p) {   // same escaping as UrlEncode in web_fs.cpp
    return p.replace(/[^A-Za-z0-9\/._\-()]/g, function (c) {
      return Array.from(new TextEncoder().encode(c)).map(function (b) {
        return '%' + b.toString(16).toUpperCase().padStart(2, '0'); }).join('');
    });
  }
  function db() {
    if (!dbp) dbp = new Promise(function (res) {
      try {
        var r = indexedDB.open(DB, 1);
        r.onupgradeneeded = function () { r.result.createObjectStore(ST); };
        r.onsuccess = function () { res(r.result); };
        r.onerror = function () { res(null); };
      } catch (e) { res(null); }
    });
    return dbp;
  }
  function idb(mode, fn) {
    return db().then(function (d) {
      if (!d) return null;
      return new Promise(function (res) {
        try {
          var q = fn(d.transaction(ST, mode).objectStore(ST));
          q.onsuccess = function () { res(q.result || null); };
          q.onerror = function () { res(null); };
        } catch (e) { res(null); }
      });
    });
  }
  async function net(url) {
    for (var i = 0; i < 4; i++) {
      try {
        var r = await fetch(url);
        if (r.ok) return new Uint8Array(await r.arrayBuffer());
        if (r.status === 404) return null;
      } catch (e) {}
      await new Promise(function (s) { setTimeout(s, 500 * (i + 1)); });
    }
    return null;
  }
  async function load(url) {
    var key = ver + '|' + url;
    var v = await idb('readonly', function (s) { return s.get(key); });
    if (v) { prog.cached++; return new Uint8Array(v); }
    v = await net(url);
    if (v) prog.bytes += v.length;
    if (v) idb('readwrite', function (s) { return s.put(v.buffer, key); });
    return v;
  }
  async function start() {
    var r = await fetch('data/files.txt', { cache: 'no-store' });
    if (!r.ok) return null;
    var txt = new Uint8Array(await r.arrayBuffer());
    ver = (r.headers.get('last-modified') || '') + ':' + txt.length;
    // Copies of an older data version go away.
    db().then(function (d) {
      if (!d) return;
      try {
        var c = d.transaction(ST, 'readwrite').objectStore(ST).openCursor();
        c.onsuccess = function () {
          var cur = c.result; if (!cur) return;
          if (String(cur.key).indexOf(ver + '|') !== 0) cur.delete();
          cur.continue();
        };
      } catch (e) {}
    });
    async function list(name) {
      try { var b = await fetch('data/' + name, { cache: 'no-store' }); if (b.ok) return (await b.text()).split('\n').filter(Boolean); } catch (e) {}
      return [];
    }
    // First the login screen, then the character screen and Lorencia (world.txt) in the background.
    var boot = await list('boot.txt'), world = await list('world.txt');
    var all = boot.concat(world), i = 0;
    prog.total = boot.length; prog.worldTotal = world.length; prog.worldDone = 0;
    function worker() {
      while (i < all.length) {
        var first = i < boot.length, u = 'data/' + enc(all[i++]);
        if (pending.has(u)) continue;
        var p = load(u);
        pending.set(u, p);
        var done = function () { if (first) prog.done++; else prog.worldDone++; return worker(); };
        return p.then(done, done);
      }
    }
    for (var w = 0; w < 8; w++) worker();
    return txt;
  }
  var ready = start();
  return {
    progress: function () { return prog; },
    ready: ready,
    get: function (url) {
      if (url === 'data/files.txt') return ready;
      var p = pending.get(url);
      if (p) { pending.delete(url); return p; }
      return load(url);
    }
  };
})();
