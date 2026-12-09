import numpy as np, sys
from PIL import Image
from scipy import ndimage
S=4;W,H=400,300
LAND=np.load('/home/claude/work/styles/ferry_masks.npz')['land']
big=np.array(Image.fromarray((LAND*255).astype(np.uint8)).resize((W*S,H*S),Image.BILINEAR))>127
def clean(m,n):
    lab,k=ndimage.label(m); sz=ndimage.sum(m,lab,range(1,k+1)); keep=np.zeros(k+1,bool); keep[1:]=sz>=n; return keep[lab]
big=clean(big,6000); big=~clean(~big,6000)
edge=big&~ndimage.binary_erosion(big,iterations=S,border_value=1)
a=edge.reshape(H,S,W,S).mean((1,3))>0.30
img=Image.fromarray((~a*255).astype(np.uint8)).convert('1'); img.save('/home/claude/work/fw2/tools/map_outline_preview.png')
bits=np.packbits(a,axis=1)  # MSB first, black=1
flat=bits.flatten()
out=['// Ferry map, style A: coastline hairline only (1 = black). 400x300, MSB first. Draw at y = MAP_DY and mask the header/footer bands.','#pragma once','#include <Arduino.h>','const uint8_t MAP_OUTLINE[] PROGMEM = {']
for i in range(0,len(flat),16): out.append('  '+','.join(f'0x{b:02X}' for b in flat[i:i+16])+',')
out.append('};')
open('/home/claude/work/fw2/ferry_display/map_outline.h','w').write('\n'.join(out)+'\n'); print(len(flat))
