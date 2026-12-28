import re,sys,json
D='/home/claude/w/mut/ftp/BachJS/BWV1087/14-canons-bwv-1087/14-canons-bwv-1087-lys/'
SETS=[["violaUN","celloUN"],["violaDEUX","celloDEUX"],["violinTROIS","violaTROIS"],["violinQuatre","celloQuatre"],["violinCinqA","violinCinqB","violaCinq","celloCinq"],["violinSixOne","violinSixTwo","celloSix"],["violinOneSept","violinTwoSept","celloSept"],["violinOneHuit","violaHuit","celloHuit"],["violinOneNeuf","violinNeuf","celloNeuf"],["violinOneDix","violinTwoDix","violaDix","celloDix"],["violinOneOnze","violinTwoOnze","violinThreeOnze","violaOnze","celloOnze"],["violinOneDouze","violinTwoDouze","violinThreeDouze","violaDouze","celloDouze"],["violinOneTreize","violinTwoTreize","violinThreeTreize","violinFourTreize","violaTreize","celloTreize"],["violinOneQuatorze","violinTwoQuatorze","violaQuatorze","celloQuatorze"]]
ST={'c':0,'d':1,'e':2,'f':3,'g':4,'a':5,'b':6}; SEM=[0,2,4,5,7,9,11]
def body(txt,name):
    i=re.search(r'(?m)^%s = '%name,txt).end(); i=txt.index('{',i); d=0; j=i
    while True:
        d+= {'{':1,'}':-1}.get(txt[j],0); j+=1
        if d==0: return txt[i:j]
def parse(txt,name):
    s=body(txt,name); m=re.search(r"\\relative\s+([a-g])([,']*)\s*\{",s); st=ST[m[1]]+7*(3+m[2].count("'")-m[2].count(","))+7   # c = C3 = 48
    s=s[m.end():]; s=re.sub(r'%.*','',s); s=re.sub(r'\\set [^\n]*','',s); s=re.sub(r'\\markup\s*\{[^}]*\}','',s); s=re.sub(r'\\clef \w+|\\bar "[^"]*"|\\pageBreak','',s)
    s=re.sub(r'(?<=[a-g,\'])\s+(?=\d)','',s)
    t=0; dur=8; out=[]; tie=False
    for m in re.finditer(r"([a-grs])(isis|eses|is|es|s)?([,']*)(\d+)?(\.*)|(~)",s):
        if m[6]: tie=True; continue
        if m[4]: dur=32//int(m[4]); d=dur; 
        else: d=dur
        if m[5]: d=d*3//2; dur=d
        if m[1] in 'rs': t+=d; tie=False; continue
        k=ST[m[1]]; o=st//7; c=[7*(o+x)+k for x in(-1,0,1)]; n=min(c,key=lambda x:abs(x-st)); n+=7*(m[3].count("'")-m[3].count(",")); st=n
        a={'is':1,'es':-1,'s':-1}.get(m[2],0) if m[2] else 0
        midi=12*(n//7)+SEM[n%7]+a  # c4 -> 60 when n//7==5
        if tie and out and out[-1][2]==midi: out[-1][1]+=d
        else: out.append([t,d,midi,n,a])
        tie=False; t+=d
    return out,t
canons=[]
for i,names in enumerate(SETS):
    txt=open(D+'canon-%d.ly'%(i+1),encoding='utf-8-sig').read(); vs=[]
    for n in names:
        v,t=parse(txt,n); vs.append(v); 
    canons.append(vs); L=[parse(txt,n)[1] for n in names]
    print(i+1,'ticks',L,'range',[(min(x[2] for x in v),max(x[2] for x in v)) for v in vs],'first',[v[0][0] for v in vs])
NAMES=SETS
def cyc(v,P,a,total):
    "notes in [a,a+P) as set"
    return [(x[0]-a,x[1],x[3],x[4]) for x in v if a<=x[0]<a+P]
for i,vs in enumerate(canons):
    total=max(x[0]+x[1] for v in vs for x in v); best=None
    for P in (64,128):
        end=max(v[-1][0] for v in vs); end=min(v[-1][0] for v in vs)//P*P if True else 0
        lastb=(min(v[-1][0]+v[-1][1] for v in vs)-1)//32*32
        for E in range(0,lastb-P+1,32):
            ok=True
            for v in vs:
                for x in v:
                    if E<=x[0] and x[0]+P<lastb:
                        if not any(y[0]==x[0]+P and y[2]==x[2] and (y[1]==x[1] or y[0]+min(x[1],y[1])>=lastb) for y in v): ok=False; 
                    if x[0]-P>=E and x[0]<lastb and not any(y[0]==x[0]-P and y[2]==x[2] for y in v): ok=False
            if ok: best=(P,E,lastb); break
        if best: break
    print(i+1,'P,E,last',best,'total',total)
json.dump(canons,open('canons.json','w'))
