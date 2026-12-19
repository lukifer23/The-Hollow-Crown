"""Capture named UI states through game commands. Always uses temporary storage."""
import os
import subprocess
import tempfile
from pathlib import Path
from PIL import Image

A, B, X, Y, L, R, SPRINT, SHOT, UP, DOWN, LEFT, RIGHT, START, SELECT = (
    1 << i for i in range(14)
)
START_GAME = [A,A]
PAUSED = START_GAME + [START]
SCREENS = {
    "title": [0],
    "cloak": [A],
    "hood": [A,LEFT,DOWN,RIGHT,RIGHT,DOWN,LEFT,DOWN,RIGHT,RIGHT],
    "short": [A,RIGHT,DOWN,RIGHT,DOWN,RIGHT,RIGHT,DOWN,RIGHT],
    "arrival": START_GAME,
    "journal": START_GAME + [SELECT],
    "hints": START_GAME + [SELECT,DOWN,Y],
    "score": START_GAME + [SELECT,DOWN,DOWN,Y],
    "patrol": START_GAME + [SELECT,DOWN,DOWN,DOWN,Y],
    "skills": START_GAME + [SELECT,RIGHT,RIGHT],
    "sunmarks": START_GAME + [SELECT,RIGHT,RIGHT,A],
    "stove": START_GAME + [SELECT,RIGHT,RIGHT,UP,A],
    "friends": START_GAME + [SELECT,LEFT],
    "pack": START_GAME + [SELECT,RIGHT],
    "map": START_GAME + [SELECT,A],
    "pause": PAUSED,
    "pad": PAUSED + [UP, UP, A],
    "help": PAUSED + [DOWN, A],
    "settings": PAUSED + [DOWN, DOWN, DOWN, A],
    "first": PAUSED + [DOWN, DOWN, DOWN, A, UP, A, B, B],
}


def capture(actions, path, binary="build/crown"):
    with tempfile.TemporaryDirectory() as d:
        commands = Path(d)/'scene.txt'
        commands.write_text(''.join(f"0 0 {k} {k}\n0 0 0 0\n" for k in actions))
        subprocess.run([binary, '--hidden', '--bench', str(Path(d)/'bench.csv'),
                        '--trace',str(commands),'--frames',str(len(actions)),
                        '--snap',str(len(actions)-1),str(Path(d)/'view.bmp')],
                       check=True, env=dict(os.environ,SDL_VIDEODRIVER='offscreen',
                                            SDL_AUDIODRIVER='dummy'))
        with Image.open(Path(d)/'view.bmp') as im:
            im.convert('RGB').save(path)


if __name__=="__main__":
    import sys
    out=Path('build/views')
    out.mkdir(parents=True,exist_ok=True)
    for name in sys.argv[1:] or SCREENS:
        capture(SCREENS[name],out/f"{name}.png")
