"""The ash pack, Dumpling, and the four little potatoes. Front is +Z."""
from math import cos, sin, tau
from organic import Mesh, bright_eye, curve, export, oval, plume


def part(name, close):
    return Mesh("dfWolf" + name + ("" if close else "Small"))


def coat(m, rows, n, paint):
    """Cross-sections along the spine with a joint on each ring."""
    rings = [[(w*cos(tau*i/n), y+h*sin(tau*i/n), z) for i in range(n)]
             for joint,z,y,w,h in rows]
    for k in range(1,len(rows)):
        a, b = rings[k-1:k+1]
        u, v = rows[k-1][0], rows[k][0]
        for i in range(n):
            t = sin(tau*(i-.5)/n)
            m.poly((u,u,v,v),paint(k,t),a[i-1],a[i],b[i],b[i-1])
    m.poly(rows[0][0],paint(0,0),*reversed(rings[0]))
    m.poly(rows[-1][0],paint(len(rows),0),*rings[-1])


def trunk(close):
    m = part("Body",close)
    def shade(k,s):
        if s>.85 and k in (4,7):
            return "WHackle"
        if s>.68 or (s>.35 and k in (3,7)):
            return "WSlate"
        if s<-.62 or (s<-.32 and k>=8):
            return "WBib"
        return "WCoat" if s>.08 else "WFlank"
    coat(m,[("WHip",-.749,.813,.098,.109),("WHip",-.665,.841,.243,.254),
            ("WHip",-.49,.841,.305,.306),("WHip",-.302,.881,.285,.272),
            ("WWaist",-.147,.905,.257,.246),("WWaist",.018,.875,.282,.292),
            ("WChest",.187,.831,.331,.358),("WChest",.373,.855,.363,.391),
            ("WChest",.52,.907,.33,.36),("WChest",.641,.917,.268,.273),
            ("WChest",.719,.95,.128,.141)],14 if close else 8,shade)
    # The mane follows the neck. The bib overlaps the moving shoulder.
    m.profile("WNeck",["WBib","WBib","WFlank","WCoat","WSlate"],14 if close else 8,
              (.649,.204,.202,0,.435),(.764,.327,.298,0,.431),
              (.962,.382,.387,0,.394),(1.152,.35,.336,0,.448),
              (1.341,.293,.253,0,.607),(1.408,.207,.164,0,.684),caps="bt")
    for s in (-1,1):
        for j in range(4 if close else 2):
            z = .57-.12*j
            plume(m,"WNeck","WBib" if j<1 else "WFlank" if j==1 else "WCoat",
                  (s*.234,1.188,z),(s*(.358+.028*sin(j)),1.018+.058*j,z-.042),
                  (s*(.32+.054*j),.773+.114*j,z-.212),.114,.066,(s,.1,0))
        if close:
            for j in range(3):
                z = -.266-.13*j
                plume(m,"WHip","WCoat" if j!=1 else "WSlate",
                      (s*.16,1.079,z),(s*.273,.947,z-.09),
                      (s*.316,.831-j*.056,z-.239),.07,.031,(s,0,0))
    for j in range(-2,3) if close else (-1,0,1):
        x = j*.109
        plume(m,"WNeck","WIvory" if j%2 else "WBib",(x,1.074,.637-abs(x)*.181),
              (1.14*x,.899,.764-abs(x)*.402),(1.3*x,.554+abs(x)*.93,.665-abs(x)*.44),
              .099,.072)
    if close:
        for j in range(5):
            x = (j-2)*.076
            plume(m,"WNeck","WHackle" if j%2 else "WCoat",(x,1.24,.445),
                  (x,1.31-abs(x)*.53,.242),(x*1.42,1.354-abs(x)*.546,.032+.19*abs(x)),
                  .064,.052,(0,1,0))
    return m


def face(close):
    m = part("Head",close)
    n = 16 if close else 10
    b = "WSkull"
    m.profile(b,["WBib","WFlank","WCoat","WCoat","WSlate","WSlate","WSlate"],n,
              (-.226,.131,.136,0,.017),(-.144,.274,.235,0,.027),
              (-.054,.359,.309,0,.017),(.049,.346,.312,0,.009),
              (.141,.314,.277,0,-.032),(.222,.242,.212,0,-.06),
              (.275,.132,.148,0,-.089),(.29,.052,.084,0,-.094),phase=0,caps="bt")
    # Dark cap tapers down the bridge of the muzzle. Leave pale cheek
    # curls and a bright stripe below each eye visible even at a distance.
    for s in (-1,1):
        oval(m,b,"WBib",(s*.21,-.064,.161),(.146,.116,.133),10 if close else 7,5 if close else 3)
        for j in range(4 if close else 2):
            y=.042-.053*j if close else .042-.127*j
            plume(m,b,("WCoat","WFlank","WBib","WBib")[j if close else j*2],
                  (s*.184,y+.06,.133),(s*.306,y,.135),
                  (s*(.47-.026*j),y-.08-.03*j,-.083-.014*j),.088,.064)
        if close:
            plume(m,b,"WFlank",(s*.145,.11,.118),(s*.332,.095,.071),
                  (s*.415,.073,-.157),.038,.044)
    def blaze(k,s):
        if s<.03:
            return "WIvory"
        if s>.68 and k<3:
            return "WCoat"
        return "WBib"
    coat(m,[(b,.127,-.013,.179,.13),(b,.234,-.022,.199,.131),
            (b,.356,-.057,.174,.096),(b,.471,-.052,.146,.076),
            (b,.543,-.042,.094,.056)],12 if close else 7,blaze)
    # A rounded triangular nose with a little reflected light at its crown.
    m.profile(b,"WInk",10 if close else 6,(-.087,.026,.022,0,.529),
              (-.05,.104,.05,0,.54),(.008,.118,.067,0,.532),
              (.032,.063,.049,0,.522),caps="bt",phase=0)
    if close:
        oval(m,b,"WNose",(0,.021,.565),(.059,.009,.023),7,3)
        for s in (-1,1):
            oval(m,b,"WBlack",(s*.058,-.016,.58),(.025,.012,.011),6,3)
            for j in range(3):
                x = .157-.011*j
                oval(m,b,"WWhisker",(x*s,-.058-.023*(j%2),.395+.029*j),(.009,.009,.009),5,3)
    return m


def expression(close):
    m = part("Eyes",close)
    for i,s in enumerate((-1,1)):
        eye = f"WEye{i}"
        # Eye rims are separate from the brow. Only a thin dark seam
        # remains visible while a sleeping pup closes both lids.
        bright_eye(m,eye,s,(.174,.048,.288),(.083,.094),.524,
                   "WAmber","WHoney",14 if close else 8,"WInk","WSpark")
        curve(m,"WSkull","WFlank",[(s*.092,.036,.301),(s*.119,-.015,.32),
              (s*.194,-.039,.288),(s*.255,.002,.236),(s*.29,.048,.164)],
              [.017,.022,.023,.023,.013],5 if close else 3)
        brow=f"WBrow{i}"
        curve(m,brow,"WSlate",[(s*.061,.116,.291),(s*.124,.157,.29),
              (s*.209,.16,.25),(s*.298,.119,.161)], [.016,.037,.044,.013],6 if close else 4)
        plume(m,brow,"WBib",(s*.111,.137,.323),(s*.165,.163,.316),(s*.242,.152,.265),.022,.021)
        if close:
            plume(m,"WSkull","WCoat",(s*.01,.077,.272),(s*.07,.177,.223),
                  (s*.19,.271,.019),.074,.033)
    return m


def mouth(close):
    m = part("Jaw",close)
    b = "WJaw"
    n = 10 if close else 6
    coat(m,[(b,.082,-.164,.115,.073),(b,.183,-.18,.161,.086),
            (b,.336,-.177,.131,.066),(b,.465,-.177,.107,.046),
            (b,.52,-.153,.061,.027)], n, lambda k,s:"WInk" if s>.46 else "WIvory")
    oval(m,"WSkull","WInk",(0,-.133,.348),(.139,.032,.157),n,4)
    oval(m,b,"WRose",(0,-.145,.391),(.085,.029,.102),n,4)
    for s in (-1,1):
        curve(m,"WSkull","WInk",[(s*.053,-.131,.51),(s*.111,-.138,.453),
              (s*.142,-.142,.338),(s*.149,-.119,.269),(s*.179,-.103,.23)],
              [.011,.012,.014,.011,.004],5 if close else 3)
        if close:
            m.stem("WSkull","WFang",(s*.117,-.124,.42),(s*.124,-.19,.398),.026,.004,6)
            m.stem(b,"WFang",(s*.117,-.165,.356),(s*.117,-.104,.364),.018,.003,5)
    return m


def ears(close):
    m = part("Ears",close)
    for i,s in enumerate((-1,1)):
        b=f"WEar{i}"
        # Local origins are set into the crown. The inside is a folded
        # bowl with a dark rim and a cream tuft at the root.
        m.profile(b,["WCoat","WCoat","WSlate","WSlate","WInk"],10 if close else 6,
                  (-.089,.117,.059),(.031,.154,.107),
                  (.157,.117,.087,.025*s,-.022),(.276,.079,.055,.062*s,-.049),
                  (.362,.033,.028,.079*s,-.061),(.394,.009,.013,.085*s,-.061),
                  phase=0,caps="bt")
        m.profile(b,["WWhisker","WEar","WEar"],7 if close else 4,
                  (.008,.081,.03,0,.084),(.081,.097,.046,0,.071),
                  (.196,.061,.031,.04*s,.042),(.327,.009,.014,.073*s,-.011),
                  phase=0,caps="bt")
        if close:
            for j in range(3):
                x = (j-1)*.056
                plume(m,b,"WBib" if j==1 else "WFlank",(x,-.027,.062),(x,.043,.104),
                      (x+.023*s,.102+.032*(j%2),.152),.035,.024)
    return m


def brush(close):
    m = part("Brush",close)
    def shade(k,s):
        return ("WSlate" if s>.23 else "WCoat" if s>-.28 else "WFlank") if k>2 else "WIvory"
    coat(m,[("WTail3",-1.617,.688,.018,.017),("WTail3",-1.513,.714,.077,.098),
            ("WTail3",-1.394,.731,.131,.148),("WTail2",-1.246,.738,.162,.186),
            ("WTail2",-1.127,.773,.176,.204),("WTail1",-.984,.812,.154,.172),
            ("WTail1",-.866,.841,.136,.126),("WTail0",-.746,.862,.099,.104),
            ("WTail0",-.514,.87,.091,.078)],10 if close else 6,shade)
    if close:
        for i in range(3):
            bone="WTail"+str(i+1)
            z=-.91-.188*i
            for s in (-1,1):
                plume(m,bone,"WFlank" if i==1 else "WCoat",(s*.067,.803,z+.071),
                      (s*(.134+.023*sin(i)),.76,z),(s*.134,.712-.041*i,z-.216),
                      .067,.042,(s,0,0))
                plume(m,bone,"WIvory" if i==2 else "WFlank",(s*.043,.808,z),
                      (s*.078,.675,z-.056),(s*.064,.579-.022*i,z-.21),
                      .081,.079,(0,1,0))
    return m


def legs(close,front):
    m=part("Fore" if front else "Rear",close)
    n=9 if close else 5
    for i in range(2) if front else range(2,4):
        s=1 if i%2 else -1
        top=f"WUpper{i}"
        mid=f"WLower{i}"
        hock=f"WCuff{i}"
        if front:
            m.profile(top,["WFlank","WFlank","WCoat","WCoat","WCoat"],n,
                      (-.19,.052,.061),(.03,.101,.099),(.49,.145,.144,.014*s,.017),
                      (.903,.178,.197,.002*s,.01),(1.226,.139,.174,-.01*s,.013),
                      (1.43,.064,.077),caps="bt")
            m.profile(mid,["WBib","WBrindle","WFlank","WFlank"],n,
                      (-.148,.039,.041),(.052,.071,.069),(.473,.074,.081,0,-.012),
                      (.95,.097,.114),(1.19,.057,.061),caps="bt")
        else:
            m.profile(top,["WFlank","WFlank","WCoat","WCoat","WCoat"],n,
                      (-.235,.047,.044),(-.013,.118,.111),(.438,.167,.181,.018*s,-.021),
                      (.887,.184,.245,0,-.044),(1.301,.14,.183),(1.478,.061,.064),caps="bt")
            m.profile(mid,["WFlank","WFlank","WFlank","WCoat","WCoat"],n,
                      (-.127,.038,.049),(.024,.071,.079),(.41,.084,.112,0,-.03),
                      (.755,.107,.141),(.96,.121,.126),(1.198,.056,.065),caps="bt")
        m.profile(hock,["WIvory","WBib","WBib","WFlank"],n,
                  (-.23,.064,.066),(.124,.084,.088),(.56,.066,.061),
                  (.957,.076,.077),(1.31,.039,.054),caps="bt")
        if close:
            for j in range(3):
                y=.72+j*.148
                plume(m,top,"WSlate" if j%2 else "WFlank",(s*.12,y+.23,.042),
                      (s*.179,y,-.047),(s*.169,y-.337,-.138),
                      .045,.024,(s,0,0))
            for j in range(2):
                plume(m,mid,"WFlank",(s*.035,.93,-.046),
                      (s*.056,.647-.151*j,-.078),(s*.049,.402-.2*j,-.156+.024*j),
                      .039,.02,(s,0,0))
    return m


def paws(close):
    m=part("Pads",close)
    for i in range(4):
        b=f"WPad{i}"
        m.profile(b,["WInk","WBib","WIvory","WBib"],10 if close else 6,
                  (.004,.091,.11,0,.047),(.029,.109,.152,0,.049),(.089,.106,.139,0,.036),
                  (.144,.073,.085,0,-.01),(.178,.045,.052,0,-.015),caps="bt")
        if close:
            for k in range(-1,2):
                z=.157-.029*abs(k)
                oval(m,b,"WIvory",(k*.064,.058,z),(.046,.05,.074),7,4)
                m.stem(b,"WWhisker",(k*.064,.056,z+.043),(k*.071,.023,z+.09),.019,.003,5)
    return m


if __name__ == "__main__":
    builders=(trunk,face,expression,mouth,ears,brush,lambda c:legs(c,True),lambda c:legs(c,False),paws)
    export("DFWolves.inc",[maker(close) for close in (True,False) for maker in builders])
