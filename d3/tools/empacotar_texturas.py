#!/usr/bin/env python3
"""Junta imagens <assinatura>*.png num pacote .d3p lido da pasta "texturas" ao lado do jogo.  uso: empacotar_texturas.py PASTA SAIDA.d3p"""
import glob, io, os, struct, sys
from PIL import Image
arqs = sorted(glob.glob(os.path.join(sys.argv[1], '*.png'))); dados = []
for a in arqs:
    b = io.BytesIO(); im = Image.open(a)
    if im.mode == 'RGBA' and im.getchannel('A').getextrema()[0] < 255: im.save(b, 'PNG')
    else: im.convert('RGB').save(b, 'JPEG', quality=95, subsampling=0)
    dados.append((int(os.path.basename(a)[:16], 16), b.getvalue()))
pos = 8 + 16 * len(dados)
with open(sys.argv[2], 'wb') as f:
    f.write(b'D3P1' + struct.pack('<I', len(dados)))
    for h, d in dados: f.write(struct.pack('<QII', h, pos, len(d))); pos += len(d)
    for _, d in dados: f.write(d)
print(len(dados), 'imagens,', pos, 'bytes')
