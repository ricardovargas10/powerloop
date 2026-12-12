# Desenha o ícone do PowerLoop (símbolo de "ligar" que vira um loop).
# Uso: python fazer-icone.py  -> gera icone.png (1024 px) e icone-256.png
import math, os
from PIL import Image, ImageDraw

AQUI = os.path.dirname(os.path.abspath(__file__))
S = 4096                      # desenha grande e reduz (bordas lisas)
img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

# fundo: quadrado arredondado escuro
pad, rad = int(S * .04), int(S * .22)
d.rounded_rectangle([pad, pad, S - pad, S - pad], rad, fill=(17, 18, 22, 255), outline=(44, 48, 55, 255), width=int(S * .012))

cx, cy, R, W = S / 2, S / 2 + S * .02, S * .27, S * .085
ROXO, AMARELO = (176, 128, 255), (242, 193, 78)
mix = lambda a, b, t: tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3)) + (255,)
pt = lambda ang, r: (cx + r * math.cos(math.radians(ang)), cy + r * math.sin(math.radians(ang)))
dot = lambda p, r, c: d.ellipse([p[0] - r, p[1] - r, p[0] + r, p[1] + r], fill=c)

# anel com degradê (roxo -> amarelo), aberto em cima
a0, a1 = 270 + 42, 270 - 42 + 360 - 26     # deixa espaço pra ponta da seta
N = 240
for i in range(N):
    t0, t1 = i / N, (i + 1.6) / N
    c = mix(ROXO, AMARELO, t0)
    d.arc([cx - R - W / 2, cy - R - W / 2, cx + R + W / 2, cy + R + W / 2], a0 + (a1 - a0) * t0, a0 + (a1 - a0) * min(1, t1), fill=c, width=int(W))
dot(pt(a0, R), W / 2, mix(ROXO, AMARELO, 0))

# ponta da seta (segue o sentido do loop)
tip_ang = a1 + 24
base_c, tip = pt(a1, R), pt(tip_ang, R)
tx, ty = -math.sin(math.radians(a1)), math.cos(math.radians(a1))      # direção do movimento
nx, ny = math.cos(math.radians(a1)), math.sin(math.radians(a1))       # para fora do círculo
hw = W * 1.05
p1 = (base_c[0] + nx * hw, base_c[1] + ny * hw)
p2 = (base_c[0] - nx * hw, base_c[1] - ny * hw)
d.polygon([p1, p2, tip], fill=AMARELO + (255,))

# traço do "ligar" no meio
top, bot = cy - R - W * .35, cy - R * .12
d.rounded_rectangle([cx - W / 2, top - W / 2, cx + W / 2, bot + W / 2], W / 2, fill=(245, 246, 248, 255))

big = img.resize((1024, 1024), Image.LANCZOS)
big.save(os.path.join(AQUI, "icone.png"))
img.resize((256, 256), Image.LANCZOS).save(os.path.join(AQUI, "icone-256.png"))
print("ok")
