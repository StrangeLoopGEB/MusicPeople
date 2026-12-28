import json
S=json.load(open('scores.json')); O=json.load(open('mine.json'))
import itertools
D=[0,0,1,1,2,3,3,4,4,5,5,6]; Db=[0,1,1,2,2,3,3,4,5,5,6,6]
def dia(p,t): return p//12*7+t[p%12]
def imit(a,b,bar,t,slow=1):
    end=max(s for s,_,_ in b); best=(0,)
    B={}
    for tb in t:
        BB={(s,dia(p,tb)) for s,d,p in b}
        for q in range(0,12*8+1):
            dl=q*bar//8 if bar%8==0 else q*bar//9
            for sg in(1,-1):
                from collections import Counter; c=Counter(); n=0
                AA={s*slow+dl:dia(p,tb) for s,_,p in a if s*slow+dl<=end}
                for s,p in BB:
                    if s in AA: c[p-sg*AA[s]]+=1
                if c:
                    k,m=c.most_common(1)[0]; r=m/max(1,len(AA))
                    if len(AA)>30 and r>best[0]: best=(round(r,3),dl/bar,sg,k,m,len(AA))
    return best
for n,x in S.items():
    v=x['v']; 
    if n=='pach': print(n,imit(v[0],v[1],x['bar'],[D]),imit(v[0],v[2],x['bar'],[D])); continue
    print(n,x['time'],'0->1',imit(v[0],v[1],x['bar'],[D,Db]),'1->0',imit(v[1],v[0],x['bar'],[D,Db]))
x=S['XV']; print('XV aug',imit(x['v'][0],x['v'][1],x['bar'],[D,Db],2),imit(x['v'][1],x['v'][0],x['bar'],[D,Db],2))
Q=384
def prof(ls,total,loop=None):
    "sixteenth grid of sounding pitches"
    g=[[None]*(total) for _ in ls]
    for i,l in enumerate(ls):
        for s,d,p in l:
            for t in range(s//96,(s+d)//96):
                if t<total: g[i][t]=p
    return g
def bad(a,b,strong=2):
    n=m=0
    for t in range(0,len(a),strong):
        if a[t] and b[t]:
            n+=1; iv=abs(a[t]-b[t])%12; m+= 3 if iv in(1,11) else 1.5 if iv in(2,10,6) else 0
    return m/max(1,n)
q=O['quaer'][0]; full=16*16; # bar 1 is the upbeat; bars 2..16 loop, 15 bars = 240 sixteenths
g=prof([q],full)[0]; cyc=g[16:]; N=240
# upbeat equals last beat of the loop: c' d'
res=[]
C=[0,2,4,5,7,9,11]
import collections
# inversion as exact mirror p -> k - p, k any semitone, and scale mirror tried too
for dl in range(0,N,2):
    for k in range(80,150):
        inv=[k-cyc[(t-dl)%N] if cyc[(t-dl)%N] else None for t in range(N)]
        res.append((bad(cyc,inv),dl/16,k))
res.sort(); print('quaerendo',res[:12])
f=prof([O['four'][0]],28*16)[0]; N=28*16
for d in range(1,14):
    import math
    r=[f[(t-d*16)%N] for t in range(N)]
    print('four delay',d,'bars', round(bad(f,r),3),end='; ')
print()
fid=O['fid']; 
g=prof(fid,37*12)
names='marz leon jaq rocc bass'.split()
for i,j in itertools.combinations(range(5),2):
    out=[(t//12+1,(t%12)/2+1,g[i][t],g[j][t]) for t in range(0,444,2) if g[i][t] and g[j][t] and abs(g[i][t]-g[j][t])%12 in(1,11)]
    print(names[i],names[j],len(out),out[:8])
for n in('perp','unis','cont','ton'):
    r=O[n]; L=max(int((x[-1][0]+x[-1][1])/96) for x in r); g=prof(r,L)
    for i,j in itertools.combinations(range(3),2):
        out=[(t//16+1,(t%16)/4+1,g[i][t],g[j][t]) for t in range(0,L,2) if g[i][t] and g[j][t] and abs(g[i][t]-g[j][t])%12 in(1,11)]; print(n,i,j,len(out),out[:8])
