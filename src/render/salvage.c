#include "dungeon.h"

// Small pieces fitted to existing surfaces. Only the moving parts and
// contents depend on the traveler. The three-point stamp means "take".
static void stamp(V p) {
    for (int i = -1; i <= 1; i++) {
        float x = p.x + i * .091f;
        tri((V){x - .063f, p.y, p.z}, (V){x + .063f, p.y, p.z},
            (V){x, p.y + (i ? .093f : .19f), p.z}, SUNLIT);
    }
}
void showFind(const Game *g, int site, V p) {
    bool inspecting = g->page == TALK && g->dialog == site;
    bool ready = findReady(&g->p, site), empty = !inspecting && findEmpty(&g->p, site);
    float x = p.x, y = p.y, z = p.z;
    Color dye = sites[site].color;
    if (site == FORGE_STRAP) {
        if (!ready || empty)
            return;
        // An oval loop with a hinged brass spring. One end falls loose
        // from the shield as soon as the hammer releases the mould.
        for (int i = 0; i < 16; i++) {
            float a = 2 * PI * i / 16, b = 2 * PI * (i + 1) / 16;
            float t = .452f * sinf(a), u = .452f * sinf(b);
            quad((V){x, 1.6f + .622f * cosf(a), z + t}, (V){x, 1.6f + .622f * cosf(b), z + u},
                 (V){x, 1.6f + .461f * cosf(b), z + u * .726f},
                 (V){x, 1.6f + .461f * cosf(a), z + t * .726f}, i % 4 ? 0x9a3327 : SUNLIT);
        }
        box3(x, 1.998f, z, .06f, .25f, .236f, SUNLIT);
        box3(x + .081f, 2.034f, z, .04f, .172f, .138f, 0x6c312d);
        limb((V){x, 1.04f, z}, (V){x + .151f, .73f, z + .14f}, .11f, .085f, 5, SUNLIT);
        y = 2.246f;
    } else if (site == SIEVE) {
        if (!ready || empty)
            return;
        dais(x, .097f, z, .681f, .095f, 18, BRONZE);
        for (int k = -2; k <= 2; k++)
            box3(x, .073f, z + .221f * k, .601f - .042f * k * k, .028f, .021f, COPPER);
        for (int i = inspecting ? 0 : g->p.recovered[FIND_FILTER]; i < 2; i++) {
            float u = x - .246f + .442f * i;
            taper(u, .117f, z, .101f, .184f, .206f, 5, 0x369aca);
            taper(u, .321f, z, .186f, .016f, .17f + .182f * i, 5, MOONLIT);
        }
        y = .679f;
    } else if (site == CHIMNEY_SHELF) {
        box3(x, .29f, -16.235f, .64f, .58f, .219f, 0x231b31);
        float front = empty ? -15.67f : -15.966f;
        box3(x, .321f, front, .573f, .482f, .091f, 0x8d4838);
        box3(x, .372f, front + .101f, .51f, .368f, .012f, 0x743344);
        box3(x, .392f, front + .153f, .138f, .055f, .065f, COPPER);
        for (int i = -1; i <= 1; i += 2)
            box3(x + .521f * i, .32f, -15.891f, .051f, .475f, .257f, BRONZE);
        if (!ready || empty)
            return;
        stamp((V){x, .499f, front + .122f});
        y = .836f;
    } else if (site == LOCK_BOX) {
        if (!ready || empty)
            return;
        taper(x, .022f, z, .237f, .303f, .233f, 8, 0xd24b29);
        taper(x, .244f, z, .302f, .266f, .155f, 8, PEARL);
        taper(x, .399f, z, .254f, .11f, .146f, 8, 0xdf6a3e);
        wheel((V){x, .626f, z}, .122f, .056f, 12, SUNLIT);
        limb((V){x, .07f, z}, (V){x, .07f, z - .712f}, .03f, .04f, 4, SUNLIT);
        y = .786f;
    } else {
        if (site == HALL_LINING) {
            // A fallen corner of the standard drapes over the skirting stone.
            for (int i = -3; i <= 3; i++) {
                float u = z + i * .146f;
                box3(-8.353f, .081f, u, .145f, 1.33f + .4f * cosf(i * 1.82f), .08f,
                     i % 2 ? 0x9e364b : 0x712443);
                box3(-7.996f, .018f, u, .349f, .063f, .08f, 0xa93c4e);
                box3(-8.197f, .71f, u, .021f, .09f, .076f, SUNLIT);
            }
            x = -7.884f;
        } else {
            // The cord winds up through the roof when either signal is sent.
            x = 12.08f;
            box3(x + .25f, 0, z, .17f, 3.71f, .471f, BRONZE);
            box3(x + .061f, .21f, z, .064f, 2.41f, .357f, BASALT);
            limb((V){x, ready ? 1.41f : .212f, z}, (V){x, 13.71f, z}, .033f, .033f, 4, SUNLIT);
            y = 1.38f;
        }
        if (!ready || empty)
            return;
        taper(x, y + .064f, z, .19f, .29f, .211f, 7, 0xa7543d);
        taper(x, y + .273f, z, .286f, .123f, .222f, 7, 0xc8784a);
        taper(x, y + .486f, z, .182f, .122f, .107f, 7, SUNLIT);
        taper(x, y + .58f, z, .116f, .195f, .106f, 7, BRONZE);
        y += .693f;
    }
    if (inspecting)
        return;
    float t = g->poseTime * DT;
    V glint = {x + .18f * sinf(t * 2), y + .193f + .13f * sinf(t * 3), z + .182f * cosf(t * 2)};
    taper(glint.x, glint.y - .17f, glint.z, 0, .101f, .17f, 4, dye);
    taper(glint.x, glint.y, glint.z, .102f, 0, .174f, 4, PEARL);
}
