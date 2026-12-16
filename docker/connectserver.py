"""Minimal MU 0.97d ConnectServer (replaces EMU ConnectServer.exe, whose sockets break under Wine).

Clients (APK, PC or the web client through the bridge) connect to TCP 44405, get the server list
and the GameServer address. Protocol as in Source/MuServer/servers/spider-emu/ConnectServer (GProtocol.cpp).
  MU_SERVERS  "code:ip:port,..."   ip = the address the clients use to reach the GameServer
  CS_PORT     default 44405
  MU_WELCOME  text shown on the login screen ("" = none)
"""
import asyncio, os, struct

SERVERS = {}
for item in os.environ.get("MU_SERVERS", "0:127.0.0.1:55901").split(","):
    if item.strip():
        code, ip, port = item.strip().split(":")
        SERVERS[int(code)] = (ip, int(port))
PORT = int(os.environ.get("CS_PORT", "44405"))
WELCOME = os.environ.get("MU_WELCOME", "Welcome to MU 95")
IDLE = 60


def notice(text):
    body = bytes([1]) + text.encode("latin-1", "replace")[:250] + b"\0"
    return bytes([0xC1, 3 + len(body), 0x0D]) + body


def server_list():
    body = bytes([0xF4, 0x02, len(SERVERS)])
    for code in sorted(SERVERS):
        body += struct.pack("<HBB", code, 0, 0xCC)
    size = 3 + len(body)
    return bytes([0xC2, size >> 8, size & 0xFF]) + body


def server_info(code):
    ip, port = SERVERS[code]
    return bytes([0xC1, 0x16, 0xF4, 0x03]) + ip.encode()[:15].ljust(16, b"\0") + struct.pack("<H", port)


async def client(reader, writer):
    peer = writer.get_extra_info("peername")
    writer.write(bytes([0xC1, 0x04, 0x00, 0x01]))
    await writer.drain()
    try:
        while True:
            head = await asyncio.wait_for(reader.readexactly(2), IDLE)
            if head[0] == 0xC1:
                size = head[1]
            elif head[0] == 0xC2:
                size = ((head[1] << 8) | (await reader.readexactly(1))[0])
                head += b"\0"
            else:
                break
            if size < len(head) or size > 1024:
                break
            pkt = head + await reader.readexactly(size - len(head))
            hc = pkt[2] if pkt[0] == 0xC1 else pkt[3]
            sub = pkt[3] if pkt[0] == 0xC1 else pkt[4]
            if hc != 0xF4:
                continue
            if sub == 0x02 or sub == 0x06:
                if WELCOME:
                    writer.write(notice(WELCOME))
                writer.write(server_list())
            elif sub == 0x03 and len(pkt) >= 6:
                code = pkt[4] | (pkt[5] << 8)
                if code in SERVERS:
                    writer.write(server_info(code))
                    print(f"{peer[0]} -> server {code} {SERVERS[code]}", flush=True)
            await writer.drain()
    except (asyncio.TimeoutError, asyncio.IncompleteReadError, ConnectionError):
        pass
    finally:
        writer.close()


async def main():
    srv = await asyncio.start_server(client, "0.0.0.0", PORT)
    print(f"ConnectServer on :{PORT}, servers {SERVERS}", flush=True)
    async with srv:
        await srv.serve_forever()

asyncio.run(main())
