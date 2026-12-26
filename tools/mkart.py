# Рисует собственную иконку и баннер игры.
from PIL import Image, ImageDraw
import os, wave
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cia')
def art(w, h):
    s = 4
    im = Image.new('RGB', (w*s, h*s), (35, 55, 80)); d = ImageDraw.Draw(im)
    W, H = w*s, h*s
    d.polygon([(0, H), (0, H*.72), (W*.3, H*.6), (W*.55, H*.75), (W*.8, H*.62), (W, H*.7), (W, H)], fill=(75, 110, 70))
    cx, cy, r = W/2, H*.42, min(W, H)*.3
    d.pieslice([cx-r, cy-r, cx+r, cy+r], 180, 360, fill=(150, 160, 120))           # каска
    d.rectangle([cx-r*1.3, cy-s, cx+r*1.3, cy+r*.22], fill=(120, 130, 95))
    d.line([(cx-r*1.2, cy+r*1.5), (cx+r*1.2, cy+r*.45)], fill=(240, 205, 100), width=int(r*.16))
    d.line([(cx+r*1.2, cy+r*1.5), (cx-r*1.2, cy+r*.45)], fill=(240, 205, 100), width=int(r*.16))
    return im.resize((w, h), Image.LANCZOS)
art(48, 48).save(os.path.join(out, 'icon.png'))
b = art(256, 128); ImageDraw.Draw(b).text((96, 108), "FRONT 1914", fill=(255, 255, 255)); b.save(os.path.join(out, 'banner.png'))
with wave.open(os.path.join(out, 'silence.wav'), 'wb') as f:
    f.setnchannels(2); f.setsampwidth(2); f.setframerate(22050); f.writeframes(bytes(22050 * 4 // 2))
