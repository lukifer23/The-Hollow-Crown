// Included by regions.c. Drive the production cache and inspect the bytes
// handed to GLES. This measures work requested, never GPU time or frame rate.
static Vertex received[2][REMOTE_VERTICES];
static GLuint vbo;
static int texture, textureKey[3], pixelBytes, boundary[3], unpack;
static GLenum rejected;

static void chooseBuffer(GLenum target, GLuint id) {
    assert(target == GL_ARRAY_BUFFER && id >= 1 && id <= 2);
    assert(active != mapsInUse + id && writing == mapsInUse + id);
    vbo = id;
}
static void takeBuffer(GLenum target, GLintptr start, GLsizeiptr bytes, const void *data) {
    assert(target == GL_ARRAY_BUFFER && vbo == writing->vbo);
    assert(start >= 0 && start == (GLintptr)progress.used * (int)sizeof(Vertex));
    assert(bytes > 0 && bytes <= BURST * (int)sizeof(Vertex));
    assert(start + bytes <= (GLsizeiptr)sizeof received[0] && !resident(progress.area));
    memcpy((unsigned char *)received[vbo - 1] + start, data, bytes);
}
static void chooseTexture(GLenum target, GLuint id) {
    assert(target == GL_TEXTURE_2D && id >= 1 && id <= 2);
    assert(active != mapsInUse + id && writing == mapsInUse + id);
    texture = id;
}
static void alignment(GLenum who, GLint n) {
    assert(who == GL_UNPACK_ALIGNMENT && (n == 2 || n == 4));
    unpack = n;
}
static void takeRows(GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt,
                     GLenum type, const void *data) {
    assert(target == GL_TEXTURE_2D && fmt == GL_RGB && type == GL_UNSIGNED_SHORT_5_6_5 &&
           unpack == 2);
    int key = surveyIndex(progress.area), offset = 0;
    assert(level >= 0 && level <= 9 && w == (DISTRICT_WIDTH >> level));
    assert(!x && y >= 0 && h > 0 && y + h <= w && !resident(progress.area));
    for (int i = DISTRICT_WIDTH; i > w; i >>= 1)
        offset += i * i * 2;
    offset += 2 * w * y;
    assert(data == maps[key].data + offset);
    if (offset == 0) {
        textureKey[texture] = -1;
        boundary[texture] = 0;
    }
    assert(boundary[texture] == offset);
    pixelBytes += 2 * w * h;
    boundary[texture] += 2 * w * h;
    if (boundary[texture] == DISTRICT_BYTES)
        textureKey[texture] = key;
}
static GLenum result(void) {
    GLenum error = rejected;
    rejected = GL_NO_ERROR;
    return error;
}

static void setupCache(void) {
    static uint16_t book[2][REMOTE_CORNERS];
    BindBuffer = chooseBuffer;
    BufferSubData = takeBuffer;
    BindTexture = chooseTexture;
    PixelStorei = alignment;
    TexSubImage2D = takeRows;
    GetError = result;
    active = mapsInUse;
    oldest = 1;
    pixelBytes = 0;
    rope = shelf = (BellView){0};
    progress.slot = NULL;
    stats = (Stats){.residentMaps = 1, .census = true};
    const int key[] = {INDEX_FIELD, INDEX_WINDMERE, INDEX_BELLWATER};
    for (int i = 0; i < 3; ++i) {
        textureKey[i] = key[i];
        surfaces[i] = i;
        mapsInUse[i] = (Landscape){.area = i ? -1 : FIELD,
                                   .vbo = i,
                                   .painted = key[i],
                                   .welded.corner = i ? book[i - 1] : NULL};
    }
}

// Expand the actual indexed uploads back to the original ordered stream.
// This catches a shifted spill between bursts even if every size is right.
static void checkUpload(int area, const unsigned *expected) {
    const Landscape *s = resident(area);
    assert(s && s != mapsInUse && s->painted == surveyIndex(area));
    int id = (int)(s - mapsInUse);
    assert(textureKey[id] == s->painted && s->bytes > 0);
    unsigned fingerprint = 2166136261u;
    int position = 0;
    for (int i = 0; i < s->welded.runs; i++) {
        Run r = s->welded.run[i];
        assert(r.first == position && r.end >= position && !(r.end % 3));
        for (; position < r.end; position++) {
            int k = r.base + s->welded.corner[position];
            assert(k >= 0 && k < s->bytes / (int)sizeof(Vertex));
            const unsigned char *v = (const unsigned char *)(received[id - 1] + k);
            for (int b = 0; b < (int)sizeof(Vertex); b++)
                fingerprint = (fingerprint ^ v[b]) * 16777619u;
        }
    }
    assert(fingerprint == expected[surveyIndex(area)]);
}
static void arrive(int area, const unsigned *expected) {
    static Game g;
    g.p.area = area;
    assert(active->area != area);
    int hit = stats.cacheHits, bytes = stats.uploadBytes;
    bool cached = resident(area) != NULL;
    assert(prepareScenery(&g) && active->area == area);
    assert(stats.cacheHits == hit + cached && (!cached || stats.uploadBytes == bytes));
    assert(stats.residentMaps >= 1 && stats.residentMaps <= 3 && resident(FIELD) == mapsInUse);
    if (area != FIELD)
        checkUpload(area, expected);
}
static void transfers(const unsigned *expected) {
    setupCache();
    arrive(BELLWATER, expected);
    arrive(FIELD, expected);
    arrive(WINDMERE, expected);
    printf("Prepainted neighbors: %d texture bytes\n", pixelBytes);
    assert(pixelBytes == 0 && stats.prepared == 2 && !stats.evicted);
    // Leave the two slots warm. A third district displaces only the older one.
    arrive(BELLWATER, expected);
    arrive(WINDMERE, expected);
    arrive(BLACKROOT, expected);
    assert(stats.evicted == 1 && !resident(BELLWATER));
    arrive(WINDMERE, expected);
    arrive(BELLBOUGH, expected);
    arrive(MARCH, expected);
    arrive(SPINE, expected);
    assert(stats.evicted == 4 && stats.residentMaps == 3);
    puts("PASS complete texture chains, packed uploads, two warm slots and eviction");
}

// A highlighted bell has one burst per frame. Its paint and geometry
// become visible together. Idle frames after completion cannot upload.
static void readBell(Game *g, int stop, int frames) {
    g->page = FAR_MAP;
    g->far.ring = true;
    g->far.at = stop;
    for (int f = 0; f < frames; ++f) {
        int bytes = stats.uploadBytes, cells = stats.gateCells;
        bool done = rope.ready;
        assert(warmDestination(g));
        int sent = stats.uploadBytes - bytes;
        assert(sent >= 0 && sent <= BURST * (int)sizeof(Vertex));
        assert(stats.gateCells - cells <= PIECES);
        assert(!done || !sent);
        if (progress.slot)
            assert(!resident(progress.area) && progress.slot != active && stats.gatePending > 0);
        else
            assert(!stats.gatePending);
        assert(active == mapsInUse && stats.residentMaps >= 1 && stats.residentMaps <= 3);
    }
}

static void previewTrips(const unsigned *expected) {
    static Game g;
    g.p.area = FIELD;
    g.p.windSites = g.p.rootSites = 1;
    int required = -1;
    for (int frames = 0; frames <= 60; frames += frames == 30 ? 30 : 15) {
        setupCache();
        readBell(&g, MAP_WINDMERE, frames);
        assert(frames || !progress.slot);
        assert(frames != 15 || (progress.slot && progress.waiting >= 0));
        assert(frames != 60 || (resident(WINDMERE) && rope.ready));
        int left = stats.uploadBytes;
        arrive(WINDMERE, expected);
        assert(!progress.slot && !stats.gatePending && stats.prepared == 1);
        assert(stats.gateCells == ARCH_PARTS && !stats.district.sortAllocs);
        assert(!stats.district.paintBytes && stats.district.vertexBytes == active->bytes);
        if (!frames)
            required = stats.uploadBytes;
        assert(stats.uploadBytes == required && required == active->bytes);
        printf("Windmere after %d frames: %d vertex bytes left, %d shifted\n", frames,
               required - left, stats.district.movedBytes);
    }
    setupCache();
    readBell(&g, MAP_WINDMERE, 15);
    assert(progress.area == WINDMERE && progress.used > 0);
    int work = stats.uploadBytes;
    readBell(&g, MAP_BLACKROOT, 14);
    assert(stats.uploadBytes == work && !stats.gateCancelled);
    readBell(&g, MAP_BLACKROOT, 2);
    assert(stats.gateCancelled == 1 && progress.area == BLACKROOT && progress.paintedBytes > 0);
    // Closing a map does not finish a rejected choice.
    g.page = PLAY;
    work = stats.uploadBytes;
    assert(warmDestination(&g) && !rope.ready && !rope.rests && stats.uploadBytes == work);
    arrive(WINDMERE, expected);
    assert(stats.gateCancelled == 2 && !resident(BLACKROOT));
    arrive(BLACKROOT, expected);
    assert(!stats.evicted && stats.prepared == 2);
    puts("PASS previews, change during geometry, leave during paint and immediate return");
}

static void approaches(const unsigned *expected) {
    static Game g;
    setupCache();
    // Leave the west road mid-upload, turn east, go home and come back.
    g.page = PLAY;
    g.p.area = FIELD;
    g.p.x = sites[WEST_ROAD].x;
    g.p.z = sites[WEST_ROAD].z;
    for (int i = 0; i < 8; ++i)
        assert(prepareScenery(&g) && active == mapsInUse && !resident(WINDMERE));
    assert(progress.area == WINDMERE && progress.used > 0);
    int bytes = stats.uploadBytes;
    g.page = PAUSE;
    assert(prepareScenery(&g) && stats.uploadBytes == bytes);
    g.page = PLAY;
    g.p.x = sites[EAST_ROAD].x;
    g.p.z = sites[EAST_ROAD].z;
    for (int i = 0; i < 64 && !resident(BELLWATER); ++i)
        assert(prepareScenery(&g));
    assert(stats.gateCancelled == 1 && !resident(WINDMERE));
    assert(resident(BELLWATER) && !pixelBytes);
    arrive(BELLWATER, expected);
    arrive(FIELD, expected);
    arrive(WINDMERE, expected);
    assert(!pixelBytes && !stats.evicted);
    // A rejected upload must not promote the region. Keep the old active
    // landscape intact until every remaining byte has been sent.
    for (int i = 0; i < 2; ++i) {
        setupCache();
        int place = i ? BELLBOUGH : WINDMERE;
        rejected = GL_OUT_OF_MEMORY;
        assert(!advance(place) && !resident(place) && active == mapsInUse);
        assert(progress.slot && !progress.used && !progress.paintedBytes);
        arrive(place, expected);
        assert(!progress.slot && stats.prepared == 1);
    }
    puts("PASS interrupted approach, pause, painted neighbors and rejected transfers");
}

static void runEdges(void) {
    // A hash hit must agree on all 128 bits, even a single sign or alpha bit.
    const Vertex point = {0.f, -1.f, 2.375f, 11, 255, 0, 128};
    uint32_t words[4];
    memcpy(words, &point, sizeof words);
    for (int i = 0; i < 128; ++i) {
        assert(sameCorner(&point, words));
        words[i / 32] ^= 1u << (i % 32);
        assert(!sameCorner(&point, words));
        words[i / 32] ^= 1u << (i % 32);
    }
    // Pack in place like the valley. Reset on a triangle boundary and
    // never refer to a similar corner in another range or an earlier cell.
    Vertex v[9] = {0};
    for (int i = 0; i < 9; ++i)
        v[i].x = (float)(i % 3);
    uint16_t indices[12] = {0};
    Welded w = {.corner = indices};
    int start = UINT16_MAX - 3;
    assert(weld(&w, v, 9, 0, start, v, false) == start + 6);
    assert(w.runs == 2 && w.run[0].end == 3 && w.run[1].first == 3 && w.run[1].base == start + 3);
    for (int i = 0; i < 9; ++i)
        assert(indices[i] == (i < 3 ? start + i : i % 3));
    assert(weld(&w, v, 3, 9, start + 6, v, false) == start + 9 && indices[9] == 3);
    assert(weld(&w, v, 2, 0, 0, v, false) == -1);
    w.runs = COUNT(w.run);
    assert(weld(&w, v, 3, 0, UINT16_MAX, v, false) == -1);
    puts("PASS exact run boundary, in-place corners, partial triangle and run overflow");
}

static void splitFaces(void) {
    // The three diagonals in the prop builders and the two caps of a beam.
    const char *shape[] = {"012213", "012230", "012023", "012345678029"};
    for (int k = 0; k < COUNT(shape); ++k) {
        int n = (int)strlen(shape[k]);
        for (int change = 0; change < 6; ++change) {
            Vertex v[12] = {0}, dst[12] = {0};
            uint16_t indices[15] = {0};
            Welded w = {.corner = indices};
            for (int i = 0; i < n; ++i)
                v[i].x = shape[k][i] - '0';
            if (change == 1)
                v[n - 3].y = -0.f;
            if (change == 2)
                v[n - (k == 1 ? 1 : 2)].a = 255;
            if (change == 3)
                v[n - 3].b = 1;
            // Last triangle falls into a new index range or starts a new cell.
            int start = change == 4 ? UINT16_MAX - (n - 3) : 15;
            int count = change == 5 ? n - 3 : n;
            int end = weld(&w, v, count, 3, start, dst, true);
            if (change == 5) {
                assert(end == start + count);
                end = weld(&w, v + count, 3, 3 + count, end, dst + count, true);
            }
            assert(end == start + n - (change ? 0 : 2));
            assert(w.runs == 1 + (change == 4));
            for (int i = 0; i < n; ++i) {
                int run = change == 4 && i >= n - 3;
                int at = w.run[run].base + indices[3 + i] - start;
                assert(at >= 0 && at < end - start && !memcmp(v + i, dst + at, sizeof *v));
            }
        }
    }
    puts("PASS split faces, end caps, signed zero, tint, alpha and range boundaries");
}

static void junctions(const unsigned *expected) {
    static Game g;
    g.page = PLAY;
    g.p.hold = OWL_BADGE;
    int bells[] = {MAP_BELLBOUGH, MAP_BLACKROOT};
    int gates[] = {BOUGH_GATE, MOSS_ARCH};
    for (int i = 0; i < 2; ++i) {
        int here = sites[gates[i]].area;
        int there = i ? BELLWATER : BLACKROOT;
        setupCache();
        arrive(WINDMERE, expected);
        arrive(here, expected);
        g.p.area = here;
        const Site *s = sites + bellSite(bells[i]);
        const Site *arch = sites + gates[i];
        g.p.x = s->x + 1;
        g.p.z = s->z;
        g.moving = false;
        int bytes = stats.uploadBytes;
        assert(nearbyDistrict(&g.p, 24) == there);
        assert(prepareScenery(&g));
        // Walk into town. The traveler may still want to go back by bell.
        g.moving = true;
        g.gait.heading = PI / 2;
        for (int n = 0; n < 45; ++n) {
            g.p.x += .16f;
            assert(prepareScenery(&g));
        }
        assert(stats.uploadBytes == bytes && !progress.slot && resident(WINDMERE));
        // A direct run back out starts while still east of the bell.
        g.gait.heading = atan2f(arch->x - g.p.x, arch->z - g.p.z);
        assert(prepareScenery(&g));
        assert(progress.area == there && progress.slot && active == resident(here));
        for (int n = 0; n < 60 && !resident(there); ++n) {
            g.p.x += (arch->x - g.p.x) * .025f;
            g.p.z += (arch->z - g.p.z) * .025f;
            bytes = stats.uploadBytes;
            assert(prepareScenery(&g));
            assert(stats.uploadBytes - bytes <= BURST * (int)sizeof(Vertex));
        }
        assert(resident(there) && stats.evicted == 1);
        arrive(there, expected);
        arrive(here, expected);
    }
    setupCache();
    arrive(WINDMERE, expected);
    arrive(BELLBOUGH, expected);
    g.p.area = OWLHOLD;
    int bytes = stats.uploadBytes;
    g.p.z = sites[YARD_GATE].z;
    // From the yard, cross to the aisle and head south to Dot's book.
    for (g.p.x = sites[YARD_GATE].x; g.p.x < -2.5f; g.p.x += .1f)
        assert(warmDoors(&g));
    for (; g.p.z > -9; g.p.z -= .2f)
        assert(warmDoors(&g));
    assert(!progress.slot && stats.uploadBytes == bytes && resident(WINDMERE));
    // Then sprint across the hall to the actual east door.
    g.p.x = sites[MARCH_DOOR].x;
    g.p.z = sites[MARCH_DOOR].z - 11;
    for (int n = 0; n < 33; ++n) {
        assert(warmDoors(&g));
        g.p.z += .26f;
    }
    assert(resident(MARCH) && stats.evicted == 1 && resident(BELLBOUGH));
    arrive(MARCH, expected);
    puts("PASS leave the bell, head west, visit the yard and run to the canal");
}

static void homeRoads(const unsigned *expected) {
    static Game g;
    setupCache();
    arrive(WINDMERE, expected);
    arrive(SPINE, expected);
    arrive(FIELD, expected);
    g.page = PLAY;
    g.p.area = FIELD;
    g.p.x = sites[WEST_ROAD].x;
    g.p.z = sites[WEST_ROAD].z;
    int sent = stats.uploadBytes;
    assert(prepareScenery(&g) && stats.uploadBytes == sent);
    arrive(BELLBOUGH, expected);
    assert(resident(WINDMERE) && !resident(SPINE));
    arrive(WINDMERE, expected);

    // A gallop into the band needs a head start, even looking away.
    const int gates[] = {BOUGH_GATE, MOSS_ARCH};
    g.p.riding = true;
    for (int i = 0; i < COUNT(gates); i++) {
        const Site *s = &sites[gates[i]];
        int target = i ? BELLWATER : BLACKROOT;
        setupCache();
        arrive(s->area, expected);
        g.p.area = s->area;
        g.p.x = s->x + 23.9f;
        g.p.z = s->z;
        for (int f = 0; f < 50; f++) {
            sent = stats.uploadBytes;
            assert(prepareScenery(&g) && active->area == s->area);
            assert(stats.uploadBytes - sent <= BURST * (int)sizeof(Vertex));
            g.p.x -= 2 * GALLOP_SPEED * DT;
        }
        assert(resident(target) && g.p.x > s->x + 3);
        arrive(target, expected);
    }
    puts("PASS return past a warm road and both west arches at a gallop");
}

static void openingTrips(const unsigned *expected) {
    static Game g, copy;
    setupCache();
    g.page = TITLE;
    g.slotArea[0] = BELLBOUGH;
    g.slotArea[1] = BLACKROOT;
    g.slotArea[2] = MARCH;
    assert(initialPaint(&g, 2) == INDEX_BELLWATER);
    g.slotState[0] = SLOT_PROTECTED;
    g.slotState[1] = SLOT_READY;
    g.slotState[2] = SLOT_RECOVERED;
    assert(highlightedDistrict(&g) == -1);
    g.slotState[0] = SLOT_MOVED;
    g.card = CARD_IO;
    assert(highlightedDistrict(&g) == -1);
    g.card = CARD_OK;
    g.shelf.mode = SHELF_ERASE;
    assert(highlightedDistrict(&g) == -1);
    g.shelf.mode = SHELF_SLOTS;
    assert(initialPaint(&g, 0) == INDEX_FIELD && initialPaint(&g, 1) == INDEX_WINDMERE);
    assert(initialPaint(&g, 2) == INDEX_BELLBOUGH);
    textureKey[2] = mapsInUse[2].painted = initialPaint(&g, 2);
    for (int f = 0; f < 60; ++f) {
        g.row = f % SHELF_ROWS;
        assert(warmDestination(&g) && !stats.uploadBytes && !progress.slot);
    }
    g.row = 0;
    copy = g;
    for (int f = 0; f < 60; ++f) {
        int bytes = stats.uploadBytes, parts = stats.gateCells;
        assert(warmDestination(&g));
        assert(stats.uploadBytes - bytes <= BURST * (int)sizeof(Vertex));
        assert(stats.gateCells - parts <= PIECES && active == mapsInUse);
    }
    assert(shelf.ready && stats.prepared == 1 && pixelBytes == 0 && !memcmp(&copy, &g, sizeof g));
    g.row = 1;
    for (int i = 0; i < 60; ++i)
        assert(warmDestination(&g) && stats.prepared == 1);
    g.page = PLAY;
    assert(warmDestination(&g) && !shelf.ready);
    arrive(BELLBOUGH, expected);
    arrive(FIELD, expected);
    // Look at another traveler, then select the third mid-upload.
    g.page = TITLE;
    for (int i = 0; i < 9; ++i)
        assert(warmDestination(&g));
    assert(progress.slot && progress.area == BLACKROOT);
    int sent = stats.uploadBytes;
    g.row = 2;
    for (int i = 0; i < 15; ++i)
        assert(warmDestination(&g) && stats.uploadBytes == sent);
    arrive(MARCH, expected);
    assert(stats.gateCancelled == 1 && !resident(BLACKROOT));
    arrive(FIELD, expected);
    g.row = 1;
    sent = stats.uploadBytes;
    for (int i = 0; i < 60; ++i)
        assert(warmDestination(&g) && stats.uploadBytes == sent);
    assert(!stats.evicted && resident(MARCH) && resident(BELLBOUGH));
    puts("PASS highlighted traveler, interrupted load, different choice and no eviction on cover");
}
