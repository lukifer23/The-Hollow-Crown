"""Capture the two occlusion regressions using the normal scripted journey."""
import os, tempfile, subprocess
from pathlib import Path
from PIL import Image
os.environ.update(SDL_VIDEODRIVER='offscreen',SDL_AUDIODRIVER='dummy')
with tempfile.TemporaryDirectory() as d:
    for index in (300,520):
        shot=Path(d)/'scene.bmp'
        subprocess.run(['build/crown','--hidden','--bench',f'{d}/{index}.csv','--width','480','--trace','build/adventure.txt','--frames',str(index+1),'--snap',str(index),str(shot)],check=True)
        im=Image.open(shot).convert('RGB')
        assert im.size==(640,480)
        # River rails and deck, then the teal cloak beneath the watchtower.
        left=iter(im.crop((224,300,270,369)).convert("RGB").tobytes())
        torso=iter(im.crop((295,245,345,323)).convert("RGB").tobytes())
        assert sum(g>75 and g>r*1.6 and b>r*1.6 for r,g,b in zip(torso,torso,torso))>900, 'traveler occluded'
        if index==300:
            assert sum(r>110 and r>g*1.32 and b<g for r,g,b in zip(left,left,left))>1800, 'bridge missing'
print('PASS rendered bridge and tower approach')
