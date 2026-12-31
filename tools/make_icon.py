"""A plain icon of our own until the player chooses one: python tools/make_icon.py   (drawn here, nothing from the game)"""
from PIL import Image, ImageDraw
S = 1024; i = Image.new('RGBA', (S, S)); d = ImageDraw.Draw(i)
d.rounded_rectangle((32, 32, S - 32, S - 32), 180, fill=(38, 42, 34, 255)); o = (226, 112, 32, 255)
d.ellipse((232, 232, 792, 792), outline=o, width=64)
for box in ((480, 130, 544, 400), (480, 624, 544, 894), (130, 480, 400, 544), (624, 480, 894, 544)): d.rectangle(box, fill=o)
i.save('launcher/icon/game.ico', sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)])
