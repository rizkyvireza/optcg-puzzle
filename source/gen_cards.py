import json
A=json.load(open('/home/claude/scrape/all.json'))
order=('OP18-060 OP18-079 OP17-039 '
'OP18-064 OP18-065 OP18-083 OP18-084 OP18-085 OP18-088 OP18-093 OP18-119 OP13-091 OP17-074 OP18-095 OP18-096 OP13-096 OP18-097 '
'OP18-098 OP18-104 OP18-106 OP18-111 OP18-112 OP18-099 OP18-100 OP18-101 OP18-103 OP18-105 OP18-107 OP18-109 OP18-110 OP18-113 OP18-116 OP18-117 EB04-058 OP16-119 OP17-109 '
'OP17-040 OP17-042 OP17-044 OP17-045 OP17-046 OP17-048 OP17-049 OP17-050 OP17-054 OP17-055 OP17-056 OP17-057 OP17-118').split()
n=lambda x:0 if x in('','-') else int(x)
names={}
rows=['{0}'];js=[None];defs=[]
for i,k in enumerate(order,1):
    c=A[k];t=c['traits'];f=0
    for b,on in enumerate(['Holy Knights of God' in t,'Celestial Dragons' in t,'CP' in t,'Rocks Pirates' in t,'Vice Admiral' in t,'Five Elders' in t,'Big Mom Pirates' in t]): f|=on<<b
    nm=names.setdefault(c['name'],len(names)+1)
    ty={'LEADER':0,'CHARACTER':1,'EVENT':2,'STAGE':3}[c['type']]
    tr=1 if c['trigger'] else 0
    rows.append('{%d,%d,%d,%d,%d,%d,%d}'%(ty,n(c['cost']),n(c['power'])//1000,n(c['counter'])//1000,f,nm,tr))
    defs.append('#define C_%s %d'%(k.replace('-','_'),i))
    js.append(dict(code=k,name=c['name'],type=c['type'],cost=n(c['cost']),power=n(c['power']),counter=n(c['counter']),color=c['color'],traits=t,text=c['text'],trigger=c['trigger']))
open('cards.h','w').write('\n'.join(defs)+'\n#define NC %d\nstatic const Card K[NC]={\n%s};\n'%(len(order)+1,',\n'.join(rows)))
json.dump(js,open('cards.json','w'),ensure_ascii=False)
print(len(order))
