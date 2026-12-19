.section .rodata
.balign 4
.global sheet
sheet: .incbin "build/type.bin"
.global sky
sky: .incbin "build/sky.bin"
.section .note.GNU-stack,"",%progbits
