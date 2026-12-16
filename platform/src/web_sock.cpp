// Browser sockets: one WebSocket per game socket, to a websockify proxy in front of the MU server.
// URL: Module.muSocketUrl(ip, port) if the page defines it, else ws(s)://<page host>/mu/<port>.
#ifdef __EMSCRIPTEN__
#include <windows.h>
#include <emscripten.h>
#include <errno.h>
#include <string.h>

EM_JS(void, mu_ws_init, (), {
    if (Module.muSockets) return;
    Module.muSockets = {};
});

EM_JS(int, mu_ws_open, (int fd, const char* ip, int port), {
    var host = UTF8ToString(ip);
    var url = Module.muSocketUrl ? Module.muSocketUrl(host, port)
        : ((location.protocol === 'https:' ? 'wss://' : 'ws://') + location.host + '/mu/' + port);
    var s = { rx: [], rxLen: 0, state: 0 };
    try {
        s.ws = new WebSocket(url);
    } catch (e) {
        console.log('MU socket error', url, e);
        return -1;
    }
    s.ws.binaryType = 'arraybuffer';
    s.ws.onopen = function() { s.state = 1; };
    s.ws.onclose = function() { s.state = 2; };
    s.ws.onerror = function() { s.state = 2; };
    s.ws.onmessage = function(ev) {
        var d = new Uint8Array(ev.data);
        s.rx.push(d);
        s.rxLen += d.length;
    };
    Module.muSockets[fd] = s;
    console.log('MU socket', fd, '->', url);
    return 0;
});

EM_JS(void, mu_ws_state, (int fd, int* avail, int* state), {
    var s = Module.muSockets[fd];
    HEAP32[avail >> 2] = s ? s.rxLen : 0;
    HEAP32[state >> 2] = s ? s.state : 2;
});

EM_JS(int, mu_ws_recv, (int fd, unsigned char* buf, int len), {
    var s = Module.muSockets[fd];
    if (!s) return -1;
    var n = 0;
    while (n < len && s.rx.length) {
        var c = s.rx[0];
        var k = Math.min(len - n, c.length);
        HEAPU8.set(c.subarray(0, k), buf + n);
        n += k;
        if (k === c.length) s.rx.shift(); else s.rx[0] = c.subarray(k);
    }
    s.rxLen -= n;
    return n;
});

EM_JS(int, mu_ws_send, (int fd, const unsigned char* buf, int len), {
    var s = Module.muSockets[fd];
    if (!s || s.state !== 1) return -1;
    s.ws.send(HEAPU8.slice(buf, buf + len));
    return len;
});

EM_JS(void, mu_ws_close, (int fd), {
    var s = Module.muSockets[fd];
    if (s) { try { s.ws.close(); } catch (e) {} delete Module.muSockets[fd]; }
});

static int g_nextFd = 100;

WINEXTERN int MuWebSocket(int, int, int) { mu_ws_init(); return g_nextFd++; }

WINEXTERN int MuWebConnect(int s, const struct sockaddr* addr, socklen_t)
{
    const struct sockaddr_in* in = (const struct sockaddr_in*)addr;
    const unsigned char* b = (const unsigned char*)&in->sin_addr.s_addr;
    char ip[32];
    snprintf(ip, sizeof(ip), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    if (mu_ws_open(s, ip, ntohs(in->sin_port)) != 0) { errno = ECONNREFUSED; return -1; }
    errno = EWOULDBLOCK;    // like a non-blocking Winsock connect: FD_WRITE comes once it is open
    return -1;
}

WINEXTERN ssize_t MuWebSend(int s, const void* buf, size_t len, int)
{
    int avail, state;
    mu_ws_state(s, &avail, &state);
    if (state == 0) { errno = EWOULDBLOCK; return -1; }
    if (state != 1) { errno = ENOTCONN; return -1; }
    return mu_ws_send(s, (const unsigned char*)buf, (int)len);
}

WINEXTERN ssize_t MuWebRecv(int s, void* buf, size_t len, int)
{
    int avail, state;
    mu_ws_state(s, &avail, &state);
    if (avail > 0) return mu_ws_recv(s, (unsigned char*)buf, (int)len);
    if (state == 2) return 0;
    errno = EWOULDBLOCK;
    return -1;
}

WINEXTERN int MuWebClose(int s) { mu_ws_close(s); return 0; }

// Names are not resolved in the browser: the proxy URL is built from the text itself.
WINEXTERN struct hostent* MuWebGetHostByName(const char*) { return NULL; }

WINEXTERN void MuSockPoll(int s, int* readable, int* writable, int* closed)
{
    int avail, state;
    mu_ws_state(s, &avail, &state);
    *readable = avail > 0;
    *writable = state == 1;
    *closed = state == 2 && avail == 0;
}
#endif
