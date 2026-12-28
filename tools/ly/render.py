import subprocess,mido,re,json,os,sys
M='/home/claude/w/mut/ftp/'
def run(name,pre,voices,time,unfold=False):
    "one staff per voice -> list of [on,dur,pitch] in 1/384 quarter"
    st=' '.join('\\new Staff { \\time %s %s }'%(time,('\\unfoldRepeats { %s }'%v if unfold else v)) for v in voices)
    open('/tmp/ly_%s.ly'%name,'w').write('\\version "2.24.0"\n'+pre+'\n\\score { << '+st+' >> \\layout { } \\midi { \\tempo 4 = 60 } }\n')
    r=subprocess.run(['lilypond','-dno-print-pages','-o','/tmp/ly_%s'%name,'/tmp/ly_%s.ly'%name],capture_output=True,text=True)
    bad=[l for l in r.stderr.split('\n') if re.search(r'barcheck|error|fatal',l)]
    if bad: print(name,len(bad),bad[:8])
    f='/tmp/ly_%s.midi'%name; mf=mido.MidiFile(f if os.path.exists(f) else f[:-1]); k=mf.ticks_per_beat; out=[]
    for t in mf.tracks:
        on={};a=0;ns=[]
        for m in t:
            a+=m.time
            if m.type=='note_on' and m.velocity: on.setdefault(m.note,[]).append(a)
            elif m.type in('note_off','note_on') and on.get(m.note): s=on[m.note].pop(0); ns.append([s,a-s,m.note])
        if ns: out.append(sorted(ns))
    return out,k
