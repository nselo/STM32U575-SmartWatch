"""Run after building Tests/ai_loopback.c. No credentials, local demo only."""
import asyncio as a
import sys
from relay import Bridge, pages, read, send

async def run():
    app=Bridge("012345",True)
    srv=await a.start_server(app.client,"127.0.0.1",0,limit=1200)
    address=srv.sockets[0].getsockname()
    phone,fp=await a.open_connection(*address)
    await send(fp,"P 012345")
    assert await read(phone,2)=="ONLINE"
    watch,fw=await a.open_connection(*address)
    proc=await a.create_subprocess_exec(sys.argv[1],stdin=-1,stdout=-1)
    async def send_watch():
        line=(await proc.stdout.readline()).strip().decode()
        await send(fw,line)
        return line
    async def to_watch():
        line=await read(watch,5)
        proc.stdin.write((line+"\n").encode())
        await proc.stdin.drain()
        return line
    assert await send_watch()=="W 012345 1"
    assert await to_watch()=="READY 1"
    assert await read(phone,2)=="START 1"
    q="请解释为什么串口需要环形缓冲区。" * 6
    await send(fp,"TEXT 1 "+q.encode().hex())
    await to_watch()
    assert await send_watch()=="ASK 1 "+q.encode().hex()
    while not (await to_watch()).startswith("END "):
        pass
    expect=[next(pages(q,1)),*pages("离线演示：手表已经确认问题。这里是测试回答，没有调用云端。"+q)]
    for image in expect:
        assert (await proc.stdout.readline()).strip().decode()==image.hex()
    assert await proc.wait()==0
    fw.close();fp.close();srv.close()
    await srv.wait_closed()
    print("PASS: C firmware + Python TCP relay + mock phone:",len(expect),"pages matched byte-for-byte")
a.run(a.wait_for(run(),20))
