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

! void row0(u32*d,const u32*s,int n): aligned longword copy
        .global _row0
_row0:  mov     r6,r0
        shlr2   r0
        shlr    r0                      ! blocks of 8
        tst     r0,r0
        bt      2f
1:      mov.l   @r5+,r1
        mov.l   @r5+,r2
        mov.l   @r5+,r3
        mov.l   @r5+,r7
        mov.l   r1,@r4
        mov.l   r2,@(4,r4)
        mov.l   r3,@(8,r4)
        mov.l   r7,@(12,r4)
        mov.l   @r5+,r1
        mov.l   @r5+,r2
        mov.l   @r5+,r3
        mov.l   @r5+,r7
        mov.l   r1,@(16,r4)
        mov.l   r2,@(20,r4)
        mov.l   r3,@(24,r4)
        mov.l   r7,@(28,r4)
        dt      r0
        bf/s    1b
        add     #32,r4
2:      mov     r6,r0
        and     #7,r0
        tst     r0,r0
        bt      4f
3:      mov.l   @r5+,r1
        dt      r0
        mov.l   r1,@r4
        bf/s    3b
        add     #4,r4
4:      rts
        nop
! u32 row2(u32*d,const u32*s,int n,u32 carry): the same, two pixels off; returns the last longword read
        .global _row2
_row2:  shlr    r6
        bf/s    5f                      ! odd one first
        tst     r6,r6
        mov.l   @r5+,r1
        mov     r1,r2
        xtrct   r7,r2
        mov.l   r2,@r4
        add     #4,r4
        mov     r1,r7
        tst     r6,r6
5:      bt      7f
6:      mov.l   @r5+,r1
        mov.l   @r5+,r3
        mov     r1,r2
        xtrct   r7,r2
        mov     r3,r7
        mov.l   r2,@r4
        mov     r3,r2
        xtrct   r1,r2
        mov.l   r2,@(4,r4)
        dt      r6
        bf/s    6b
        add     #8,r4
7:      rts
        mov     r7,r0

! void xface(Xf*c,const u8*vi,int n,int win): see render.c.  mac.w does each row of the matrix in three instructions,
! and the divider works on 1/z while x and y are being computed
        .align  4
        .global _xface
_xface: mov.l   r8,@-r15
        mov.l   r9,@-r15
        mov.l   r10,@-r15
        mov.l   r11,@-r15
        mov.l   r12,@-r15
        mov.l   r13,@-r15
        mov.l   r14,@-r15
        mov.l   @(48,r4),r8             ! mv
        mov.l   @(52,r4),r9             ! v
        mov.l   @(56,r4),r11            ! st
        mov.l   @(60,r4),r12            ! stamp
        mov.w   xdiv,r13
xloop:  mov.b   @r5+,r0
        extu.b  r0,r0
        add     r7,r0
        mov     r0,r2
        shll2   r2
        mov     r2,r3
        shll2   r3
        add     r3,r2
        add     r9,r2                   ! &v[i]: 20 bytes each
        mov.b   @(r0,r11),r1
        cmp/eq  r12,r1
        bt      xold
        mov.b   r12,@(r0,r11)
        mov     r0,r1
        add     r1,r1
        add     r0,r1
        add     r1,r1
        add     r8,r1                   ! &mv[i]: 6 bytes each
        mov     r4,r0
        clrmac
        mac.w   @r1+,@r0+
        mac.w   @r1+,@r0+
        mac.w   @r1+,@r0+
        add     #-6,r1
        mov.l   @(20,r4),r10
        sts     macl,r3
        clrmac
        shll2   r3
        mac.w   @r1+,@r0+
        swap.w  r3,r3
        exts.w  r3,r3
        mac.w   @r1+,@r0+
        add     r10,r3                  ! z
        mov.l   @(40,r4),r14
        mac.w   @r1+,@r0+
        mov.l   r3,@r13                 ! 1/z starts
        mov.l   r14,@(4,r13)
        add     #-6,r1
        sts     macl,r10
        clrmac
        shll2   r10
        mac.w   @r1+,@r0+
        swap.w  r10,r10
        mov.l   r3,@(8,r2)
        exts.w  r10,r10
        mac.w   @r1+,@r0+
        mov.l   @(24,r4),r14
        add     r14,r10                 ! x
        mac.w   @r1+,@r0+
        mov.l   r10,@r2
        mov.w   xnear,r14
        sts     macl,r1
        shll2   r1
        swap.w  r1,r1
        exts.w  r1,r1
        mov.l   @(28,r4),r0
        add     r0,r1                   ! y
        cmp/ge  r14,r3
        bf/s    xclose
        mov.l   r1,@(4,r2)
        mov.l   @(4,r13),r14            ! collect 1/z
        dmuls.l r10,r14
        mov.l   @(36,r4),r3
        sts     mach,r0
        sts     macl,r10
        xtrct   r0,r10
        dmuls.l r1,r14
        add     r3,r10
        mov.l   r10,@(12,r2)
        mov.l   @(32,r4),r3
        sts     mach,r0
        sts     macl,r1
        xtrct   r0,r1
        sub     r1,r3
        dt      r6
        bf/s    xloop
        mov.l   r3,@(16,r2)
xend:   mov.l   @r15+,r14
        mov.l   @r15+,r13
        mov.l   @r15+,r12
        mov.l   @r15+,r11
        mov.l   @r15+,r10
        mov.l   @r15+,r9
        rts
        mov.l   @r15+,r8
xold:   mov.l   @(8,r2),r3
        mov.w   xnear,r14
        cmp/ge  r14,r3
        bf      xclose
xnext:  dt      r6
        bf      xloop
        bra     xend
        nop
xclose: mov     #1,r3
        bra     xnext
        mov.l   r3,@(44,r4)
xdiv:   .word   0xFF00
xnear:  .word   640
