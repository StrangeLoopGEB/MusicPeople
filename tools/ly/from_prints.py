from render import *
pre='\\include "/home/claude/w/tools/ly/offering.ily"'
G=[('perp',['\\perpLead','\\perpFoll','\\perpThem'],'4/4'),('crab',['\\crab'],'4/4'),('unis',['\\unisLead','\\unisFoll','\\unisBass'],'4/4'),('cont',['\\contThem','\\contLead','\\contFoll'],'4/4'),('augm',['\\augmFoll','{ \\augmThemA \\augmThemA \\augmThemA }','{ \\augmLeadUp }','{ \\augmLeadA }'],'4/4'),('ton',['\\tonThem','\\tonBass','\\tonAlto'],'4/4'),('quaer',['\\quaer'],'4/4'),('four',['\\four'],'4/4')]
R={}
for n,v,t in G:
    r,k=run(n,pre,v,t); R[n]=r; print(n,k,[(len(x),(x[-1][0]+x[-1][1])/k/4) for x in r])
r,k=run('fid','\\include "/home/claude/w/tools/ly/fidelio.ily"',['\\marz','\\leon','\\jaqu','\\rocc','\\bass'],'6/8'); R['fid']=r; print('fid',[(len(x),(x[-1][0]+x[-1][1])/k/3) for x in r])
json.dump(R,open('mine.json','w'))
