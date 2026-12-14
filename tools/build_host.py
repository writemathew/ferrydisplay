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
# Like the Arduino IDE, which preprocesses before making prototypes: a function inside an #if gets its prototype
# only where that #if is on. (2026-12-14: a P4 build failed on GitHub because of a function that exists only on e-paper.)
FN=re.compile(r'^([A-Za-z_][\w:<>\*&\s]*?[\s\*&])(\w+)\(([^;{}()]*(?:\([^)]*\)[^;{}()]*)*)\)\s*\{',re.M)
def conds_at(text):                   # list of (offset, condition stack) at each function definition
  stack=[]; out={}; pos=0
  lines=text.split('\n'); offs=[]
  for ln in lines: offs.append(pos); pos+=len(ln)+1
  starts={m.start():m for m in FN.finditer(text)}
  li=0
  for i,ln in enumerate(lines):
    st=ln.strip()
    m=re.match(r'#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)',st)
    if m:
      k,c=m.group(1),re.sub(r'//.*','',m.group(2)).strip()
      if k=='if': stack.append([c,False])
      elif k=='ifdef': stack.append(['defined(%s)'%c,False])
      elif k=='ifndef': stack.append(['!defined(%s)'%c,False])
      elif k=='elif' and stack: stack[-1]=['!(%s) && (%s)'%(stack[-1][0],c),False]
      elif k=='else' and stack: stack[-1][1]=not stack[-1][1]
      elif k=='endif' and stack: stack.pop()
    if offs[i] in starts: out[offs[i]]=[(c,e) for c,e in stack]
  return out
for f in files:
  t=open(os.path.join(d,f)).read()
  cs=conds_at(t)
  for m in FN.finditer(t):
    ty=m.group(1).strip()
    if ty.split()[0] in('if','for','while','else','return','switch','template','enum','struct'):continue
    a=re.sub(r'=\s*[^,)]+','',m.group(3))
    st=cs.get(m.start(),[])
    for c,e in st: pr.append('#if %s(%s)'%('!' if e else '',c))
    pr.append(f'{ty} {m.group(2)}({a});')
    pr+=['#endif']*len(st)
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
