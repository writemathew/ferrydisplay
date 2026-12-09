import sys
from PIL import Image, ImageDraw
names=['1_ferry','2_sched','3_weather','4_radar','5_cal','6_horo','7_tides','8_mgr','9c_done','q2_medium']
out=sys.argv[1]
ims=[]
for n in names:
    bits=''.join(open(f'out/{n}.pbm').read().split('\n')[2:]).replace(' ','')
    im=Image.new('L',(400,300),255); im.putdata([0 if c=='1' else 255 for c in bits[:120000]]); ims.append(im)
sh=Image.new('L',(2*820+20,5*620+20),190)
for i,im in enumerate(ims): sh.paste(im.resize((800,600),Image.NEAREST),(20+(i%2)*820,20+(i//2)*620))
sh.save(out)
