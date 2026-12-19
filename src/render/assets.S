.section .rodata
.balign 4
.global sheet
sheet: .incbin "build/type.bin"
.global sky
sky: .incbin "build/sky.bin"
.global tile_valley
tile_valley: .incbin "build/valley.bin"
.global tile_windmere
tile_windmere: .incbin "build/windmere.bin"
.global tile_falls
tile_falls: .incbin "build/falls.bin"
.balign 4
.global recordings
recordings: .incbin "build/bank.bin"
.section .note.GNU-stack,"",%progbits
