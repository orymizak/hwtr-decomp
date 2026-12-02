/*
 * KMC GCC 64-bit integer runtime helpers (handwritten MIPS assembly).
 *
 * Routines:
 *   __muldi3        64-bit multiply
 *   __ll_udivrem    64-bit / 64-bit unsigned div/rem (divisor >= 2^32)
 *   __ll_udivrem32  64-bit / 32-bit unsigned div/rem (divisor < 2^32)
 *   __divdi3        64-bit signed divide
 *   __moddi3        64-bit signed remainder
 *   __udivdi3       64-bit unsigned divide
 *   __umoddi3       64-bit unsigned remainder
 *   __fixdfdi       double -> signed 64-bit integer
 *   __floatdidf     signed 64-bit integer -> double
 */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

/* 4-byte alignment padding before __muldi3 */
glabel __ll_pad
    nop
endlabel __ll_pad

glabel __muldi3
    multu      $a1, $a2
    mflo       $t0
    nop
    nop
    multu      $a0, $a3
    mflo       $v1
    addu       $t0, $t0, $v1
    nop
    multu      $a0, $a2
    mflo       $v1
    mfhi       $v0
    jr         $ra
     addu      $v0, $v0, $t0
endlabel __muldi3

/*
 * Unsigned 64-bit div/rem for divisor ($a2:$a3) with $a2 != 0.
 * Returns quotient in $v0:$v1, remainder in $a0:$a1.
 */
glabel __ll_udivrem
    xor        $v1, $v1, $v1
    sltu       $t9, $a2, $a0
    bnez       $t9, .Ludivrem_norm
     nop
    bne        $a0, $a2, .Ludivrem_zero
     nop
    sltu       $t9, $a3, $a1
    bnez       $t9, .Ludivrem_norm
     nop
    bne        $a1, $a3, .Ludivrem_zero
     nop
    xor        $a1, $a1, $a1
    xor        $a0, $a0, $a0
    addiu      $v1, $zero, 1
    jr         $ra
     xor       $v0, $v0, $v0
.Ludivrem_zero:
    jr         $ra
     xor       $v0, $v0, $v0
.Ludivrem_norm:
    addiu      $v0, $zero, 1
    lui        $t0, 0x8000
.Ludivrem_norm_loop:
    and        $t9, $a2, $t0
    bnez       $t9, .Ludivrem_div_loop
     nop
    srl        $t9, $a3, 31
    sll        $a2, $a2, 1
    or         $a2, $a2, $t9
    sll        $a3, $a3, 1
    sltu       $t9, $a2, $a0
    bnez       $t9, .Ludivrem_norm_next
     nop
    bne        $a0, $a2, .Ludivrem_norm_undo
     nop
    sltu       $t9, $a3, $a1
    beqz       $t9, .Ludivrem_norm_undo
     nop
.Ludivrem_norm_next:
    j          .Ludivrem_norm_loop
     sll       $v0, $v0, 1
.Ludivrem_norm_undo:
    sll        $t9, $a2, 31
    srl        $a3, $a3, 1
    or         $a3, $a3, $t9
    srl        $a2, $a2, 1
.Ludivrem_div_loop:
    sltu       $t9, $a2, $a0
    bnez       $t9, .Ludivrem_sub
     nop
    bne        $a0, $a2, .Ludivrem_shift
     nop
    sltu       $t9, $a1, $a3
    bnez       $t9, .Ludivrem_shift
     nop
.Ludivrem_sub:
    sltu       $t9, $a1, $a3
    subu       $a1, $a1, $a3
    subu       $a0, $a0, $a2
    subu       $a0, $a0, $t9
    or         $v1, $v1, $v0
.Ludivrem_shift:
    sll        $t9, $a2, 31
    srl        $a3, $a3, 1
    or         $a3, $a3, $t9
    srl        $a2, $a2, 1
    srl        $v0, $v0, 1
    bnez       $v0, .Ludivrem_div_loop
     nop
    jr         $ra
     xor       $v0, $v0, $v0
endlabel __ll_udivrem

/*
 * Unsigned 64-bit / 32-bit div/rem ($a0:$a1 / $a3).
 * Returns quotient in $v0:$v1, remainder in $t1.
 */
glabel __ll_udivrem32
    divu       $zero, $a0, $a3
    bnez       $a3, .Ludivrem32_hi_ok
     nop
    break      7
.Ludivrem32_hi_ok:
    mflo       $t2
    mfhi       $a0
    xor        $t0, $t0, $t0
.Ludivrem32_loop:
    beqz       $a0, .Ludivrem32_done
     nop
    addu       $v1, $a1, $zero
    addu       $v0, $a0, $zero
    addu       $t1, $a3, $zero
.Ludivrem32_shift:
    sll        $t9, $v0, 31
    srl        $v1, $v1, 1
    or         $v1, $v1, $t9
    srl        $v0, $v0, 1
    bnez       $v0, .Ludivrem32_shift
     srl       $t1, $t1, 1
    addiu      $t1, $t1, 1
    divu       $zero, $v1, $t1
    bnez       $t1, .Ludivrem32_est_ok
     nop
    break      7
.Ludivrem32_est_ok:
    mflo       $v1
    xor        $v0, $v0, $v0
    addu       $t0, $t0, $v1
    sltu       $t9, $t0, $v1
    addu       $t2, $t2, $v0
    addu       $t2, $t2, $t9
    nop
    multu      $v1, $a3
    mflo       $v1
    mfhi       $v0
    sltu       $t9, $a1, $v1
    subu       $a1, $a1, $v1
    subu       $a0, $a0, $v0
    j          .Ludivrem32_loop
     subu      $a0, $a0, $t9
.Ludivrem32_done:
    divu       $zero, $a1, $a3
    bnez       $a3, .Ludivrem32_lo_ok
     nop
    break      7
.Ludivrem32_lo_ok:
    mflo       $v1
    mfhi       $t1
    xor        $v0, $v0, $v0
    addu       $v1, $v1, $t0
    sltu       $t9, $v1, $t0
    addu       $v0, $v0, $t2
    jr         $ra
     addu      $v0, $v0, $t9
endlabel __ll_udivrem32
    nop

glabel __divdi3
    lui        $t0, 0x8000
    addu       $v1, $a0, $zero
    xor        $v1, $v1, $a2
    and        $t9, $t0, $a0
    beqz       $t9, .Ldivdi3_check_b
     nop
    addiu      $t1, $zero, -1
    xor        $a1, $a1, $t1
    xor        $a0, $a0, $t1
    addiu      $a1, $a1, 1
    sltiu      $t9, $a1, 1
    addu       $a0, $a0, $t9
.Ldivdi3_check_b:
    and        $t9, $t0, $a2
    beqz       $t9, .Ldivdi3_sign
     nop
    addiu      $t1, $zero, -1
    xor        $a3, $a3, $t1
    xor        $a2, $a2, $t1
    addiu      $a3, $a3, 1
    sltiu      $t9, $a3, 1
    addu       $a2, $a2, $t9
.Ldivdi3_sign:
    and        $v1, $v1, $t0
    beqz       $v1, __udivdi3
     nop
    bnez       $a2, .Ldivdi3_div64
     nop
    addu       $t5, $ra, $zero
    jal        __ll_udivrem32
     nop
    j          .Ldivdi3_negate
     addu      $ra, $t5, $zero
.Ldivdi3_div64:
    addu       $t5, $ra, $zero
    jal        __ll_udivrem
     nop
    addu       $ra, $t5, $zero
.Ldivdi3_negate:
    addiu      $a3, $zero, -1
    xor        $v1, $v1, $a3
    xor        $v0, $v0, $a3
    addiu      $v1, $v1, 1
    sltiu      $t9, $v1, 1
    jr         $ra
     addu      $v0, $v0, $t9
endlabel __divdi3
    nop
    nop

glabel __moddi3
    lui        $t0, 0x8000
    addu       $v1, $a0, $zero
    and        $t9, $t0, $a0
    beqz       $t9, .Lmoddi3_check_b
     nop
    addiu      $t1, $zero, -1
    xor        $a1, $a1, $t1
    xor        $a0, $a0, $t1
    addiu      $a1, $a1, 1
    sltiu      $t9, $a1, 1
    addu       $a0, $a0, $t9
.Lmoddi3_check_b:
    and        $t9, $t0, $a2
    beqz       $t9, .Lmoddi3_sign
     nop
    addiu      $t1, $zero, -1
    xor        $a3, $a3, $t1
    xor        $a2, $a2, $t1
    addiu      $a3, $a3, 1
    sltiu      $t9, $a3, 1
    addu       $a2, $a2, $t9
.Lmoddi3_sign:
    and        $v1, $v1, $t0
    beqz       $v1, __umoddi3
     nop
    bnez       $a2, .Lmoddi3_div64
     nop
    addu       $t5, $ra, $zero
    jal        __ll_udivrem32
     nop
    addu       $ra, $t5, $zero
    addu       $v1, $t1, $zero
    j          .Lmoddi3_negate
     xor       $v0, $v0, $v0
.Lmoddi3_div64:
    addu       $t5, $ra, $zero
    jal        __ll_udivrem
     nop
    addu       $ra, $t5, $zero
    addu       $v1, $a1, $zero
    addu       $v0, $a0, $zero
.Lmoddi3_negate:
    addiu      $a3, $zero, -1
    xor        $v1, $v1, $a3
    xor        $v0, $v0, $a3
    addiu      $v1, $v1, 1
    sltiu      $t9, $v1, 1
    jr         $ra
     addu      $v0, $v0, $t9
endlabel __moddi3
    nop
    nop
    nop

glabel __udivdi3
    bnez       $a2, .Ludivdi3_div64
     nop
    j          __ll_udivrem32
     nop
.Ludivdi3_div64:
    j          __ll_udivrem
     nop
endlabel __udivdi3
    nop
    nop

glabel __umoddi3
    bnez       $a2, .Lumoddi3_div64
     nop
    addu       $t5, $ra, $zero
    jal        __ll_udivrem32
     nop
    addu       $ra, $t5, $zero
    addu       $v1, $t1, $zero
    jr         $ra
     xor       $v0, $v0, $v0
.Lumoddi3_div64:
    addu       $t5, $ra, $zero
    jal        __ll_udivrem
     nop
    addu       $ra, $t5, $zero
    addu       $v1, $a1, $zero
    jr         $ra
     addu      $v0, $a0, $zero
endlabel __umoddi3

glabel __fixdfdi
    addiu      $sp, $sp, -8
    sdc1       $fa0, 0($sp)
    lw         $a0, 0($sp)
    lw         $a1, 4($sp)
    addiu      $sp, $sp, 8
    addu       $v1, $a0, $zero
    srl        $a0, $a0, 20
    andi       $a0, $a0, 0x7FF
    sltiu      $t9, $a0, 0x3FF
    bnez       $t9, .Lfixdfdi_zero
     addiu     $a0, $a0, -0x3FF
    sltiu      $t9, $a0, 64
    beqz       $t9, .Lfixdfdi_overflow
     nop
    addu       $a2, $v1, $zero
    addu       $a3, $a1, $zero
    addu       $v0, $v1, $zero
    lui        $t9, 0xF
    ori        $t9, $t9, 0xFFFF
    and        $v0, $v0, $t9
    lui        $t9, 0x10
    or         $v0, $v0, $t9
    sltiu      $t9, $a0, 52
    bnez       $t9, .Lfixdfdi_rshift
     addiu     $a0, $a0, -52
    beqz       $a0, .Lfixdfdi_sign
     nop
    addu       $v1, $a0, $zero
    addiu      $a0, $a0, -32
    negu       $a0, $a0
    addu       $a1, $a3, $zero
    srlv       $a1, $a1, $a0
    addu       $a0, $v1, $zero
    sllv       $v0, $v0, $a0
    or         $v0, $v0, $a1
    j          .Lfixdfdi_sign
     sllv      $a3, $a3, $a0
.Lfixdfdi_rshift:
    negu       $a0, $a0
    addu       $v1, $a0, $zero
    sltiu      $t9, $a0, 32
    bnez       $t9, .Lfixdfdi_rshift_small
     addiu     $a0, $a0, -32
    addu       $a3, $v0, $zero
    xor        $v0, $v0, $v0
    j          .Lfixdfdi_sign
     srlv      $a3, $a3, $a0
.Lfixdfdi_rshift_small:
    negu       $a0, $a0
    addu       $a1, $v0, $zero
    sllv       $a1, $a1, $a0
    addu       $a0, $v1, $zero
    srlv       $a3, $a3, $a0
    or         $a3, $a3, $a1
    srlv       $v0, $v0, $a0
.Lfixdfdi_sign:
    lui        $t9, 0x8000
    and        $t9, $t9, $a2
    beqz       $t9, .Lfixdfdi_ret
     nop
    addiu      $v1, $zero, -1
    xor        $a3, $a3, $v1
    xor        $v0, $v0, $v1
    addiu      $a3, $a3, 1
    sltiu      $t9, $a3, 1
    addu       $v0, $v0, $t9
.Lfixdfdi_ret:
    jr         $ra
     addu      $v1, $a3, $zero
.Lfixdfdi_overflow:
    addiu      $v1, $zero, 0
    jr         $ra
     lui       $v0, 0x8000
.Lfixdfdi_zero:
    xor        $v0, $v0, $v0
    jr         $ra
     xor       $v1, $v1, $v1
endlabel __fixdfdi
    nop

glabel __floatdidf
    addu       $v1, $a1, $zero
    addu       $v0, $a0, $zero
    or         $a0, $a0, $a1
    bnez       $a0, .Lfloatdidf_nonzero
     nop
    addiu      $sp, $sp, -8
    sw         $v0, 0($sp)
    sw         $v1, 4($sp)
    ldc1       $fv0, 0($sp)
    jr         $ra
     addiu     $sp, $sp, 8
.Lfloatdidf_nonzero:
    xor        $a2, $a2, $a2
    lui        $a0, 0x8000
    and        $t9, $a0, $v0
    beqz       $t9, .Lfloatdidf_norm
     nop
    addiu      $a3, $zero, -1
    xor        $v1, $v1, $a3
    xor        $v0, $v0, $a3
    addiu      $v1, $v1, 1
    sltiu      $t9, $v1, 1
    addu       $v0, $v0, $t9
    addu       $a2, $a0, $zero
.Lfloatdidf_norm:
    xor        $a0, $a0, $a0
    lui        $t9, 0xFFE0
    and        $t9, $t9, $v0
    beqz       $t9, .Lfloatdidf_lshift
     nop
.Lfloatdidf_rshift:
    sll        $t9, $v0, 31
    srl        $v1, $v1, 1
    or         $v1, $v1, $t9
    srl        $v0, $v0, 1
    addiu      $a0, $a0, 1
    lui        $t9, 0xFFE0
    and        $t9, $t9, $v0
    bnez       $t9, .Lfloatdidf_rshift
     nop
    j          .Lfloatdidf_pack
     nop
.Lfloatdidf_lshift:
    lui        $t9, 0x10
    and        $t9, $t9, $v0
    bnez       $t9, .Lfloatdidf_pack
     nop
    srl        $t9, $v1, 31
    sll        $v0, $v0, 1
    or         $v0, $v0, $t9
    sll        $v1, $v1, 1
    j          .Lfloatdidf_lshift
     addiu     $a0, $a0, -1
.Lfloatdidf_pack:
    lui        $t9, 0xF
    ori        $t9, $t9, 0xFFFF
    and        $v0, $v0, $t9
    or         $v0, $v0, $a2
    addiu      $a0, $a0, 0x433
    sll        $a0, $a0, 20
    or         $v0, $v0, $a0
    addiu      $sp, $sp, -8
    sw         $v0, 0($sp)
    sw         $v1, 4($sp)
    ldc1       $fv0, 0($sp)
    jr         $ra
     addiu     $sp, $sp, 8
endlabel __floatdidf
    nop
    nop
