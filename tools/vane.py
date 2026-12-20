"""Fen's road vanes. +Z faces the archer. The two wings fold at the shoulders."""
from math import sin, cos, tau
from sculpt import Mesh, barrel, export


def feather(m,joint,side,base,tip,width,paint):
    # Fold a kite of enamel across a raised gilt spine.
    x,y,z=base
    u,v,w=tip
    dx,dy=u-x,v-y
    length=(dx*dx+dy*dy)**.5
    a=(.53*dx+x,.53*dy+y,z+.05)
    offset=width/length
    upper=(a[0]-offset*dy,a[1]+offset*dx,a[2])
    lower=(a[0]+offset*dy,a[1]-offset*dx,a[2])
    cap=(a[0],a[1],a[2]+.099)
    def point(p):
        return (side*p[0],p[1],p[2])
    for i,wing in enumerate((upper,lower)):
        m.poly(joint,paint,point(base),point(wing),point(cap),light=7-i*2)
        m.poly(joint,paint,point(wing),point(tip),point(cap),light=15-i*4)
        m.poly(joint,"BRASS",point(base),point(wing),point(tip),light=8)
    m.stem(joint,"SILK",point(cap),point(tip),.024,.004,3)


def model():
    m=Mesh("fisher")
    barrel(m,"VANE_BODY",["WALNUT","BRASS","NAVY","SILK","PULSE","GOLD"],12,
           (-.312,.194,.211,0),(-.202,.488,.484,0),(-.05,.567,.567,0),
           (.149,.565,.565,0),(.21,.492,.492,0),(.256,.35,.35,0),
           (.298,.268,.268,0),caps="b")
    # The round strike plate sits in the breast. A gold pupil
    # drops into the plate soon after the bird starts calling.
    barrel(m,"VANE_PLATE",["DARK","GOLD","PULSE","IVORY"],10,
           (.219,.299,.299,0),(.337,.303,.303,0),(.363,.248,.248,0),
           (.385,.139,.139,0),(.415,0,0,0),caps="")
    m.profile("VANE_BODY",["DARK","IVORY","NAVY","OCEAN","SILK"],8,
              (.349,.176,.122),(.523,.284,.209),(.608,.363,.256),
              (.788,.344,.264),(.914,.233,.154),(.968,.083,.074),caps="t")
    barrel(m,"VANE_BODY","BRASS",4,(.162,.197,.094,.616),(.331,.13,.073,.614),
           (.582,0,0,.56),caps="")
    for side,joint in ((-1,"PORT"),(1,"STARBOARD")):
        # Gold eyelids and the tuft behind the ear.
        x=.168*side
        barrel(m,"VANE_BODY",["SILK","DARK","IVORY"],6,
               (.172,.115,.118,.724,x),(.258,.087,.095,.713,x),
               (.283,.046,.044,.722,x),(.289,.024,.023,.741,x-.01*side))
        feather(m,"VANE_BODY",side,(.08,.796,-.08),(.514,1.136,-.143),.095,"OCEAN")
        feather(m,"VANE_BODY",side,(.057,.716,-.143),(.546,.839,-.242),.09,"NAVY")
        # Tail and outer wing, rising in steps from the shield.
        feather(m,"VANE_BODY",side,(.199,-.394,-.067),(.443,-.826,-.132),.123,"SILK")
        feather(m,"VANE_BODY",side,(.063,-.398,-.131),(.141,-1.094,-.304),.126,"OCEAN")
        for i in range(5):
            feather(m,joint,side,(.438,.233-.084*i,-.081-i*.023),
                    (1.78-.218*i,.879-.365*i,-.18+.032*i),.183-.012*i,
                    ("BRASS","OCEAN","NAVY","OCEAN","BRASS")[i])
        feather(m,joint,side,(.378,.163,.012),(1.214,.567,.058),.186,"IVORY")
        feather(m,joint,side,(.438,.19,.063),(.814,.319,.137),.117,"PULSE")
        barrel(m,joint,["BRASS","IVORY"],6,
               (-.143,.152,.151,.16,.507*side),(.19,.143,.143,.16,.507*side),
               (.21,.075,.075,.16,.507*side))
    return m


if __name__=="__main__":
    export("vane.h",[model()])
