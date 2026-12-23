| 68000 side: linked at 0x880800. Copies the resident program to work RAM and leaves the cartridge bus to the SH-2s.
        .text
        .org 0
        bra.w   go
        .org 0x40
        rte
        .org 0x80
        rte
        .org 0xC0
        rte
        .org 0x100
        rte
        .org 0x110
go:     move.w  #0x2700,sr
        lea     0x00FFF000,sp
        move.w  #0,0xA1512C             | forget an old hand-over (RESET button)
        lea     prog(pc),a0
        lea     0x00FF0000,a1
        move.w  #(progend-prog)/4,d0
1:      move.l  (a0)+,(a1)+
        dbra    d0,1b
        jmp     0x00FF0000
        .align 2
prog:   .incbin "obj/mdram.bin"
        .align 2
progend: .long 0
