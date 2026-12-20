"""Exercise only the new shell selector, in an isolated directory."""
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

src = Path("launcher.sh").read_text()
selector = src[src.index("            feature="):src.index("            result=$?")]
# Keep any test executables and files strictly inside our own temporary folder.
with tempfile.TemporaryDirectory(prefix="hc-selector-") as temp:
    root = Path(temp)
    local = root / ".local/hollow-crown-menu"
    game = root / "hollow-crown-preview"
    for folder in local, game:
        folder.mkdir(parents=True)
    feature, base, crown = local / "home", root / "home", game / "crown"
    for path, name in [(base, "baseline"), (feature, "home")]:
        path.write_text('#!/bin/sh\n[ "$*" = "--pair --native" ] || exit 99\n' +
                        ('exit "$CHOICE"\n' if path == feature else 'exit 88\n'))
        path.chmod(0o755)
        selector = selector.replace(hashlib.sha256(Path(name).read_bytes()).hexdigest(),
                                    hashlib.sha256(path.read_bytes()).hexdigest())
    selector = selector.replace("/home/player/", str(root) + "/")
    if 'doas' in selector or 'appctl' in selector or '/home/player/' in selector:
        raise SystemExit("Unexpected launch code in test selector")

    def check(choice, code):
        result = subprocess.run(["/bin/sh", "-c", selector],
                                env=dict(os.environ, isles=temp, CHOICE=str(choice)))
        if result.returncode != code:
            raise SystemExit(f"Selector returned {result.returncode}, expected {code}")

    check(15, 88)
    crown.touch(mode=0o755)
    for code in range(11, 17):
        check(code, code)
    for code in (0, 1, 17, 127, 139):
        check(code, 88)
    for path in (feature, base):
        original = path.read_bytes()
        path.write_bytes(original + b"\n")
        check(14, 88)
        path.write_bytes(original)
    feature.unlink()
    check(16, 88)
    print("Selector fallback and all six ordinary return codes passed")
