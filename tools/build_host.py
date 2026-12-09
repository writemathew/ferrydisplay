import re,glob,os,sys
d='ferry_display'
files=['ferry_display.ino']+sorted(f for f in os.listdir(d) if f.endswith('.ino') and f!='ferry_display.ino')
src=''.join(open(os.path.join(d,f)).read()+'\n' for f in files)
# prototypes: column-0 function definitions "type name(args) {"
pr=[]
def protos(text):
  out=[]
  for m in re.finditer(r'^([A-Za-z_][\w:<>\*&\s]*?[\s\*&])(\w+)\(([^;{}()]*(?:\([^)]*\)[^;{}()]*)*)\)\s*\{',text,re.M):
    t=m.group(1).strip()
    if t.split()[0] in('if','for','while','else','return','switch','template','enum','struct'):continue
    a=re.sub(r'=\s*[^,)]+','',m.group(3))
    out.append(f'{t} {m.group(2)}({a});')
  return out
for f in files:                       # native-only files: their prototypes only where BOARD_NATIVE is on (the IDE preprocesses first)
  t=open(os.path.join(d,f)).read()
  if f.startswith('znative'): pr+=['#if BOARD_NATIVE']+protos(t)+['#endif']
  else: pr+=protos(t)
src_done=True
for m in ([] if src_done else re.finditer(r'^([A-Za-z_][\w:<>\*&\s]*?[\s\*&])(\w+)\(([^;{}()]*(?:\([^)]*\)[^;{}()]*)*)\)\s*\{',src,re.M)):
    t=m.group(1).strip()
    if t.split()[0] in('if','for','while','else','return','switch','template','enum','struct'):continue
    a=re.sub(r'=\s*[^,)]+','',m.group(3))
    pr.append(f'{t} {m.group(2)}({a});')
open('sim/_proto.h','w').write('\n'.join(pr)+'\n')
inc=re.findall(r'^#include.*$',src,re.M)
# like the Arduino IDE: prototypes go just before the first function definition
m0=re.search(r'^([A-Za-z_][\w:<>\*&\s]*?[\s\*&])(\w+)\(([^;{}()]*(?:\([^)]*\)[^;{}()]*)*)\)\s*\{',src,re.M)
k=m0.start()
open('sim/_sketch.cpp','w').write('#include "Arduino.h"\n'+src[:k]+'#include "_proto.h"\n'+src[k:])
