"""Original single-channel insignia for the spare section of the type sheet."""
from math import sin, cos, pi
from PIL import Image, ImageDraw

def draw_icons(sheet, scale=1):
    symbols=[]
    def new():
        nonlocal draw
        icons=Image.new('L',(128,128))
        symbols.append(icons)
        draw=ImageDraw.Draw(icons)
    def points(coords):
        return [round(x*4) for x in coords]
    def shape(coords,value=255):
        draw.polygon(points(coords),fill=value)
    def line(coords,w=2,value=255):
        draw.line(points(coords),fill=value,width=round(w*4),joint="curve")
    def disk(x,y,r,value=255):
        draw.ellipse(points([x-r,y-r,x+r,y+r]),fill=value)
    draw=None
    new() # blade
    shape([11,17,22,5,29,3,27,10,15,21])
    line([6,12,20,26],3);line([4,28,13,19],3);disk(5,27,2.5)
    new() # bow
    line([4,4,12,4,20,8,24,12,28,20,28,28],2.5)
    line([4,4,28,28],1.8);line([4,28,26,6],2.5)
    shape([23,3,29,3,29,9])
    new() # magic
    shape([15,2,18,12,28,15,18,18,15,29,12,18,2,15,12,12])
    disk(15,15,2,0);disk(25,5,2);disk(5,25,1.7)
    new() # shield
    shape([3,6,16,2,29,6,26,21,16,30,6,21])
    shape([7,9,16,6,25,9,23,19,16,26,9,19],0)
    shape([16,8,22,10,21,18,16,23])
    new() # compass
    disk(16,16,13);disk(16,16,10,0)
    shape([25,6,20,19,7,26,12,13]);disk(16,16,1.7,0)
    new() # hammer
    line([5,28,19,14],4)
    shape([10,8,16,2,26,11,23,17,20,18])
    shape([21,19,27,13,30,17,25,22])
    new() # health
    disk(10,12,7);disk(22,12,7);shape([4,16,16,28,28,16,16,12])
    line([6,12,7,9,10,8],1.5,0)
    new() # leaf
    shape([3,25,5,14,12,8,29,3,24,19,16,26,7,26])
    line([3,28,21,11],2.5,0);line([3,28,10,21],2)
    new() # coin
    disk(16,16,13);disk(16,16,10,0);disk(16,16,8)
    shape([16,10,20,16,16,22,12,16],0)
    new() # tea
    disk(23,17,6);disk(23,17,3,0)
    shape([3,12,23,12,21,22,17,25,9,25,5,22])
    line([4,28,23,28]);line([10,10,9,6,12,3]);line([16,10,15,6,18,2])
    new() # bloom
    for i in range(5):
        disk(16+8*cos(i*2*pi/5-.3),16+8*sin(i*2*pi/5-.3),5.6)
    disk(16,16,6);disk(16,16,3.4,0)
    new() # fish
    shape([2,16,9,10,16,10,23,14,29,9,29,23,23,18,16,22,9,22])
    shape([9,11,13,6,18,11]);disk(8,15,1.6,0)
    new() # home
    shape([2,15,16,3,30,15,26,15,26,28,19,28,19,19,13,19,13,28,6,28,6,15])
    disk(16,12,2,0)
    new() # location
    disk(16,13,10);shape([7,17,16,30,25,17]);disk(16,13,4,0)
    new() # bell
    disk(16,5,3);disk(16,14,9);shape([7,14,25,14,29,24,3,24]);disk(16,25,3)
    line([8,20,24,20],1.7,0)
    new() # lantern
    disk(16,8,5);disk(16,8,3,0);shape([3,12,16,6,29,12,24,12,22,28,10,28,8,12])
    shape([11,14,21,14,19,24,13,24],0)
    new() # crown
    shape([3,9,10,15,16,4,22,15,29,9,25,23,7,23])
    line([7,27,25,27],2.4);disk(16,17,2,0)
    new() # pack
    disk(16,8,6);disk(16,8,3.7,0)
    shape([4,10,9,7,23,7,28,10,28,27,4,27])
    line([6,14,16,17,26,14],2.2,0);line([16,15,16,21],3)
    new() # journal
    shape([3,5,16,9,29,5,29,24,16,28,3,24])
    line([16,7,16,26],2,0)
    for i in [11,16]:
        line([6,i,12,i+2],1.6,0);line([20,i+2,26,i],1.6,0)
    new() # check
    line([4,16,12,24,28,7],4)
    new() # crescent
    disk(16,16,13);disk(21,11,11,0)
    new() # sun
    disk(16,16,7)
    for i in range(8):
        x,y=cos(pi*i/4),sin(pi*i/4)
        line([16+x*9,16+y*9,16+x*14,16+y*14],2.6)
    new() # pair
    for x,y in [(22,11),(10,12)]:
        disk(x,y,5);shape([x-7,y+15,x-6,y+8,x,y+4,x+6,y+8,x+7,y+15])
    new() # paw
    disk(16,21,7);disk(11,23,4);disk(21,23,4)
    for x,y in [(6,14),(12,8),(20,8),(26,14)]:
        disk(x,y,3.2)
    new() # a short sabre rising through a wake of sparks
    shape([6,23,11,17,22,12,28,4,26,12,18,20,10,24])
    line([4,17,15,28],2.4)
    line([3,29,9,23],3)
    line([4,13,9,11,15,5],2)
    disk(5,6,1.5)
    new() # amber eye
    shape([1,16,9,8,16,6,23,8,31,16,23,24,16,26,9,24])
    shape([5,16,11,11,21,11,27,16,21,21,11,21],0)
    disk(16,16,6.5)
    shape([16,11,19,16,16,21,13,16],0)
    line([16,1,16,5]);line([16,27,16,31])
    new() # hearthfire
    shape([5,14,10,17,11,10,17,1,19,10,24,14,25,9,29,18,26,26,16,30,6,26,3,20])
    disk(12.5,18,3.7,0);disk(19.5,18,3.7,0)
    shape([9,19,16,26,23,19],0)
    new() # ward bell with sound waves
    disk(16,6,3)
    disk(16,13,6)
    shape([10,12,22,12,23,20,26,24,6,24,9,20])
    disk(16,26,2.6)
    for s in (-1,1):
        line([16+s*10,8,16+s*13,12,16+s*14,18],2.1)
    new() # two lifting wings
    for s in (-1,1):
        shape([16,24,16+s*7,13,16+s*15,7,16+s*12,16,16+s*8,17,
               16+s*11,18,16+s*7,22,16+s*5,22,16+s*6,24,16,29])
    shape([16,2,20,9,16,16,12,9])
    new() # stove
    line([4,14,4,11,9,11]);line([28,14,28,11,23,11])
    shape([6,11,26,11,24,18,20,21,12,21,8,18])
    for x in (11,17,23):
        line([x,8,x-2,5,x,2])
    line([5,24,27,29],2.6);line([5,29,27,24],2.6)
    new() # bezel
    shape([16,0,23,8,31,16,23,24,16,31,8,24,0,16,8,8])
    shape([16,2,29,16,16,29,2,16],0)
    for x,y in ((16,3),(3,16),(16,28),(28,16)):
        disk(x,y,1.4)
    new() # small lock
    disk(16,12,9)
    disk(16,12,6,0)
    shape([5,12,27,12,27,28,5,28])
    disk(16,18,2.4,0);line([16,18,16,24],2,0)
    assert len(symbols)<=48
    for i,icon in enumerate(symbols):
        edge = 32 * scale
        sheet.paste(icon.resize((edge, edge), Image.Resampling.LANCZOS), (i%16*edge,412*scale+i//16*edge))
