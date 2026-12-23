.section .rodata
.balign 4
.global sheet
sheet: .incbin "build/type.bin"
.global fieldInk
fieldInk: .incbin "build/fieldink.bin"
.global fieldInkEnd
fieldInkEnd:
.global windowView
windowView: .incbin "build/atelier.bin"
.global pigments
pigments: .incbin "build/portraits.bin"
.global cirrus
cirrus: .incbin "build/cirrus.bin"
.global cards
cards: .incbin "build/postcards.bin"
.global chapters
chapters: .incbin "build/chapters.bin"
.global gloam
gloam: .incbin "build/gloam.bin"
.global sky
sky: .incbin "build/sky.bin"
.global cloudCover
cloudCover: .incbin "build/cloud.bin"
.global tile_valley
tile_valley: .incbin "build/valley.bin"
.global tile_windmere
tile_windmere: .incbin "build/windmere.bin"
.global tile_falls
tile_falls: .incbin "build/falls.bin"
.global tile_winter
tile_winter: .incbin "build/winter.bin"
.global tile_march
tile_march: .incbin "build/march.bin"
.global tile_bellbough
tile_bellbough: .incbin "build/bellbough.bin"
.global tile_blackroot
tile_blackroot: .incbin "build/blackroot.bin"
.balign 4
.global tile_fields
tile_fields: .incbin "build/fields.bin"
.global tile_bellcut
tile_bellcut: .incbin "build/bellcut.bin"
.global tile_reach
tile_reach: .incbin "build/reach.bin"
.global tile_watch
tile_watch: .incbin "build/watch.bin"
.global valleyPaper
valleyPaper: .incbin "build/chart.bin"
.global grain
grain: .incbin "build/grain.bin"
.balign 4
.global recordings
recordings: .incbin "build/bank.bin"
.section .note.GNU-stack,"",%progbits
