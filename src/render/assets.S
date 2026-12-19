.section .rodata
.balign 4
.global sheet
sheet: .incbin "build/type.bin"
.global sky
sky: .incbin "build/sky.bin"
.global meadow
meadow: .incbin "build/valley.bin"
.global windmere
windmere: .incbin "build/windmere.bin"
.global falls
falls: .incbin "build/falls.bin"
.balign 4
.global recordings
recordings: .incbin "build/bank.bin"
.section .note.GNU-stack,"",%progbits
