"""WebSocket -> TCP bridge for the MU web client.

The browser opens ws(s)://<site>/mu/<port>; the bridge connects to MU_HOST:<port>
and forwards bytes both ways. Only the ports in MU_PORTS are allowed.
"""
import asyncio, os
import websockets

HOST = os.environ.get("MU_HOST", "127.0.0.1")
PORTS = {int(p) for p in os.environ.get("MU_PORTS", "44405,55901").split(",") if p.strip()}
# MU_TARGETS "44405=connect,55901=muserver": a host per port (other ports go to MU_HOST).
TARGETS = {}
for item in os.environ.get("MU_TARGETS", "").split(","):
    if "=" in item:
        port, host = item.split("=", 1)
        TARGETS[int(port)] = host.strip()
        PORTS.add(int(port))
LISTEN = int(os.environ.get("BRIDGE_PORT", "8081"))


async def handle(ws):
    path = ws.request.path.rstrip("/")
    try:
        port = int(path.rsplit("/", 1)[-1])
    except ValueError:
        await ws.close(1008, "bad path"); return
    if port not in PORTS:
        await ws.close(1008, "port not allowed"); return
    try:
        reader, writer = await asyncio.open_connection(TARGETS.get(port, HOST), port)
    except OSError as e:
        print(f"connect {TARGETS.get(port, HOST)}:{port} failed: {e}", flush=True)
        await ws.close(1011, "server down"); return
    print(f"open {ws.remote_address} -> {TARGETS.get(port, HOST)}:{port}", flush=True)

    async def up():
        async for msg in ws:
            writer.write(msg if isinstance(msg, bytes) else msg.encode("latin-1"))
            await writer.drain()

    async def down():
        while data := await reader.read(65536):
            await ws.send(data)

    tasks = [asyncio.create_task(up()), asyncio.create_task(down())]
    await asyncio.wait(tasks, return_when=asyncio.FIRST_COMPLETED)
    for t in tasks:
        t.cancel()
    writer.close()
    await ws.close()


async def main():
    async with websockets.serve(handle, "0.0.0.0", LISTEN, max_size=None, compression=None):
        print(f"bridge on :{LISTEN} ports {sorted(PORTS)} targets {TARGETS} default {HOST}", flush=True)
        await asyncio.Future()

asyncio.run(main())
