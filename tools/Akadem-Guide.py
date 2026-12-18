"""Rebuild the packaged Chinese map from a completed Sights run (Pillow on Windows)."""
import argparse
from pathlib import Path
import re

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "Unreal/RusLife/Source/RusLife/Akadem"
INK, PANEL, WHITE = "#0c2227", "#142e33", "#f4f6ee"
MINT, GOLD, GREY = "#64dfc2", "#ffc971", "#abc3c7"


def guide(run):
    report = (run / "route.txt").read_text(encoding="utf-8-sig")
    if not report.rstrip().endswith("PASS Sights"):
        raise ValueError("Select a completed Sights run")
    distances = dict(re.findall(r"to (.*?): ([\d.]+) metres", report))
    nav = (SRC / "AkademNavigation.cpp").read_text(encoding="utf-8")
    stops = re.findall(r'TEXT\("(.*?)"\), TEXT\("(.*?)"\), \{(-?\d+), (-?\d+)\}', nav)
    if len(stops) != 7:
        raise ValueError("Update the map for the new navigation stops")
    canvas = Image.new("RGB", (2160, 1600), PANEL)
    pen = ImageDraw.Draw(canvas)
    pen.rectangle((0, 0, 862, 1599), fill=INK)

    def label(x, y, string, size, color=WHITE, bold=False, anchor="lm"):
        font = ImageFont.truetype("msyhbd.ttc" if bold else "msyh.ttc", size)
        pen.text((x, y), string, font=font, fill=color, anchor=anchor)

    def pin(x, y, key):
        pen.ellipse((x-26, y-26, x+26, y+26), GOLD if key == 5 else MINT, INK, 3)
        label(x, y-1, str(key), 29, INK, True, "mm")

    label(60, 73, "GTAinRussian     /     АКАДЕМГОРОДОК", 28, MINT, True)
    label(58, 154, "科学城地标图", 62, WHITE, True)
    label(805, 160, "新西伯利亚    ·    北向上", 25, GREY, anchor="rm")
    pen.line((60, 212, 805, 212), "#3c595d", 2)
    scale = .00345

    def project(north, east):
        return round(420 + scale*float(east)), round(1290 - scale*float(north))

    for i in range(-2, 3):
        x = project(0, i*50000)[0]
        pen.line((x, 256, x, 1352), "#193338", 2)
    for i in range(7):
        y = project(i*50000, 0)[1]
        pen.line((60, y, 805, y), "#193338", 2)
    for name in ("AkademRoads.inl", "AkademLandmarkData.inl"):
        for line in (SRC / name).read_text(encoding="utf-8").splitlines():
            if "ELeg::" not in line:
                continue
            n, e, n2, e2 = re.findall(r"-?[\d.]+", line)[:4]
            pen.line((project(n, e), project(n2, e2)), MINT if "Spur" in line else GREY, 7)
    tags = [("НГУ", -36, -6), ("宿舍", -36, -8), ("科技园", 34, 36),
            ("Эдем", -43, -57), ("林间别墅", 35, 22), ("科学家之家", 39, 0), ("商业中心", -36, 20)]
    for key, ((_, _, n, e), (tag, dx, dy)) in enumerate(zip(stops, tags), 1):
        x, y = project(n, e)
        pin(x, y, key)
        label(x+dx, y+dy, tag, 27, GOLD if key == 5 else WHITE, True, "lm" if dx > 0 else "rm")
    pen.line((70, 1391, 70, 1407, 70+round(50000*scale), 1407, 70+round(50000*scale), 1391), WHITE, 4)
    label(156, 1365, "500 m", 23, GREY, anchor="mm")
    for x, text, color in ((70,"首圈和长圈", GREY), (338,"地标接入道路", MINT)):
        pen.line((x, 1478, x+50, 1478), color, 7)
        label(x+70, 1478, text, 24, GREY)
    label(805, 1478, "约 11.26 公里", 25, WHITE, True, "rm")
    label(920, 84, "从别墅车库出发", 50, WHITE, True)
    label(920, 155, "按 M 打开地图，按数字键选目的地，再按 M 返回驾驶。", 27, GREY)
    # Only exterior shots of public buildings are copied into the shared guide.
    for i, (key, step) in enumerate(((1,6), (2,12), (3,8), (4,10), (6,18), (7,17))):
        title, street, _, _ = stops[key-1]
        x, y = 920 + i%2*615, 212 + i//2*412
        with Image.open(run / f"step-{step:02d}.png") as frame:
            canvas.paste(frame.convert("RGB").resize((568, 320), Image.Resampling.LANCZOS), (x, y))
        pin(x+28, y+362, key)
        label(x+70, y+348, title, 29, WHITE, True)
        label(x+70, y+383, street, 24, GREY)
        label(x+564, y+365, f"{float(distances[title])/1000:.2f} km", 29, MINT, True, "rm")
    pen.line((920, 1438, 2100, 1438), "#3c595d", 2)
    label(920, 1485, "5    导航回家          0    取消导航          Home    带车回到车库", 29, GOLD, True)
    pen.rectangle((0, 1530, 2160, 1600), fill=INK)
    label(60, 1565, "© OpenStreetMap contributors     ·     ODbL 1.0     ·     www.openstreetmap.org/copyright", 22, GREY)
    label(2100, 1565, "游戏内里程按双向道路估算，仅供试玩。", 22, GREY, anchor="rm")
    canvas.save(ROOT / "docs/科学城地标.jpg", quality=96, subsampling=0)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("run", type=Path)
    guide(cli.parse_args().run)
