! void fill_rows(u8*row,int n,s32 xa,s32 ma,s32 xb,s32 mb,u32 col)
! flat span per row between two 16.16 edges, 320-byte pitch. Fills right to left: mov.l @-Rn is one instruction per 4 pixels.
        .section .data
        .align  4
        .global _fill_rows
_fill_rows:
        mov.l   r8,@-r15
        mov.l   r9,@-r15
        mov.l   r10,@-r15
        mov.l   r11,@-r15
        mov.l   @(16,r15),r8
        mov.l   @(20,r15),r9
        mov.l   @(24,r15),r10
        mov.w   w320,r11
1:      swap.w  r6,r1
        exts.w  r1,r1
        swap.w  r8,r2
        exts.w  r2,r2
        cmp/gt  r2,r1
        bf/s    2f
        add     r7,r6
        mov     r1,r3
        mov     r2,r1
        mov     r3,r2
2:      cmp/pz  r1
        bt/s    3f
        add     r9,r8
        mov     #0,r1
3:      cmp/gt  r11,r2
        bf      4f
        mov     r11,r2
4:      mov     r2,r3
        sub     r1,r3                   ! pixels
        cmp/pl  r3
        bf      next
        add     r4,r2                   ! one past the end
        mov     #8,r0
        cmp/ge  r0,r3
        bf      91f
5:      mov     r2,r0
        tst     #3,r0
        bt      6f
        mov.b   r10,@-r2
        bra     5b
        add     #-1,r3
6:      mov     r3,r0
        shlr2   r0                      ! longs
        mov     #8,r1
        bra     8f
        cmp/ge  r1,r0
7:      mov.l   r10,@-r2
        mov.l   r10,@-r2
        mov.l   r10,@-r2
        mov.l   r10,@-r2
        mov.l   r10,@-r2
        mov.l   r10,@-r2
        mov.l   r10,@-r2
        mov.l   r10,@-r2
        add     #-8,r0
        cmp/ge  r1,r0
8:      bt      7b
        tst     r0,r0
        bt      9f
81:     dt      r0
        bf/s    81b
        mov.l   r10,@-r2
9:      mov     #3,r0
        and     r0,r3
        tst     r3,r3
        bt      next
91:     dt      r3
        bf/s    91b
        mov.b   r10,@-r2
next:   dt      r5
        bf/s    1b
        add     r11,r4
        mov.l   @r15+,r11
        mov.l   @r15+,r10
        mov.l   @r15+,r9
        rts
        mov.l   @r15+,r8
w320:   .word   320
