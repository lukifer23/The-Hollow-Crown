import csv, sys, statistics, math
for path in sys.argv[1:]:
    data=list(csv.DictReader(open(path)))
    assert data and all(int(r['frame'])==i and r['save_ms'] is not None for i,r in enumerate(data))
    print(path,'peak KiB',max(int(r['rss_kib']) for r in data),'peak save ms',max(float(r['save_ms']) for r in data))
    waits=sorted(float(r.get("sync_ms",0)) for r in data)
    if waits[-1]:
        print("GPU wait included in draw, median/p95/p99/worst",round(statistics.median(waits),3),
              *(waits[math.ceil(len(waits)*p)-1] for p in (.95,.99,1)))
    transfers=sorted(float(r["stream_ms"]) for r in data if int(r.get("stream_kib",0))>0)
    if transfers:
        print("landscape uploads",len(transfers),"CPU median/p95/p99/worst",
              round(statistics.median(transfers),3),
              *(transfers[math.ceil(len(transfers)*p)-1] for p in (.95,.99,1)))
    if 'map_slots' in data[0]:
        print("maps built/hits/evicted", *(sum(int(r[k]) for r in data)
              for k in ('map_built','map_hit','map_evicted')), "peak slots/geometry KiB/map textures KiB",
              *(max(int(r[k]) for r in data) for k in ('map_slots', 'geometry_kib','terrain_tex_kib')))
    if 'gate_pieces' in data[0]:
        print("arch pieces/fallbacks/cancelled", *(sum(int(r[k]) for r in data)
              for k in ("gate_pieces", "gate_fallback", "gate_cancel")),
              "peak pieces/waiting/bytes",
              *(max(int(r[k]) for r in data) for k in ("gate_pieces", "gate_pending", "upload_bytes")))
    if 'index_bytes' in data[0]:
        cols = ('near_tris','horizon_tris','static_tris','actor_tris')
        assert all(sum(int(r[c]) for c in cols)==int(r['tris']) for r in data)
        valley=[r for r in data if r['phase']=='play' and r['area']=='0']
        if valley:
            print("Hearthvale mean triangles near/horizon/static/actor",
                  *(round(statistics.mean(int(r[c]) for r in valley)) for c in cols),
                  "peak middle cells/wall cuts/index bytes",
                  *(max(int(r[c]) for r in valley) for c in ('middle_cells','wall_cuts','index_bytes')))
            if 'ridge_cuts' in valley[0]:
                print("Ranges hidden behind hills, mean/peak",
                      round(statistics.mean(int(r['ridge_cuts']) for r in valley),1),
                      max(int(r['ridge_cuts']) for r in valley))
    if 'survey_mask' in data[0]:
        seen=0
        for r in data:
            mask=int(r['survey_mask'])
            if mask & ~seen:
                print("First horizon submission mask",hex(mask & ~seen),
                      "frame",r["frame"],r["phase"],"draw ms",r["draw"])
                seen |= mask
    if 'cover_calls' in data[0]:
        print("tree cutaway frames/peak calls/peak triangles/fallbacks",
              sum(int(r["cover_calls"]) > 0 for r in data),
              max(int(r["cover_calls"]) for r in data),
              max(int(r["cover_tris"]) for r in data),
              sum(int(r["cover_fallback"]) for r in data))
    if 'room_built' in data[0]:
        cold=[row for row in data if int(row['room_built'])]
        if cold:
            print("Interior builds/hits/evictions/peak slots", len(cold),
                  sum(int(r['room_hit']) for r in data),sum(int(r['room_evicted']) for r in data),
                  max(int(r['room_slots']) for r in data))
            print("Peak room bytes / CPU ms / upload ms",
                  max(int(r['room_bytes']) for r in cold),
                  *(max(float(r[k]) for r in cold) for k in ('room_cpu_ms','room_upload_ms')))
    if 'ink_bytes' in data[0]:
        strips=[r for r in data if int(r['ink_bytes'])]
        if strips:
            print("outer paint strips/bytes/peak strip bytes/peak ms", len(strips),
                  sum(int(r['ink_bytes']) for r in strips), max(int(r['ink_bytes']) for r in strips),
                  max(float(r['ink_ms']) for r in strips))
    if 'cache_cells' in data[0]:
        print("cells built/evicted",*(sum(int(r[k]) for r in data) for k in ('cell_built','cell_evicted')),
              "peak near/far/resident/pending",*(max(int(r[k]) for r in data)
                for k in ('near_cells','far_cells','cache_cells','cell_pending')))
        loads=[r for r in data if int(r['cell_built'])]
        if loads:
            print("peak upload bytes/terrain KiB/paint KiB/triangles/calls",
                  *(max(int(r[k]) for r in data) for k in ('cell_bytes','hills_kib','fields_tex_kib','tris','calls')))
            for key in ('cell_cpu_ms','cell_upload_ms'):
                costs=sorted(float(r[key]) for r in loads)
                print(key, "median/p95/p99/worst",round(statistics.median(costs),4),
                      *(costs[math.ceil(len(costs)*p)-1] for p in (.95,.99,1)))
    for phase in ('first','transition','menu','flight','play'):
        rows=[r for r in data if r['phase']==phase]
        if not rows: continue
        times=sorted(float(r['ms']) for r in rows)
        print(phase,len(rows),'median/p95/p99/worst',round(statistics.median(times),3),*(times[math.ceil(len(times)*p)-1] for p in (.95,.99,1)), 'median sim/draw/swap',*(round(statistics.median(float(r[k]) for r in rows),3) for k in ('sim','draw','swap')))
