| hooks.s -- SHAMPLE: the panel's key dispatch, REC3 (code 0x36). With FUNC held its press is
| SHAMPLE's (stock would open the recordings menu, 0x4003105c, FUNC's own REC3 handler), and so is
| that press's release. Every other key, and REC3 alone, goes to its handler as before.
        .text
        .globl  shp_press, shp_release

| at 0x4003191c, the press: a0 the key's press handler, d2 the key, d4 the flag (1)
shp_press:
        cmpi.l  #0x36,%d2
        bne.s   1f
        move.l  %a0,-(%sp)
        move.l  %d4,-(%sp)
        move.l  %d2,-(%sp)
        jsr     shp_key
        addq.l  #8,%sp
        movea.l (%sp)+,%a0
        tst.l   %d0
        bne.s   2f                      | ours
1:      move.l  %d4,-(%sp)              | displaced: the handler, as stock calls it
        move.l  %d2,-(%sp)
        jsr     (%a0)
        addq.l  #8,%sp
2:      jmp     0x40031924

| at 0x400317ec, the release: a0 the key's release handler, d2 the key
shp_release:
        cmpi.l  #0x36,%d2
        bne.s   1f
        move.l  %a0,-(%sp)
        clr.l   -(%sp)
        move.l  %d2,-(%sp)
        jsr     shp_key
        addq.l  #8,%sp
        movea.l (%sp)+,%a0
        tst.l   %d0
        bne.s   2f                      | the release of a press SHAMPLE took
1:      clr.l   -(%sp)                  | displaced
        move.l  %d2,-(%sp)
        jsr     (%a0)
        addq.l  #8,%sp
2:      jmp     0x400317f4
