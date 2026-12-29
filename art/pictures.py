# Cuts the two renders into the plugin's pictures: python3 art/pictures.py up.png down.png
import json, os, subprocess, sys
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); res = os.path.join(here, '..', 'res')
L = json.loads(subprocess.check_output(['node', '-e', "const L=require('./layout.js');console.log(JSON.stringify({W1:L.W1,W2:L.W2,H:L.H,KEYS:[L.M0,L.BED0,L.M1-L.M0,L.FOOT-L.BED0]}))"], cwd=here))
up, down = (Image.open(f).convert('RGB') for f in sys.argv[1:3]); k = up.width / (L['W1'] + L['W2']); assert k == up.height / L['H'] and up.size == down.size
def cut(picture, name, x, y, w, h):
    picture.crop([round(v * k) for v in (x, y, x + w, y + h)]).save(os.path.join(res, name), quality=93, subsampling=0, optimize=True); print(name, os.path.getsize(os.path.join(res, name)) // 1024, 'KB')
cut(up, 'Zhamba.jpg', 0, 0, L['W1'], L['H']); cut(up, 'ZhambaSplit.jpg', L['W1'], 0, L['W2'], L['H']); cut(down, 'KeysDown.jpg', *L['KEYS'])
