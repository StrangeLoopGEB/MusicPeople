"""The page in Chromium: a phone, a phone on its side, a desktop, requests, saving, reloading, and opened straight from disk. Serve dist/ on port 8123 first."""
import array, math, os, struct, sys, time, wave, zipfile
from playwright.sync_api import sync_playwright
out = 'build_web/shots'; os.makedirs(out, exist_ok=True); U = 'http://localhost:8123/index.html'; bad = []
def check(ok, what): print('ok   ' if ok else 'FAIL ', what); ok or bad.append(what)
def level(f): w = wave.open(f); a = array.array('h'); a.frombytes(w.readframes(w.getnframes())); return round(20 * math.log10(math.sqrt(sum(x * x for x in a[::5]) / max(1, len(a[::5]))) / 32768 + 1e-9), 1), round(w.getnframes() / w.getframerate(), 1)
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); errs = []
    def page(**k): c = b.new_context(accept_downloads=True, **k); g = c.new_page(); g.on('pageerror', lambda e: errs.append(str(e))); g.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None); t = time.time(); g.goto(U); g.wait_for_function('booted', timeout=60000); print('ready in %.1fs' % (time.time() - t)); return g
    g = page(viewport={'width': 390, 'height': 664}, device_scale_factor=2, has_touch=True, is_mobile=True)
    for w, seed, bar in (('dance', 21, 37), ('goldberg', 21, 22), ('oblique', 21, 40), ('ravi', 21, 40), ('otto', 21, 40), ('slainte', 21, 40), ('dream', 21, 40), ('beatnik', 21, 40), ('vega', 21, 40), ('mud', 21, 40), ('metal', 21, 40)):
        if w != 'dance': g.tap(f'[data-go={w}]'); g.wait_for_timeout(1200)
        g.evaluate(f"worker.postMessage({{t:'seed',v:{seed}}})")
        if w == 'dance': g.wait_for_timeout(1500); check(g.evaluate('playing && ctx.state') == 'running' and g.is_hidden('#sound'), 'starts by itself, with the sound on where the browser lets it')
        g.evaluate(f"worker.postMessage({{t:'jump',bar:{bar}}})"); g.wait_for_timeout(3500); print(g.inner_text('#where'), '|', g.inner_text('#news')); check(g.evaluate('info[0]') > (bar - 1) * 16, w + ' plays on a phone')
        for t in ('music', 'people', 'ask', 'rules', 'setup'): g.tap(f'nav [data-tab={t}]'); g.wait_for_timeout(250); g.screenshot(path=f'{out}/{w}-{t}.png')
        check(g.is_visible('.ver') and g.inner_text('.ver') in open('CMakeLists.txt').read() and len(g.inner_text('.ver')) >= 5, w + ' shows the version'); check(g.evaluate('document.documentElement.scrollWidth') <= 390, w + ' fits the width')
    # a card of your own, in the Oblique house: turn it over, tap somebody, and it's theirs
    g.tap('[data-go=oblique]'); g.wait_for_timeout(1500); g.tap('nav [data-tab=ask]'); g.get_by_role('button', name='Deal', exact=True).tap(); g.wait_for_timeout(2500); aside = g.inner_text('.aside'); check(aside.startswith('Your card: '), 'you can turn over a card: ' + aside); g.wait_for_timeout(3000); g.screenshot(path=f'{out}/oblique-deal.png')
    who = g.evaluate("(() => { const r = canvas.getBoundingClientRect(), s = spots[2]; return [r.left + s[0] / 410 * r.width, r.top + (s[1] - 16) / 246 * r.height] })()"); g.touchscreen.tap(*who); g.wait_for_timeout(2500); after = g.inner_text('.aside'); check(after.startswith('Last card, drawn by you'), 'and give it to somebody by tapping them: ' + after)
    g.tap('[data-go=vega]'); g.wait_for_timeout(1500)
    at = g.evaluate('info[0]|0'); g.tap('[data-go=dance]'); g.wait_for_timeout(2500); g.tap('[data-go=vega]'); g.wait_for_timeout(1500); back = g.evaluate('info[0]|0'); check(0 <= back - at < 40, f'each house keeps its place: {at} then {back}')
    g.tap('#play'); g.wait_for_timeout(17000); check(g.evaluate('ctx.state') == 'suspended', 'goes to sleep after stopping'); g.tap('#play'); g.wait_for_timeout(1000); check(g.evaluate('ctx.state') == 'running', 'and wakes'); g.close()
    g = page(viewport={'width': 1440, 'height': 1000})
    for w in ('dance', 'goldberg', 'oblique', 'ravi', 'otto', 'slainte', 'dream', 'beatnik', 'vega', 'mud', 'metal'):
        g.click(f'[data-go={w}]'); g.wait_for_timeout(900); g.evaluate("worker.postMessage({t:'seed',v:21})")
        if g.inner_text('#play') == 'Play': g.click('#play')
        g.wait_for_timeout(800); g.evaluate("worker.postMessage({t:'jump',bar:41})"); g.wait_for_timeout(1500); n = g.evaluate('asksKept'); g.click('#ask .asks button >> nth=7'); g.click('#ask .asks button >> nth=0'); g.wait_for_timeout(4500); check(g.evaluate('asksKept') == n + 2, w + ' takes requests'); g.screenshot(path=f'{out}/desk-{w}.png', full_page=True); fit = g.evaluate('[document.documentElement.scrollWidth, document.documentElement.scrollHeight]'); check(fit[0] <= 1440 and fit[1] <= 1000, f'{w} fits a wide window without scrolling: {fit}'); tops = g.evaluate("['#music','#stage','#ask','#rules','#setup'].map(s => Math.round($(s).getBoundingClientRect().top))"); check(tops[0] < tops[1] < tops[2] == tops[3] == tops[4], f'{w} is in the same order as the plug-in: {tops}')
        cut = g.evaluate("[...document.querySelectorAll('#ask button, .sliders b, #setup button, .genres button')].filter(b => b.scrollWidth > b.clientWidth + 1).map(b => b.textContent)"); check(not cut, f'{w} has room for its words: {cut}')
        g.click('.nightb'); g.wait_for_timeout(300); check(g.locator('#nights .bonds p').count() == 6 and 'and' in g.inner_text('#nights .bonds'), w + ' says who gets on'); g.click('#nights >> text=Close')
        with g.expect_download() as d: g.click('text=Last 64 bars as MIDI')
        d.value.save_as('build_web/t.mid'); m = open('build_web/t.mid', 'rb').read(); check(m[:4] == b'MThd' and struct.unpack('>H', m[10:12])[0] == (6 if w == 'dance' else 5), f'{w} saves MIDI: {d.value.suggested_filename}')
        for each in '01':
            g.click('text=Audio…'); g.select_option('#bounce select >> nth=0', '8'); g.select_option('#bounce select >> nth=1', each); g.fill('#bounce input', '41'); t = time.time()
            with g.expect_download(timeout=180000) as d: g.click('text=Make it')
            q = 'build_web/x.zip' if each == '1' else 'build_web/x.wav'; d.value.save_as(q); g.wait_for_timeout(150); g.click('#bounce >> text=Close')
            if each == '1': z = zipfile.ZipFile(q); l = [(n.filename, *level(z.open(n))) for n in z.infolist()]; check(z.testzip() is None and len(l) == (6 if w in ('dance', 'oblique') else 5), f'{w} a WAV each in {time.time() - t:.1f}s: {l}')
            else: l = level(q); check(l[0] > -40, f'{w} one WAV: {l}')
    g.evaluate("worker.postMessage({t:'next'})"); g.wait_for_timeout(1500); s = g.evaluate('[S.world,seed,night]'); g.reload(); g.wait_for_function('booted&&info'); g.wait_for_timeout(500); check(s == g.evaluate('[S.world,seed,night]'), f'kept over a reload: {s}')
    g.click('[data-go=goldberg]'); g.wait_for_timeout(800); g.select_option('#music .song select >> nth=0', '2'); g.wait_for_timeout(700); check(g.evaluate("document.querySelectorAll('#music .song select')[1].options.length") == 9, 'the pieces follow the music'); print(g.inner_text('.aside')); g.click('text=About and licences'); g.screenshot(path=f'{out}/about.png'); g.close()
    g = page(viewport={'width': 844, 'height': 340}, device_scale_factor=2, is_mobile=True, has_touch=True); g.tap('[data-go=oblique]'); g.wait_for_timeout(2300); g.screenshot(path=f'{out}/side.png'); g.tap('nav [data-tab=ask]'); g.tap('#help'); g.tap('#ask .asks button >> nth=5'); g.wait_for_timeout(300); check(g.evaluate('asksKept') == 0, 'help makes no request'); g.close()
    c = b.new_context(); g = c.new_page(); g.on('pageerror', lambda e: errs.append('file ' + str(e))); g.goto('file://' + os.path.abspath('dist/index.html')); g.wait_for_function('booted', timeout=60000); g.wait_for_timeout(2500); check(g.evaluate('clock.eaten') > 20000, 'plays when opened from disk'); g.close()
    # narrow phones: every house's button can be read
    for wide in (320, 360, 412):
        g = page(viewport={'width': wide, 'height': 640}, device_scale_factor=2, has_touch=True, is_mobile=True)
        for w in ('goldberg', 'metal'): g.tap(f'[data-go={w}]'); g.wait_for_timeout(700); cut = g.evaluate("[...document.querySelectorAll('.seg button')].filter(b => b.scrollWidth > b.clientWidth).map(b => b.textContent)"); check(not cut and g.evaluate('document.documentElement.scrollWidth') <= wide, f'{w} at {wide} wide has room for the houses: {cut}')
        g.screenshot(path=f'{out}/narrow-{wide}.png'); g.close()
    b.close()
    # and a browser that won't let a page make a sound until it's been touched, which is most of them
    b = p.chromium.launch(args=['--autoplay-policy=document-user-activation-required'])
    for how in ('#sound', '#play', '[data-go=mud]', 'key'):
        # Playwright's own evaluate counts as somebody touching the page, so this asks the debugger instead
        g = b.new_context(viewport={'width': 390, 'height': 664}, device_scale_factor=2, has_touch=True, is_mobile=True).new_page(); g.on('pageerror', lambda e: errs.append('silent ' + str(e))); cdp = g.context.new_cdp_session(g); look = lambda s: cdp.send('Runtime.evaluate', {'expression': s, 'userGesture': False, 'returnByValue': True})['result'].get('value'); g.goto(U)
        for _ in range(100):
            g.wait_for_timeout(200)
            if look('booted && !!info'): break
        g.wait_for_timeout(1000); a = look('info[0]'); g.wait_for_timeout(2500); z = look('info[0]'); check(z > a + 8 and look("playing && !$('#sound').hidden && (!ctx || ctx.state !== 'running')"), f'silent, but playing: step {a:.0f} to {z:.0f}')
        if how == '#sound': g.screenshot(path=f'{out}/silent.png')
        if how == 'key': g.keyboard.press('a')
        else: x, y = look(f"(() => {{ const r = $('{how}').getBoundingClientRect(); return [r.x + r.width / 2, r.y + r.height / 2] }})()"); g.touchscreen.tap(x, y)
        g.wait_for_timeout(2500); e = look('clock.eaten'); check(look("playing && ctx.state === 'running' && $('#sound').hidden") and e > 20000, f'{how} turns the sound on: {e}'); check(how[0] == '[' or look('info[0]') > z - 20, 'and carries on from there'); g.close()
    check(not errs, f'no errors: {errs}'); b.close()
print(len(bad), 'failed'); sys.exit(len(bad))
