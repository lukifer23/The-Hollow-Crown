"""Compile the optional conversations. IDs survive changes to the menu order."""
from pathlib import Path
import json
import re
import sys

from routines import check, unique

# ID 1..16 mirrors the original quilt bit, even if the quilt is rearranged.
SPEAKERS = ("PIP", "TRADER", "INNKEEPER", "KEEPER", "SMITH", "HEALER",
            "SAGE", "SHEPHERD", "GUARD", "STRANGER", "AMA", "ORLA", "NIM",
            "YARA", "EDA", "JORY", "RIME", "WICK", "BESS", "KIT", "HOBB", "IRIS_WAIN", "TANSY", "JOSS", "BROCK", "DOT", "SEDGE", "POLLARD", "RIVER_WARDEN", "THISTLE", "HETTIE", "BRAM", "FIG", "ONDRA", "SHALE", "NUB", "NOD", "TUCK", "EIDER", "MARRAM", "BOOM", "POSY", "BETTANY", "QUILL")
EVIDENCE = {
    "SHOW_BLADES", "SHOW_ARCHERY", "SHOW_SORCERY", "SHOW_DEFENSE", "SHOW_EXPLORING", "SHOW_CRAFT",
    "MADE_PIPES", "ANYTIME", "SAW_SLEDGE", "CRADLE_POST", "RIVER_GANNET", "RIVER_OSIER",
    "WORE_WOOL", "READ_REGISTER", "IVI_SUNRISE", "AT_WINDOW", "FOUND_REED",
    "FEN_SUNRISE", "PRESENTED_KNOT", "READ_WEDDING", "RETURNED_FIRE",
    "GAVE_PICTURE", "HEARD_CHORD", "SECOND_FIRE", "RETURNED_TERN", "HOME_MEAL", "MADE_MOTH", "READ_SIX",
    "MENDED_MUG", "MET_BORROWERS", "SAW_AIM", "FALLEN_DOOR", "CART_RUT", "SAW_CUPS", "WATCH_SUN",
    "SEEN_MOLT", "KNOWS_CALL", "READ_NINTH",
    "BED_NOTE", "MESS_BOWL", "ONE_HAND", "BROKEN_DIE", "REFUSED_HOUR", "WHEEL_SONG",
    "PAIRED_VOICES", "HORN_SENT", "WING_SENT", "MOTHER_LETTER", "MANTLE_EARNED",
    "SAW_WHEEL", "AT_COUNTER", "FAMILY_HOME", "ROPE_HOUSE", "AMBER_TRAIL",
    "SPOKE_FIRST", "SPOKE_LAST", "FIRST_TYRE", "SIX_FEET",
    "SAW_RULE", "BARGE_FIRST", "STAIR_FIRST", "WAGON_TEAMS",
    "WATCHED_WINGS", "STAG_SEEN", "BAKERS_WORD", "CHILDREN_HEARD", "TWO_PAUSES",
    "TURNED_DRUM", "GOT_STAMP", "REACHED_SEDGE", "SHARED_SUPPER", "SHARED_CUP", "SAW_SPLICE", "RAIN_DIARY", "FOUND_FERRY",
    "READ_HOLD_LOG", "SOCK_CART", "SAW_GROOVE", "SAW_PEGS", "ROAD_LIT", "WORE_OWL", "BLUE_ANSWER",
    "ANSWERED_CUP", "KNEW_SEDGE", "SAW_BELL", "KNEW_OSIER", "CARRIED_HOME", "SAW_CUPS_JUMP", "SAW_YOKES", "SAW_STEPS", "WALKED_LAMPS", "PUPS_GREW",
    "ROAD_SKETCH", "SAW_MOTH", "OWL_BLINKED", "BIRD_BOWED", "BOTH_FISH", "SMALL_PRINTS", "MET_OTTERS", "JUNIOR_WARDEN",
    "MET_KEEPER", "RANG_CHANGES", "READ_WALL", "HEARD_PIPE", "HEARD_SLEEPER", "SENT_HOME", "LET_HER_STAY", "RODE_FERRY", "SAW_SNAIL", "SAW_PANES", "SAW_ARMOR", "BEAT_CAPTAIN",
    "KNEW_FROST", "CROSSED_ICE", "SAW_CRACK", "SAW_RED_SIGN", "SAW_STRAW_GANG", "HEDGE_SAT",
    "READ_HUNT_BOOK", "RATTLE_DONE", "WICK_DONE", "TOM_DONE", "READ_ROOT", "WORD_SENT",
    "SAT_IN_CHAIRS", "HAS_KEY", "DOORS_OPEN", "ALL_MENDED", "BRAM_WORKS", "FIG_PLAYS", "READ_HATCH", "COPPER_HOME",
    "FORGE_LIT", "HEARD_STONE", "READ_PLATE", "TOOTH_OUT", "SAW_HOOKS", "BIG_ONE_SAT", "KNOWS_EMBER",
    "LAKE_AWAKE", "READ_RACK", "TURNED_OVER", "SAW_DOORSTEPS", "DIM_HOME", "KNOWS_DEEP",
    "WINDOW_MENDED", "SAW_CHAIR", "SAW_CITY", "KNOWS_COAST",
    "MARKED_PIPE", "LETTER_READ", "CHAIR_EMPTY", "STAMP_DOWN", "SECOND_TIME", "KEPT_SPOON", "KEPT_BOAT", "KEPT_BUTTON", "KEPT_CHAIR", "RAFT_SAILS", "LID_OFF", "DAWN_HOME"
}


def words(t, maximum):
    return (isinstance(t, str) and t == t.strip() and 0 < len(t) <= maximum and
            all(32 <= ord(c) < 127 for c in t) and "  " not in t)


def compile_book(data):
    check(data.keys() == {"schema", "people"} and data["schema"] == 1, "unexpected schema")
    book, keys, graph = {}, {}, {}
    for person in data["people"]:
        check(person.keys() == {"id", "speaker", "name", "topics"}, "speaker fields")
        i, site, name = person["id"], person["speaker"], person["name"]
        check(type(i) is int and 1 <= i <= len(SPEAKERS) and i not in book, "speaker ID")
        check(site == SPEAKERS[i-1] and words(name, 16), f"wrong identity for {site}")
        topics = person["topics"]
        check(1 <= len(topics) <= 12, f"{site} topic count")
        mask, free, prompts = 1, False, set()
        for row in topics:
            check(row.keys() - {"later"} == {"slot", "key", "when", "after", "ask", "reply", "again"},
                  f"topic fields for {site}")
            n, key = row["slot"], row["key"]
            check(type(n) is int and 1 <= n < 32 and not mask & (1 << n), f"{site} slot")
            check(re.fullmatch("[A-Z][A-Z_]{2,40}", key) and key not in keys, f"{site} key")
            check(row["when"] in EVIDENCE, f"{key} evidence")
            deps = row["after"]
            check(type(deps) is list and len(set(deps)) == len(deps) <= 2, f"{key} links")
            check(words(row["ask"], 42) and words(row["reply"], 145) and
                  words(row["again"], 145), f"{key} page")
            check(row["again"] != row["reply"], f"{key} repeated greeting")
            # An answer the world has overtaken. It replaces both of the others.
            later = row.get("later")
            check("later" not in row or (type(later) is dict and later.keys() == {"when", "say"} and
                  later["when"] in EVIDENCE - {"ANYTIME", row["when"]} and words(later["say"], 145) and
                  later["say"] not in (row["reply"], row["again"])), f"{key} later answer")
            check(row["ask"] not in prompts, f"{key} duplicate question")
            prompts.add(row["ask"])
            mask |= 1 << n
            free |= (row["when"] == "ANYTIME" and not deps)
            keys[key] = i * 32 + n
            graph[key] = deps
        check(free, f"{site} needs an open question")
        book[i] = (site, name, topics, mask)
    check(len(book) == len(SPEAKERS), "missing resident")

    # A reference can point across a road or two speakers, never back
    # to itself. Inherit both river outcomes to detect impossible chains.
    known = {}
    def visit(key, path):
        check(key in keys and key not in path, f"missing or circular topic {key}")
        if key not in known:
            row = next(r for r in book[keys[key]//32][2] if r["key"] == key)
            events = {row["when"]}
            for other in graph[key]:
                events |= visit(other, path | {key})
            check(not {"RIVER_GANNET", "RIVER_OSIER"} <= events, f"conflicting choices at {key}")
            for a, b in (("BARGE_FIRST", "STAIR_FIRST"), ("SPOKE_FIRST", "SPOKE_LAST"),
                         ("SHARED_CUP", "SHARED_SUPPER")):
                check(not {a, b} <= events, f"conflicting discoveries at {key}")
            known[key] = events
        return known[key]
    for key in keys:
        visit(key, set())

    q = json.dumps
    out = ["// Generated by tools/conversations.py", "enum {"]
    for k, v in sorted(keys.items(), key=lambda e:e[1]):
        out.append(f"    TOPIC_{k} = {v},")
    out += ["};", "static const Topic topics[] = {"]
    who = ["static const Speaker speakers[] = {"]
    start = 0

    for i, (site, name, topics, mask) in sorted(book.items()):
        who.append(f"    [{i-1}] = {{{site}, {q(name)}, {start}, {len(topics)}, 0x{mask:x}u}},")
        for t in topics:
            req = ["TOPIC_"+k for k in t['after']] + ['0','0']
            out.append(f"    {{TOPIC_{t['key']}, {t['when']}, {{{req[0]}, {req[1]}}},")
            late = t.get("later")
            tail = f", {late['when']}, {q(late['say'])}" if late else ", 0, NULL"
            out.append(f"     {q(t['ask'])}, {q(t['reply'])}, {q(t['again'])}{tail}}},")
        start += len(topics)
    return "\n".join(out + ["};"] + who + ["};", ""])


if __name__ == "__main__":
    data = json.loads(Path("content/conversations.json").read_text(), object_pairs_hook=unique)
    Path(sys.argv[1]).write_text(compile_book(data))
