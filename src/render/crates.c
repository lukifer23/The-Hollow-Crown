#include "dungeon.h"

enum { OAK = 0x925335, BAND = 0x473344, OIL = 0xe29948, WICKER = 0xffce64,
       PAPER_SLIP = 0xffefd0, LAKE = 0x348bab, HINGE = 0x474964, WAX_STAMP = 0xcb4028 };

static void supperBell(float x, float y, float z) {
    taper(x, y, z, .145f, .129f, .035f, 8, OIL);
    taper(x, y + .035f, z, .117f, .071f, .148f, 8, WICKER);
    taper(x, y + .183f, z, .07f, .024f, .043f, 8, OIL);
    taper(x, y - .042f, z, .023f, .034f, .046f, 6, BAND);
}

// A hinged door and a pair of bells switch ends. Each crew keeps the
// painted bottom half of the old box for return loads.
static void crate(const Game *g, bool inn, float x, float y, float z, bool close) {
    unsigned k = g->p.parcels;
    bool fitted = k & (inn ? GUEST_BELL : BEE_SHUTTER);
    int front = inn ? 1 : -1;
    Color paint = inn ? LAKE : WICKER;
    box3(x, y, z, .574f, .55f, .368f, OAK);
    box3(x, y + .07f, z, .592f, .136f, .391f, paint);
    box3(x, y + .55f, z, .63f, .087f, .415f, OIL);
    if (close) {
        for (int d = -1; d <= 1; d += 2)
            box3(x + .504f * d, y + .014f, z, .041f, .522f, .407f, BAND);
        box3(x, y + .207f, z + front * .394f, .231f, .267f, .018f, PAPER_SLIP);
        box3(x + .094f, y + .265f, z + front * .426f, .055f, .102f, .019f, WAX_STAMP);
    }
    if (fitted && !inn) {
        box3(x, y + .637f, z, .412f, .398f, .311f, WICKER);
        box3(x, y + 1.035f, z, .48f, .069f, .352f, OAK);
        box3(x, y + .669f, z - .322f, .127f, .077f, .02f, BAND);
        for (int d = -1; d <= 1; d += 2) {
            box3(x + .325f * d, y + .677f, z - .345f, .118f, .282f, .028f, OIL);
            box3(x + .227f * d, y + .689f, z - .39f, .021f, .262f, .021f, HINGE);
        }
    } else if (fitted) {
        for (int d = -1; d <= 1; d += 2) {
            box3(x + .456f * d, y + .637f, z, .037f, .476f, .046f, OAK);
            supperBell(x + .202f * d, y + .852f, z);
        }
        box3(x, y + 1.071f, z, .536f, .092f, .1f, g->p.inn & OWN_INN ? WICKER : LAKE);
        if ((k & (TRADE_SENT << INN_TRADE)) && !(k & (RETURN_BOUGHT << INN_TRADE)))
            taper(x, y + .637f, z + .14f, .15f, .233f, .096f, 8, PAPER_SLIP);
    } else if (inn == !!(k & NEW_PLATE)) {
        for (int d = -1; d <= 1; d += 2)
            supperBell(x + .213f * d, y + .666f, z);
    } else {
        for (int d = -1; d <= 1; d += 2) {
            box3(x + .198f * d, y + .637f, z, .131f, .067f, .211f, HINGE);
            box3(x + .212f * d, y + .685f, z, .025f, .091f, .229f, WICKER);
        }
    }
}

static void pressBench(const Game *g, float x, float y, float z, bool close) {
    const Save *p = &g->p;
    unsigned k = p->parcels;
    bool sight = k & TRADE_SENT;
    box3(x, y, z, .534f, .595f, .33f, BAND);
    box3(x, y + .595f, z, .638f, .105f, .42f, OIL);
    for (int d = -1; d <= 1; d += 2)
        box3(x + .474f * d, y + .7f, z, .065f, .65f, .059f, OAK);
    box3(x, y + 1.325f, z, .614f, .104f, .127f, p->partnership ? WICKER : OAK);
    float raise = (k & NEW_PLATE) ? .079f * (1 + sinf(g->poseTime * DT * 2.82f)) : .125f;
    box3(x, y + .7f, z, .334f, .045f, .266f, PAPER_SLIP);
    box3(x, y + .75f + raise, z, .309f, .124f, .203f, k & NEW_PLATE ? WAX_STAMP : HINGE);
    box3(x, y + .873f + raise, z, .074f, .456f - raise, .071f, OIL);
    if (sight) {
        box3(x, y + 1.086f, z - .147f, .199f, .274f, .034f, WICKER);
        box3(x, y + 1.125f, z - .194f, .161f, .191f, .024f, 0x6cfff3);
    }
    if (close) {
        // A brass clip is a partner's. The ticket hangs until collection.
        for (int n = 0; n < BUSINESSES; n++) {
            float at = x + (n - 3.5f) * .128f;
            bool partner = n == WAGON_TRADE ? p->partnership > 0 :
                           n == INN_TRADE ? (p->inn & OWN_INN) != 0 : tradeShare(p, n - FIRST_SHOP) > 0;
            box3(at, y + .42f, z - .349f, .045f, partner ? .121f : .048f, .024f, partner ? WICKER : OAK);
            if (k & (TRADE_SENT << n))
                box3(at, y + .177f, z - .354f, .053f, .22f, .02f,
                     k & (RETURN_BOUGHT << n) ? LAKE : PAPER_SLIP);
        }
    }
}

void parcelScene(const Game *g) {
    int area = g->p.area;
    int id = area == FIELD ? PRESS_CASE : area == BELLWATER ? INN_CASE : ORCHARD_CASE;
    float x = sites[id].x, z = sites[id].z + (id == INN_CASE ? -.79f : .79f);
    if (!inView(x, z, 1.8f))
        return;
    float y = surface(area, x, z);
    if (blocksView(g, (V){x, y + .8f, z}, .88f))
        return;
    bool close = dist(x - eye.x, z - eye.z) < 13;
    contact(area, x, z, .62f, .398f, 147);
    if (id == PRESS_CASE)
        pressBench(g, x, y, z, close);
    else
        crate(g, id == INN_CASE, x, y, z, close);
}
