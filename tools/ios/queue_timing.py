"""Audio progress seen from the frame loop, including across queue starts."""

# Same bit order as DFAudioEvent. More than one event can be delivered
# between draws. Their order and multiplicity cannot be inferred here.
EVENTS = ("request", "active", "denied", "open", "resume", "unavailable",
          "interruption began", "interruption ended", "device arrived", "device left",
          "route changed", "media reset", "watchdog timeout", "queue error",
          "app resigned", "app active")


def update_timing(frames, slowest):
    """Break down only measured work, including the callback before the gap."""
    if "audio_syncs" not in frames[0]:
        return
    wait = work = enqueue = interval = 0
    peak = None
    for row in frames:
        calls = int(row["audio_syncs"])
        span = int(row["audio_interval_us"])
        if not calls:
            if span or int(row["audio_wait_us"]) or int(row["audio_work_us"]):
                raise ValueError(f"Audio timing without a game update on frame {row['frame']}")
            continue
        wait = max(wait, int(row["audio_wait_us"]))
        work = max(work, int(row["audio_work_us"]))
        high = int(row["audio_enqueue_peak_us"])
        if high < enqueue or span < interval or span > int(row["audio_gap_us"]):
            raise ValueError(f"Inconsistent serial queue peaks on frame {row['frame']}")
        enqueue = high
        if span > interval:
            peak = row
            interval = span
            previous, mix, submit, game = (int(row["audio_" + key]) for key in
                ("previous_us", "previous_mix_us", "previous_enqueue_us", "between_game_us"))
            if mix + submit > previous or previous + game > span or submit > enqueue:
                raise ValueError(f"Inconsistent audio timing on frame {row['frame']}")
    print(f"    At that frame, sync count {int(slowest['audio_syncs'])}, "
          f"{int(slowest['audio_wait_us'])} us waiting to enter, "
          f"{int(slowest['audio_work_us'])} us in game updates.")
    print(f"    Observed peaks in us, wait {wait}, update {work} per frame, "
          f"enqueue {enqueue} per active buffer.")
    gap = int(frames[-1]["audio_gap_us"])
    if not gap:
        return
    # The snapshot rides back on a game update. A final callback may
    # have set a new record with no update left to collect its details.
    if peak is None or interval != gap:
        print("    No matching handoff for the longest refill interval.")
        return
    calls = int(peak["audio_between_updates"])
    print(f"    In the {gap} us gap, prior fill through enqueue {previous} us "
          f"(mix {mix}, enqueue {submit}), {game} us across {calls} game update{'s' if calls != 1 else ''}, "
          f"unattributed {gap-previous-game} us.")


def refill_recovery(frames):
    """Find the first observed progress after the recorder reported a gap.

    Enqueued pairs can arrive in a batch. Keep the target intervals and
    the start numbers separate from callback timing and audible output.
    """
    last = 0
    shown = 0
    for index, row in enumerate(frames):
        gaps = int(row["audio_long_gaps"])
        if gaps <= last:
            continue
        last = gaps
        shown += 1
        start = int(row["audio_starts"])
        queued = int(row["audio_samples"])
        elapsed = 0.
        detail = "no later count change"
        for j in range(index + 1, len(frames)):
            after = frames[j]
            elapsed += float(after["dt_ms"])
            change = int(after["audio_samples"]) - queued
            if change:
                detail = (f"{change:+d} pairs at frame {int(after['frame'])}, "
                          f"{elapsed:.3f} ms by display targets, start {int(after['audio_starts'])}")
                break
        print(f"  After refill warning at frame {int(row['frame'])}, start {start}, "
              f"{queued} pairs, {detail}.")
        if shown == 3:
            break


def queue_progress(frames):
    """Return the longest interval observed with a stationary enqueue count.

    Times are sums of display target intervals. Time spent in the background
    with the display link stopped is invisible. Never reset at a new
    audio_starts value. The same sample count can span multiple starts.
    """
    if not all(k in frames[0] for k in ("audio_samples", "audio_starts", "dt_ms")):
        return 0.
    first = peak = latest = None
    interval = longest = 0.
    event_frames = 0
    for index, frame in enumerate(frames):
        bits = int(frame.get("audio_events", 0))
        if bits:
            event_frames += 1
            if event_frames <= 24:
                labels = [name for i, name in enumerate(EVENTS) if bits & (1 << i)]
                if bits >> len(EVENTS):
                    labels.append(f"unrecognized bits {bits >> len(EVENTS):x}")
                state = "running" if int(frame["audio_running"]) else "stopped"
                print(f"  Audio frame {int(frame['frame'])}, start {int(frame['audio_starts'])}, "
                      f"{state}, {int(frame['audio_device_io_us'])/1000:.2f} ms I/O. " +
                      ", ".join(labels))
        if first is None:
            if int(frame["audio_starts"]):
                first = index
            continue
        if frame["audio_samples"] == frames[first]["audio_samples"]:
            interval += float(frame["dt_ms"])
            if interval > longest:
                longest, peak, latest = interval, first, index
        else:
            first, interval = index, 0.
    if "audio_update_us" in frames[0]:
        peak_update = max(frames, key=lambda row: float(row["audio_update_us"]))
        print(f"  Peak game-thread audio update {float(peak_update['audio_update_us'])/1000:.3f} ms "
              f"at frame {int(peak_update['frame'])}, including serial wait.")
        update_timing(frames, peak_update)
    if int(frames[-1].get("audio_long_gaps", 0)):
        refill_recovery(frames)
    if event_frames > 24:
        print(f"  Another {event_frames-24} frames with audio events in the recording.")
    if peak is not None:
        begin, end = frames[peak], frames[latest]
        message = (f"  Longest unchanged audio count {longest:.3f} ms, frames "
                   f"{int(begin['frame'])}–{int(end['frame'])}, starts "
                   f"{int(begin['audio_starts'])}–{int(end['audio_starts'])}.")
        if latest+1 < len(frames):
            after = frames[latest+1]
            message += (f" Next change at frame {int(after['frame'])}, "
                        f"{longest+float(after['dt_ms']):.3f} ms from the first reading.")
        else:
            message += " No further change before the recording ended."
        print(message)
    return longest


def foreground_starts(frames):
    """Identify restored app sessions even when activation spans several frames."""
    if "audio_events" not in frames[0]:
        return None
    suspended = active = False
    restored = set()
    for frame in frames:
        flags = int(frame["audio_events"])
        if not flags:
            continue
        if flags & (1 << 14):
            suspended, active = True, False
        if suspended and flags & (1 << 15):
            active = True
        if active and flags & ((1 << 3) | (1 << 4)) and int(frame["audio_running"]):
            restored.add(int(frame["audio_starts"]))
            suspended = active = False
    return restored


def observations(path):
    """Project a saved capture onto the watcher's inputs, without scene or player data."""
    import csv
    with path.open(newline="") as stream:
        reader = csv.reader(stream)
        header = next(reader)
        frame, dt, starts, samples = map(header.index, ("frame", "dt_ms", "audio_starts", "audio_samples"))
        running = header.index("audio_running") if "audio_running" in header else None
        for row in reader:
            if len(row) != len(header) or "" in row:
                # A UI recording can end with one unfinished line on process exit.
                if next(reader, None) is None:
                    return
                raise ValueError(f"incomplete row at line {reader.line_num-1}")
            active = running is None or int(row[running])
            yield int(row[frame]), float(row[dt]), int(row[starts]) if active else 0, int(row[samples])


def replay(paths):
    """Observe only. The old traces cannot tell how a different queue would have recovered."""
    import subprocess
    import tempfile
    total = 0
    with tempfile.TemporaryFile(mode="w+") as report:
        with subprocess.Popen(["build/ios-host/queue", "--observe"], text=True,
                              stdin=subprocess.PIPE, stdout=report) as process:
            with process.stdin as output:
                for number, path in enumerate(paths, 1):
                    before = total
                    for frame, dt, start, samples in observations(path):
                        print(number, frame, dt, start, samples, file=output)
                        total += 1
                    if total == before:
                        raise ValueError(f"empty capture {number}")
        if process.returncode:
            raise RuntimeError(f"watchdog returned {process.returncode}")
        report.seek(0)
        alarms = report.readlines()
        print("".join(alarms), end="")
        print(f"Observed {len(paths)} recordings, {total} frames, {len(alarms)} possible restarts.")
        return len(alarms)


if __name__ == "__main__":
    import argparse
    from pathlib import Path

    parser = argparse.ArgumentParser(description="Replay audio counts through the host watchdog.")
    parser.add_argument("recording", type=Path, nargs="+")
    parser.add_argument("--expect", type=int, help="require this many restart candidates")
    args = parser.parse_args()
    count = replay(args.recording)
    if args.expect is not None and count != args.expect:
        parser.error(f"expected {args.expect} candidates, observed {count}")
