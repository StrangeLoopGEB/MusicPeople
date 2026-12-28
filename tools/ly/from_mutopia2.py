from render import *
import glob
f=M+'TelemannGP/TelemannGP-canons-sonate1/TelemannGP-canons-sonate1.ly'
t=open(f,encoding='utf-8-sig').read(); i=t.index('allegro ='); t=t[i:t.index('\\paper{')]; t=re.sub(r'\\segno _"[^"]*"','',t).replace('^\\staccatissimo','').replace('_\\fermata','').replace('\\fermata','').translate({91:32,93:32,40:32,41:32}).replace('\\bar".|."','').replace('^\\staccat','')
r,k=run('tele',t,['\\transpose c c\' \\allegro','{ R2 \\transpose c c\' \\allegro }'],'2/4'); print([(len(x),(x[-1][0]+x[-1][1])/k/2,min(p for _,_,p in x),max(p for _,_,p in x)) for x in r],k)
S=json.load(open('scores.json')); S['tele']=dict(time='2/4',bar=k*2,v=r)
fj='{ \\repeat unfold 2 { f\'4 g\' a\' f\' } \\repeat unfold 2 { a\'4 bes\' c\'\'2 } \\repeat unfold 2 { c\'\'8 d\'\' c\'\' bes\' a\'4 f\' } \\repeat unfold 2 { f\'4 c\' f\'2 } }'
r,k=run('jacq','',[fj],'4/4'); S['jacq']=dict(time='4/4',bar=k*4,v=r); print(len(r[0]),r[0][-1]); json.dump(S,open('scores.json','w'))
