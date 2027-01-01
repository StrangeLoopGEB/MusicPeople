# Made Goldberg's violin. The double bass it also made, for the cello, isn't used since 0.11.0: see takes.py. Don't run this over zones.h as it stands.
import numpy as np, os, subprocess, json
from scipy.io import wavfile
from scipy.signal import resample_poly, butter, sosfiltfilt
from scipy.interpolate import CubicSpline
import warnings; warnings.filterwarnings('ignore')
B='/home/claude/w/VSCO-2-CE/Strings/'
def load(f):
    sr,x=wavfile.read(f); x=x.astype(float)
    if x.ndim>1: x=x[:,np.argmax((x**2).sum(0))]
    return sr,x/np.abs(x).max()
def rms(x,n): c=np.cumsum(np.concatenate([[0],x**2])); i=np.arange(len(x)); a=np.clip(i-n//2,0,len(x)); b=np.clip(i+n//2,0,len(x)); return np.sqrt((c[b]-c[a])/np.maximum(1,b-a))
def track(x,sr,f,bw=.045):
    N=len(x); M=1<<int(np.ceil(np.log2(N))); X=np.fft.fft(x,M); fr=np.fft.fftfreq(M,1/sr); num=0; den=1e-20; k=max(3,int(sr*.004))|1
    for h in range(1,7):
        if h*f>sr*.4: break
        w=np.exp(-.5*((fr-h*f)/(min(h*f*bw,.3*f)+2))**2)*(fr>0)*2; z=np.fft.ifft(X*w)[:N]; d=z[1:]*np.conj(z[:-1]); d=np.concatenate([d[:1],d]); v=np.angle(d)*sr/2/np.pi/h; e=abs(z)**2*h*h; num=num+v*e; den=den+e
    return num/den,1
def flat(x,sr,f,on,passes=5):
    y=x; q0=None
    for p in range(passes):
        q,_=track(y,sr,f,.045 if p<2 else .03)
        if q0 is None: q0=q
        r=np.clip(q/f,2**(-.7/12),2**(.7/12)); a=int((on+.1)*sr); r=sosfiltfilt(butter(2,[14,24,30,30,30][p],fs=sr,output='sos'),r); r[:a]=np.median(r[a:a+int(.25*sr)]) if p==0 else r[a]
        P=np.concatenate([[0],np.cumsum(r)])[:-1]; m=np.arange(0,int(P[-1])); t=np.interp(m,P,np.arange(len(P))); up=resample_poly(y,2,1); y=CubicSpline(np.arange(len(up))/2,up)(t)
    return y,q0
def cents(q,f): return 1200*np.log2(np.clip(q/f,.5,2))
zones=[]; pcm=[]
def sustain(kind,f,midi,keep,L0,L1,dec):
    sr,x=load(B+f); fz=440*2**((midi-69)/12); e=rms(x,int(.02*sr)); top=np.percentile(e,90); on=np.argmax(e>.35*top)/sr; s0=max(0,int((on-.25)*sr)); x=x[s0:s0+int((keep+.9)*sr)]; on-=s0/sr
    if dec>1: x=resample_poly(x,1,dec); sr//=dec
    y,q=flat(x,sr,fz,on); q2,_=track(y,sr,fz); a,b=int((on+.5)*sr),int((on+keep-.3)*sr)
    # level out bow wobble once the note is speaking
    e=rms(y,int(.2*sr)); ref=e[a:b].mean(); g=(ref/np.maximum(e,ref*.25))**.8; w=np.clip((np.arange(len(y))/sr-on-.15)/.3,0,1); y=y*(1+(g-1)*w); y*=.16/np.sqrt((y[a:b]**2).mean())
    # loop: whole number of periods, so harmonics meet
    per=sr/fz; best=None; fade=int(.22*sr)
    for L in np.arange(L0,L0+.5,.04):
        la=int((on+L)*sr); u=y[la-fade:la]; lo=la+int(1.0*sr*dec**.5); hi=min(len(y)-20,int((on+L1+.3)*sr)); seg=y[lo-fade:hi]; M=1<<int(np.ceil(np.log2(len(seg)+fade))); xc=np.fft.irfft(np.fft.rfft(seg,M)*np.conj(np.fft.rfft(u,M)),M)[:len(seg)-fade]; cs=np.cumsum(np.concatenate([[0],seg**2])); en=cs[fade:fade+len(xc)]-cs[:len(xc)]; r=xc/np.sqrt((u*u).sum()*np.maximum(en,1e-9)); i=int(np.argmax(r))
        if best is None or r[i]>best[0]: best=(r[i],lo+i-la,la)
    tq,_=track(y[a:b],sr,fz,.02); k=int(.1*sr); midi_true=midi+12*np.log2(np.median(tq[k:-k])/fz)
    c,n,la=best; le=la+n; th=np.linspace(0,1,fade); corr=max(0,c); g=1/np.sqrt(th**2+(1-th)**2+2*th*(1-th)*corr); y=y[:le+8].copy(); y[le-fade:le]=(y[le-fade:le]*(1-th)+y[la-fade:la]*th)*g; y[le:le+8]=y[la:la+8]
    ee=rms(y,int(.01*sr)); att=np.argmax(ee>.45*.16); st=max(0,att-int(.03*sr)); y=y[st:]; y[:int(.004*sr)]*=np.linspace(0,1,int(.004*sr))
    print('%-34s midi %d vib %.0f->%.0f cents loop corr %.2f len %.2fs loop %.2fs peak %.2f'%(os.path.basename(f),midi,np.std(cents(q[a:b],fz)),np.std(cents(q2[a:b],fz)),c,len(y)/sr,n/sr,abs(y).max()))
    print('   true',round(float(midi_true),3)); add(kind,y,sr,float(midi_true),att-st,la-st,le-st)
def pizz(kind,f,midi,dec,keep):
    sr,x=load(B+f)
    if dec>1: x=resample_poly(x,1,dec); sr//=dec
    on=np.argmax(abs(x)>.25*abs(x).max()); x=x[max(0,on-int(.004*sr)):][:int(keep*sr)]; k=int(.25*len(x)); x[-k:]*=np.linspace(1,0,k)**2; x*=.7/abs(x).max(); x[:20]*=np.linspace(0,1,20)
    # true pitch from the ring: every harmonic, weighted by its strength
    fz=440*2**((midi-69)/12); q,_=track(x,sr,fz,.05); a,b=int(.06*sr),int(.4*sr); best=(0,np.median(q[a:b]))
    x*=.13/np.sqrt((x[:int(.25*sr)]**2).mean()); x=np.tanh(x/1.2)*1.2
    tm=69+12*np.log2(best[1]/440); print('%-34s midi %.2f %.2fs'%(os.path.basename(f),tm,len(x)/sr)); tm={45:45.14,56:55.94}.get(midi,tm) if kind==3 else tm; add(kind,x,sr,tm,0,0,0)   # those two: the body's own 112 Hz fools the tracker, so taken from the third and fifth harmonics
off={44100:0,22050:0}; bank={44100:[],22050:[]}
def add(kind,y,sr,root,att,la,le):
    y=np.concatenate([y,np.zeros(64)]); zones.append((kind,0 if sr==44100 else 1,off[sr],len(y),root,att,la,le)); bank[sr].append(y); off[sr]+=len(y)
for n,m in (('G3',55),('A3',57),('C4',60),('E4',64),('G4',67),('A4',69),('C5',72),('E5',76),('G5',79),('A5',81),('C6',84),('E6',88)): sustain(0,'Solo Violin/Arco Vib/LLVln_ArcoVib_%s_f.wav'%n,m,3.0,.9,2.7,1)
for n,m in (('E0',28),('F#0',30),('G0',31),('A#0',34),('C1',36),('D1',38),('F#1',42),('G#1',44),('A1',45),('C#2',49),('E2',52),('G#2',56),('B2',59)): sustain(1,'Solo Contrabass/SusNV/BKCtbss_SusNV_%s_v3_rr1.wav'%n,m,4.6,1.5,4.3,2)
for n,m in (('G3',55),('C4',60),('E4',64),('A4',69),('C5',72),('E5',76),('G5',79),('A5',81),('E6',88)): pizz(2,'Solo Violin/Pizz/LLVln_Pizz_%s_f_RR2.wav'%n,m,1,.8)
for n,m in (('E0',28),('G0',31),('C1',36),('E1',40),('A1',45),('C#2',49),('E2',52),('G#2',56)): 
    f='Solo Contrabass/Pizz/BKCtbss_Pizz_%s_v%d_rr1.wav'%(n,3 if n in('E0','G0','C1','E1') else 1)
    if n=='E1': continue
    pizz(3,f,m,2,1.8)
out='/home/claude/w/goldberg/Resources/samples'; os.makedirs(out,exist_ok=True)
for sr,nm in ((44100,'violin'),(22050,'bass')):
    y=np.concatenate(bank[sr]); print(nm,len(y)/sr,'s peak',abs(y).max()); y=np.clip(y/1.6,-1,1); wavfile.write('/tmp/%s.wav'%nm,sr,(y*32767).astype(np.int16)); subprocess.run(['ffmpeg','-y','-loglevel','error','-i','/tmp/%s.wav'%nm,'-c:a','libvorbis','-q:a','7','-map_metadata','-1',out+'/%s.ogg'%nm],check=True); print(os.path.getsize(out+'/%s.ogg'%nm))
h=['// Made by tools/samples.py. Where each recorded note is in violin.ogg (44.1 kHz) and bass.ogg (22.05 kHz).','#pragma once','namespace goldberg','{','struct Zone { int kind, bank, at, len; float root; int attack, loop, end; };   // kind: 0 violin, 1 bass, 2 violin plucked, 3 bass plucked','inline constexpr Zone kZone[] = {']+['    { %d, %d, %d, %d, %.3ff, %d, %d, %d },'%z for z in zones]+['};','} // namespace goldberg','']
open('/home/claude/w/goldberg/core/zones.h','w').write('\n'.join(h))
