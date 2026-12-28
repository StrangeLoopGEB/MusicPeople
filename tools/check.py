import json
C=json.load(open('canons.json'))
# canon 12: viola C natural in bars 6 and 10 is a dropped sharp (bar 2 has it, and the violin sounds C sharp in the same bar)
for x in C[11][3]:
    if x[2]==60 and x[0] in (184,312) or (x[2]%12==0 and x[4]==0 and x[0]%128==56): print('fix',x); x[2]+=1; x[4]=1
def mism(vs,P,E,last):
    o=[]
    for i,v in enumerate(vs):
        for x in v:
            if x[0]-P>=E and x[0]<last and not any(y[0]==x[0]-P and y[2]==x[2] for y in v): o.append((i,x[:3],[y[:3] for y in v if y[0]==x[0]-P]))
    return o
for c,P,E,last in ((11,128,192,384),(12,64,512,640),(13,128,192,448)): print(c+1,mism(C[c],P,E,last)[:12])
PE={0:(64,160,256),1:(64,160,256),2:(64,64,192),3:(64,64,160),4:(64,64,192),5:(64,64,192),6:(64,32,256),7:(64,64,224),8:(64,32,256),9:(64,64,256),10:(64,128,256),11:(128,192,384),12:(64,512,640),13:(128,192,448)}
def cyc(v,P,E): return {(x[0]-E)%P:x[3] for x in v if E<=x[0]<E+P}
for c,vs in enumerate(C):
    P,E,_=PE[c]; cs=[cyc(v,P,E) for v in vs]
    for i in range(len(vs)):
        for j in range(len(vs)):
            if i==j: continue
            best=(0,)
            for kind in ('same','inverted','backwards','back+inv','half speed inv','quarter inv','half speed','quarter'):
                f={'half speed inv':2,'half speed':2,'quarter':4,'quarter inv':4}.get(kind,1); inv='inv' in kind and -1 or 1; back='back' in kind
                a=cs[i]; b=cs[j]
                for d in range(0,P,1):
                    from collections import Counter
                    if back:
                        # compare onsets of quarter-note lines only
                        a2={(-t)%P:s for t,s in a.items()}
                    else: a2=a
                    k=Counter(); 
                    for t,s in b.items():
                        # follower time t corresponds to leader time (t-d)/f, any wrap
                        for w in range(f):
                            q=(t-d+w*P)
                            if q%f==0 and (q//f)%P in a2: k[s-inv*a2[(q//f)%P]]+=1; break
                    if k:
                        n=k.most_common(1)[0]; score=n[1]/max(1,len(b))
                        if score>best[0]+1e-9: best=(score,kind,d/8,n[0])
            if best[0]>.8: print('canon',c+1,'voice',j,'=',best[1],'of voice',i,'after',best[2],'beats, step',best[3],'%.0f%%'%(best[0]*100))
json.dump(C,open('canons2.json','w'))
