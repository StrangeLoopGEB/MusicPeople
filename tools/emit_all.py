"""Writes core/canons.h (types) and core/canons.cpp (every note). Input: canons2.json (the fourteen), ly/mine.json (read from the printed scores), ly/scores.json (typeset scores)."""
import json,os,sys
H=os.path.dirname(os.path.abspath(__file__)); OUT=sys.argv[1] if len(sys.argv)>1 else H+'/../core/goldberg'
ROLES='Ground GroundInv GroundBack GroundBackInv Leads FollowsInv Follows HalfInv Quarter Slow SlowInv Doubles Bass Theme Backwards Verse Answers Below'.split()
D=lambda l,o=0:(l,o,0); O=lambda l,o=0:(l,o,1); N=(-1,0,0)
CC=[]   # dicts
def add(label,title,by,lines,roles,seats,loop,cycle,tonic,minor=0,phrase=0,bar=32,beat=8,fine=1,climb=0,laps=0):
    "lines: [[on,len,pitch]] in ticks; notes from loop+cycle (or last) on are the close"
    CC.append(dict(label=label,title=title,by=by,lines=lines,roles=roles,seats=seats,loop=loop,cycle=cycle,last=None,tonic=tonic,minor=minor,phrase=phrase or cycle,bar=bar,beat=beat,fine=fine,climb=climb,laps=laps))
    return CC[-1]
# ---- the fourteen canons on the Goldberg ground, exactly as in 0.1.0
C=json.load(open(H+'/canons2.json'))
PE=[(64,192,256),(64,192,256),(64,64,192),(64,96,160),(64,64,192),(64,64,192),(64,64,256),(64,96,224),(64,64,256),(64,64,256),(64,128,256),(128,256,384),(64,512,640),(128,192,448)]
T=["Canon simplex","All' roverscio","Motu recto e contrario","Motu contrario e recto","Canon duplex a 4","Canon simplex a 3","Idem a 3","Il soggetto in alto, a 3","In unisono, post semifusam, a 3","Per syncopationes et ligaturas","Canon duplex a 5","Canon duplex a 5, on the slow ground","Canon triplex a 6","Per augmentationem et diminutionem"]
G,GI,GB,GBI,L,I,S,SI,Q,SL,SLI='Ground GroundInv GroundBack GroundBackInv Leads FollowsInv Follows HalfInv Quarter Slow SlowInv'.split()
R=[[G,GB],[GBI,GI],[GI,G],[G,GI],[L,I,G,GI],[L,I,G],[I,L,G],[I,G,L],[L,S,G],[L,GI,G,I],[I,L,I,L,G],[I,L,I,L,G],[L,SL,SLI,I,G,GI],[L,Q,SI,G]]
SE=[[[D(0,1)],[D(1,1)],[O(0)],[O(1)]],[[D(0,1)],[D(1,1)],[O(0)],[O(1)]],[[O(0)],[D(1,1)],[O(1)],[D(1,-1)]],[[O(0)],[D(0,1)],[D(1,1)],[O(1)]],
[[O(0)],[O(1)],[O(2)],[O(3)]],[[O(0)],[O(1)],[D(2,1)],[O(2)]],[[O(0)],[O(1)],[D(2,1)],[O(2)]],[[O(0)],[D(1,1)],[O(1)],[O(2)]],[[O(0)],[O(1)],[D(2,1)],[O(2)]],
[[O(0)],[O(1)],[O(2)],[O(3)]],[[O(0)],[O(1)],[O(3),O(2)],[O(4)]],[[O(0)],[O(1)],[O(3),O(2)],[O(4)]],[[O(0),O(1)],[O(3),O(2)],[O(4)],[O(5)]],[[O(0)],[O(1)],[O(2)],[O(3)]]]
for c,vs in enumerate(C):
    P,E,last=PE[c]; ls=[]
    for v in vs:
        a=[]
        for t,d,m,_,_ in v:
            if t>=E+P and t<last: continue
            if t>=last:
                if t<last+16: a.append([t,min(28,max(d,2)),m])
            else: a.append([t,min(d,255),m])
        if not any(x[0]>=last for x in a): s=[x for x in v if x[0]<last<x[0]+x[1]]; a.append([last,28,s[-1][2]])
        else: t,d,m=a[-1]; a[-1]=[t,last+28-t,m]
        ls.append(a)
    add('Canon %d'%(c+1),T[c],'Bach, on the ground of the Goldberg aria (BWV 1087)',ls,R[c],SE[c],E,P,7)['last']=last
sets=[('Goldberg ground',0,14)]
def newset(n): sets.append([n,len(CC),0])
def endset(): sets[-1][2]=len(CC)-sets[-1][1]; sets[-1]=tuple(sets[-1])
# ---- helpers
def tk(v,unit):
    o=[]
    for s,d,p in v:
        a=round(s/unit); b=round((s+d)/unit); assert abs(a*unit-s)<=2,(s,unit); o.append([a,max(1,b-a),p])
    return o
def merge(v):
    "one string at a time: where two notes start together keep the top one, and stop a note when the next begins"
    v=sorted(v,key=lambda x:(x[0],-x[2])); o=[]
    for x in v:
        if o and o[-1][0]==x[0]: continue
        if o and o[-1][0]+o[-1][1]>x[0]: o[-1][1]=x[0]-o[-1][0]
        o.append(list(x))
    return o
def split(v):
    "notes longer than a byte are held in two bows"
    o=[]
    for s,d,p in v:
        while d>192: o.append([s,192,p]); s+=192; d-=192
        o.append([s,d,p])
    return o
def upto(v,end): return [x for x in v if x[0]<end]
def close(v,end,p): return [[s,min(d,end-s),q] for s,d,q in upto(v,end)]+[[end,28,p]]
J=json.load(open(H+'/ly/scores.json')); M=json.load(open(H+'/ly/mine.json'))
def whole(key,bars,sel=None,unit=48):
    x=J[key]; bar=round(x['bar']/unit); v=[split(merge(tk(l,unit))) for l in x['v']]; return bar,v
# ---- the nine canons of the Goldberg Variations: once through, closing on their own last bar
newset('Goldberg Variations')
NM={3:"Canone all'Unisono",6:'Canone alla Seconda',9:'Canone alla Terza',12:'Canone alla Quarta, in moto contrario',15:'Canone alla Quinta, in moto contrario',18:'Canone alla Sesta',21:'Canone alla Settima',24:"Canone all'Ottava",27:'Canone alla Nona'}
BARS={3:16,6:32,9:16,12:32,15:32,18:32,21:16,24:32,27:32}; BEAT={3:12,6:12,9:8,12:8,15:8,18:16,21:8,24:12,27:12}; PH={3:2,6:8,9:2,12:4,15:4,18:4,21:2,24:4,27:4}
A='Answers'; B='Bass'
RO={3:[L,S,B],6:[S,L,B],9:[L,A,B],12:[I,L,B],15:[I,L,B],18:[L,A,B],21:[L,A,B],24:[L,A,B],27:[A,L]}
ST={3:[[O(0)],[O(1)],[D(2,1)],[O(2)]],6:[[O(0)],[D(1)],[O(1)],[O(2)]],9:[[O(0)],[O(1)],[D(2,1)],[O(2)]],12:[[O(1)],[D(0,1)],[O(0)],[O(2)]],15:[[O(0)],[D(1)],[O(1)],[O(2)]],18:[[O(1)],[O(0)],[D(2,1)],[O(2)]],21:[[O(1)],[D(0,1)],[O(0)],[O(2)]],24:[[O(0)],[D(1)],[O(1)],[O(2)]],27:[[O(1)],[D(1)],[D(0,1)],[O(0)]]}
for v in NM:
    bar,ls=whole('v%02d'%v,0)
    if v==6:   # typeset with first and second endings: first half with its first ending, second half with its second
        ls=[[x for x in l if x[0]<16*bar]+[[s-32*bar,d,p] for s,d,p in l if s>=48*bar] for l in ls]
    add('Variation %d'%v,NM[v],'Bach, Goldberg Variations (BWV 988)',ls,RO[v],ST[v],0,(BARS[v]-1)*bar,7,int(v in(15,21)),PH[v]*bar,bar,BEAT[v],laps=1)
endset()
# ---- the Musical Offering
newset('The Musical Offering'); W='Bach, The Musical Offering (BWV 1079)'; TH='Theme'
def mo(k,unit=48): return [merge(tk(l,unit)) for l in M[k]]
p=mo('perp'); add('Offering 1','Canon perpetuus super thema regium',W,[close(p[0],224,75),close(p[1],224,48),close(p[2],224,67)],[L,S,TH],[[O(0)],[D(2)],[O(2)],[O(1)]],64,160,0,1,32)
c=mo('crab')[0]; r=sorted([[576-s-d,d,q] for s,d,q in c]); add('Offering 2','Canon a 2, cancrizans (the crab)',W,[close(c,576,60),close(r,576,63)],[L,'Backwards'],[[O(0)],[D(1)],[O(1)],[D(0,-1)]],0,576,0,1,64)
u=mo('unis'); add('Offering 3','A 2 violini in unisono',W,[close(u[0],320,67),close(u[1],320,75),close(u[2],320,48)],[L,S,TH],[[O(0)],[O(1)],[D(2,1)],[O(2)]],64,256,0,1,64)
k=mo('cont'); add('Offering 4','Per motum contrarium',W,[close(k[0],160,79),close(k[1],160,63),close(k[2],160,48)],[TH,L,I],[[O(0)],[O(1)],[O(2)],[D(1,-1)]],32,128,0,1,64)
g=M['augm']; b8=[[s,d,q] for s,d,q in tk(g[1],24)]; la=tk(g[3],24); up=tk(g[2],24)
lead=up+[x for x in la if x[0]>=64]+[[s+512,d,q] for s,d,q in la]+[[s+1024,d,q] for s,d,q in la if s<128]
f=tk(g[0],24); f=[x for x in f if x[0]<1152]
add('Offering 5','Per augmentationem, contrario motu',W,[close(merge(f),1152,67),close(merge([x for x in b8 if x[0]<1152]),1152,63),close(merge(lead),1152,48)],[SI,TH,L],[[O(0)],[O(1)],[O(2)],[D(2,-1)]],128,1024,0,1,128,64,16,2)
t=mo('ton'); add('Offering 6','Per tonos, higher every time',W,[close(t[0],320,67),close(t[1],320,48),close(t[2],320,63)],[TH,L,A],[[D(0,1)],[O(0)],[O(2)],[O(1)]],64,256,0,1,128,32,8,1,2,6)
q=mo('quaer')[0]   # riddle: one line and "seek and ye shall find". Answer: upside down, two and a half bars later
def roll(first,cyc,L,start,end):
    o=list(first); n=start
    while n<end:
        o+=[[s+n,d,x] for s,d,x in cyc if s+n<end]; n+=L
    return o
one=roll([x for x in q if x[0]<32],[[s-32,d,x] for s,d,x in q if s>=32],480,32,608)
two=[[s+80,d,110-x] for s,d,x in one if s+80<608]
add('Offering 7','Quaerendo invenietis, a 2',W,[close(merge(one),608,63),close(merge(two),608,48)],[L,I],[[D(0,1)],[D(1,1)],[O(0)],[O(1)]],128,480,0,1,96)
h=mo('four')[0]; f4=[]
for i,o in enumerate((0,0,-12,-24)):
    x=roll([],h,896,224*i,672+896); f4.append(close(merge([[s,d,z+o] for s,d,z in x]),1568,(74,70,62,43)[i]))
add('Offering 8','Quaerendo invenietis, a 4',W,f4,[L,S,S,S],[[O(0)],[O(1)],[O(2)],[O(3)]],672,896,7,1,32)
endset()
# ---- Pachelbel
newset("Pachelbel's Canon"); bar,p=whole('pach',56); p=[close(l,1792,l[-1][2]) for l in p]
add('Canon in D','Canon per 3 Violini e Basso','Johann Pachelbel',p,[L,S,S,G],[[O(0)],[O(1)],[O(2)],[O(3)]],0,56*32,2,0,64,laps=1); endset()
# ---- Beethoven
newset('Fidelio quartet'); m,l,j,r,b=[merge(tk(x,48)) for x in M['fid']]; bb=24
cello=[x for x in b if x[0]<17*bb-4]+r; viola=[x for x in b if 17*bb<=x[0]<25*bb-4]+j
add('Mir ist so wunderbar','Quartet from Fidelio, Act I','Ludwig van Beethoven',[m,l,viola,cello],[L,S,'Verse','Verse'],[[O(0)],[O(1)],[O(2)],[O(3)]],0,36*bb,7,0,96,bb,12,laps=1); endset()
# ---- others
newset('More canons')
bar,x=whole('XII',0); add('Canon alla Ottava','from The Art of Fugue','Bach, The Art of Fugue (BWV 1080)',x,[L,A],[[O(0)],[D(0)],[D(1,1)],[O(1)]],0,102*bar,2,1,8*bar,bar,6,laps=1)
bar,x=whole('XV',0); add('Per augmentationem','in contrario motu, from The Art of Fugue','Bach, The Art of Fugue (BWV 1080)',x,[L,SI],[[O(0)],[D(0)],[D(1,1)],[O(1)]],0,108*bar,2,1,4*bar,bar,16,laps=1)
bar,x=whole('tele',0); e=J['tele']['v'][0][-1][0]//48; assert e%bar==0   # the leader's last bar, where the follower stops too
add('Canonic sonata','Allegro from Sonata I for two violins','Georg Philipp Telemann',[close(x[0],e,55),close(x[1],e,67)],[L,S],[[O(0)],[O(1)],[D(1,-1)],[D(0,-1)]],0,e,7,0,8*bar,bar,8,laps=1)
y=tk(J['jacq']['v'][0],48); fj=[]
for i,o in enumerate((12,0,0,-12)): fj.append(close(merge([[s,d,z+o] for s,d,z in roll([],y,256,64*i,448)]),448,(77,69,60,53)[i]))
add('Frère Jacques','a round in four','Traditional',fj,[L,S,S,S],[[O(0)],[O(1)],[O(2)],[O(3)]],192,256,5,0,64,32,8); endset()
sets.append(('Anything',0,len(CC)))
# ---- write
def cs(s): return '"'+s.replace('"','\\"')+'"'
o=['// Every note they can play. Made by tools/emit_all.py; see README.md for where each score came from.','#include "canons.h"','','namespace goldberg','{']; tab=[]
for n,c in enumerate(CC):
    last=c['last'] if c['last'] is not None else c['loop']+c['cycle']; c['last']=last; refs=[]
    assert last+300<65536
    for i,l in enumerate(c['lines']):
        l=[x for x in l if x[0]<last]+[x for x in l if x[0]>=last]; assert all(a[0]<b[0] for a,b in zip(l,l[1:])),(c['label'],i,[(a,b) for a,b in zip(l,l[1:]) if a[0]>=b[0]][:3]); assert all(0<x[1]<256 for x in l),(c['label'],i)
        ps=sorted(x[2] for x in l); cut=n>=14; lo=ps[int(len(ps)*.04)] if cut else ps[0]; hi=ps[-1-int(len(ps)*.08)] if cut else ps[-1]
        o.append('static constexpr Note k%d_%d[] = { %s };'%(n+1,i,', '.join('{ %d, %d, %d }'%tuple(x) for x in l))); refs.append('{ k%d_%d, %d, r%s, %d, %d }'%(n+1,i,len(l),c['roles'][i],lo,hi)); c['lines'][i]=l
    tail=max(x[0]+x[1] for l in c['lines'] for x in l)-last
    st=', '.join('{ '+', '.join('{ %d, %d, %d }'%x for x in (s+[N])[:2])+' }' for s in c['seats']); own=sum(any(x[2] for x in s) for s in c['seats'])
    tab.append('    { %s, %s, %s, %d, %d, %d, %d, %d, %d, %d, %s, %d, %d, %d, %d, %d, %d, { %s }, { %s } },'%(cs(c['label']),cs(c['title']),cs(c['by']),len(c['lines']),own,c['loop'],c['cycle'],last,tail,c['tonic'],'true' if c['minor'] else 'false',c['phrase'],c['bar'],c['beat'],c['fine'],c['climb'],c['laps'],', '.join(refs),st))
    print('%2d %-22s loop %4d cycle %4d tail %3d phrase %3d notes %s'%(n,c['label'],c['loop'],c['cycle'],tail,c['phrase'],[len(l) for l in c['lines']]))
o+=['','const Canon kCanon[kCanons] = {']+tab+['};','} // namespace goldberg','']; open(OUT+'/canons.cpp','w').write('\n'.join(o))
h='''// The music: every canon the household knows, and how they're grouped. The notes themselves are in canons.cpp.
#pragma once
#include <cstdint>

namespace goldberg
{
/** Times are in ticks from the start of the canon: 32nd notes, or 64ths where `fine` is 2. */
struct Note { uint16_t on; uint8_t len, pitch; };
enum Role { %s };
struct Line { const Note* n; int count; int role; int lo, hi; /* near enough the lowest and highest notes */ };
struct Seat { int8_t line, octave, own; };
struct Canon
{
    const char* label; const char* title; const char* by;
    int lines, own;             // how many lines, and how many players it takes to cover them
    int loop, cycle, last;      // `loop` to `loop + cycle` comes round for as long as they like; notes from `last` on are the close
    int tail;                   // how long the close lasts
    int tonic; bool minor;      // the key it was written in
    int phrase;                 // people join, leave and turn the page at multiples of this
    int bar, beat, fine;        // the metre, in ticks
    int climb, laps;            // semitones higher each time round, and how many times round they'd naturally go (0: as they feel)
    Line line[6]; Seat seat[4][2];
};
inline constexpr int kCanons = %d;
extern const Canon kCanon[kCanons];

struct Set { const char* name; int first, count; };
enum Music { mGround, mVariations, mOffering, mPachelbel, mFidelio, mMore, mAnything, kSets };
inline constexpr Set kSet[kSets] = { %s };
} // namespace goldberg
'''%(', '.join('r'+x for x in ROLES),len(CC),', '.join('{ %s, %d, %d }'%(cs(a),b,c) for a,b,c in sets)); open(OUT+'/canons.h','w').write(h); json.dump(CC,open('/tmp/cc.json','w')); print(sets)
