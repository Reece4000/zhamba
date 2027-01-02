#!/usr/bin/env python3
"""Builds everything the plugin needs of Antioch's panel, from art/antioch/layout.js to res/ and src/antioch/ui/:

    python3 art/antioch/panel.py            all of it, in about a minute
    python3 art/antioch/panel.py --draft    fewer samples and half the size, into build/art/antioch only: to look at a change

 1. check.js         do all the edges stand on their lines?
 2. code.js          layout.js and art/font.js, written as src/antioch/ui/Layout.hpp and Font.hpp
 3. lettering.html   what is printed on the panel and the keys, drawn by Chrome
 4. scene.py         the panel rendered by Blender, once with the keys up and once with them down
 5. res/             the renders, cut into the plugin's two pictures

It needs Node, Chrome, Blender 5 and Python with Pillow. If they are somewhere else, set CHROME and BLENDER.
The steps in between are kept in build/art/antioch. Building the plugin itself needs none of this."""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image

ART = Path(__file__).resolve().parent
ROOT = ART.parent.parent
WORK = ROOT / 'build' / 'art' / 'antioch'
RES = ROOT / 'res'
MAC = '/Applications/%s.app/Contents/MacOS/%s'
CHROME = os.environ.get('CHROME', MAC % ('Google Chrome', 'Google Chrome') if sys.platform == 'darwin' else 'google-chrome')
BLENDER = os.environ.get('BLENDER', MAC % ('Blender', 'Blender') if sys.platform == 'darwin' else 'blender')
DRAFT = '--draft' in sys.argv


def run(*command, leave=False, **more):
    done = subprocess.run([str(c) for c in command], cwd=ROOT, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, **more)
    if done.returncode and not leave:
        sys.exit('%s failed:\n%s' % (command[0], done.stdout[-3000:]))
    return done.stdout


def fresh(path):
    path.unlink(missing_ok=True)
    return path


def lettering(what, size):
    out = fresh(WORK / ('%s.png' % what))
    said = run(CHROME, '--headless=new', '--allow-file-access-from-files', '--no-first-run', '--hide-scrollbars', '--force-device-scale-factor=1',
        '--virtual-time-budget=4000', '--user-data-dir=%s' % (WORK / ('chrome-' + what)), '--window-size=%d,%d' % size,
        '--screenshot=%s' % out, (ART / 'lettering.html').as_uri() + '#' + what, timeout=60, leave=True)
    if not out.exists():  # the picture counts, not how Chrome ends: it can crash on its way out
        sys.exit('Chrome made no picture:\n' + said[-3000:])
    with Image.open(out) as p:
        grey = p.convert('L')
    if grey.size != size or not grey.getextrema()[1]:
        sys.exit('no lettering in %s' % out)
    grey.save(out)


def render(name, *more):
    out = fresh(WORK / name)
    said = run(BLENDER, '-b', '--factory-startup', '--python-exit-code', '1', '-P', ART / 'scene.py', '--', WORK, out, *more)
    if not out.exists():
        sys.exit('Blender made no picture:\n' + said[-3000:])
    with Image.open(out) as p:
        return p.convert('RGB')


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    print(run('node', ART / 'check.js').strip().splitlines()[-1])
    if not DRAFT:
        print(run('node', ART / 'code.js').strip())
    layout = json.loads(run('node', '-p', "JSON.stringify(require('./art/antioch/layout.js').BLENDER)"))
    (WORK / 'layout.json').write_text(json.dumps(layout))
    width, height = layout['W'], layout['H']
    with ThreadPoolExecutor(2) as both:
        list(both.map(lambda what: lettering(what, (width * 8, height * 8)), ('panel', 'keys')))
    scale, samples = (2, 24) if DRAFT else (4, 80)
    if DRAFT:
        render('up.png', scale, samples)
        print(WORK / 'up.png')
        return
    with ThreadPoolExecutor(2) as both:
        up, down = both.map(lambda more: render(*more), (('up.png', scale, samples), ('down.png', scale, samples, 'down')))

    def cut(picture, name, x, y, w, h):
        box = [round(v * scale) for v in (x, y, x + w, y + h)]
        picture.crop(box).save(RES / name, quality=93, subsampling=0, optimize=True)
        print('res/%s, %d KB' % (name, (RES / name).stat().st_size // 1024))

    RES.mkdir(exist_ok=True)
    cut(up, 'Antioch.jpg', 0, 0, width, height)
    cut(down, 'AntiochKeysDown.jpg', *layout['BEDS'][0])


main()
