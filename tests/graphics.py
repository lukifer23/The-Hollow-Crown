"""Verify the real scripted route using named moments across timing changes."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from tour import capture

views=capture(("bridge","tower","guardian","nest","home"), verify=True)
for name, im in views.items():
    assert im.size==(640,480)
    if name in ("bridge","tower","guardian"):
        # Teal cloak should remain visible below the center of the viewport.
        x = 213 if name=="guardian" else 240
        torso=iter(im.crop((x,245,x+50,323)).tobytes())
        assert sum(g>75 and g>r*1.6 and b>r*1.6 for r,g,b in zip(torso,torso,torso))>900, name+' traveler occluded'
    if name=="bridge":
        left=iter(im.crop((315,300,347,369)).tobytes())
        assert sum(r>110 and r>g*1.32 and b<g for r,g,b in zip(left,left,left))>1050, 'bridge missing'
print('PASS rendered bell investigation, bridge, guardian, choice and homecoming')
