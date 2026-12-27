"""Build the original mono instrument and effects bank. Only PCM reaches the console."""
from array import array
from math import pi, sin, exp, cos, sqrt
from pathlib import Path
from random import Random
import sys

HZ = 16000
rng = Random(0xDAA7)
samples = array("h")
clips = []
tau = 2 * pi


def hz(midi):
    return 440 * 2 ** ((midi - 69) / 12)


def noise():
    return rng.uniform(-1, 1)


def shape(t, attack, damping, release):
    return min(1, max(0, t / attack)) * exp(-t * damping) * min(1, max(0, release))


def bake(name, length, sample, root=60, attack=.003, tail=.084):
    n = int(HZ * length)
    low, dry = 0., []
    for i in range(n):
        t = i / HZ
        s = sample(t)
        # Remove DC before applying the final fades.
        low += .008 * (s - low)
        ramp = shape(t, attack, 0, (length - t) / tail)
        dry.append((s - low) * ramp)
    peak = max(map(abs, dry))
    assert peak > .001 and n < 65524 and name not in [c[0] for c in clips]
    clips.append((name, len(samples), n, root))
    samples.extend(round(30200 * s / peak) for s in dry)
    samples.append(0)  # Interpolation guard at the end of each recording.


def modes(name, note, length, rate, partials, buzz=0, attack=.002):
    # Sum the decaying resonant modes of a struck plate or plucked string.
    terms = [(tau * hz(note) * mul, amp, rate * decay, rng.uniform(0, .24))
             for mul, amp, decay in partials]
    assert max(term[0] for term in terms) < tau * HZ / 2
    def tone(t):
        pick = .17 * buzz * noise() * exp(-t * 46)
        return pick + sum(sin(f*t + phase) * exp(-d*t) * w for f, w, d, phase in terms)
    bake(name, length, tone, note, attack)


def strings():
    # Slightly stretched partials and a second, slightly sharp course.
    modes("harp", 60, 2.79, 1.56, [
        (1,1,1),(2.001,.44,1.25),(3.004,.19,2),(4.01,.15,2.8),
        (5.02,.13,3.7),(6.04,.048,5),(9.03,.052,8),(1.004,.3,1.26)], .25)
    modes("lute", 55, 2.09, 2.42, [
        (1,1,1),(2.003,.5,1.07),(3.006,.38,1.7),(4.013,.19,2),
        (6.023,.16,4.8),(1.005,.65,1.3),(2.012,.22,1.7),(7.03,.07,3.3),
        (8.04,.028,4.3),(11.07,.09,6),(13.1,.027,8)], .95)
    modes("dulcimer", 69, 2.91, 1.3, [
        (1,.77,1),(.996,.44,1),(1.006,.52,1.1),(2.003,.29,.95),
        (2.012,.11,1.7),(3.014,.19,1.24),(4.022,.155,2.41),
        (5.033,.11,2.8),(6.079,.076,4.5),(8.126,.11,4.2)], .54)
    modes("bass", 43, 2.58, 2.08, [(1,.83,1),(2,.69,1.21),
                                     (3,.21,1.36),(4,.22,2),(7,.14,3.1)], .4, .009)

    def bow(t):
        # Two bow strokes with independent intonation and slight rosin noise.
        u = tau*hz(45)*t
        a = u + .105*sin(tau*4.8*t) - .25*exp(-15*t)
        b = u*.9958 + .162*sin(tau*4.3*t + .72)
        curve = (.76+.21*sin(t*3.08-.32)+.068*sin(t*8)) * exp(-.132*t)
        return curve * (noise()*.037 + sum(amp*(sin(a*i)+.55*sin(b*i+.05*i))
                           for i,amp in enumerate([1,.7,.41,.27,.158,.21,.094,.047,.052,.022],1)))
    bake("viol", 3.84, bow, 45, .169, .43)

    def flute(t):
        wind = (.5+.5*min(1,t*17)) * exp(-.17*t)
        a = tau*hz(69)*t + .236*min(1,t*1.9)*sin(31*t) + .41*exp(-34*t)
        air = (.019+.053*exp(-16*t))*noise()
        return wind * (sin(a)+.176*sin(2*a+.08)+.105*sin(3*a)+.03*sin(5*a)+air)
    bake("reed", 2.34, flute, 69, .061, .21)


def metal():
    # The town bell carries a low hum an octave below the strike.
    modes("bell", 62, 4.04, .936, [
        (.497,.79,1),(1,1,.86),(1.195,.26,1.32),(1.495,.19,1.56),
        (2.005,.43,1.31),(2.619,.105,2.5),(3.033,.16,2.64),
        (4.094,.077,3.22),(5.47,.085,4.04),(7.056,.08,4.9)], .36, .007)
    modes("mallet", 69, 1.767, 2.36, [(1,1,1),(2.76,.28,1.7),
                                       (5.41,.11,2.86),(8.93,.056,4)], .28)
    modes("steel", 76, .734, 6.95, [(1,.61,1.21),(1.68,.61,1),
                                      (2.427,.26,1.57),(3.31,.207,2.41),
                                      (4.31,.13,2.778),(5.02,.12,3.44)], 2.28, .001)
    modes("string", 53, .435, 11.52, [(1,.84,1),(2.08,.51,1.033),(3.075,.34,1),
                                        (6.06,.24,1),(10.08,.19,2.2)], 2.7, .001)
    modes("wood", 59, .233, 23.5, [(1,.93,1),(2.46,.42,1),(4.04,.22,1.38)], 1.1)

def percussion():
    def skin(t):
        a = tau*(93*t - .882*exp(-t*59))
        return (.91*sin(a)+.51*sin(a*1.588)+.26*sin(a*2.14)+.141*sin(2.72*a))*exp(-t*7.1) + .33*noise()*exp(-65*t)
    bake("drum", .75, skin, attack=.001)

    def stone(t):
        u = tau*132*t - 1.4*exp(-t*89)
        return (sin(u)+.68*sin(2.13*u)) * exp(-t*23) + .7*noise()*exp(-40*t)
    bake("step", .253, stone, attack=.001)
    def hoof(t):
        return sum((sin(tau*213*u)+.75*sin(tau*471*u)+.33*noise()) *
                   shape(u,.002,49,1) for u in (t,t-.033))
    bake("hoof", .174, hoof)

    def soft(t):
        return noise()*sum(amp*shape(t-off,.014,27,1) for amp,off in ((.44,0),(.19,.058),(.11,.138)))
    bake("turf", .316, soft, tail=.04)
    bake("swing", .311, lambda t: noise()*exp(-230*(t-.121)**2))
    bake("shaker", .158, lambda t: noise()*exp(-36*t))
    bake("twig", .087, lambda t: (sin(t*5945)+noise())*exp(-109*t), attack=.0008,tail=.012)

    def rasp(t):
        a = tau*(94*t + 2.1*sin(5.34*t-.54)) + .146*sin(164*t)
        return (sin(a) + .82*sin(2*a) + .37*sin(3*a) + .42*sin(4*a+.5)
                + .35*sin(5*a)+.22*noise()) * exp(-3*t) * (1+.511*sin(97*t))
    bake("chuff", .74, rasp, attack=.078, tail=.19)


def creatures():
    def whistle(t):
        def note(u, f, d, contour):
            if u < 0 or u >= d:
                return 0
            a = tau*(u*f+contour*u*u)+.67*sin(tau*19*u)
            return (sin(a)+.21*sin(2*a)+.026*noise())*sin(pi*u/d)**1.4
        return note(t,1400,.145,2630)+note(t-.185,1900,.235,-1610)+note(t-.316,1570,.115,1360)
    bake("bird", .455, whistle)
    def owl(t):
        a=tau*(484*t + 1.81*sin(5*t))
        return (sin(a)+.123*sin(2*a)+.05*noise()) * (sin(pi*t/.573)**1.29)
    bake("hoot", .573, owl)

    bubbles=[(rng.random()**2*.296,rng.uniform(380,1930),rng.uniform(.11,.55)) for _ in range(31)]
    def splash(t):
        swirl = sum(w*sin(tau*f*(t-v)*(1+2*(t-v)))*exp(-43*(t-v))
                    for v,f,w in bubbles if v<t<v+.139)
        return .77*noise()*exp(-8*t) + swirl
    bake("splash", .568, splash, attack=.016)

    def spark(t):
        u = tau*(228*t + 241*t*t + .102*sin(16*t))
        return (sin(u)+.29*sin(2*u)+.16*sin(3.023*u)+.2*noise())*exp(-3.5*t)
    bake("spirit", 1.174, spark, attack=.075, tail=.421)


def hillside():
    # Two low nasal notes, a lower returning hoot and a wind-whistle
    # with a weak split octave. All modulation is baked here.
    def goose(t):
        u=t if t<.282 else t-.324
        if u<0 or u>.282:
            return 0
        a=tau*((342 if t<.282 else 283)*u-356*u*u+.41*sin(23*u))
        return (sin(a)+.82*sin(2*a)+.48*sin(3*a)+.37*sin(5*a)+.09*noise())*sin(pi*u/.282)**1.7
    bake("goose",.63,goose,attack=.016)
    def locket(t):
        u=t if t<.29 else t-.344
        d=.23 if t<.29 else .528
        if u<0 or u>d:
            return 0
        a=tau*((597 if d<.3 else 414)*u+.74*sin(9*u))
        return (sin(a)+.076*sin(2*a)+.027*noise())*sin(pi*u/d)**1.27
    bake("locket",.879,locket,attack=.038)
    def horn(t):
        a=tau*(863*t+26*t*t+.057*sin(43*t))
        return (.73*sin(a)+.31*sin(a*1.994)+.15*sin(a*2.016)+.111*noise())*sin(pi*t/.694)**2
    bake("ibex",.694,horn,attack=.06)
    # Two off-centre taps on pottery and a hollow note from the chamber.
    def pots(t):
        out=0
        for delay,base,level in ((0,891,.82),(.133,1123,.74),(.303,403,.39)):
            u=t-delay
            if u<=0: continue
            a=tau*base*u
            strike=(sin(a)+.37*sin(1.466*a)+.21*sin(2.17*a))
            out+=level*(.23*noise()*exp(-141*u)
                        +strike*(1-exp(-402*u))*exp(-(18 if delay<.3 else 9)*u))
        return out
    bake("pots",.746,pots,attack=.004)



def roadside():
    # Two dry wing beats on warm glass.
    def moth(t):
        out=0
        for delay,level in ((0,.7),(.071,1),(.139,.52)):
            u=t-delay
            if u>0:
                out+=level*(.55*noise()*exp(-88*u)+sin(tau*1870*u)*exp(-51*u)+.4*sin(tau*3110*u)*exp(-79*u))
        return out
    bake("moth",.27,moth,attack=.002)
    # A small owl that would rather nobody heard it. Low, soft and rolled.
    def whirr(t):
        a=tau*(392*t-58*t*t+.31*sin(21*t))
        roll=.62+.38*sin(tau*17*t)
        return (sin(a)+.17*sin(2*a)+.04*noise())*roll*sin(pi*t/.71)**1.2
    bake("whirr",.71,whirr,attack=.05)
    # Mother asks once and two cubs answer over each other.
    def otters(t):
        def squeak(u,f,d,rise):
            if u<0 or u>=d:
                return 0
            a=tau*(f*u+rise*u*u+.19*sin(58*u))
            return (sin(a)+.34*sin(2*a)+.13*sin(3*a)+.05*noise())*sin(pi*u/d)**1.1
        return .8*squeak(t,770,.16,1240)+squeak(t-.21,1310,.1,1830)+.85*squeak(t-.27,1490,.12,1520)+.6*squeak(t-.41,1370,.08,2100)
    bake("otters",.52,otters,attack=.006)
    # Two reedy notes, the second one lower, like somebody bowing.
    def pipe(t):
        def note(u,f,d):
            if u<0 or u>=d:
                return 0
            a=tau*(f*u+.23*sin(31*u))
            return (sin(a)+.46*sin(2*a)+.21*sin(3*a)+.06*noise())*sin(pi*u/d)**.9
        return note(t,1174,.17)+.86*note(t-.21,880,.26)
    bake("wader",.5,pipe,attack=.008)
    # A whole school turning at once, one plop after another.
    drops=[(i*.043+rng.uniform(0,.02),rng.uniform(430,890),rng.uniform(.3,.8)) for i in range(7)]
    def plop(t):
        return sum(w*sin(tau*(f*(t-v)+1700*(t-v)**2))*exp(-31*(t-v))
                   for v,f,w in drops if v<t<v+.17)+.05*noise()*exp(-7*t)
    bake("plop",.49,plop,attack=.004)


def boatswain():
    # Same first breath. A second one after a distinct gap means right.
    def pip(t):
        if t < 0 or t >= .126:
            return 0
        a = tau * (1090*t + 127*t*t - .88*sin(31*t))
        return (sin(a) + .117*sin(2*a) + .037*sin(3*a))*sin(pi*t/.126)**.63
    bake("port", .15, pip, attack=.005, tail=.024)
    bake("starboard", .343, lambda t: pip(t) + .95*pip(t-.193), attack=.005, tail=.024)


def emit():
    assert len(samples)*2 < 1280*1024
    folder = Path("build")
    with (folder/"bank.h").open("w") as f:
        print("// Generated from tools/instruments.py",file=f)
        print("enum {", *["S_"+c[0].upper()+"," for c in clips], "CLIPS };",file=f)
        print("static const Clip clips[CLIPS] = {",file=f)
        for _,offset,frames,root in clips:
            print("    {%d, %d, %d}," % (offset,frames,root),file=f)
        print("};",file=f)
        print("static const unsigned pitchStep[73]={",file=f)
        print(", ".join(str(round((1<<16)*HZ/22050*2**(key/12))) for key in range(-36,37)),file=f)
        print("};",file=f)
    if sys.byteorder == "big":
        samples.byteswap()
    (folder/"bank.bin").write_bytes(samples.tobytes())
    print(f"{len(clips)} original instruments and effects, {len(samples)*2} bytes")


if __name__ == "__main__":
    strings()
    metal()
    percussion()
    creatures()
    hillside()
    roadside()
    boatswain()
    emit()
