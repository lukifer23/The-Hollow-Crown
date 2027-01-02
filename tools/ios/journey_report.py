#!/usr/bin/env python3
"""Verify the real-time story route and report frame costs by encounter."""
import argparse
import csv
import filecmp
import heapq
import math
from bisect import bisect_right
from collections import Counter, defaultdict
from itertools import groupby
from pathlib import Path

from profile import match_timings, percentile, play_intervals, read_frames, shown_pairs
from queue_timing import queue_progress
from watch_windows import GATE_WINDOWS

PLAY, WORLD, VAULT, KEEPER = 2, 0, 1, 1


CHOIR, CRYPT, BEAT_UNDERTOW, CRYPT_BITS = 34, 35, 4096, 16383


def table_layout(data, supplied, check):
    """Older captures lack byte counts. Require all three from the same binary."""
    keys = ("step_bytes", "page_bytes", "first_bytes")
    recorded = None
    if any(key in data[0] for key in keys):
        check(all((row.get(key) or "").isdecimal() for row in data for key in keys),
              "incomplete reference layout")
        sizes = {tuple(int(row[key]) for key in keys) for row in data}
        check(len(sizes) == 1, "reference layout changed during capture")
        recorded = sizes.pop()
        check(not supplied or recorded == tuple(supplied), "reference layout mismatch")
    layout = recorded or supplied
    if layout:
        step, page, first = layout
        check(0 < step <= page and page > 0 and page % 1024 == 0 and
              (page & (page - 1)) == 0 and 0 < first <= page, "invalid reference sizes")
        source = "recorded" if recorded else "provided"
        print(f"Reference layout ({source}), {step} bytes per command on {page}-byte "
              f"pages with {first} bytes available in the first page.")
    return layout


def reference_kib(tick, layout):
    """Span of table pages touched in order. Residency can be lower or higher."""
    if not tick:
        return 0
    step, page, first = layout
    beyond = max(0, int(tick) * step - first)
    return (1 + (beyond + page - 1) // page) * (page // 1024)


def reference_report(name, samples, layout):
    if not layout or len(samples) < 2:
        return
    # Match every transition, including quiet samples. A coincident change
    # in file-backed memory alone cannot establish which pages are resident.
    hits = rises = same_rises = 0
    for a, b in zip(samples, samples[1:]):
        span = reference_kib(b["journey_tick"], layout) - reference_kib(a["journey_tick"], layout)
        external = b["external_kib"] - a["external_kib"]
        hits += external == span
        rises += span > 0
        same_rises += span > 0 and external == span
    first, last = samples[0], samples[-1]
    extra = reference_kib(last["journey_tick"], layout) - reference_kib(first["journey_tick"], layout)
    print(f"{name}, {len(samples)} VM samples at ticks {int(first['journey_tick'])}–"
          f"{int(last['journey_tick'])}. Command span grew {extra} KiB. "
          f"External delta matched {hits}/{len(samples)-1} times, "
          f"including {same_rises}/{rises} increases in span.")
    fields = ("rss_kib", "footprint_kib", "internal_kib", "external_kib", "compressed_kib", "metal_kib")
    deltas = ", ".join(f"{k[:-4]} {last[k]-first[k]:+.0f}" for k in fields)
    print(f"  Observed change in KiB, {deltas}.")


def device_report(path, expected, check, supplied=None):
    with path.open(newline="") as src:
        data = list(csv.DictReader(src))
    check(len(data) >= 2, "missing device conditions")
    route = data[0]["route"]
    check(route in {"vault", "companions", "lowcrypt", "wardens", "stride", "hands", "dotsbook", "hammer", "sail", "watch", "underdeep"} and
          all(d["route"] == route for d in data), "inconsistent route")
    ticks = [int(d["tick"]) for d in data]
    times = [float(d["elapsed"]) for d in data]
    gaps = [b-a for a, b in zip(times, times[1:])]
    check(ticks[0] == 0 and ticks[-1] == expected and ticks == sorted(ticks) and
          0 <= times[0] < times[-1] and all(0 <= g < 10 for g in gaps), "device timeline")
    levels = [float(d["battery_level"]) for d in data]
    brightness = [float(d["brightness"]) for d in data]
    check(all(x == -1 or 0 <= x <= 1 for x in levels + brightness), "invalid power readings")
    heat = [int(d["thermal"]) for d in data]
    check(all(h in (0, 1) for h in heat), "thermal stop")
    power = ("unknown", "unplugged", "charging", "full")
    states = [int(d["battery_state"]) for d in data]
    check(all(0 <= s < len(power) for s in states), "battery state")
    sources = ", ".join(dict.fromkeys(power[s] for s in states))
    battery = "unavailable" if min(levels) < 0 else f"{levels[0]:.1%} to {levels[-1]:.1%}"
    light = "unavailable" if min(brightness) < 0 else f"{min(brightness):.1%}–{max(brightness):.1%}"
    hz = sorted({int(d["max_hz"]) for d in data})
    check(hz[0] > 0 and all(d["low_power"] in ("0", "1") for d in data), "power settings")
    print(f"{route} sampled {len(data)} times over {times[-1]:.2f}s, longest gap {max(gaps):.2f}s. "
          f"Thermal nominal {heat.count(0)}, fair {heat.count(1)}. "
          f"Battery {battery} ({sources}), brightness {light}, "
          f"low power on {sum(int(d['low_power']) for d in data)} samples, maximum Hz {hz}.")
    return route, table_layout(data, supplied, check)


def crypt_groups(frames, check):
    end = frames[-1]
    check(end["page"] == PLAY and end["area"] == CHOIR, "return to the Choir")
    check(end["crypt"] == CRYPT_BITS and end["coins"] == 97 and end["xp"] == 326 and
          end["health"] == 36, "Low Crypt rewards or health")
    room = [f for f in frames if f["page"] == PLAY and f["area"] == CRYPT]
    fight = [f for f in room if f["undertow_hp"] > 0 and
             (f["undertow_wind"] or f["undertow_attacks"] or f["undertow_hp"] < 260)]
    check(fight and any(f["undertow_wind"] for f in fight) and
          any(f["undertow_attacks"] for f in fight), "captain did not attack")
    check(any(f["attack"] and 0 < f["undertow_hp"] < 260 for f in fight) and
          any(f["undertow_phase"] and f["undertow_hp"] <= 130 for f in fight),
          "missing damage or second phase")
    check(any(f["undertow_hp"] <= 0 and int(f["crypt"]) & BEAT_UNDERTOW for f in room),
          "missing defeat of Undertow")
    print(f"PASS all 14 crypt flags, 97 coins, 326 XP, 36 health. {len(room)} Low Crypt frames, "
          f"{len(fight)} fighting Undertow, peak {max(f['triangles'] for f in fight):.0f} fight triangles.")
    groups = [("Low Crypt", room), ("Undertow", fight)]
    if "journey_tick" in end:
        # Keep these historical tick ranges fixed. Align independent VM
        # samples, including those in menus, by the command counter.
        window = [f for f in frames if 59066 <= f["journey_tick"] <= 59178
                  and f["area"] == CHOIR and f["page"] == PLAY]
        check(window, "missing late return to the Choir")
        groups.append(("Late Choir", window))
        print(f"Choir ticks 59066–59178, {len(window)} play frames. "
              f"Peak stream wait {max(f.get('stream_wait_ms', 0) for f in window):.3f} ms, "
              f"maximum target interval {max(f['dt_ms'] for f in window):.3f} ms.")
        samples = [f for f in frames[::60] if f.get("footprint_kib", -1) >= 0]
        if samples:
            before = [f for f in samples if f["journey_tick"] < 59046]
            after = [f for f in samples if f["journey_tick"] > 59178]
            inspect = [f for f in samples if 59046 <= f["journey_tick"] <= 59178]
            for f in before[-1:] + inspect + after[:1]:
                keys = ("rss_kib", "footprint_kib", "internal_kib", "external_kib",
                        "compressed_kib", "metal_kib")
                sizes = " ".join(f"{f[key]/1024:.2f}" for key in keys)
                print(f"  VM at tick {int(f['journey_tick'])}, page {int(f['page'])} "
                      f"area {int(f['area'])}, {sizes}")
    return groups


def wardens_groups(frames, expected, check):
    bellbough, owlhold = 31, 32
    end = frames[-1]
    check(expected==24560 and end["page"]==PLAY and end["area"]==owlhold, "Owlhold return")
    check(end["coins"]==45 and end["xp"]==69 and end["health"]==100 and
          end["kevin"]==-1 and end["hunt"]==-1, "board payouts or unresolved jobs")
    hall = [f for f in frames if f["page"]==PLAY and f["area"]==owlhold]
    road = [f for f in frames if f["page"]==PLAY and f["area"]==bellbough]
    # These bits count submitted models. They do not establish screen visibility.
    den = [f for f in road if int(f["wolves"]) & 31 == 31]
    kevin = [f for f in road if int(f["wolves"]) & 32 and 0<f["kevin"]<1000]
    fight = [f for f in road if int(f["wolves"]) >> 6]
    check(hall and den and fight and kevin, "missing a location or wolf")
    check(not any(int(f["wolves"]) & 4 for f in road if f["kevin"]>=0), "duplicate Kevin")
    check(any(f["kevin"]==1000 for f in road) and max(f["kevin"] for f in kevin)>480,
          "short escort")
    for f in frames:
        count = int(f["wolves"]).bit_count()
        extra = f["wolf_faces"]-count*2354
        check(0<=extra<=count*3648 and extra%3648==0 and f["actor_triangles"]>=f["wolf_faces"],
              f"wolf geometry at frame {int(f['frame'])}")
    check(any((int(f["wolves"])>>6).bit_count()==2 for f in fight) and
          all(any(f[k] for f in fight) for k in ("wolf_wind","wolf_pounce","wolf_retreat","attack")),
          "incomplete encounter")
    check(any(f["hunt"]>0 for f in road), "hunt completion")
    print(f"PASS board, {expected} ticks, {len(den)} den frames, {len(kevin)} escort, "
          f"{len(fight)} pack, {max(f['wolf_faces'] for f in road):.0f} peak wolf faces, "
          "45 coins, 69 XP and 100 health.")
    return [("Owlhold",hall), ("Den",den), ("Kevin",kevin), ("Ash wolves",fight)]


def deep_groups(frames, expected, check):
    """Independent checks on the recorded journey, even if pilot and app agree."""
    end = frames[-1]
    columns = ("deep_bits glow_left deep_alive dim_hp first_waker wakers_up wakers_down "
               "dim_splits dim_wave snuffer_puffs dim_blots snuffer_wind dim_lit").split()
    check(expected == 89672 and all(k in end for k in columns), "Underdeep recording")
    check((end["page"], end["area"], end["deep_bits"], end["glow_left"],
           end["health"], end["coins"], end["xp"]) ==
          (PLAY, 42, (1 << 26)-1, 0, 38, 184, 559), "return to the mine after reload")

    # Events on this earned route. Keep the one-step transitions exact
    # without assuming that there will be one displayed frame per tick.
    discoveries = ((75933, 0), (77113, 1), (77348, 2), (78235, 3), (78353, 4),
                   (78953, 5), (79576, 6), (79797, 11), (80328, 7), (80538, 8),
                   (82451, 9), (82686, 25), (83443, 10), (83971, 12), (84015, 13),
                   (84016, 14), (84430, 23), (84654, 15), (84777, 17), (85027, 18),
                   (85741, 20), (86175, 21), (87530, 16), (87951, 19), (88202, 22),
                   (89601, 24))
    bits = seen = 0
    visit = []
    for f in frames:
        t = int(f["journey_tick"])
        while seen < len(discoveries) and discoveries[seen][0] <= t:
            bits |= 1 << discoveries[seen][1]
            seen += 1
        check(f["deep_bits"] == bits, f"Underdeep discoveries at {t}")
        check((f["area"] == 46) == (84015 <= t < 88886), f"Unlit Rooms at {t}")
        if f["area"] == 46:
            visit.append(f)
        else:
            check(all(f[k] == 0 for k in columns[2:]), f"stale combat state at {t}")

    # Hushwater and the Pillow come before the optional fight.
    for page, first, stop, name in ((70, 77738, 78235, "quiet pans"),
                                     (71, 78634, 78953, "lake"),
                                     (72, 80691, 82451, "low song")):
        rows = [f for f in frames if first <= f["journey_tick"] < stop]
        check(rows and rows[0]["journey_tick"] < first+6 and
              rows[-1]["journey_tick"] >= stop-6 and
              all(r["page"] == page for r in rows), name)

    def crystal(t):
        # The first and last visits both see the near crystal wake,
        # shine for 330 steps and begin its 150-step rest.
        for arrival in (84820, 88473):
            age = t-arrival
            if 0 <= age < 480:
                return 330-age if age < 330 else age-480
        return 0

    # Three sets of three strikes. The last cut takes the boss
    # below zero, then the reload removes the boss and both copies.
    strikes = (87631, 87656, 87683, 87758, 87783, 87810, 87899, 87924, 87951, 88252)
    health = (230, 204, 176, 143, 117, 89, 56, 30, 2, -31, 0)
    for f in visit:
        t = int(f["journey_tick"])
        awake, asleep = int(f["wakers_up"]), int(f["wakers_down"])
        first = crystal(t)
        check(f["first_waker"] == first and 0 <= awake < 64 and 0 <= asleep < 64 and
              not awake & asleep and bool(awake & 1) == (first > 0) and
              bool(asleep & 1) == (first < 0), f"crystal or rest at {t}")
        if 84682 <= t < 85123:
            check(f["glow_left"] == (420-(t-84682) if t < 84920 else 0),
                  f"snuffer and Glow at {t}")
        if 84811 <= t < 85022:
            cap = 16 if t < 84867 or 84952 <= t < 85008 else 0
            puff = int(84867 <= t < 84920 or t >= 85008)
            check((f["snuffer_wind"], f["snuffer_puffs"]) == (cap, puff),
                  f"first two puffs at {t}")
        splits = (int(t >= 87684) + int(t >= 87811)) if t < 88252 else 0
        lit = 87524 <= t < 87684 or 87719 <= t < 87811 or 87857 <= t < 87951
        check(f["dim_splits"] == splits and f["dim_lit"] == lit and not f["dim_wave"],
              f"Big Dim light or phase at {t}")
        check(f["dim_hp"] == health[bisect_right(strikes, t)], f"Big Dim health at {t}")
        if 87504 <= t < 88252:
            # Bits 0..5 are the original occupants. Bit 6 is the Big
            # Dim, 7 and 8 are its copies and 9 and 10 the visitors.
            alive = (64 if t < 87684 else 448 if t < 87802 else 192 if t < 87811
                     else 1984 if t < 87858 else 1728 if t < 87951 else 0)
            blots = (3 if t < 87532 or 87641 <= t < 87657 else
                     2 if t < 87616 or 87657 <= t < 87746 else int(87746 <= t < 87753))
            check(f["deep_alive"] == alive and f["dim_blots"] == blots, f"copies or blots at {t}")
            check((f["coins"], f["xp"]) == ((104, 479) if t < 87951 else (164, 559)),
                  f"one shadow reward at {t}")
    groups = []
    for name, first, last in (("First Glow", 78410, 78633), ("Gold line", 84480, 84624),
                              ("Two puffs", 84704, 85327), ("Return fight", 86625, 87376),
                              ("Big Dim", 87504, 87950), ("At the lamp", 87951, 88199),
                              ("Last glimmer", 88652, 88846)):
        rows = [f for f in frames if first <= f["journey_tick"] <= last]
        check(rows and rows[0]["journey_tick"] < first+6 and rows[-1]["journey_tick"] > last-6
              and all(f["page"] == PLAY for f in rows), name+" span")
        groups.append((name, rows))
    print("PASS Underdeep, 26 discoveries, light and darkness, two splits, one reward and a reload.")
    return groups


def watch_groups(frames, expected, check):
    """Validate the earned route independently of the per-step command table."""
    end = frames[-1]
    check(expected == 40192 and end.get("journey_tick") == expected and
          (end["page"], end["area"], end["health"], end["coins"], end["xp"]) ==
          (PLAY, WORLD, 100, 0, 24) and abs(end["world_x"]) < 2 and abs(end["world_z"]) < 2,
          "Last Watch return to the bell")
    fields = ("watch_marks", "watch_pin", "flag_x", "flag_z", "flag_set", "guard_accounts",
              "trader_accounts", "sage_accounts", "bess_accounts", "pass_map", "pass_pan")
    check(all(k in end for k in fields), "missing Last Watch recording")
    marks = (4130, 6338, 7707, 8906, 9634, 10954, 13571, 15209)
    replies = (21277, 21440, 21940, 22355, 30883, 31046)
    # XP is awarded once for each new inscription. The second stop at
    # Crook Rest and Bess repeating her answer must leave the totals alone.
    for f in frames:
        t = f["journey_tick"]
        n = bisect_right(marks, t)
        check(f["watch_marks"] == (1 << n)-1 and f["xp"] == n*3,
              f"Watch discoveries or XP at {int(t)}")
        flag = (1, 425, -34) if t >= 447 else (0, 0, 0)
        check((f["flag_set"], f["flag_x"], f["flag_z"]) == flag, f"red flag at {int(t)}")
        # Leave the flag on the map after arrival, with navigation free
        # for visits to readers on the long journey home.
        if t < 20543 or t >= 40129:
            check(f["watch_pin"] == (-2048 if 447 <= t < 8138 else 0), f"pin at {int(t)}")
        chart = 10198 <= t < 10327
        check((f["pass_map"], f["pass_pan"]) == (chart, -1 if 10263 <= t < 10327 else 0)
              and (not chart or f["page"] == 8), f"pass map at {int(t)}")
        n = bisect_right(replies, t)
        check((f["guard_accounts"], f["trader_accounts"], f["sage_accounts"], f["bess_accounts"]) ==
              (min(n, 2), int(n >= 3), int(n >= 4), max(n-4, 0)), f"Watch accounts at {int(t)}")

    for t in marks:
        check(any(f["page"] == 31 and t <= f["journey_tick"] < t+199 for f in frames),
              f"missing inscription at {t}")
    for t in replies+(31215,):
        check(any(f["page"] == 3 and t <= f["journey_tick"] < t+56 for f in frames),
              f"missing conversation at {t}")
    check({f["pass_pan"] for f in frames if f["pass_map"]} == {0, -1}, "missing map view")
    groups = []
    for name, first, _, last in GATE_WINDOWS:
        rows = [f for f in frames if first <= f["journey_tick"] <= last]
        check(rows and rows[0]["journey_tick"] < first+6 and rows[-1]["journey_tick"] > last-6
              and all(f["page"] == PLAY and f["area"] == WORLD and f["shadow_draws"] > 0 and
                      f["shadow_triangles"] > 0 for f in rows), f"Watch window or shadows at {name}")
        groups.append((name, rows))
    print("PASS Last Watch, 8 discoveries, 6 accounts, two map views, red flag and 24 XP at home.")
    return groups


WIND_TALE, SKY_LIFT = 44, 45
SAIL_LEGS = (("Kid rescue", 6089, 426), ("To the Watch", 7063, 660),
             ("To the Stair", 7789, 660))


def sail_groups(frames, expected, check):
    """The pilot earns the whistle once and takes both full rides."""
    end = frames[-1]
    check(expected == 8666 and "sail_flags" in end and end["journey_tick"] == expected and
          (end["page"], end["area"], end["health"], end["coins"], end["xp"]) ==
          (PLAY, WORLD, 100, 0, 43), "Sailback return or payment")
    check(end["sail_flags"] == 15 and end["sail_complete"] and not end["sail_carry"] and
          not end["sail_voyage"] and not end["travel_y"], "Sailback final state")
    check(any(f["sail_carry"] and f["sail_brace"] for f in frames), "no braced loop")
    changes = [f for i, f in enumerate(frames) if i and f["sail_flags"] != frames[i-1]["sail_flags"]]
    check([f["sail_flags"] for f in changes] == [1, 3, 7, 15], "kid, reel, rescue and whistle order")
    for f in frames:
        t = f["journey_tick"]
        bits = (t >= 4641) + 2*(t >= 5211) + 4*(t >= 6089) + 8*(t >= 6929)
        check(f["sail_flags"] == bits and f["sail_complete"] == (t >= 6929),
              f"Sailback discoveries at {int(t)}")
    lesson = changes[-1]
    check(lesson["page"] == WIND_TALE and lesson["sail_first"] and
          lesson["xp"] == frames[int(lesson["frame"])-1]["xp"]+40 and lesson["sail_complete"],
          "first call or its 40 XP")
    groups = []
    for leg, samples in groupby(frames, lambda f: f["sail_voyage"]):
        flight = list(samples)
        if not leg:
            check(all(f["page"] != SKY_LIFT for f in flight), "unidentified flight")
            continue
        check(len(groups) < 3 and leg == len(groups)+1, "repeated or out of order flight")
        label, start, duration = SAIL_LEGS[int(leg)-1]
        check(all(f["page"] == SKY_LIFT and f["area"] == WORLD and
                  f["sail_flags"] == (7 if leg == 1 else 15) and
                  f["journey_tick"] - f["sail_tick"] == start and 0 <= f["sail_tick"] < duration
                  for f in flight), label + " phase")
        # A menu can present at a lower rate, and one callback may step
        # more than once. Each underlying simulation tick was verified.
        check(flight[0]["sail_tick"] < 6 and flight[-1]["sail_tick"] >= duration-6, label + " span")
        i = int(flight[-1]["frame"])+1
        check(i < len(frames) and frames[i]["page"] == PLAY and frames[i]["area"] == WORLD
              and not frames[i]["travel_y"], label + " arrival")
        groups.append((label, flight))
    check(len(groups) == 3, "Sailback rescue, climb and descent")
    print("PASS flint kid, one 40 XP award and both perches, 43 XP, 100 health.")
    return groups


def hammer_report(frames, expected, check, layout=None):
    """One earned journey and 24 alternating repeats before the same claim."""
    workshop, drill_yard = 106, 125
    fight, walk, paused, result = 12, 13, 14, 15
    end = frames[-1]
    check(expected == 111916 and (end["page"], end["area"]) == (PLAY, WORLD), "hammer return")
    check("bench_mode" in end and end["hammer"] == 0x1ffe and end["spare"] == 0x780001 and
          end["coins"] == 44 and end["xp"] == 686 and end["health"] == 100,
          "repaired hammer, Horn bow, spare roll, Dot or payment")
    first = next((i for i, f in enumerate(frames) if f["bench_mode"] == fight), None)
    last = next((i for i in reversed(range(len(frames))) if frames[i]["bench_mode"] == result), None)
    check(first is not None and last is not None and first < last, "missing yard visits")
    yard = frames[first:last+1]
    check(all(f["page"] == workshop and f["area"] == drill_yard and
              f["xp"] == yard[0]["xp"] and f["coins"] == yard[0]["coins"] for f in yard),
          "left the drill or received an early reward")
    check(end["xp"] == yard[0]["xp"] + 75, "Talla's payment")
    rounds = []
    for card, block in groupby(yard, lambda f: f["bench_mode"] == result):
        group = list(block)
        if card:
            check(all(f["bench_won"] and f["bench_claimed"] == (len(rounds) == 1) for f in group),
                  "missed result or repeated credit")
            continue
        live = [f for f in group if f["bench_mode"] in (fight, walk)]
        is_walk = len(rounds) % 2
        check(live and all(f["bench_mode"] == (walk if is_walk else fight) and
                           f["bench_lives"] == 3 for f in live), "round type or lost bell")
        check(live[0]["bench_time"] < 6 and live[-1]["bench_time"] >= (300 if is_walk else 378),
              "incomplete motion trace")
        notes = {int(f["bench_note"]) for f in live}
        if is_walk:
            check({17, 19, 20} <= notes, "brake, wheel or spring")
        else:
            check({26, 15, 24, 27} <= notes and any(f["bench_arrow"] for f in live) and
                  any(f["bench_stop"] for f in live), "Firefly, Guard or frozen strike")
        rounds.append(live)
    check(len(rounds) == 25 and any(f["bench_mode"] == paused for f in yard),
          "expected 13 clean catches, 12 walks and the mid-round pause")
    print("PASS 13 clean rounds, 12 inspection walks, one credit, one 75 XP payment, "
          "44 coins, 686 XP, 100 health.")
    # Include transitions and result cards throughout the repeated visits.
    samples = [f for f in yard if f["frame"] % 60 == 0 and f.get("footprint_kib", -1) >= 0]
    reference_report("West Yard", samples, layout)
    for start, stop, name in ((1, 9, "First"), (17, 25, "Last")):
        subset = [f for visit in rounds[start:stop] for f in visit]
        rss = [f["rss_kib"] for f in subset if f["rss_kib"] > 0]
        print(f"{name} four pairs, {len(subset)} active frames, median RSS "
              f"{percentile(rss, .5)/1024:.2f} MiB, peak Metal "
              f"{max(f['metal_kib'] for f in subset)/1024:.2f} MiB.")
    report_groups([("Inspection", [f for f in yard if f["bench_mode"] == walk]),
                   ("Loose hammer", [f for f in yard if f["bench_mode"] == fight]),
                   ("Result card", [f for f in yard if f["bench_mode"] == result])],
                  yard, page=workshop)


def dotsbook_groups(frames, expected, check):
    end = frames[-1]
    check(expected == 75022 and end["page"] == PLAY and end["area"] == 32, "Dot's Owlhold return")
    check(end["second_book"] == 0x11ffffff and end["thanks"] == 255 and
          end["coins"] == 747 and end["xp"] == 584 and end["health"] == 100,
          "four keepsakes, lullaby or rewards")
    groups = []
    for name, area, ticks in (("Owlhold", 32, 4423), ("Briar Edge", 36, 10008),
                              ("Thornwild", 37, 5348), ("Humming Hollow", 91, 1589),
                              ("Dripping Pool", 89, 1354), ("Crooked Field", 88, 2050),
                              ("Draughty Corrie", 90, 1845)):
        visit = [f for f in frames if f["page"] == PLAY and f["area"] == area]
        # A frame can consume several commands across a transition.
        check(abs(sum(f["ticks"] for f in visit) - ticks) < 48, f"short or repeated {name} visit")
        groups.append((name, visit))
    corrie = groups[-1][1]
    latched = [f for f in corrie if f["red_door"]]
    check(latched and any(f["red_door"] >= 166 and f["red_door"] == f["draught_stun"] for f in latched),
          "missing slam and stun")
    check(all(f["red_door"] == max(0, 72521 - f["journey_tick"]) *
              (f["journey_tick"] >= 72351) for f in corrie), "red door cooldown")
    groups.append(("Slam and recovery", [f for f in corrie if 72292 <= f["journey_tick"] < 72582]))
    print(f"PASS Dot's book, {len(latched)} latched frames, four hollows and one lullaby, "
          "four keepsakes, 747 coins, 584 XP and 100 health.")
    return groups


def guard_resize(frames, check):
    # Commands are replayed at 60 Hz. These are state and resource checks.
    # They cannot tell whether UIKit cancelled an actual thumb on the glass.
    passed = []
    for a, b in zip(frames, frames[1:]):
        if (a["points_w"], a["points_h"]) == (b["points_w"], b["points_h"]):
            continue
        if not (a["guard"] and b["guard"] and a["brace"] == b["brace"] == 5):
            continue
        tick = int(b["journey_tick"])
        check(a["page"] == b["page"] == PLAY and a["area"] == b["area"] == WORLD and
              a["weapon"] == b["weapon"] == 11 and not a["riding"] and not b["riding"],
              f"lost sword or field view crossing tick {tick}")
        step = math.hypot(b["world_x"]-a["world_x"], b["world_z"]-a["world_z"])
        check(step <= .14 * b["ticks"] + .0001, f"position jump crossing tick {tick}")
        for f in (a, b):
            w, h = f["points_w"], f["points_h"]
            check(w > f["safe_left"] + f["safe_right"] >= 0 and
                  h > f["safe_top"] + f["safe_bottom"] >= 0, f"invalid insets near tick {tick}")
            for x, y in (("drawable_w", "drawable_h"), ("width", "height")):
                check(f[x] > 0 and f[y] > 0 and abs(f[x] * h - f[y] * w) <= w + h,
                      f"invalid {x} aspect near tick {tick}")
        check((a["drawable_w"], a["drawable_h"]) != (b["drawable_w"], b["drawable_h"]),
              f"drawable unchanged at tick {tick}")
        passed.append(f"{tick} ({a['points_w']:.0f} to {b['points_w']:.0f} pt wide)")
    check(passed, "no display change under a fully raised shield")
    print("PASS guarded viewport changes at " + ", ".join(passed))


def stride_groups(frames, expected, check):
    check(expected == 3264 and "journey_tick" in frames[0], "incomplete stride pilot")
    road = [f for f in frames if f["journey_tick"] >= 2276]
    check(road and all(f["page"] == PLAY and f["area"] == WORLD and f["weapon"] == 11
                       and not f["riding"] and not f["attack"] for f in road), "sword walk")
    end = road[-1]
    check(end["coins"] == 13 and end["xp"] == 5 and end["health"] == 100 and end["hunt"] == -1,
          "hunt result on the bridge")
    check(not end["moving"] and not end["guard"] and not end["jump_y"] and
          abs(end["world_x"]) < .1 and 26 < end["world_z"] < 26.5, "stop on the bridge")

    def segment(a, b):
        return [f for f in road if a <= f["journey_tick"] <= b]

    travel = segment(2301, 2658)
    guard = segment(2689, 2862)
    turn = segment(2895, 2986)
    jump = segment(2987, 3036)
    bridge = segment(3116, 3232)
    for a, b, low, high in ((2315, 2378, .2, .8), (2391, 2464, 1, 1.6),
                            (2476, 2528, 2, 3), (2542, 2600, 4, 5), (2614, 2658, 7, 8)):
        pace = segment(a, b)
        check(pace and all(low < f["speed"] < high for f in pace), f"walking speed at {a}")
    check(guard and all(f["guard"] for f in guard) and max(f["world_x"] for f in guard) > 1.5,
          "moving guard")
    check(turn and jump and max(f["jump_y"] for f in jump) > .7, "turn and takeoff")
    check(bridge and all(f["guard"] and f["brace"] == 5 for f in bridge), "maintain the shield")
    for a, b, x in ((3121, 3132, 0), (3171, 3182, .74), (3221, 3232, 0)):
        hold = segment(a, b)
        check(hold and all(not f["moving"] and abs(f["world_x"]-x) < .04 for f in hold),
              f"stationary guard at {a}")
    check(all(f["shadow_draws"] and f["shadow_triangles"] and f["rigs"] for f in travel + bridge),
          "rendered bodies and shadows")
    print(f"PASS {expected} ticks, five paces, moving guard, turn, jump, both guarded steps and recovery.")
    return [("Road", travel), ("Guard", guard), ("Turn", turn), ("Jump", jump), ("Bridge", bridge)]


def memory_report(frames, layout=None):
    """Use independent samples, without counting the repeated values between them."""
    if "footprint_kib" not in frames[0]:
        return
    keys = ("rss_kib", "footprint_kib", "internal_kib", "external_kib", "compressed_kib", "metal_kib")
    samples = [f for f in frames[::60] if f["footprint_kib"] >= 0]
    if not samples:
        print("VM counters unavailable on this run.")
        return
    print(f"VM samples {len(samples)} of {len(frames[::60])}. "
          "MiB in order RSS, footprint, internal, external, compressed, Metal.")
    def sizes(row):
        return " ".join(f"{row[k]/1024:.2f}" for k in keys)
    print("  First", sizes(samples[0]), "last", sizes(samples[-1]))
    reference_report("Whole journey", samples, layout)
    for k in keys[:2]:
        high = max(samples, key=lambda f: f[k])
        print(f"  Peak {k} at tick {int(high['journey_tick'])}", sizes(high))
        adjacent = [(a, b) for a, b in zip(samples, samples[1:])
                    if b["frame"] == a["frame"]+60 and b[k] > a[k]]
        if adjacent:
            a, b = max(adjacent, key=lambda pair: pair[1][k]-pair[0][k])
            print(f"  Largest {k} rise, ticks {int(a['journey_tick'])}–{int(b['journey_tick'])}, "
                  f"{sizes(a)} to {sizes(b)}")


def reach_report(frames, reference, captured, check):
    """Join the host's offered sites to submissions, then to actual presentations."""
    check(filecmp.cmp(reference / "DFMeasuredJourney.h", captured, shallow=False),
          "different recorded commands or outcomes")
    offers = [None]  # Before the first command there is no offer.
    with (reference / "DFMeasuredOffers.csv").open(newline="") as stream:
        rows = csv.reader(stream)
        check(next(rows, []) == ["journey_tick", "page", "area", "site"], "offers header")
        for row in rows:
            tick, page, area, site = map(int, row)
            check(tick == len(offers), "offers tick order")
            offers.append((page, area, site))
    check(len(offers) == 1 + frames[-1]["journey_tick"], "offers length")
    flips, arrivals = set(), set()
    previous = None
    for f in frames:
        state = offers[int(f["journey_tick"])]
        if state is not None:
            check(state[:2] == (f["page"], f["area"]), f"offers state at frame {int(f['frame'])}")
            if previous and previous[0] == state[0] == PLAY:
                if (state[2] >= 0) != (previous[2] >= 0):
                    flips.add(f["frame"])
                if state[1] != previous[1]:
                    arrivals.add(f["frame"])
        previous = state
    print(f"Hand caption changed {len(flips)} times between play submissions.")
    groups = defaultdict(lambda: ([], [], []))
    by_event = defaultdict(list)
    residual = defaultdict(list)
    for (_, _, hz, w, h), a, b, gap in shown_pairs(frames):
        if hz <= 0:
            continue
        changed = a["frame"] in flips
        if a["frame"] in arrivals:
            by_event[hz, w, h, "arrival with change" if changed else "arrival only"].append(gap)
        elif changed:
            by_event[hz, w, h, "caption only"].append(gap)
        gaps, entries, submissions = groups[hz, w, h, changed]
        gaps.append(gap)
        # The budget is sampled immediately before dfHostFrame. Only
        # CADisplayLink uses the same clock target for dt and deadline.
        # A skipped submission can span several intervals. Keep its gap
        # but never pretend the last dt describes all of them.
        if b["frame"] != a["frame"] + 1:
            continue
        submitted = gap + a["delay"] - b["delay"]
        submissions.append(submitted)
        entered = None
        if a.get("metal_link") == b.get("metal_link") == 0:
            entered = b["dt_ms"] + a["budget_ms"] - b["budget_ms"]
            entries.append(entered)
        if gap > 2500/hz and not changed and a["frame"] not in arrivals:
            # Keep the worst adjacent pairs for which neither the hand
            # nor arrival explains a change to the controls.
            heap = residual[hz, w, h]
            heapq.heappush(heap, (gap, a["frame"], a, b, entered, submitted))
            if len(heap) > 3:
                heapq.heappop(heap)
    for (hz, w, h, changed), (gaps, entries, submissions) in sorted(groups.items()):
        label = "after caption change" if changed else "other play"
        print(f"  {hz} Hz, {w}x{h}, {label}, {len(gaps)} shown intervals, "
              f"{sum(x > 1500/hz for x in gaps)} over 1.5 periods, "
              f"{sum(x > 2500/hz for x in gaps)} over 2.5, "
              f"p95 {percentile(gaps, .95):.3f} ms, peak {max(gaps):.3f} ms.")
        for name, times in (("host entry", entries), ("submission", submissions)):
            if times:
                print(f"    {len(times)} adjacent {name} intervals, "
                      f"estimated p95 {percentile(times, .95):.3f} ms, peak {max(times):.3f} ms.")
    for (hz, w, h, label), gaps in sorted(by_event.items()):
        print(f"  {hz} Hz, {w}x{h}, {label}, {len(gaps)} shown intervals, "
              f"{sum(x > 2500/hz for x in gaps)} over 2.5 periods, "
              f"median {percentile(gaps, .5):.3f} ms, p95 {percentile(gaps, .95):.3f} ms, "
              f"peak {max(gaps):.3f} ms.")
    for (hz, w, h), pairs in sorted(residual.items()):
        for gap, number, a, b, entered, submitted in sorted(pairs, reverse=True):
            entry = f"{entered:.3f}" if entered is not None else "unavailable"
            print(f"  {hz} Hz, {w}x{h}, same area {a['area']:.0f} and caption, "
                  f"frame {number:.0f}, tick {a['journey_tick']:.0f}, {gap:.3f} ms. "
                  f"Estimated host spacing {entry}, submission {submitted:.3f}, "
                  f"delay {a['delay']:.3f} to {b['delay']:.3f} ms.")


def show_gaps(frames, *, page=PLAY, label="Play"):
    """Locate late presentations using original submission IDs and the requested period."""
    worst = {}
    totals = {}
    for (_, area, hz, w, h), a, b, gap in shown_pairs(frames, page=page):
        if hz <= 0:
            continue
        view = (hz, w, h)
        if view not in totals:
            totals[view] = Counter()
        stats = totals[view]
        stats["count"] += 1
        stats["elapsed"] += gap
        if gap <= 1500 / hz:
            continue
        stats["late"] += 1
        if gap > 2500 / hz:
            stats["long"] += 1
            stats["target"] += b["dt_ms"] > 1500 / hz
            stats["draw"] += b["draw_ms"] > 1000 / hz
            stats["gpu"] += b["gpu_ms"] > 1000 / hz
            stats["unreported"] += b["gpu_ms"] <= 0
        # Keep both endpoints. A delayed callback can describe an earlier
        # drawable, and a gap is not in itself evidence of a GPU stall.
        heap = worst.setdefault(view, [])
        heapq.heappush(heap, (gap, int(b["frame"]), area, a, b))
        if len(heap) > 3:
            heapq.heappop(heap)
    for (hz, w, h), stats in sorted(totals.items()):
        rate = (f"{1000 * stats['count'] / stats['elapsed']:.2f} displayed/s"
                if stats["elapsed"] > 0 else "display rate unavailable")
        print(f"{label} at {hz} Hz, {w}x{h}, {stats['count']} presentation intervals, {rate}. "
              f"{stats['late']} over 1.5 periods, {stats['long']} over 2.5.")
        if stats["long"]:
            print(f"  On frames ending gaps over 2.5 periods, target interval over 1.5 periods "
                  f"{stats['target']}, draw over one period {stats['draw']}, "
                  f"GPU over one period {stats['gpu']}, unreported GPU {stats['unreported']}.")
        for gap, _, area, a, b in sorted(worst.get((hz, w, h), ()), reverse=True):
            ticks = ""
            if "journey_tick" in b:
                ticks = f", ticks {a['journey_tick']:.0f}–{b['journey_tick']:.0f}"
            gpu = f"{b['gpu_ms']:.3f}" if b["gpu_ms"] > 0 else "unreported"
            wait = f"{b['drawable_wait_ms']:.3f}" if "drawable_wait_ms" in b else "unreported"
            print(f"  {gap:.3f} ms in area {area}, frames {a['frame']:.0f}–{b['frame']:.0f}{ticks}. "
                  f"Later submission in ms, target interval {b['dt_ms']:.3f}, "
                  f"draw {b['draw_ms']:.3f}, GPU {gpu}, "
                  f"drawable wait {wait}, display delay {b['delay']:.3f}.")


def play_windows(frames):
    """Five minutes of simulation at a time, preserving the edges of each visit."""
    stride = 60*60*5
    if "journey_tick" not in frames[0] or frames[-1]["journey_tick"] <= stride:
        return
    # A presentation interval belongs wholly to one scene, requested
    # refresh, surface, audio session and window. Exclude menu changes.
    first = 0
    start = 0
    for i, frame in enumerate(frames):
        if i+1 < len(frames) and frames[i+1]["journey_tick"] <= first+stride:
            continue
        window = frames[start:i+1]
        by_view = {}
        for (_, _, hz, w, h), intervals in play_intervals(window).items():
            by_view.setdefault((hz, w, h), []).extend(intervals)
        for (hz, w, h), values in by_view.items():
            if not hz or sum(values) <= 0:
                continue
            samples = [f for f in window if f["page"] == PLAY and
                       (f["hz"], f["width"], f["height"]) == (hz, w, h)]
            waits = [f["delay"] for f in samples if f.get("shown_at", 0) > 0]
            gpu = [f["gpu_ms"] for f in samples if f["gpu_ms"] > 0]
            print(f"Play ticks {int(window[0]['journey_tick'])}..{int(frame['journey_tick'])} at {hz} Hz, {w}x{h}, "
                  f"{len(values)} intervals, {1000*len(values)/sum(values):.2f} displayed/s, "
                  f"{sum(ms > 1500/hz for ms in values)} over 1.5 periods, "
                  f"p99 {percentile(values,.99):.3f} ms.")
            costs = []
            for label, data in (("delay", waits), ("GPU", gpu)):
                if data:
                    costs.append(f"p95 {label} {percentile(data,.95):.3f} ms")
            print("  " + ", ".join(costs + [
                f"peak RSS {max(f['rss_kib'] for f in samples)/1024:.1f} MiB",
                f"peak Metal {max(f['metal_kib'] for f in samples)/1024:.1f} MiB."]))
        start = i + 1
        first += stride


def hands_groups(frames, expected, check):
    check(expected == 25159 and "visor_triangles" in frames[0] and
          "first_person" in frames[0], "wrong practice recording")
    check(all(f["page"] == PLAY and f["first_person"]
              for f in frames if f["visor_triangles"]), "hand pass outside first person")
    view = [f for f in frames if f["page"] == PLAY and f["first_person"] and
            f["area"] == WORLD and 23457 <= f["journey_tick"] <= 25075]
    check(view and all(f["visor_triangles"] > 0 for f in view), "missing foreground draw")
    check(sum(f["ticks"] for f in view) >= 1600, "short first-person practice")
    check(not frames[-1]["first_person"] and frames[-1]["weapon"] == 11 and
          frames[-1]["health"] == 79, "field camera or equipment not restored")
    groups = []
    for name, tool, start, stop in (("Blade", 11, 23457, 24052),
                                    ("Bow", 22, 24053, 24497),
                                    ("Staff", 33, 24498, 24776),
                                    ("Return", 11, 24777, 25075)):
        part = [f for f in view if start <= f["journey_tick"] <= stop]
        check(part and all(f["weapon"] == tool for f in part), f"{name} selection")
        groups.append((name, part))
    blade, bow, staff, home = (part for _, part in groups)
    check(any(f["guard"] and f["moving"] for f in blade) and
          any(f["attack"] and not f["guard"] for f in blade), "shield and sword")
    check(any(f["quick_arrows"] for f in bow) and any(f["draw_percent"] >= 100 for f in bow)
          and any(f["charged_arrows"] for f in bow), "quick and drawn arrows")
    check(any(f["staff_shots"] and f["attack"] for f in staff), "staff cast")
    check(any(f["moving"] for f in home), "return on foot")
    print(f"PASS {len(view)} first-person frames. Moving guard, cuts, quick and full draw, "
          f"staff bolts, camera return. Peak foreground {max(f['visor_triangles'] for f in view):.0f} triangles.")
    return groups


def report(directory, required_route=None, require_resize=False, continuous_audio=False,
           offers=None, reference_layout=None):
    def check(ok, detail):
        if not ok:
            raise ValueError(f"{directory.name} failed {detail}")

    status = (directory / "status").read_text().strip()
    check(status.startswith("PASS "), status)
    observed, expected = map(int, status.split()[1].split("/"))
    check(observed == expected and observed > 0, "incomplete recording")
    frames = read_frames(directory / "frames.csv")
    device = directory / "device.csv"
    # Captures before the power recorder have no route file.
    route, layout = None, None
    if device.exists():
        route, layout = device_report(device, expected, check, reference_layout)
    elif reference_layout:
        raise ValueError("reference comparison requires device conditions")
    check(route or "undertow_hp" not in frames[0], "missing device recording")
    if require_resize:
        required_route = "stride"
    if required_route:
        legacy = route is None and required_route == "companions"
        check(legacy or route == required_route, f"expected {required_route}")
    if layout or offers:
        check("journey_tick" in frames[0], "missing command indices")
    if "journey_tick" in frames[0]:
        tick = 0
        for f in frames:
            tick += int(f["ticks"])
            check(tick == f["journey_tick"], f"command count at frame {int(f['frame'])}")
    check(frames and sum(f["ticks"] for f in frames) == expected, "tick count")
    check(all(f["frame"] == i for i, f in enumerate(frames)), "missing frame")
    check(frames[-1]["audio_samples"] > 0 and not any(f["audio_errors"] for f in frames),
          "audio queue")
    end = frames[-1]
    if end.get("audio_long_gaps"):
        first = next(f for f in frames if f["audio_long_gaps"])
        print(f"Audio warning. {end['audio_long_gaps']:.0f} active refill gaps over the queue budget, "
              f"first seen at frame {first['frame']:.0f}, maximum {end['audio_gap_us']/1000:.3f} ms.")
    stalled = queue_progress(frames) > 1000
    if stalled:
        print("Audio warning. No new enqueues observed for over a second.")
    if continuous_audio:
        check("audio_long_gaps" in end and "audio_starts" in end and end["audio_starts"] and
              end.get("audio_active", 0) > 0, "missing audio evidence")
        check(not stalled and not end["audio_long_gaps"], "interrupted audio progress")
    check(match_timings(frames), "frame IDs")
    play_windows(frames)
    show_gaps(frames)
    if offers:
        reach_report(frames, *offers, check)
    memory_report(frames, layout)
    if route == "underdeep":
        report_groups(deep_groups(frames, expected, check), frames, coverage=True)
        return
    if route == "watch":
        report_groups(watch_groups(frames, expected, check), frames, coverage=True)
        return
    if route == "sail":
        groups = sail_groups(frames, expected, check)
        for label, start, end in (("Watch climb", 7262, 7475), ("Watch descent", 7795, 8444)):
            window = [f for f in frames if start <= f["journey_tick"] <= end]
            check(window and all(f["page"] == SKY_LIFT for f in window), label + " samples")
            groups.append((label, window))
        show_gaps(frames, page=SKY_LIFT, label="Sailback")
        report_groups(groups, frames, page=SKY_LIFT)
        return
    if route == "hammer":
        hammer_report(frames, expected, check, layout)
        return
    if route == "stride":
        groups = stride_groups(frames, expected, check)
        if require_resize:
            guard_resize(frames, check)
        report_groups(groups, frames)
        return
    if route == "lowcrypt":
        groups = crypt_groups(frames, check)
    elif route == "hands":
        groups = vault_groups(frames, expected, check, True)
        groups.extend(hands_groups(frames, expected, check))
    elif route == "dotsbook":
        groups = dotsbook_groups(frames, expected, check)
    elif route == "wardens":
        groups = wardens_groups(frames, expected, check)
    else:
        groups = vault_groups(frames, expected, check, "companions" in (route, required_route))
    check(all(f["local_lights"] and f["shadow_draws"] and f["shadow_triangles"] for f in groups[0][1]),
          "interior shadows or lights")
    report_groups(groups, frames)


def vault_groups(frames, expected, check, require_companions):
    check(frames[-1]["page"] == PLAY and frames[-1]["area"] == WORLD, "return to the field")
    vault = [f for f in frames if f["page"] == PLAY and f["area"] == VAULT]
    fight = [f for f in vault if f["opponent"] == KEEPER]
    check(vault and fight, "no keeper encounter")
    check(any(0 < f["opponent_hp"] < 145 for f in fight) and
          any(f["opponent_hp"] <= 0 for f in fight), "damage and defeat")
    check(any(f["attack"] for f in fight), "no attacks during the fight")
    print(f"PASS {expected} ticks, {len(vault)} vault frames, {len(fight)} with the keeper, "
          f"{max(f['triangles'] for f in fight):.0f} peak fight triangles, "
          f"{frames[-1]['health']:.0f} health at the end.")
    groups = [("Vault", vault), ("Keeper", fight)]

    def together(f):
        return f["page"] == PLAY and f["area"] == WORLD and f.get("reed") and f.get("cinder")

    party = [f for f in frames if together(f)]
    if require_companions or party:
        ticks = sum(f["ticks"] for f in party)
        check(together(frames[-1]) and ticks >= 1600, "short companion walk")
        check(max(f["speed"] for f in party) > 6.5, "no companion sprint")
        check(any(f["guard"] for f in party), "no moving guard")
        print(f"PASS both companions for {ticks:.0f} field ticks, {len(party)} frames, "
              f"peak {max(f['triangles'] for f in party):.0f} triangles")
        groups.append(("Companions", party))
    return groups


def report_groups(groups, frames, *, page=PLAY, coverage=False):
    for label, group in groups:
        print(label, end="")
        for key in ("dt_ms", "sim_ms", "draw_ms", "gpu_ms", "drawable_wait_ms"):
            times = [f[key] for f in group if key != "gpu_ms" or f[key] > 0]
            if times:
                print(f"  p95 {key} {percentile(times, .95):.3f}", end="")
        print()
        # Split the fight from the approach, and keep gaps between
        # separate visits or refresh-rate changes out of both samples.
        selected = {f["frame"] for f in group}
        visits = play_intervals(frames, lambda f: f["frame"] in selected, page=page)
        if page == SKY_LIFT or coverage:
            shown = [r["delay"] for r in group if r.get("shown_at", 0) > 0]
            gpu = sum(r["gpu_ms"] > 0 for r in group)
            print(f"  {len(group)} submitted, {gpu} GPU samples, {len(shown)} timed presentations" +
                  (f", p95 submission to display {percentile(shown,.95):.3f} ms" if shown else ""))
            if not visits:
                print("  Display cadence unavailable.")
        for (_, _, hz, width, height), values in visits.items():
            seconds = sum(values) / 1000
            if seconds <= 0:
                continue
            print(f"  {label} {width}x{height} at {hz} Hz, {len(values)} intervals in {seconds:.3f} s,"
                  f" {len(values)/seconds:.2f} displayed/s, p95 {percentile(values,.95):.3f} ms,"
                  f" p99 {percentile(values,.99):.3f} ms")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    route = parser.add_mutually_exclusive_group()
    for flag, name, scope in (
            ("vault", "vault", "Cradle Hall"),
            ("crypt", "lowcrypt", "the Low Crypt route"),
            ("companions", "companions", "the extended homestead route"),
            ("wardens", "wardens", "Owlhold, Kevin and the ash wolves"),
            ("dotsbook", "dotsbook", "Dot’s second book and four hollows"),
            ("sail", "sail", "the flint kid rescue and both crossings"),
            ("watch", "watch", "the eight inscriptions and the journey home"),
            ("underdeep", "underdeep", "Hushwater, the two splits and return to the mine"),
            ("hammer", "hammer", "Talla and the two repeated floor drills"),
            ("hands", "hands", "the companion walk and first-person weapon practice"),
            ("stride", "stride", "walking and guard to the bridge")):
        route.add_argument("--" + flag, action="store_const", const=name, dest="route",
                           help="require " + scope)
    route.add_argument("--guard-resize", action="store_true",
                       help="require a bell road display change under a raised shield")
    parser.add_argument("--continuous-audio", action="store_true",
                        help="fail on active refill gaps or a one-second enqueue stall")
    parser.add_argument("--offers", nargs=2, type=Path, metavar=("REFERENCE_DIR", "CAPTURE_HEADER"),
                        help="match offline hand caption changes to the exact captured journey")
    parser.add_argument("--reference-layout", nargs=3, type=int, metavar=("STEP", "PAGE", "FIRST"),
                        help="older measurements only, byte counts from the exact recorded build")
    args = parser.parse_args()
    report(args.directory, args.route, args.guard_resize, args.continuous_audio, args.offers,
           args.reference_layout)
