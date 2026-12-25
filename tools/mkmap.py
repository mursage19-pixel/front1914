# Рисует карту: суша из Natural Earth (world-atlas), границы 1914 года заданы вручную.
import json, os
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
W, H, S = 320, 240, 4
def px(lon, lat): return ((lon + 11) * W / 56, (62 - lat) * H / 28)

t = json.load(open(os.path.join(HERE, 'land-50m.json')))
sx, sy = t['transform']['scale']; tx, ty = t['transform']['translate']
arcs = []
for a in t['arcs']:
    x = y = 0; pts = []
    for dx, dy in a:
        x += dx; y += dy; pts.append((x*sx+tx, y*sy+ty))
    arcs.append(pts)
def ring(ids):
    out = []
    for i in ids:
        out += arcs[i] if i >= 0 else arcs[~i][::-1]
    return out
land = Image.new('L', (W*S, H*S), 0); d = ImageDraw.Draw(land)
for g in t['objects']['land']['geometries']:
    for poly in (g['arcs'] if g['type'] == 'MultiPolygon' else [g['arcs']]):
        for k, r in enumerate(poly):
            pts = ring(r)
            d.polygon([(a*S, b*S) for a, b in (px(*p) for p in pts)], fill=0 if k else 255)
land = land.resize((W, H), Image.BOX).load()

# порядок стран как в game.h
GER,AUH,FRA,ENG,RUS,ITA,SER,BEL,TUR,BUL,ROM,GRE,NEU = range(13)
def P(s): return [tuple(map(float, p.split(','))) for p in s.split()]
BORDERS = [  # позже нарисованные перекрывают ранние
 (NEU, P("-12,63 46,63 46,33 -12,33")),
 (ENG, P("-11,61 2,61 2,51.2 1,50.7 -6,49.5 -11,51")),
 (RUS, P("20.5,70 46,63 46,41 40,40.5 37,44 33,44 30,45.2 28.2,45.5 28.1,46.6 26.6,48.2 24,50.5 22,50.4 19.5,50.3 18,51.3 18.2,52.5 19.5,53.2 22.8,54.4 21.2,55.3 19,59 22,60.5 24,66 20.5,69")),
 (FRA, P("-5.5,48.8 1.6,51.2 2.5,51.1 4.2,50 5.8,49.5 6.2,49 7,48 7,47.4 6,46.2 7,45.9 6.7,45 7.6,43.7 6,42.8 3,42.4 -1.8,43.3 -2,47")),
 (FRA, P("8.4,43.1 9.7,43.1 9.7,41.3 8.4,41.3")),
 (BEL, P("2.5,51.1 3.4,51.4 5,51.45 5.9,51 6.3,50.3 5.8,49.5 4.2,50")),
 (GER, P("6,51.9 7,53.7 8.6,55 9.6,54.9 12,54.5 14,54.6 18,54.9 19.5,54.5 21,55.3 22.8,54.4 19.5,53.2 18.2,52.5 18,51.3 19.2,50.3 18.6,49.9 16.8,50.4 14.8,51 12.2,50.2 13.8,48.7 13,47.6 10,47.3 7.6,47.6 7,48 6.2,49 5.8,49.5 6.3,50.3 5.9,51")),
 (AUH, P("9.6,47.3 13,47.6 13.8,48.7 12.2,50.2 14.8,51 16.8,50.4 18.6,49.9 19.5,50.3 22,50.4 24,50.5 26.6,48.2 25,47.6 26,45.6 22.7,44.6 21,44.8 19.2,44.9 19.5,43.6 18.5,42.4 15,43.8 13.6,45.6 13.5,46.5 12,47 10.5,46.9 10.4,45.8 11,46")),
 (ITA, P("6.7,45 7,45.9 8.5,46.2 10.4,46.5 11,45.8 13.5,46.2 13.7,45.6 12.3,45.3 13,44 16.5,41.9 19,40 16,37.5 15.8,36 12,37 12,38.5 15,39 12,41 9.8,43.9 7.6,43.7")),
 (ITA, P("8,41.2 10,41.2 10,38.8 8,38.8")),
 (ROM, P("22.7,44.6 26,45.6 25,47.6 26.6,48.2 28.1,46.6 28.2,45.5 29.8,45.3 28.6,43.7 27,44.1 25,43.7 22.7,43.9")),
 (SER, P("19.2,44.9 21,44.8 22.7,44.6 22.7,43.9 23,42 22,41.1 20.7,41.1 19.8,42.5 19,42.2 18.5,42.4 19.5,43.6")),
 (BUL, P("22.7,43.9 25,43.7 27,44.1 28.6,43.7 28,42 26.3,41.7 24.5,41.3 23,41.3 23,42")),
 (GRE, P("20,39.7 21,40.9 23,41.3 24.5,41.2 24,40 26,39 29,36 26,34 22,35 20,38")),
 (TUR, P("26.3,41.7 28,42 30,41.3 35,42.3 41.5,41.5 46,39.5 46,33 36,33 30,35.5 26.5,37 26,40.3 26,40.8")),
]
# точки провинций (долгота, широта), порядок как в game.c
SITES = P("""-0.1,51.5 -2.2,53.5 -3.3,48.2 2.4,50.4 2.4,48.6 -0.3,45.2 4.8,45.9 5.2,43.8 6,48.7 4.4,50.6
7.3,51.4 10,53.3 13.4,52.5 11.6,48.4 7.7,48.5 17,51.1 20.5,54
14.4,50 16.4,48.2 19.1,47.3 23.5,49.7 14.3,46 17.8,44
9.2,45.5 12,45.6 12.5,42.3 15.5,40.6
21,43.8 25.8,44.6 24.8,42.6 22,39.3 28,41.2 33,39.5 41,39.8
21,52.2 25,57 30,59.5 27.5,54 30.5,50.4 30.7,47.3 37.5,55.6 36.2,49.8 43,49 42,43.8
7.8,46.8 -3.7,40.4""")
OWN = [ENG,ENG,FRA,FRA,FRA,FRA,FRA,FRA,FRA,BEL,GER,GER,GER,GER,GER,GER,GER,AUH,AUH,AUH,AUH,AUH,AUH,
       ITA,ITA,ITA,ITA,SER,ROM,BUL,GRE,TUR,TUR,TUR,RUS,RUS,RUS,RUS,RUS,RUS,RUS,RUS,RUS,RUS,NEU,NEU]
assert len(SITES) == len(OWN) == 46

cm = Image.new('L', (W, H), NEU); d = ImageDraw.Draw(cm)
for c, poly in BORDERS: d.polygon([px(*p) for p in poly], fill=c)
cm = cm.load()
SEA, GREY = 255, 254          # GREY: нейтралы, по которым нельзя ходить
sites = [px(*p) for p in SITES]
grid = []
for y in range(H):
    for x in range(W):
        if land[x, y] < 100: grid.append(SEA); continue
        c = cm[x, y]
        cand = [i for i in range(46) if OWN[i] == c]
        if c == NEU:          # свои провинции есть только у Швейцарии и Испании
            lon, lat = x*56/W - 11, 62 - y*28/H
            cand = [44] if 6 < lon < 10.5 and 45.8 < lat < 47.8 else [45] if lon < 3.3 and 36 < lat < 43.8 else []
        grid.append(min(cand, key=lambda i: (sites[i][0]-x)**2 + (sites[i][1]-y)**2) if cand else GREY)
for i, (x, y) in enumerate(sites):   # метка должна лежать внутри своей провинции
    own = [(k % W, k // W) for k, v in enumerate(grid) if v == i]
    assert own, i
    sites[i] = min(own, key=lambda p: (p[0]-x)**2 + (p[1]-y)**2)
with open(os.path.join(HERE, '..', 'source', 'mapdata.h'), 'w') as f:
    f.write('/* создано tools/mkmap.py */\n#pragma once\n')
    f.write('static const short SITE[46][2] = {%s};\n' % ','.join('{%d,%d}' % p for p in sites))
    f.write('static const unsigned char MAPGRID[240*320] = {\n')
    for y in range(H): f.write(','.join(map(str, grid[y*W:(y+1)*W])) + ',\n')
    f.write('};\n')
# предпросмотр
COL = [(110,110,110),(214,182,90),(64,110,200),(190,60,70),(80,150,90),(120,190,110),(150,90,170),
       (230,140,60),(60,160,160),(160,120,80),(225,220,80),(120,190,230),(200,200,200)]
im = Image.new('RGB', (W, H)); q = im.load()
for y in range(H):
    for x in range(W):
        v = grid[y*W+x]
        col = (35,55,80) if v == SEA else (150,150,145) if v == GREY else COL[OWN[v]]
        if v != SEA:
            for nx, ny in ((x+1,y),(x,y+1)):
                if nx < W and ny < H:
                    u = grid[ny*W+nx]
                    if u != v and u != SEA:
                        same = u < 254 and v < 254 and OWN[u] == OWN[v]
                        col = tuple(int(k*(0.75 if same else 0.35)) for k in col)
        q[x, y] = col
im.resize((960, 720), Image.NEAREST).save('/home/claude/front1914_map.png')
