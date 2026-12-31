"""Group5 LAN bridge. Run on a trusted classroom LAN only."""
import argparse
import asyncio as aio
import json
import os
import secrets
import re
from pathlib import Path
import time
import urllib.request
from PIL import Image, ImageDraw, ImageFont

PORT = 8765
WIDTH, HEIGHT = 288, 120
FONT = os.getenv("WATCH_FONT", "C:/Windows/Fonts/msyh.ttc")
MAX_TEXT = 384


def pages(text, count=3):
    font = ImageFont.truetype(FONT, 17)
    lines, row = [], ""
    for ch in text.replace("\r", "")[:600]:
        if ch == "\n" or font.getlength(row + ch) > WIDTH - 4:
            lines.append(row)
            row = ""
            if len(lines) >= 5 * count:
                lines[-1] = lines[-1][:-2] + "…"
                break
        if ch != "\n":
            row += ch
    if row or not lines:
        lines.append(row)
    for offset in range(0, len(lines), 5):
        img = Image.new("1", (WIDTH, HEIGHT))
        draw = ImageDraw.Draw(img)
        for j, line in enumerate(lines[offset:offset + 5]):
            draw.text((1, 24*j), line, font=font, fill=1)
        yield img.tobytes()


def deepseek(question):
    data = dict(model=os.getenv("DEEPSEEK_MODEL", "deepseek-chat"),
                messages=[{"role":"system", "content":"请用中文纯文本回答，不用Markdown，限140个汉字。"},
                          {"role":"user","content":question}], max_tokens=400, stream=False)
    req = urllib.request.Request("https://api.deepseek.com/chat/completions",
        json.dumps(data).encode(), {"Content-Type":"application/json",
        "Authorization":"Bearer " + os.environ["DEEPSEEK_API_KEY"]})
    with urllib.request.urlopen(req, timeout=25) as resp:
        result = json.loads(resp.read(131072))["choices"][0]["message"]["content"].strip()
    if not result:
        raise ValueError("empty answer")
    return result


async def send(w, s):
    w.write((s+"\n").encode("ascii"))
    await aio.wait_for(w.drain(), 4)


async def read(r, timeout):
    b = await aio.wait_for(r.readline(), timeout)
    if not b or not b.endswith(b"\n"):
        raise EOFError()
    return b.decode("ascii").strip()


class Bridge:
    def __init__(self, pin, demo):
        self.pin, self.demo = pin, demo
        self.phone = self.watch = None
        self.rid = self.question = None
        self.busy = False
        self.attempts = {}
        self.last_call = -100

    async def bitmap(self, w, rid, index, data):
        # One line carries eight raster rows. UART and TCP may split it anywhere.
        for n in range(15):
            if self.watch is not w or self.rid != rid:
                return
            await send(w, f"B {rid} {index} {n} {data[n*288:n*288+288].hex()}")
            await aio.sleep(.065)

    async def answer(self, w, rid, question):
        try:
            if self.demo:
                text = "离线演示：手表已经确认问题。这里是测试回答，没有调用云端。" + question
            else:
                text = await aio.wait_for(aio.to_thread(deepseek, question), 30)
            images = await aio.to_thread(lambda: list(pages(text)))
            for n, image in enumerate(images, 1):
                await self.bitmap(w, rid, n, image)
            if self.watch is w and self.rid == rid:
                await send(w, f"END {rid} {len(images)}")
        except Exception:
            if not w.is_closing():
                await send(w, f"ERR {rid} API")

    async def client(self, r, w):
        task = None
        try:
            ip = w.get_extra_info("peername")[0]
            now = time.monotonic()
            failures = self.attempts[ip] = [t for t in self.attempts.get(ip,[]) if now-t < 60]
            login = (await read(r, 6)).split()
            if len(failures)>=8 or len(login)<2 or not secrets.compare_digest(login[1], self.pin):
                failures.append(now)
                await send(w, "DENIED")
                return
            if login[0] == "P":
                if self.phone:
                    await send(w,"BUSY")
                    return
                self.phone = w
                await send(w, "ONLINE")
                while True:
                    msg = await read(r, 75)
                    if msg=="PING":
                        await send(w,"PONG")
                        continue
                    if not self.watch or self.question or self.busy:
                        continue
                    fields = msg.split()
                    if len(fields)!=3 or fields[:2]!=["TEXT",self.rid]:
                        continue
                    raw = bytes.fromhex(fields[2])
                    if not 0<len(raw)<=MAX_TEXT or not raw.decode().strip() or b"\0" in raw:
                        await send(w,"INVALID")
                        continue
                    self.question = raw.hex()
                    target, rid = self.watch, self.rid
                    await send(target, f"Q {rid} {self.question}")
                    await send(w, "RECEIVED "+rid)
            elif login[0]=="W" and len(login)==3 and login[2].isdigit() and len(login[2])<=10:
                rid = login[2]
                if self.watch or not self.phone:
                    await send(w, f"ERR {rid} "+("BUSY" if self.watch else "PHONE"))
                    return
                self.watch, self.rid = w, rid
                self.busy = False
                self.question = None
                await send(w, "READY "+rid)
                await send(self.phone,"START "+rid)
                while True:
                    msg = await read(r, 70)
                    if msg=="CANCEL "+rid:
                        break
                    if msg=="STOP "+rid and self.phone and not self.question:
                        await send(self.phone, msg)
                    if self.question and not self.busy and msg==f"ASK {rid} {self.question}":
                        if not self.demo and time.monotonic()-self.last_call<5:
                            await send(w,"ERR "+rid+" LIMIT")
                            break
                        self.busy = True
                        self.last_call = time.monotonic()
                        q = bytes.fromhex(self.question).decode()
                        task = aio.create_task(self.respond(w,rid,q))
        except (EOFError, ValueError, OSError, aio.TimeoutError):
            pass
        finally:
            if task:
                task.cancel()
            if self.watch is w:
                rid = self.rid
                self.watch = self.rid = self.question = None
                self.busy = False
                if self.phone and not self.phone.is_closing():
                    self.phone.write(f"CANCEL {rid}\n".encode())
            if self.phone is w:
                self.phone = None
                if self.watch and not self.busy and not self.watch.is_closing():
                    self.watch.write(f"ERR {self.rid} PHONE\n".encode())
            w.close()

    async def respond(self,w,rid,question):
        try:
            await self.bitmap(w,rid,0,next(pages(question,1)))
            await send(w,"THINK "+rid)
            await self.answer(w,rid,question)
        except (OSError, aio.TimeoutError):
            w.close()


def local_pin():
    # Never print the header, which also holds unrelated private device settings.
    path = Path(__file__).resolve().parents[1] / "Core/Inc/watch_local.h"
    if path.is_file():
        match = re.search(r'^#define WATCH_LOCAL_PIN "(\d{6})"', path.read_text(encoding="utf-8-sig"), re.M)
        if match:
            return match[1]
    return f"{secrets.randbelow(1000000):06d}"


async def main():
    p=argparse.ArgumentParser()
    p.add_argument("--demo", action="store_true", help="offline answer, no API request")
    p.add_argument("--bind", default="127.0.0.1", help="PC LAN IPv4 address")
    args=p.parse_args()
    if not args.demo and not os.getenv("DEEPSEEK_API_KEY"):
        p.error("Set DEEPSEEK_API_KEY or use --demo")
    next(pages("中文"))
    bridge=Bridge(local_pin(),args.demo)
    server=await aio.start_server(bridge.client,args.bind,PORT,limit=1200)
    print("DEMO" if args.demo else "LIVE",args.bind,PORT,"PIN",bridge.pin,flush=True)
    async with server:
        await server.serve_forever()


if __name__=="__main__":
    try:
        aio.run(main())
    except KeyboardInterrupt:
        pass
