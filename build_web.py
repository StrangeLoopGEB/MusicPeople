#!/usr/bin/env python3
"""Builds dist/index.html: the houses compiled to WebAssembly, and everything else the page needs, in one file. Also a native copy for the tests."""
import base64, ctypes, html, io, json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
R = os.path.dirname(os.path.abspath(__file__)); B = f'{R}/build_web'; os.makedirs(B, exist_ok=True); os.makedirs(f'{R}/dist', exist_ok=True)
COMMON = ['-std=c++17', '-fvisibility=hidden', '-fno-exceptions', '-fno-rtti', '-DNDEBUG']
# -ffp-contract=off keeps the sums the same on every machine, so a seed gives the same night everywhere
WASM = ['--target=wasm32-wasi', '-O3', '-ffp-contract=off', '-msimd128', '-mbulk-memory', '-fno-threadsafe-statics', '-stdlib=libc++', '-isystem', '/usr/lib/llvm-18/include/wasm32-wasi/c++/v1', '-D_WASI_EMULATED_PROCESS_CLOCKS']
NATIVE = ['-O2', '-ffp-contract=off', '-fPIC']
UNITS = ['web/web.cpp'] + [f'core/{w}/{f}.cpp' for w, fs in (('dance', ('world', 'picture', 'Words')), ('goldberg', ('world', 'picture', 'bank', 'canons')), ('oblique', ('world', 'picture')), ('acoustic', ('studio',)), ('ravi', ('world', 'picture')), ('otto', ('world', 'picture')), ('slainte', ('world', 'picture')), ('dream', ('world', 'picture')), ('beatnik', ('world', 'picture')), ('vega', ('world', 'picture')), ('mud', ('world', 'picture')), ('metal', ('world', 'picture'))) for f in fs] + [f'engines/s950/src/{x}.cpp' for x in ('Engine', 'Record', 'Edits', 'SamplePoints', 'Disk')] + ['engines/durham/src/Ladder.cpp', 'engines/stb/stb_vorbis.c']
INC = [f'-I{R}/{x}' for x in ('core', 'engines/s950/include', 'engines/s950/src', 'engines/durham/include')]
def run(c):
    r = subprocess.run(c, capture_output=True, text=True, cwd=R)
    if r.returncode: print(' '.join(c)); print(r.stderr[-6000:]); os._exit(1)
def compile_all():
    jobs, objs = [], {'wasm': [], 'so': []}
    for kind, flags in (('wasm', WASM), ('so', NATIVE)):
        for u in UNITS + (['web/rt.cpp'] if kind == 'wasm' else []):
            o = f"{B}/{u.replace('/', '_')}.{kind}.o"; objs[kind].append(o); c = u.endswith('.c')
            jobs.append(['clang' if c else 'clang++'] + ([] if c else COMMON) + [f for f in flags if not (c and f.startswith('-stdlib'))] + ['-w', '-DSTB_VORBIS_NO_STDIO', '-DSTB_VORBIS_NO_PUSHDATA_API', '-D_USE_MATH_DEFINES'] + INC + ['-c', u, '-o', o])
    with ThreadPoolExecutor(os.cpu_count()) as p: list(p.map(run, jobs))
    run(['clang++', '--target=wasm32-wasi', '-nodefaultlibs', '-nostartfiles', '-L/usr/lib/llvm-18/lib/wasm32-wasi', '-L/usr/lib/wasm32-wasi'] + objs['wasm'] + ['-Wl,--no-entry', '-Wl,--gc-sections', '-Wl,--strip-all', '-Wl,--export-dynamic', '-Wl,--export=__wasm_call_ctors', '-Wl,-z,stack-size=1048576', '-lc++', '-lc++abi', '-lc', '-lm', '/usr/lib/llvm-18/lib/clang/18/lib/wasi/libclang_rt.builtins-wasm32.a', '-o', f'{B}/music.wasm'])
    run(['clang++', '-shared'] + objs['so'] + ['-o', f'{B}/music.so']); print('music.wasm', os.path.getsize(f'{B}/music.wasm'))

b64 = lambda b: base64.b64encode(b).decode(); rb = lambda p: open(f'{R}/{p}', 'rb').read(); text = lambda p: rb(p).decode('utf-8', 'replace')
def pack():
    from fontTools import subset; from fontTools.ttLib import TTFont; from PIL import Image
    def font(path):
        f = TTFont(f'{R}/Resources/fonts/{path}'); o = subset.Options(); o.flavor = 'woff2'; o.layout_features = ['kern', 'mark'] + ([] if path == 'pixelify.ttf' else ['liga'])     # its fi looks like an A
        o.name_IDs = [0, 1, 2, 3, 4, 5, 6, 13, 14]; s = subset.Subsetter(o); s.populate(unicodes=list(range(32, 127)) + [0xa0, 0xb7, 0xe0, 0xe4, 0xe8, 0xe9, 0xf6, 0xfc, 0x2013, 0x2018, 0x2019, 0x201c, 0x201d, 0x2026]); s.subset(f); f.flavor = 'woff2'; b = io.BytesIO(); f.save(b); return b64(b.getvalue())
    fonts = ''.join(f"@font-face{{font-family:{n};font-weight:{w};src:url(data:font/woff2;base64,{font(p)})}}\n" for n, w, p in (('Pixelify', '400 700', 'pixelify.ttf'), ('Rubik', '400', 'rubik.ttf'), ('Rubik', '500 700', 'rubik-medium.ttf'), ('Alegreya', '400', 'alegreya.ttf'), ('Alegreya', '500 700', 'alegreyabold.ttf'), ('Fell', '400', 'fell.ttf')))
    def png(im): b = io.BytesIO(); im.save(b, 'PNG'); return 'data:image/png;base64,' + b64(b.getvalue())
    logo = Image.open(f'{R}/Resources/strange_loop_mobius.png').convert('RGBA'); small = logo.resize((170, 60), Image.LANCZOS); icon = Image.new('RGBA', (180, 180), '#25227d'); m = logo.resize((156, 55), Image.LANCZOS); icon.paste(m, (12, 62), m)
    ofl = text('Resources/fonts/OFL-Rubik.txt'); lic = '\n'.join(text(f'Resources/fonts/OFL-{n}.txt').split('\n')[0] for n in ('PixelifySans', 'Rubik', 'IMFellEnglish', 'AlegreyaSans')) + '\n' + ofl[ofl.index('\n') + 1:] + '\n\n---- Flite ----\n\n' + text('docs/FLITE_LICENCE.txt') + '\n\n---- The bagpipe ----\n\n' + text('Resources/samples/SOURCES.md').split('the bagpipe\n\n')[1]
    x = ctypes.CDLL(f'{B}/music.so'); x.vw_text.restype = ctypes.c_void_p; n = x.mp_describe(); info = json.loads(ctypes.string_at(x.vw_text(), n))   # the controls come from the same tables the plug-in uses
    version = re.search(r'project\(MusicPeople VERSION ([\d.]+)', text('CMakeLists.txt'))[1]     # the same number the plug-in shows
    parts = {'VERSION': version, 'FONTS': fonts, 'CSS': text('web/style.css'), 'ICON': png(icon.convert('P', palette=Image.ADAPTIVE)), 'LOGO': png(small), 'LICENCES': html.escape(lic), 'MUSIC': b64(open(f'{B}/music.wasm', 'rb').read()), 'WORKER': text('web/worker.js'), 'WORKLET': text('web/worklet.js'), 'INFO': json.dumps(info, ensure_ascii=False).replace('</', '<\\/'), 'APP': text('web/app.js')}
    for s in ('violin', 'viola', 'cello', 'keys', 'ravi', 'otto', 'slainte', 'piano', 'bass', 'jazz', 'mud', 'metal'): parts[s.upper()] = b64(rb(f'Resources/samples/{s}.ogg'))
    page = re.sub(r'%([A-Z]+)%', lambda m: parts[m[1]], text('web/page.html')); open(f'{R}/dist/index.html', 'w', encoding='utf-8').write(page); print('dist/index.html', round(len(page.encode()) / 1e6, 2), 'MB')
if '--pack' not in sys.argv: compile_all()
pack()
