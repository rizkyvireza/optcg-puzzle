import json,base64,glob,hashlib,os
C=json.load(open('cards.json'));img=json.load(open('img.json'));B=[]
seen=set()
for f in sorted(glob.glob('bank/*.txt')):
    for l in open(f):
        t=l.split()
        if len(t)!=6 or len(t[5])!=548*2: continue
        k,sv,n,nodes=int(t[0]),int(t[1]),int(t[2]),int(t[3]);h=hashlib.md5(t[5].encode()).hexdigest()[:8]
        if h in seen: continue
        seen.add(h);b=bytes.fromhex(t[5]);B.append(dict(id=h,k=k,sv=sv/n,nodes=nodes,s=base64.b64encode(b).decode(),me=b[0],op=b[208]))
import math,random
random.seed(5)
def score(p): return math.log10(p['nodes']+1)-6*p['sv']
sel=[]
OK=json.load(open('ok.json')) # only puzzles that passed the full playthrough
B=[p for p in B if p['id'] in OK]
W=[p for p in B if p['k']==1 and p['nodes']>=60];H=[p for p in B if p['k']==3]
import os as _o
DROP=set(open('drop.txt').read().split()) if _o.path.exists('drop.txt') else set()
W=[p for p in W if p['id'] not in DROP];H=[p for p in H if p['id'] not in DROP]
random.shuffle(H);c3={};h2=[]
for p in H:
    if c3.get(p['me'],0)<int(_o.environ.get('CAP','66')): c3[p['me']]=c3.get(p['me'],0)+1;h2.append(p)
H=h2
# spread lethal puzzles evenly over the nine matchups
random.shuffle(W);cnt={};w2=[]
cap=int(_o.environ.get('CAP','66'))//3
for p in W:
    m=(p['me'],p['op'])
    if cnt.get(m,0)<cap: cnt[m]=cnt.get(m,0)+1;w2.append(p)
for G in (w2,H):
    G.sort(key=score)
    for i,p in enumerate(G): p['d']=min(2,i*3//len(G)) if G else 0
sel=[]
for d in range(3):  # each day shows three different leaders where possible
    g={m:[p for p in w2+H if p['d']==d and p['me']==m] for m in(1,2,3)}
    for m in g: random.shuffle(g[m])
    n=0
    while any(g.values()):
        m=(n+d)%3+1
        if not g[m]: m=max(g,key=lambda k:len(g[k]))
        sel.append(g[m].pop());n+=1
out=[dict(id=p['id'],k=p['k'],d=p['d'],s=p['s']) for p in sel]
t=open('src.html').read()
j=lambda x:json.dumps(x,ensure_ascii=False,separators=(',',':')).replace('</','<\\/')
t=t.replace('/*CARDS*/',j(C),1).replace('/*IMG*/',j(img),1).replace('/*BANK*/',j(out),1).replace('/*WASM*/',base64.b64encode(open('engine.wasm','rb').read()).decode(),1)
os.makedirs('dist',exist_ok=True);open('dist/index.html','w').write(t)
from collections import Counter
print(len(t)//1024,'KB',Counter((p['k'],p['d']) for p in out),Counter((p['k'],p['me']) for p in sel))
