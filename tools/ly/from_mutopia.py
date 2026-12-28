from render import *
import glob
P='''nograce = #(define-music-function (m) (ly:music?) (music-filter (lambda (x) (not (music-is-of-type? x 'grace-music))) m))
'''
def pre(f):
    t=subprocess.run(['convert-ly',f],capture_output=True,text=True).stdout; t=re.split(r'(?m)^\s*\\score\s*\{',t)[0]; return re.sub(r'\\version.*','',t)+'\n'+P
V={3:('12/8',['sopranoOne','sopranoTwo','bass']),6:('3/8',['sopranoOne','sopranoTwo','bass']),9:('4/4',['sopranoOne','sopranoTwo','bass']),12:('3/4',['bassOne','soprano','bassTwo']),15:('2/4',['sopranoOne','sopranoTwo','bass']),18:('2/2',['alto','soprano','bass']),21:('4/4',['sopranoTwo','sopranoOne','bass']),24:('9/8',['sopranoOne','sopranoTwo','bass']),27:('6/8',['bass','soprano'])}
R={}
for v,(t,vs) in V.items():
    f=glob.glob(M+'BachJS/BWV988/bwv-988-v%02d/*.ly'%v)[0]
    r,k=run('v%02d'%v,pre(f),['\\nograce \\%s'%x for x in vs],t,v==6); a,b=map(int,t.split('/')); bar=k*4*a//b
    R['v%02d'%v]=dict(time=t,bar=bar,v=r); print(v,t,len(r),[(len(x),round((x[-1][0]+x[-1][1])/bar,2),min(p for _,_,p in x),max(p for _,_,p in x)) for x in r],'grain',min(d for x in r for _,d,_ in x))
for n,t in(('XII','9/16'),('XV','2/2')):
    f=M+'BachJS/BWV1080/contrapunctus%s/contrapunctus%s.ly'%(n,n); r,k=run(n,pre(f),['\\nograce \\right','\\nograce \\left'],t); a,b=map(int,t.split('/')); bar=k*4*a//b
    R[n]=dict(time=t,bar=bar,v=r); print(n,[(len(x),round((x[-1][0]+x[-1][1])/bar,2),min(p for _,_,p in x),max(p for _,_,p in x)) for x in r],'grain',min(d for x in r for _,d,_ in x))
d=M+'PachelbelJ/Canon_per_3_Violini_e_Basso/Canon_per_3_Violini_e_Basso-lys/'
r,k=run('pach','\n'.join('\\include "%s%s.ily"'%(d,x) for x in('violin_common','violin_one','violin_two','violin_three','violoncello'))+P,['\\nograce \\%s'%x for x in('violinone','violintwo','violinthree','violoncello')],'4/4')
R['pach']=dict(time='4/4',bar=k*4,v=r); print('pach',[(len(x),(x[-1][0]+x[-1][1])/k/4,min(p for _,_,p in x),max(p for _,_,p in x)) for x in r],'grain',min(d for x in r for _,d,_ in x))
json.dump(R,open('scores.json','w'))
