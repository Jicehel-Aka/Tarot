#!/usr/bin/env python3
# Regenere CARDS.BIN (BGR565) depuis les cartes 60x80 + le dos (planche 4).
# BGR565 : (r>>3)|((g>>2)<<5)|((b>>3)<<11)  == lcd_color_rgb() du composant gamebuino.
from PIL import Image
import numpy as np, sys
CW,CH,COLS,ROWS=60,80,14,6
cards_dir = sys.argv[1] if len(sys.argv)>1 else "cards"
back_png  = sys.argv[2] if len(sys.argv)>2 else None   # dos deja en 60x80 (optionnel)
order=[]
for s in 'CKTP':
    for r in ['A','2','3','4','5','6','7','8','9','10','J','Cv','Q','K']: order.append(f'{s}{r}')
order+=[f'A{n:02d}' for n in range(1,22)]+['EXCUSE']
atlas=Image.new('RGB',(COLS*CW,ROWS*CH),(0,0,0))
for i,cid in enumerate(order):
    atlas.paste(Image.open(f'{cards_dir}/{cid}.png').convert('RGB'),((i%COLS)*CW,(i//COLS)*CH))
if back_png:
    atlas.paste(Image.open(back_png).convert('RGB').resize((CW,CH)),((78%COLS)*CW,(78//COLS)*CH))
a=np.asarray(atlas).astype(np.uint16)
bgr=((a[:,:,0]>>3)|((a[:,:,1]>>2)<<5)|((a[:,:,2]>>3)<<11)).astype('<u2')
bgr.tofile('CARDS.BIN'); print('CARDS.BIN', bgr.size*2, 'octets')
