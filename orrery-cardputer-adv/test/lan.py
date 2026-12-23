#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""lan.py ADDRESS PORT: esp32sim listens on 127.0.0.1 only; this passes ADDRESS:PORT on to it, for ADDRESS's /24.

esp32sim only lets pages it served itself control it (it checks Origin). The same rule is kept here for this address: a
request from any other site's page, or by another host name, is refused; the rest go on under the local name."""
import asyncio, ipaddress, sys
addr, port = sys.argv[1], int(sys.argv[2])
net = ipaddress.ip_network(addr + '/24', strict=False)

async def pipe(r, w):
    try:
        while d := await r.read(65536):
            w.write(d)
            await w.drain()
    except OSError:
        pass
    finally:
        w.close()

def localized(head):
    """the request's head with this address's Host and Origin made local; None: not ours"""
    here, there, out, host = f'{addr}:{port}', f'127.0.0.1:{port}', [], False
    for line in head.decode('latin-1').split('\r\n'):
        name, _, value = line.partition(':')
        name, value = name.lower(), value.strip()
        if name == 'host':
            if value != here:
                return None
            line, host = f'Host: {there}', True
        elif name == 'origin':
            if value != f'http://{here}':
                return None
            line = f'Origin: http://{there}'
        out.append(line)
    return '\r\n'.join(out).encode('latin-1') if host else None

async def client(r, w):
    if ipaddress.ip_address(w.get_extra_info('peername')[0]) not in net:
        return w.close()
    try:
        head = localized(await asyncio.wait_for(r.readuntil(b'\r\n\r\n'), 10))
    except (OSError, asyncio.TimeoutError, asyncio.IncompleteReadError, asyncio.LimitOverrunError):
        head = None
    if not head:
        return w.close()
    try:
        r2, w2 = await asyncio.open_connection('127.0.0.1', port)
    except OSError:
        return w.close()
    w2.write(head)
    await asyncio.gather(pipe(r, w2), pipe(r2, w))

async def main():
    async with await asyncio.start_server(client, addr, port) as s:
        await s.serve_forever()
asyncio.run(main())
