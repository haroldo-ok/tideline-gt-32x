!-----------------------------------------------------------------------
! Tideline GT 32X - ROM header and SH2 startup code
!
! From haroldo-ok/hexgl-32x (MIT), adapted. Follows the ROM layout mandated by the
! SEGA 32X hardware:
!   0x000  initial 68000 vector table (console boots in MegaDrive mode)
!   0x100  standard MegaDrive cartridge header
!   0x200  Mars 68000 exception jump table
!   0x3C0  Mars (32X) module header
!   0x3F0  standard SEGA 32X startup/security block (mandatory boot data,
!          identical in every 32X cartridge - included from
!          sega_startup.inc)
!   0x800  68000 main program (src-md/m68k.s, linked at 0x880800)
!   ....   SH2 code (this file's entry points + the C game)
!-----------------------------------------------------------------------

        .text
        .global _start
_start:

!-----------------------------------------------------------------------
! Initial 68000 vectors: vector 0 is the initial stack pointer, all the
! others point at the 32X startup block at 0x3F0.
!-----------------------------------------------------------------------

        .long   0x01000000,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0

!-----------------------------------------------------------------------
! MegaDrive cartridge header at 0x100
!-----------------------------------------------------------------------

        .ascii  "SEGA 32X        "                      /* console */
        .ascii  "(C)TIDE 2026.DEC"                      /* copyright */
        .ascii  "TIDELINE GT 32X                 "      /* domestic name (48) */
        .ascii  "                "
        .ascii  "TIDELINE GT 32X                 "      /* overseas name (48) */
        .ascii  "                "
        .ascii  "GM TIDEGT32-00"                        /* serial */
        .word   0x0000                                  /* checksum (0 = skip) */
        .ascii  "J6              "                      /* I/O support */
        .long   0x00000000,0x0007FFFF                   /* ROM start, end */
        .long   0x00FF0000,0x00FFFFFF                   /* RAM start, end */
        .ascii  "RA"
        .byte   0xF8,0x20
        .long   0x00200001,0x002001FF                   /* battery SRAM, odd bytes */
        .ascii  "    "                                  /* notes (52) */
        .ascii  "                "
        .ascii  "                "
        .ascii  "                "
        .ascii  "F               "                      /* region: all */

!-----------------------------------------------------------------------
! Mars 68000 exception jump table at 0x200. Once the adapter is enabled
! its internal vector table routes 68000 exceptions here.
!-----------------------------------------------------------------------

        .macro  jump address
        .word   0x4EF9,\address>>16,\address&0xFFFF
        .endm

        .macro  call address
        .word   0x4EB9,\address>>16,\address&0xFFFF
        .endm

        jump    0x880800    /* reset = hot start -> 68k main */
        call    0x880840    /* BusError */
        call    0x880840    /* AddrError */
        call    0x880840    /* IllInstr */
        call    0x880840    /* DivByZero */
        call    0x880840    /* CHK */
        call    0x880840    /* TrapV */
        call    0x880840    /* Privilege */
        call    0x880840    /* Trace */
        call    0x880840    /* LineA */
        call    0x880840    /* LineF */
        .space  72          /* reserved */
        call    0x880840    /* Spurious */
        call    0x880840    /* Level1 */
        jump    0x880900    /* Level2 EXT */
        call    0x880840    /* Level3 */
        jump    0x880880    /* Level4 HBlank */
        call    0x880840    /* Level5 */
        jump    0x8808C0    /* Level6 VBlank */
        call    0x880840    /* Level7 */
        call    0x880840    /* Trap0 */
        call    0x880840    /* Trap1 */
        call    0x880840    /* Trap2 */
        call    0x880840    /* Trap3 */
        call    0x880840    /* Trap4 */
        call    0x880840    /* Trap5 */
        call    0x880840    /* Trap6 */
        call    0x880840    /* Trap7 */
        call    0x880840    /* Trap8 */
        call    0x880840    /* Trap9 */
        call    0x880840    /* TrapA */
        call    0x880840    /* TrapB */
        call    0x880840    /* TrapC */
        call    0x880840    /* TrapD */
        call    0x880840    /* TrapE */
        call    0x880840    /* TrapF */
        .space  166         /* reserved */

!-----------------------------------------------------------------------
! Mars module header at 0x3C0
!-----------------------------------------------------------------------

        .ascii  "TIDELINE GT 32X "              /* module name (16) */
        .long   0x00000000                      /* version */
        .long   __text_end-0x02000000           /* source of initial data (ROM offset) */
        .long   0x00000000                      /* destination (SDRAM offset) */
        .long   __data_size                     /* size of initial data */
        .long   _pri_start                      /* master SH2 entry */
        .long   _sec_start                      /* slave SH2 entry */
        .long   _pri_vbr                        /* master SH2 VBR */
        .long   _sec_vbr                        /* slave SH2 VBR */

!-----------------------------------------------------------------------
! Standard SEGA 32X startup/security block at 0x3F0 (0x410 bytes).
! Mandatory boot data required on every 32X cartridge.
!-----------------------------------------------------------------------

        .include "mars/sega_startup.inc"

!-----------------------------------------------------------------------
! 68000 main program at 0x800 (runs at 0x880800 in 68k address space)
!-----------------------------------------------------------------------

        .incbin "obj/md.bin"
        .org    0x3000                  /* tunes: the 68000 reads them at 0x883000 */
        .incbin "obj/fm.bin"

        .align  4

!-----------------------------------------------------------------------
! SH2 entries.  COMM0 = "GTM!" tells the slave and the 68000 that RAM is ready.
!-----------------------------------------------------------------------
        .align  4
        .global _pri_start,_sec_start
_pri_start:
        mov     #-16,r0
        extu.b  r0,r0
        ldc     r0,sr                   /* mask interrupts */
        mov.l   p_stack,r15
        ! restore .data from the cartridge (the boot ROM did it at power-on, RESET does not)
        mov.l   p_src,r1
        mov.l   p_dst,r2
        mov.l   p_dste,r3
5:      mov.l   @r1+,r0
        mov.l   r0,@r2
        add     #4,r2
        cmp/hs  r3,r2
        bf      5b
        ! zero .bss through the uncached alias
        mov.l   p_bss,r1
        mov.l   p_bsse,r2
        mov     #0,r0
0:      cmp/hs  r2,r1
        bt      1f
        mov.l   r0,@r1
        bra     0b
        add     #4,r1
1:      mov.l   p_ccr,r1
        mov     #0x11,r0
        mov.b   r0,@r1                  /* purge + enable cache */
        mov     #-48,r0
        extu.b  r0,r0
        ldc     r0,sr                   /* level 13: only the RESET button gets through */
        mov.l   p_main,r0
        jsr     @r0
        nop
2:      bra     2b
        nop
        .align  4
p_stack: .long  0x0603F800
p_src:  .long   __text_end
p_dst:  .long   __data_start+0x20000000
p_dste: .long   __data_end+0x20000000
p_bss:  .long   __bss_start+0x20000000
p_bsse: .long   __bss_end+0x20000000
p_ccr:  .long   0xFFFFFE92
p_main: .long   _main

        .align  4
_sec_start:
        mov     #-16,r0
        extu.b  r0,r0
        ldc     r0,sr
        mov.l   s_stack,r15
        mov.l   s_comm,r1
        mov.l   s_ok,r0
        mov.l   r0,@(4,r1)              /* COMM4 = S_OK (harmless if the boot ROM already did) */
        mov.l   s_go,r2
3:      mov.l   @r1,r0
        cmp/eq  r2,r0
        bf      3b
        mov.l   s_ccr,r1
        mov     #0x11,r0
        mov.b   r0,@r1
        mov.l   s_main,r0
        jsr     @r0
        nop
4:      bra     4b
        nop
        .align  4
s_stack: .long  0x06040000
s_comm: .long   0x20004020
s_ok:   .ascii  "S_OK"
s_go:   .ascii  "GTM!"
s_ccr:  .long   0xFFFFFE92
s_main: .long   _slave_main

! console RESET button (VRES): restart this CPU
        .align  4
_pri_vres:
        mov.l   v_clr,r1
        mov.w   r0,@r1
        mov.w   @r1,r0
        mov.l   v_pri,r0
        jmp     @r0
        nop
        .align  4
_sec_vres:
        mov.l   v_clr,r1
        mov.w   r0,@r1
        mov.w   @r1,r0
        mov.l   v_dma,r1                /* stop the sound DMA */
        mov     #0,r0
        mov.l   r0,@r1
        mov.l   v_sec,r0
        jmp     @r0
        nop
        .align  4
v_clr:  .long   0x20004014
v_pri:  .long   _pri_start
v_sec:  .long   _sec_start
v_dma:  .long   0xFFFFFF9C

! a crashed CPU leaves its mark in COMM14 for the tests
        .align  4
_pri_err:
        mov.l   e_comm,r1
        mov.l   e_code,r0
        mov.w   r0,@r1
5:      bra     5b
        nop
_irq_none:
        rte
        nop
        .align  4
e_comm: .long   0x2000402E
e_code: .long   0x0000DEAD

! vector tables, copied to SDRAM with .data so interrupts never wait for the cartridge
        .section .data
        .align  4
        .global _pri_vbr,_sec_vbr
_pri_vbr:
        .long   _pri_start,0x0603F800,_pri_start,0x0603F800
        .rept   60
        .long   _pri_err
        .endr
        .rept   7
        .long   _irq_none
        .endr
        .long   _pri_vres               /* 71: level 14 */
        .rept   8
        .long   _irq_none
        .endr
        .align  4
_sec_vbr:
        .long   _sec_start,0x06040000,_sec_start,0x06040000
        .rept   60
        .long   _pri_err
        .endr
        .rept   7
        .long   _irq_none
        .endr
        .long   _sec_vres
        .long   _audio_irq              /* 72: sound DMA block finished */
        .rept   7
        .long   _irq_none
        .endr
