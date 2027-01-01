"""Audio progress seen from the frame loop, including across queue starts."""

# Same bit order as DFAudioEvent. More than one event can be delivered
# between draws. Their order and multiplicity cannot be inferred here.
EVENTS = ("request", "active", "denied", "open", "resume", "unavailable",
          "interruption began", "interruption ended", "device arrived", "device left",
          "route changed", "media reset", "watchdog timeout", "queue error",
          "app resigned", "app active")


def queue_progress(frames):
    """Return the longest interval observed with a stationary enqueue count.

    Times are sums of callback intervals. Time spent in the background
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
