"""The same again with a native build of the same code. Run after engine.mjs, with the same number of seconds."""
import array, ctypes as C, math, struct, sys
SECS = int(sys.argv[1]) if len(sys.argv) > 1 else 60; B = 'build_web'; x = C.CDLL(f'./{B}/music.so'); x.mp_out.restype = C.POINTER(C.c_float); x.mp_kept_data.restype = C.c_void_p; x.mp_bank.argtypes = [C.c_char_p, C.c_int] * 4; o = [open(f'Resources/samples/{n}.ogg', 'rb').read() for n in ('violin', 'viola', 'cello', 'keys')]; x.mp_bank(*[v for b in o for v in (b, len(b))]); x.mp_pack.argtypes = [C.c_int, C.c_char_p, C.c_int]; q = [open(f'Resources/samples/{n}.ogg', 'rb').read() for n in ('ravi', 'otto', 'slainte', 'piano', 'bass', 'jazz', 'mud', 'metal')]; [x.mp_pack(i, b, len(b)) for i, b in enumerate(q)]; bad = 0
for w, n in enumerate(('dance', 'goldberg', 'oblique', 'ravi', 'otto', 'slainte', 'dream', 'beatnik', 'vega', 'mud', 'metal')):
    x.mp_use(w)
    for seed in (21, 777, 40404):
        x.mp_wipe(); x.mp_seed(seed); x.mp_render(1024, 0, 0); N = SECS * 48000 // 1024; L = array.array('f'); R = array.array('f')
        for i in range(N):
            if i % 200 == 50: x.mp_ask((i // 200) % 9, 15, 60, 80)
            x.mp_render(1024, 1, 0); L.frombytes(C.string_at(x.mp_out(0, 0), 4096)); R.frombytes(C.string_at(x.mp_out(0, 1), 4096))
        k = x.mp_kept(); mine = C.string_at(x.mp_kept_data(), k * 32); web = open(f'{B}/{n}-{seed}.kept', 'rb').read(); p = array.array('f'); p.frombytes(open(f'{B}/{n}-{seed}.pcm', 'rb').read()); L.extend(R); e = sum((a - b) ** 2 for a, b in zip(L[::7], p[::7])); s = sum(a * a for a in L[::7])
        A, W = ([struct.unpack_from('<dfiii', q, i * 32) for i in range(len(q) // 32)] for q in (mine, web)); same = len(A) == len(W) and all(abs(a[0] - b[0]) < 1e-4 and a[2:] == b[2:] for a, b in zip(A, W)); bad += not same
        x.mp_render(1024, 0, 0); print(n, seed, 'notes', k, 'the same notes' if same else 'DIFFERENT', '| sound differs by %.0f dB' % (10 * math.log10(e / s + 1e-20)))
sys.exit(bad)
