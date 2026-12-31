import asyncio as a
from relay import Bridge, send, read

async def main():
    b=Bridge("012345", True)
    srv=await a.start_server(b.client,"127.0.0.1",0,limit=1200)
    async def client(login):
        r,w=await a.open_connection("127.0.0.1",srv.sockets[0].getsockname()[1])
        await send(w,login)
        return r,w
    r,w=await client("P 111111")
    assert await read(r,1)=="DENIED"
    w.close()
    p,t=await client("P 012345")
    assert await read(p,1)=="ONLINE"
    r,w=await client("W 012345 23")
    assert await read(r,1)=="READY 23"
    assert await read(p,1)=="START 23"
    await send(w,"STOP 23")
    assert await read(p,1)=="STOP 23"
    q="请解释一下什么是串口？".encode().hex()
    await send(t,"TEXT 22 "+q)
    await send(t,"TEXT 23 "+q)
    assert await read(r,1)=="Q 23 "+q
    assert await read(p,1)=="RECEIVED 23"
    await send(t,"ASK 23 "+q)
    await send(w,"ASK 23 61")
    await a.sleep(.05)
    assert not b.busy
    await send(w,"ASK 23 "+q)
    for page in (0,1):
        img=bytearray()
        for n in range(15):
            msg=await read(r,2)
            assert msg.startswith(f"B 23 {page} {n} ")
            img.extend(bytes.fromhex(msg.split()[-1]))
        assert len(img)==4320 and any(img)
        if not page:
            assert await read(r,2)=="THINK 23"
    assert await read(r,2)=="END 23 1"
    await send(w,"CANCEL 23")
    assert await read(p,1)=="CANCEL 23"
    w.close();t.close();srv.close()
    await srv.wait_closed()
    print("PASS: PIN, voice controls, stale IDs, MCU-only submit, question and answer raster")
a.run(main())
