"""Makes keys.ogg and core/keys.h from the English harpsichord in VCSL (Versilian Studios, CC0). Arg: the folder that holds Sustains and Releases."""
import numpy as np, subprocess, sys, os
from scipy.io import wavfile
import warnings; warnings.filterwarnings('ignore')
B=sys.argv[1]; H=os.path.dirname(os.path.abspath(__file__))+'/..'; SR=44100
def load(f):
    sr,x=wavfile.read(f); assert sr==SR; x=x.astype(float); return x.mean(1) if x.ndim>1 else x
def pitch(x,m):
    S=np.log(1e-9+abs(np.fft.rfft(x[3500:3500+65536]*np.hanning(65536),1<<19))); fr=SR/(1<<19); f=440*2**((m-69)/12); c=np.arange(-40,41)
    return m+c[int(np.argmax([sum(S[int(round(f*2**(k/1200)*h/fr))] for h in range(1,7)) for k in c]))]/100
Z=[]; P=[]; at=0
def add(kind,x,root):
    global at
    x=np.concatenate([x,np.zeros(64)]); Z.append((kind,2,at,len(x),root,0,0,0)); P.append(x); at+=len(x)
# the files name the lowest octave 0; the strings sound two octaves above what that suggests
N='C C# D D# E F F# G G# A A# B'.split()
for n in 'A#0 D1 F#1 A#1 D2 F#2 A#2 D3 F#3 A#3 D4 F#4 A#4 D5 E5'.split():
    m=int(n[-1])*12+N.index(n[:-1])+24; x=load(B+'/Sustains/Normal/ZuckermannKitHarpsi_Normal_Sus_%s_rr1.wav'%n); on=int(np.argmax(abs(x)>.1*abs(x).max())); x=x[max(0,on-90):]
    r=pitch(x,m); x=x[:int((4.2 if m<54 else 3.4 if m<72 else 2.4)*SR)]; k=int(.4*len(x)); x[-k:]*=np.linspace(1,0,k)**2; x[:40]*=np.linspace(0,1,40)
    x*=.115/np.sqrt((x[:int(.35*SR)]**2).mean()); pk=abs(x).max(); x=np.tanh(x/1.2)*1.2 if pk>1 else x; print(n,m,'root %.2f peak %.2f'%(r,pk)); add(4,x,r)
# the jack falling back: soft, and pitched near enough
for n in 'C1 C2 C3 C4 C5'.split():
    m=int(n[-1])*12+N.index(n[:-1])+24; x=load(B+'/Releases/Normal/ZuckermannKitHarpsi_Normal_Rel_%s_rr1.wav'%n); on=int(np.argmax(abs(x)>.15*abs(x).max())); x=x[max(0,on-90):][:int(.3*SR)]; k=int(.6*len(x)); x[-k:]*=np.linspace(1,0,k)**2; x*=.35/abs(x).max(); add(5,x,m)
y=np.concatenate(P); wavfile.write('/tmp/keys.wav',SR,(np.clip(y/1.6,-1,1)*32767).astype(np.int16)); out=H+'/Resources/samples/keys.ogg'
subprocess.run(['ffmpeg','-y','-loglevel','error','-i','/tmp/keys.wav','-c:a','libvorbis','-q:a','5','-map_metadata','-1',out],check=True); print('%.0f s, %d bytes'%(len(y)/SR,os.path.getsize(out)))
open(H+'/../core/goldberg/keys.h','w').write('\n'.join(['// Made by tools/keys.py. Where each recorded harpsichord note is in keys.ogg (44.1 kHz).','#pragma once','#include "zones.h"','namespace goldberg','{','inline constexpr Zone kKeyZone[] = {   // kind: 4 a string plucked, 5 the jack falling back']+['    { %d, %d, %d, %d, %.3ff, %d, %d, %d },'%z for z in Z]+['};','} // namespace goldberg','']))
