"""Build a private overlay from the owner's pinned three-game launcher."""
import argparse
import hashlib
import zlib
from pathlib import Path

from PIL import Image
from tile import card

inputs = {
    "launcher.sh": "a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e",
    "home": "9b472563e1457cb835997d893fa3ab9433df208a5485e17a2174f8dee65fe864",
    "home.c": "d6dcf737b63b5bb7f057ab1ad780a19656df8551245abc38b153cce1ae651042",
    "screens.h": "74a5a8dbe200ded9900996fe4017ea57d9a3719a89d087f1eca815fb0a788fc6",
    "library.h": "f66ac5745b27e0262c5b5f4aaeae293a0b236c7234c3adf481654bdcd2788322",
    "doom.h": "0e56a26e7203773caa9b5c6ddd7d6db2b18fde91c71eed4f042453a54e0fbcd5",
    "volume.h": "edd0d2e1dfdbd76450897e3c92412d39bb512abd94eb597cb3b4bb06560e6627",
    "glyphs.h": "df52b8c60af07f901fa974ddb66fa6ad6a01fe9b942a55983703f58407041a7e",
}

# Exercise the same decode, selection, command and library paths without starting
# any application. The native library still uses its existing launch commands.
verify = r"""
    if(hasCrown) {
        if(p!=DOOM_TILE || !draw(r,t,p,-1)) return 1;
#ifdef PROOF
        if(!capture("selected.rgb")) return 1;
#endif
        if(move(&p,decode(SDL_CONTROLLER_BUTTON_A))!=PLAY_LIBRARY ||
           strcmp(request,CROWN_COMMAND)) return 1;
        puts("The Hollow Crown selection passed");
        if(move(&p,RIGHT)!=STAY || p!=SHELF || !draw(r,t,p,-1)) return 1;
#ifdef PROOF
        if(!capture("library.rgb")) return 1;
#endif
        if(move(&p,LEFT)!=STAY || p!=DOOM_TILE || move(&p,BACK)!=STAY || p!=GAME) return 1;
        if(!draw(r,t,p,-1)) return 1;
#ifdef PROOF
        if(!capture("resting.rgb")) return 1;
#endif
        for(int i=0;i<3;++i) move(&p,decode(SDL_CONTROLLER_BUTTON_DPAD_DOWN));
        if(p!=DOOM_TILE || move(&p,BROWSE)!=STAY || p!=LIBRARY) return 1;
        scan(NATIVE_DOOM);
        for(int i=0;i<total;++i) {
            if(games[i].system!=NATIVE_DOOM || !makeCommand(&games[i],request) ||
               strcmp(request,doomCommands[games[i].phase])) return 1;
        }
        printf("Native Doom library passed %d games\n",total);
        move(&p,BACK);
    } else """


def adapt(folder):
    for name, expected in inputs.items():
        data = (folder / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != expected:
            raise SystemExit(f"Unsupported launcher input: {name}")
        if name not in ("home", "launcher.sh"):
            Path(name).write_bytes(data)
    with Path("artwork.h").open("w") as f:
        for hot, var in enumerate(("crownOff", "crownOn")):
            rgb = zlib.compress(card(hot).tobytes(), 9)
            f.write("static const unsigned char " + var + "[] = {\n")
            for i in range(0, len(rgb), 32):
                f.write(",".join(map(str, rgb[i:i+32])) + ",\n")
            f.write("};\n")

    src = Path("home.c").read_text()
    start = src.index("static enum Result move(")
    src = src[:start] + '#include "card.h"\n' + src[start:]
    pos = src.index("refreshDoom();", start)
    src = src[:pos] + "if(hasCrown) return openCrown(page);\n        " + src[pos:]
    # Only the split row's visibility and directional links change.
    for s in ("LEFT && hasDoom", "= hasDoom ? DOOM_TILE", "if(hasDoom && page!="):
        if src.count(s) != 1:
            raise SystemExit("Unexpected launcher navigation")
        src = src.replace(s, s.replace("hasDoom", "(hasCrown || hasDoom)"))
    pos = src.rindex("    }", 0, src.index("    if (SDL_UpdateTexture"))
    src = src[:pos] + """\
        if(hasCrown && !drawCrown(page==DOOM_TILE)) return false;
""" + src[pos:]
    pos = src.index("if(hasDoom) {", src.index("static int check("))
    src = src[:pos].rstrip() + verify + src[pos:]
    src = src.replace("reopen:\n", "reopen:\n    hasCrown=crownReady();\n")
    Path("featured.c").write_text(src)


def integrate(folder):
    # This is the only launch point that changes. The original binary, the
    # other featured games and the supervisor interface stay in place.
    path = folder / "launcher.sh"
    if hashlib.sha256(path.read_bytes()).hexdigest() != inputs[path.name]:
        raise SystemExit("Unknown launcher script")
    original = path.read_text()
    invocation = next(line for line in original.splitlines() if '"$isles/home" --pair' in line)
    if original.count(invocation) != 1:
        raise SystemExit("Ambiguous launcher entry")
    digest = hashlib.sha256(Path("home").read_bytes()).hexdigest()
    entry = """            feature=/home/player/.local/hollow-crown-menu/home
            choice=1
            if [ -x "$feature" ] && [ -x /home/player/hollow-crown-preview/crown ] &&
               [ "$(sha256sum "$feature" | cut -d ' ' -f 1)" = "FEATURE_DIGEST" ] &&
               [ "$(sha256sum "$isles/home" | cut -d ' ' -f 1)" = "BASE_DIGEST" ]; then
                "$feature" --pair --native
                choice=$?
            fi
            case "$choice" in
                11|12|13|14|15|16) (exit "$choice") ;;
                *) ORIGINAL ;;
            esac"""
    entry = entry.replace("FEATURE_DIGEST", digest).replace("BASE_DIGEST", inputs["home"])
    result = original.replace(invocation, entry.replace("ORIGINAL", invocation.strip()))
    Path("launcher.sh").write_text(result)


def inspect(folder):
    for name, index in [("resting", 25), ("selected", 26), ("library", 27)]:
        expected = Image.open(folder / f"home-{index}.png").convert("RGB")
        expected.paste(card(index == 26), (22, 273))
        seen = Image.frombytes("RGB", (640, 480), Path(name + ".rgb").read_bytes())
        if seen.tobytes() != expected.tobytes():
            raise SystemExit(f"Unexpected pixels in {name} view")
        seen.save(name + ".png")
    integrate(folder)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    parser.add_argument("--inspect", action="store_true")
    args = parser.parse_args()
    (inspect if args.inspect else adapt)(args.folder)
