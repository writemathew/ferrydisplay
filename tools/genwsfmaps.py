# Ferry maps for the P4's "all routes" overview and per-route views, drawn from OpenStreetMap coastline
# (tools/osm/*.json, Overpass exports; (c) OpenStreetMap contributors, ODbL).
# Each map is stored as land coverage 0..15 per pixel, run-length coded (2 bytes per run: 4-bit value, 12-bit length).
# Writes ferry_display/wsf_maps.h and ferry_display/wsf_maps_data.cpp. Run from the repo root.
import json, math, numpy as np, os
from PIL import Image, ImageDraw
from scipy import ndimage
SRC = [f for f in ['tools/osm/kitsap.json', 'tools/osm/wsf-north.json', 'tools/osm/wsf-all.json', 'tools/osm/wsf-region.json'] if os.path.exists(f)]
# wsf-region.json: coastline 46.9..49.0 N, 124.8..120.7 W, for the zoomed-out rain map (Mat, 2026-12-08)
seen, coast, lakes = set(), [], []
def stitch(lines):
    lines=[list(l) for l in lines if len(l)>1]; out=[]
    while lines:
        cur=lines.pop(); ch=True
        while ch and cur[0]!=cur[-1]:
            ch=False
            for i,l in enumerate(lines):
                if l[0]==cur[-1]: cur+=l[1:]
                elif l[-1]==cur[-1]: cur+=l[::-1][1:]
                elif l[-1]==cur[0]: cur=l[:-1]+cur
                elif l[0]==cur[0]: cur=l[::-1][:-1]+cur
                else: continue
                lines.pop(i); ch=True; break
        out.append(cur)
    return out
for f in SRC:
    for e in json.load(open(f))['elements']:
        if e['type']=='way' and 'geometry' in e and e['id'] not in seen:
            seen.add(e['id']); part=[]                                  # split at missing nodes (null) so no false long segments
            for g in e['geometry']:
                if g: part.append((g['lat'],g['lon']))
                elif part: coast.append(part); part=[]
            if part: coast.append(part)
        if e['type']=='relation':
            lakes.append((stitch([[(g['lat'],g['lon']) for g in m['geometry'] if g] for m in e['members'] if m.get('geometry') and m.get('role')!='inner']),
                          stitch([[(g['lat'],g['lon']) for g in m['geometry'] if g] for m in e['members'] if m.get('geometry') and m.get('role')=='inner'])))
COS = math.cos(math.radians(47.9))
ends={}                                                           # how many ways start/end at each point
for c in coast:
    for q in (c[0],c[-1]): ends[q]=ends.get(q,0)+1
class View:
    def __init__(s, name, lon0, lat1, ky, W, H): s.name, s.lon0, s.lat1, s.ky, s.kx, s.W, s.H = name, lon0, lat1, ky, ky*COS, W, H
    def p(s, lat, lon, ss=1): return ((lon-s.lon0)*s.kx*ss, (s.lat1-lat)*s.ky*ss)
from scipy.spatial import cKDTree
def landmask(v, SS=2):
    # Land/water by the nearest coastline: OSM coastlines have land on their left, so each pixel takes the side
    # of the closest stretch of coast. Unlike flood-filling, small gaps in the coastline data can't flip whole areas.
    W,H=v.W*SS,v.H*SS; P=[]; N=[]; E=[]; vx={}
    m=0.25*max(W,H)
    for c in coast:
        loose=(ends.get(c[0],0)<2, ends.get(c[-1],0)<2)                # an end no other way continues from
        pts=np.array([v.p(*q,SS) for q in c])
        if len(pts)<2: continue
        if (pts[:,0].max()<-m or pts[:,0].min()>W+m or pts[:,1].max()<-m or pts[:,1].min()>H+m): continue
        prevN=None
        for si,((x0,y0),(x1,y1)) in enumerate(zip(pts,pts[1:])):
            dx,dy=x1-x0,y1-y0; L=math.hypot(dx,dy)
            if L<1e-6: continue
            n=(dy/L,-dx/L)
            # vertex sample with the averaged normal of its two segments: at a sharp turn the nearest point
            # is the vertex itself, and one segment's normal alone gives the wrong side (thin false wedges)
            if prevN is not None:
                a=(prevN[0]+n[0],prevN[1]+n[1]); la=math.hypot(*a)
                if la>1e-6: P.append((x0,y0)); N.append((a[0]/la,a[1]/la)); E.append(False)
            else: vx[(c[0])]=(vx.get(c[0],(0,0))[0]+n[0],vx.get(c[0],(0,0))[1]+n[1],x0,y0)
            prevN=n
            k=max(1,int(L/1.0))
            for t in (np.arange(k)+0.5)/k:
                P.append((x0+dx*t,y0+dy*t)); N.append(n); E.append(False)
        if prevN is not None:
            ex,ey=pts[-1]; vx[c[-1]]=(vx.get(c[-1],(0,0))[0]+prevN[0],vx.get(c[-1],(0,0))[1]+prevN[1],ex,ey)
        # samples near a loose end can't tell sides beyond it (that made thin false wedges): mark them
        for j,lo in ((0,loose[0]),(-1,loose[1])):
            if lo:
                ex,ey=pts[j]
                for q in range(len(P)-1,-1,-1):
                    if math.hypot(P[q][0]-ex,P[q][1]-ey)<=6*SS: E[q]=True
                    if len(P)-q>4000: break
    for q,(nx,ny,ex,ey) in vx.items():                             # joints between ways (and loose ends)
        la=math.hypot(nx,ny)
        if la>1e-6 and ends.get(q,0)>=2: P.append((ex,ey)); N.append((nx/la,ny/la)); E.append(False)
    P=np.array(P); N=np.array(N); E=np.array(E)
    ys,xs=np.mgrid[0:H,0:W]; Q=np.stack([xs.ravel()+0.5,ys.ravel()+0.5],1)
    d,ii=cKDTree(P).query(Q,k=12)
    # nearest sample that isn't at a loose end (fall back to the nearest)
    bad=E[ii]; first=np.argmax(~bad,1); allbad=bad.all(1); first[allbad]=0
    i=ii[np.arange(len(Q)),first]
    land=((Q-P[i])*N[i]).sum(1)>0
    land=land.reshape(H,W)
    land=ndimage.median_filter(land.astype(np.uint8),3)>0
    im=Image.new('L',(W,H),0); dr=ImageDraw.Draw(im)
    def ok(r):                                                   # closed rings only (open ones draw spikes), and big enough to see
        if len(r)<4 or r[0]!=r[-1]: return False
        P=[v.p(*q,SS) for q in r]; a=0.5*abs(sum(x0*y1-x1*y0 for (x0,y0),(x1,y1) in zip(P,P[1:])))
        return a>=12*SS*SS
    for outer,inner in lakes:
        for r in outer:
            if ok(r): dr.polygon([v.p(*q,SS) for q in r], fill=255)
        for r in inner:
            if len(r)>2 and r[0]==r[-1]: dr.polygon([v.p(*q,SS) for q in r], fill=0)
    land&=~(np.array(im)>0)
    return np.array(Image.fromarray((land*255).astype(np.uint8)).resize((v.W,v.H),Image.LANCZOS))
# terminals (WSDOT ids verified against a vessellocations sample, 2026-11-29); positions approximate (to verify)
T = {1:('ANACORTES',48.5071,-122.6773), 13:('LOPEZ',48.5703,-122.8835), 18:('SHAW',48.5843,-122.9298), 15:('ORCAS',48.5970,-122.9435),
     10:('FRIDAY HARBOR',48.5357,-123.0136), 17:('PORT TOWNSEND',48.1107,-122.7600), 11:('COUPEVILLE',48.1595,-122.6726),
     14:('MUKILTEO',47.9485,-122.3020), 5:('CLINTON',47.9747,-122.3516), 8:('EDMONDS',47.8130,-122.3855), 12:('KINGSTON',47.7955,-122.4962),
     7:('SEATTLE',47.6025,-122.3398), 3:('BAINBRIDGE',47.6229,-122.5097), 4:('BREMERTON',47.5622,-122.6243),
     9:('FAUNTLEROY',47.5232,-122.3962), 22:('VASHON',47.5106,-122.4637), 20:('SOUTHWORTH',47.5130,-122.4958),
     16:('PT DEFIANCE',47.3061,-122.5143), 21:('TAHLEQUAH',47.3317,-122.5070)}
# routes north to south: code (WSDOT OpRouteAbbrev), title, terminals, path legs (lists of terminal ids / (lat, lon) waypoints)
R = [('ana-sj', 'ANACORTES – SAN JUANS', [1, 13, 18, 15, 10], [[1, (48.515, -122.75), (48.523, -122.80), (48.545, -122.845), 13], [13, 18], [18, 15], [15, (48.588, -122.975), (48.560, -122.995), 10], [10, (48.545, -122.95), (48.548, -122.89), 13]]),
     ('pt-cou', 'PORT TOWNSEND – COUPEVILLE', [17, 11], [[17, (48.135, -122.715), 11]]),
     ('muk-cl', 'MUKILTEO – CLINTON', [14, 5], [[14, 5]]),
     ('ed-king', 'EDMONDS – KINGSTON', [8, 12], [[8, (47.806, -122.44), 12]]),
     ('sea-bi', 'BAINBRIDGE – SEATTLE', [7, 3], [[7, (47.607, -122.42), 3]]),
     ('sea-br', 'SEATTLE – BREMERTON', [7, 4], [[7, (47.595, -122.45), (47.588, -122.53), (47.590, -122.556), (47.575, -122.590), 4]]),
     ('f-v-s', 'FAUNTLEROY – VASHON – SOUTHWORTH', [9, 22, 20], [[9, 22], [22, 20], [9, (47.517, -122.45), 20]]),
     ('pd-tal', 'PT DEFIANCE – TAHLEQUAH', [16, 21], [[16, 21]])]
def ll(q): return (T[q][1], T[q][2]) if isinstance(q, int) else q
def fit(name, pts, W, H, pad):
    lats=[p[0] for p in pts]; lons=[p[1] for p in pts]
    dlat=(max(lats)-min(lats)) or 0.01; dlon=((max(lons)-min(lons)) or 0.01)*COS
    ky=min(W/(dlon*(1+2*pad)), H/(dlat*(1+2*pad)*1.0))
    ky=min(ky, W/(0.02*(1+2*pad)))
    clat=(max(lats)+min(lats))/2; clon=(max(lons)+min(lons))/2
    return View(name, clon-(W/2)/(ky*COS), clat+(H/2)/ky, ky, W, H)
import sys
BIG = '--10' in sys.argv                                         # 10.1" set (1024x600, 2026-12-13): python3 tools/genwsfmaps.py --10
OVH, RVW, RVH, RGH = (514, 1024, 370, 514) if BIG else (394, 800, 250, 394)   # overview height, route view size, region height
views=[View('overview', -123.45, 48.66, OVH/(48.66-47.27), 340*OVH//394, OVH)]
for code,title,terms,legs in R:
    if code=='sea-bi': continue                                  # Bainbridge keeps its own detailed map (ferry_map_b)
    pts=[ll(q) for leg in legs for q in leg]
    views.append(fit(code, pts, RVW, RVH, 0.22 if len(terms)>2 else 0.32))
# zoomed-out rain & cloud map: exactly the rain-map box (525 x 394) over 48.95..46.95 N from 124.75 W.
# Must match R2_* in radar.ino (the weather grid is fetched over the same box).
views.append(View('region', -124.75, 48.95, RGH/2.0, RGH*4//3, RGH))   # 10.1": 685 x 514, same box
# 400 x 300 black-and-white boards (e-paper catch-up, Mat 2026-12-09): route views 400 x 196 above the sailings bar,
# and the same Puget Sound box at 400 x 300. Drawn 1-bit on the device (coverage >= 8 = land).
for code,title,terms,legs in R:
    if code=='sea-bi': continue
    pts=[ll(q) for leg in legs for q in leg]
    views.append(fit('e-'+code, pts, 400, 196, 0.22 if len(terms)>2 else 0.32))
views.append(View('e-region', -124.75, 48.95, 300/2.0, 400, 300))
def rle(a):
    q=np.clip((a.astype(int)*15+127)//255,0,15).flatten(); out=bytearray(); i=0
    while i<len(q):
        j=i; v=q[i]
        while j<len(q) and q[j]==v and j-i<4095: j+=1
        n=j-i; out+=bytes([(v<<4)|(n>>8), n&255]); i=j
    return out
hdr=['// Generated by tools/genwsfmaps.py: ferry maps for the all-routes overview and route views.','// Coastline (c) OpenStreetMap contributors, ODbL.','#pragma once','#include <stdint.h>',
     'struct WsfView { const char* code; const uint8_t* rle; uint32_t len; int16_t w, h; float lon0, lat1, ky, kx; };',
     'struct WsfTerm { int id; const char* name; float lat, lon; };',
     'struct WsfLeg { int16_t n; float pts[8][2]; };',
     'struct WsfRoute { const char* code; const char* title; int nTerm; int term[5]; int nLeg; WsfLeg leg[5]; int view; int eview; };',
     'const int WSF_NVIEWS = %d, WSF_NTERMS = %d, WSF_NROUTES = %d;' % (len(views), len(T), len(R)),
     'const int WSF_REGION = %d, WSF_EREGION = %d;   // the Puget Sound views (P4 rain map, 400x300 boards)' % ([v.name for v in views].index('region'), [v.name for v in views].index('e-region')),
     'extern const WsfView WSF_VIEWS[WSF_NVIEWS];','extern const WsfTerm WSF_TERMS[WSF_NTERMS];','extern const WsfRoute WSF_ROUTES[WSF_NROUTES];']
cpp=['#include "board.h"', '#if %sdefined(BOARD_CROWPANEL_P4_10)   // one map set per screen size' % ('' if BIG else '!'), '#include "wsf_maps.h"']
total=0; vdef=[]
for v in views:
    a=landmask(v); b=rle(a); total+=len(b)
    Image.fromarray(a).save('out/wsf_%s%s.png'%('10_' if BIG else '',v.name))
    cpp.append('static const uint8_t RLE_%s[] = {%s};'%(v.name.replace('-','_'),','.join(map(str,b))))
    vdef.append('{"%s", RLE_%s, %d, %d, %d, %.6ff, %.6ff, %.4ff, %.4ff}'%(v.name,v.name.replace('-','_'),len(b),v.W,v.H,v.lon0,v.lat1,v.ky,v.kx))
cpp.append('const WsfView WSF_VIEWS[WSF_NVIEWS] = {\n  '+',\n  '.join(vdef)+'\n};')
cpp.append('const WsfTerm WSF_TERMS[WSF_NTERMS] = {\n  '+',\n  '.join('{%d, "%s", %.4ff, %.4ff}'%(k,n,la,lo) for k,(n,la,lo) in T.items())+'\n};')
rdef=[]; vi={v.name:i for i,v in enumerate(views)}
for code,title,terms,legs in R:
    ls=[]
    for leg in legs:
        p=[ll(q) for q in leg]; ls.append('{%d, {%s}}'%(len(p),','.join('{%.4ff, %.4ff}'%q for q in p)))
    rdef.append('{"%s", "%s", %d, {%s}, %d, {%s}, %d, %d}'%(code,title,len(terms),','.join(map(str,terms)),len(legs),', '.join(ls),vi.get(code,-1),vi.get('e-'+code,-1)))
cpp.append('const WsfRoute WSF_ROUTES[WSF_NROUTES] = {\n  '+',\n  '.join(rdef)+'\n};')
cpp.append('#endif')
if not BIG: open('ferry_display/wsf_maps.h','w').write('\n'.join(hdr)+'\n')
open('ferry_display/wsf_maps10_data.cpp' if BIG else 'ferry_display/wsf_maps_data.cpp','w').write('\n'.join(cpp)+'\n')
print('maps: %d views, %d bytes'%(len(views),total))
