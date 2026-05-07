# P-256 ECDH for RISC-V
# Version: 1.0
# Author: Xiang Ma
# about 8500 Bytes Code Size

#define qingke_v3c			1		/* qingke v3c has B extension, and mcpy instruction. */

.global P256_pointmult
.global P256_ecdh_keygen
.global P256_ecdh_shared_secret
.global P256_ecdh_memory_set
.global P256_ecdh_memory_reset

.section    .data.P256_ecdh_memory
.align 2
P256_ecdh_memory:
	.word 0

.section    .p256_ecdh.P256_ecdh_memory_set, "ax", @progbits
.align 2
.func
P256_ecdh_memory_set:
	addi sp, sp, -8
	sw a1, 0(sp)
	add a0, a0, 1328
	la a1, P256_ecdh_memory
	sw a0, 0(a1)
	lw a1, 0(sp)
	addi sp, sp, 8
    ret
    .endfunc

.section    .p256_ecdh.P256_ecdh_memory_reset, "ax", @progbits
.align 2
.func
P256_ecdh_memory_reset:
	addi sp, sp, -8
	sw a0, 0(sp)
	la a0, P256_ecdh_memory
	sw zero, 0(a0)
	lw a0, 0(sp)
	addi sp, sp, 8
    ret
    .endfunc

.section    .p256_ecdh, "ax", @progbits
.align 2
.func
P256_mul64:
    mul a0, t0, a2
    mulhu t3, t0, a2
    mul t4, t0, a3
    mulhu t5, t0, a3
    mul a1, t1, a2
    mulhu t2, t1, a2
    mul a2, t1, a3
    mulhu a3, t1, a3
    add a2, a2, t2
    sltu t2, a2, t2
    add a3, a3, t2
    add a2, a2, t5
    sltu t2, a2, t5
    add a3, a3, t2
    add a1, t4, a1
    sltu t4, a1, t4
    add a1, a1, t3
    sltu t3, a1, t3
    add t4, t3, t4
    add a2, a2, t4
    sltu t3, a2, t4
    add a3, a3, t3
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_mul128:
    addi s1, s1, -32
    sw ra, 28(s1)
    jal P256_mul64
    sw a1, 0(s1)
    sw a0, 4(s1)
    mv a1, t6
    mv t6, a2
    lw a0, 0(a1)
    lw t0, 8(a1)
    lw t1, 12(a1)
    lw a1, 4(a1)
    mv a2, t0
    mv t3, t1
    sltu a7, a2, a0
    sub a2, a2, a0
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a1
    sub t3, t3, a1
    or a7, a7, a6
    sub t2, x0, a7
    xor a2, a2, t2
    xor t3, t3, t2
    sltu a7, a2, t2
    sub a2, a2, t2
    sub t3, t3, t2
    sub t3, t3, a7
    sw t3, 8(s1)
    sw a2, 12(s1)
    mv a2, a4
    mv a4, a3
    lw a0, 0(a2)
    lw a1, 4(a2)
    lw a3, 12(a2)
    lw a2, 8(a2)
    sltu a7, a0, a2
    sub a0, a0, a2
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, a3
    sub a1, a1, a3
    or a7, a7, a6
    sub t3, x0, a7
    xor a0, a0, t3
    xor a1, a1, t3
    sltu a7, a0, t3
    sub a0, a0, t3
    sub a1, a1, t3
    sub a1, a1, a7
    xor t3, t3, t2
    mv a5, t3
    sw a1, 16(s1)
    sw a0, 20(s1)
    jal P256_mul64
    mv t0, t6
    mv t1, a4
    xor t2, t2, t2
    add a0, a0, t0
    sltu a7, a0, t0
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t2
    sltu a6, a3, t2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv t6, a2
    mv a4, a3
    lw a2, 20(s1)
    lw a3, 16(s1)
    lw t0, 12(s1)
    lw t1, 8(s1)
    sw a1, 8(s1)
    sw a0, 12(s1)
    jal P256_mul64
    lw t0, 12(s1)
    lw t1, 8(s1)
    mv t2, a5
    mv t3, a5
    xor a0, a0, t2
    xor a1, a1, t2
    xor a2, a2, t2
    xor a3, a3, t2
    andi a7, t2, 1
    srai t2, t2, 1
    add a0, a0, t0
    sltu a6, a0, t0
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add t0, t0, a2
    sltu a6, t0, a2
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a3
    sltu a6, t1, a3
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    xor a2, a2, a2
    add t2, t2, a2
    sltu a6, t2, a2
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a2
    sltu a6, t3, a2
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    lw a2, 4(s1)
    lw a3, 0(s1)
    mv t4, a2
    mv t5, a3
    add a2, a2, a0
    sltu a7, a2, a0
    add a3, a3, a1
    sltu a6, a3, a1
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv a0, t6
    mv a1, a4
    add t0, t0, a0
    sltu a6, t0, a0
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a1
    sltu a6, t1, a1
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a0
    sltu a6, t2, a0
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a1
    sltu a6, t3, a1
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    lw ra, 28(s1)
    addi s1, s1, 32
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_mulmod:
    addi s1, s1, -80
    sw ra, 76(s1)
    sw a0, 72(s1)
    sw a2, 4(s1)
    sw a1, 0(s1)
    mv t6, a2
    mv a4, a1
    mv a0, a2
    lw t0, 0(a0)
    lw t1, 4(a0)
    addi a0, a0, 16
    lw a2, 0(a1)
    lw a3, 4(a1)
    addi a1, a1, 16
    addi s1, s1, -8
    sw a1, 4(s1)
    sw a0, 0(s1)
    jal P256_mul128
    addi a0, s1, 24
    sw a3, 4(a0)
    sw a2, 0(a0)
    addi a0, s1, 16
    mv a2, t4
    mv a3, t5
    sw a3, 4(a0)
    sw a2, 0(a0)
    addi a0, a0, 8
    lw a1, 0(s1)
    lw a2, 4(s1)
    addi s1, s1, -8
    sw t3, 12(s1)
    sw t2, 8(s1)
    sw t1, 4(s1)
    sw t0, 0(s1)
    mv t6, a1
    mv a4, a2
    lw t0, 0(a1)
    lw t1, 4(a1)
    addi a1, a1, 8
    lw a3, 4(a2)
    lw a2, 0(a2)
    jal P256_mul128
    mv a0, t4
    mv a1, t5
    mv t4, t2
    mv t5, t3
    lw t2, 0(s1)
    lw t3, 4(s1)
    addi s1, s1, 8
    add a0, a0, t2
    sltu a7, a0, t2
    add a1, a1, t3
    sltu a6, a1, t3
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    lw t2, 0(s1)
    lw t3, 4(s1)
    addi s1, s1, 8
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    addi t3, s1, 24
    sw a3, 12(t3)
    sw a2, 8(t3)
    sw a1, 4(t3)
    sw a0, 0(t3)
    addi t3, t3, 16
    mv t6, t3
    xor a0, a0, a0
    mv t2, t4
    mv t3, t5
    add t0, t0, a0
    sltu a6, t0, a0
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a0
    sltu a6, t1, a0
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a0
    sltu a6, t2, a0
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a0
    sltu a6, t3, a0
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    lw a1, 4*0(s1)
    lw a2, 4*1(s1)
    mv a5, a2
    addi s1, s1, -8
    sw t3, 4*3(s1)
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
    lw a0, 0(a1)
    lw a2, 4*2(a1)
    lw a3, 4*3(a1)
    lw t0, 4*4(a1)
    lw t1, 4*5(a1)
    lw t2, 4*6(a1)
    lw t3, 4*7(a1)
    lw a1, 4(a1)
    sltu a7, a0, t0
    sub a0, a0, t0
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, t1
    sub a1, a1, t1
    or a7, a7, a6
    sltu a6, a2, a7
    sub a2, a2, a7
    sltu a7, a2, t2
    sub a2, a2, t2
    or a7, a7, a6
    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, t3
    sub a3, a3, t3
    or a7, a7, a6
    sub t0, x0, a7
    xor a0, a0, t0
    xor a1, a1, t0
    xor a2, a2, t0
    xor a3, a3, t0
    sltu a7, a0, t0
    sub a0, a0, t0
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, t0
    sub a1, a1, t0
    or a7, a7, a6
    sltu a6, a2, a7
    sub a2, a2, a7
    sltu a7, a2, t0
    sub a2, a2, t0
    or a7, a7, a6
    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, t0
    sub a3, a3, t0
    or a7, a7, a6
    mv t2, a5
    mv a5, t0
    mv t1, t6
    sw a3, 12(t1)
    sw a2, 8(t1)
    sw a1, 4(t1)
    sw a0, 0(t1)
    addi t1, t1, 16
    mv a4, t1
    mv t4, a0
    mv t5, a1
    lw a0, 0(t2)
    lw a1, 4(t2)
    lw a2, 8(t2)
    lw a3, 12(t2)
    lw t0, 16(t2)
    lw t1, 20(t2)
    lw t3, 28(t2)
    lw t2, 24(t2)
    sltu a7, t0, a0
    sub t0, t0, a0
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a1
    sub t1, t1, a1
    or a7, a7, a6
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a2
    sub t2, t2, a2
    or a7, a7, a6
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a3
    sub t3, t3, a3
    or a7, a7, a6
    sub a0, x0, a7
    xor t0, t0, a0
    xor t1, t1, a0
    xor t2, t2, a0
    xor t3, t3, a0
    sltu a7, t0, a0
    sub t0, t0, a0
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a0
    sub t1, t1, a0
    or a7, a7, a6
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a0
    sub t2, t2, a0
    or a7, a7, a6
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a0
    sub t3, t3, a0
    or a7, a7, a6
    mv a1, a5
    xor a0, a0, a1
    mv a1, a4
    sw t3, 12(a1)
    sw t2, 8(a1)
    sw t1, 4(a1)
    sw t0, 0(a1)
    addi a1, a1, 16
    addi s1, s1, -4
    sw a0, 4*0(s1)
    mv a2, t4
    mv a3, t5
    jal P256_mul128
    lw a0, 4*0(s1)
    mv a5, a0
    xor a2, a2, a0
    xor a3, a3, a0
    xor t0, t0, a0
    xor t1, t1, a0
    xor t2, t2, a0
    xor t3, t3, a0
    addi s1, s1, -4*3
    sw t3, 4*3(s1)
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
    addi a1, s1, 32
    lw t0, 0(a1)
    lw t1, 4(a1)
    lw t2, 8(a1)
    lw t3, 12(a1)
    addi a1, a1, 16
    mv a1, t5
    xor a1, a1, a0
    mv t6, t0
    mv t0, t4
    andi a7, a0, 1
    srai a0, a0, 1
    xor a0, a0, t0
    mv t0, t6
    add a0, a0, t0
    sltu a6, a0, t0
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    addi t0, x0, 0
    mv t0, a7
    mv t6, t0
    addi a6, s1, 48
    lw t0, 0(a6)
    lw t1, 4(a6)
    lw t2, 8(a6)
    lw t3, 12(a6)
    add a0, a0, t0
    sltu a7, a0, t0
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv t5, t0
    addi t0, s1, 48
    sw a3, 12(t0)
    sw a2, 8(t0)
    sw a1, 4(t0)
    sw a0, 0(t0)
    addi t0, t0, 16
    lw a0, 4*0(s1)
    lw a1, 4*1(s1)
    lw a2, 4*2(s1)
    lw a3, 4*3(s1)
    addi s1, s1, 16
    mv t0, t5
    add t0, t0, a0
    sltu a6, t0, a0
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a1
    sltu a6, t1, a1
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a2
    sltu a6, t2, a2
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a3
    sltu a6, t3, a3
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv a1, a7
    mv a0, t6
    mv t6, a1
    andi a7, a0, 1
    srai a0, a0, 1
    lw a0, 4*0(s1)
    lw a1, 4*1(s1)
    lw a2, 4*2(s1)
    lw a3, 4*3(s1)
    addi s1, s1, 16
    add t0, t0, a0
    sltu a6, t0, a0
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a1
    sltu a6, t1, a1
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a2
    sltu a6, t2, a2
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a3
    sltu a6, t3, a3
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv t4, a0
    addi a0, s1, 32
    sw t3, 12(a0)
    sw t2, 8(a0)
    sw t1, 4(a0)
    sw t0, 0(a0)
    mv a0, t4
    mv t2, a5
    mv t1, t6
    addi t0, x0, 0
    add t1, t1, t2
    sltu a6, t1, t2
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add a0, a0, t1
    sltu a7, a0, t1
    add a1, a1, t2
    sltu a6, a1, t2
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t2
    sltu a6, a3, t2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    addi t3, s1, 48
    sw a3, 12(t3)
    sw a2, 8(t3)
    sw a1, 4(t3)
    sw a0, 0(t3)
    addi t3, t3, 16
reduce:
    lw a0, 4*0(s1)
    lw a1, 4*1(s1)
    lw a2, 4*2(s1)
    lw a3, 4*3(s1)
    lw t0, 4*4(s1)
    lw t1, 4*5(s1)
    lw t2, 4*6(s1)
    lw t3, 4*7(s1)
    addi s1, s1, 4*8
    add a3, a3, a0
    sltu a7, a3, a0
    add t0, t0, a1
    sltu a6, t0, a1
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a2
    sltu a6, t1, a2
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a0
    sltu a6, t2, a0
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    mv t4, a2
    mv t5, a3
    mv t6, t0
    mv a4, t1
    mv a5, t2
    add t3, t3, a1
    sltu a6, t3, a1
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    lw a2, 4*0(s1)
    lw a3, 4*1(s1)
    lw t0, 4*2(s1)
    lw t1, 4*3(s1)
    addi s1, s1, 16
    add a2, a2, a0
    sltu a6, a2, a0
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, a1
    sltu a6, a3, a1
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    add t0, t0, a7
    sltu a7, t0, a7
    add t1, t1, a7
    sltu a7, t1, a7
    mv t2, a7
    sltu a7, t3, a0
    sub t3, t3, a0
    sltu a6, a2, a7
    sub a2, a2, a7
    sltu a7, a2, a1
    sub a2, a2, a1
    or a7, a7, a6
    mv a0, t4
    mv a1, t5
    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, a0
    sub a3, a3, a0
    or a7, a7, a6
    sltu a6, t0, a7
    sub t0, t0, a7
    sltu a7, t0, a1
    sub t0, t0, a1
    or a7, a7, a6
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t2, a6
    sub t2, t2, a6
    mv a0, a5
    add a0, a0, a1
    sltu a7, a0, a1
    mv a5, a0
    mv a0, t6
    add t3, t3, a0
    sltu a6, t3, a0
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv ra, t3
    mv a0, t4
    add a2, a2, a0
    sltu a6, a2, a0
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, a1
    sltu a6, a3, a1
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    add t0, t0, a0
    sltu a6, t0, a0
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a1
    sltu a6, t1, a1
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    li t3, 0
    add t2, t2, t3
    sltu a6, t2, t3
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    lw a0, 4*0(s1)
    lw a1, 4*1(s1)
    addi s1, s1, 8
    add t2, t2, a0
    sltu a7, t2, a0
    add a1, a1, t3
    sltu a6, a1, t3
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    mv a6, t3
    add t3, t3, a6
    sltu a6, t3, a6
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv a0, a4
    add a2, a2, a0
    sltu a7, a2, a0
    mv t4, a2
    mv a2, a5
    add a3, a3, a2
    sltu a6, a3, a2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv t5, a3
    mv a3, t6
    add t0, t0, a3
    sltu a6, t0, a3
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    mv t6, t0
    add t1, t1, a0
    sltu a6, t1, a0
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a3
    sltu a6, t2, a3
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add a1, a1, a0
    sltu a6, a1, a0
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    lw a2, 4*0(s1)
    lw t0, 4*1(s1)
    addi s1, s1, 4*2
    add a2, a2, t3
    sltu a6, a2, t3
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    li t3, 0
    add t0, t0, t3
    sltu a6, t0, t3
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    mv a6, t3
    add t3, t3, a6
    sltu a6, t3, a6
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    sltu a7, t1, a3
    sub t1, t1, a3
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a0
    sub t2, t2, a0
    or a7, a7, a6
    mv a3, a5
    mv a0, ra
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, a3
    sub a1, a1, a3
    or a7, a7, a6
    sltu a6, a2, a7
    sub a2, a2, a7
    sltu a7, a2, a0
    sub a2, a2, a0
    or a7, a7, a6
    li a3, 0
    sltu a6, t0, a7
    sub t0, t0, a7
    sltu a7, t0, a3
    sub t0, t0, a3
    or a7, a7, a6
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a3
    sub t3, t3, a3
    or a7, a7, a6
    mv ra, t0
    mv a4, t3
    mv t0, t6
    add t0, t0, a0
    sltu a7, t0, a0
    add t1, t1, a3
    sltu a6, t1, a3
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    mv t3, a5
    add t2, t2, t3
    sltu a6, t2, t3
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add a1, a1, a0
    sltu a6, a1, a0
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t3
    sltu a6, a2, t3
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    mv t3, ra
    add t3, t3, a0
    sltu a6, t3, a0
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv a0, a4
    add a0, a0, a3
    sltu a6, a0, a3
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    li a3, 0
    li a7, 1
    mv t6, a0
    mv a0, t4
    add a0, a0, a3
    sltu a6, a0, a3
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    mv a4, t3
    mv t3, t5
    add t3, t3, a3
    sltu a6, t3, a3
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv a5, a0
    mv t5, t3
    add t0, t0, a3
    sltu a6, t0, a3
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    xori a7, a7, 1
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a3
    sub t1, t1, a3
    or a7, a7, a6
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a3
    sub t2, t2, a3
    or a7, a7, a6
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, a3
    sub a1, a1, a3
    or a7, a7, a6
    li a3, 1
    sltu a6, a2, a7
    sub a2, a2, a7
    sltu a7, a2, a3
    sub a2, a2, a3
    or a7, a7, a6
    li a3, 0
    mv a0, a4
    mv t3, t6
    xori a7, a7, 1
    add a0, a0, a3
    sltu a6, a0, a3
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    xori a7, a7, 1
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a3
    sub t3, t3, a3
    or a7, a7, a6
    mv t4, a2
    mv a2, a5
    mv a4, a0
    mv a3, t5
reduce2:
    add a2, a2, t3
    sltu a7, a2, t3
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    add a4, a4, t3
    sltu a6, a4, t3
    add a4, a4, a7
    sltu a7, a4, a7
    or a7, a7, a6
    li a0, 0
    add t1, t1, a0
    sltu a6, t1, a0
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a0
    sltu a6, t2, a0
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add a1, a1, a0
    sltu a6, a1, a0
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    lw a0, 4*0(s1)
    addi s1, s1, 4*1
    sw t2, 16(a0)
    sw t1, 12(a0)
    sw t0, 8(a0)
    sw a3, 4(a0)
    sw a2, 0(a0)
    addi a0, a0, 20
    andi t1, t3, 1
    mv a2, t4
    mv a3, a4
    add a2, a2, t1
    sltu a6, a2, t1
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    sw a3, 8(a0)
    sw a2, 4(a0)
    sw a1, 0(a0)
    addi a0, a0, 12
    lw ra, 4*0(s1)
    addi s1, s1, 4*1
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_sqr64:
#if qingke_v3c
    zext.h a0, t0
#else
    li a6, 0x0000ffff
    and a0, t0, a6
#endif
    srli a1, t0, 16
    mv a2, a0
    mul a2, a1, a2
    mul a0, a0, a0
    mul a1, a1, a1
    srli a3, a2, 15
    slli a2, a2, 17
    add a0, a0, a2
    sltu a7, a0, a2
    add a1, a1, a3
    sltu a6, a1, a3
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    sltu a7, t0, t1
    sub t0, t0, t1
    sub t2, x0, a7
    xor t0, t0, t2
    sltu a7, t0, t2
    sub t0, t0, t2
#if qingke_v3c
	zext.h a2, t1
#else
    li a6, 0x0000ffff
    and a2, t1, a6
#endif
    srli a3, t1, 16
    mv t1, a2
    mul t1, t1, a3
    mul a2, a2, a2
    mul a3, a3, a3
    srli t2, t1, 15
    slli t1, t1, 17
    add a2, a2, t1
    sltu a7, a2, t1
    add a3, a3, t2
    sltu a6, a3, t2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    li t2, 0
    add a2, a2, a1
    sltu a7, a2, a1
    add a3, a3, t2
    sltu a6, a3, t2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    srli t1, t0, 16
#if qingke_v3c
	zext.h t0, t0
#else
    li a6, 0x0000ffff
    and t0, t0, a6
#endif
    mv a1, t0
    mul a1, t1, a1
    mul t0, t0, t0
    mul t1, t1, t1
    srli t2, a1, 15
    slli a1, a1, 17
    add t0, t0, a1
    sltu a7, t0, a1
    add t1, t1, t2
    sltu a6, t1, t2
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    mv a1, a2
    sltu a7, a1, t0
    sub a1, a1, t0
    sltu a6, a2, a7
    sub a2, a2, a7
    sltu a7, a2, t1
    sub a2, a2, t1
    or a7, a7, a6
    mv t1, a3
    li t2, 0
    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, t2
    sub a3, a3, t2
    or a7, a7, a6
    add a1, a1, a0
    sltu a7, a1, a0
    add a2, a2, t1
    sltu a6, a2, t1
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t2
    sltu a6, a3, t2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_sqr128:
    addi s1, s1, -4
    sw ra, 0(s1)
    mv a0, t0
    mv a1, t1
    sltu a7, a0, t2
    sub a0, a0, t2
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, t3
    sub a1, a1, t3
    or a7, a7, a6
    sub a2, x0, a7
    xor a0, a0, a2
    xor a1, a1, a2
    sltu a7, a0, a2
    sub a0, a0, a2
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, a2
    sub a1, a1, a2
    or a7, a7, a6
    mv t4, a0
    mv t5, a1
    mv t6, t2
    jal P256_sqr64
    mv t0, t6
    mv t1, t3
    mv t6, a0
    mv a4, a1
    mv a5, a2
    mv t3, a3
    jal P256_sqr64
    mv t0, a5
    add a0, a0, t0
    sltu a7, a0, t0
    add a1, a1, t3
    sltu a6, a1, t3
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t2
    sltu a6, a3, t2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv t3, a3
    mv a5, a0
    mv t0, t4
    mv t4, a1
    mv t1, t5
    mv t5, a2
    jal P256_sqr64
    mv t0, a5
    mv t1, t4
    mv t2, t5
    sltu a7, t0, a0
    sub t0, t0, a0
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a1
    sub t1, t1, a1
    or a7, a7, a6
    mv a0, t2
    mv a1, t3
    sltu a6, a0, a7
    sub a0, a0, a7
    sltu a7, a0, a2
    sub a0, a0, a2
    or a7, a7, a6
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, a3
    sub a1, a1, a3
    or a7, a7, a6
    li a2, 0
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a2
    sub t2, t2, a2
    or a7, a7, a6
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a2
    sub t3, t3, a2
    or a7, a7, a6
    mv a2, t6
    add a2, a2, t0
    sltu a7, a2, t0
    mv a3, a4
    add a3, a3, t1
    sltu a6, a3, t1
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv t0, a5
    add t0, t0, a0
    sltu a6, t0, a0
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    mv t1, t4
    add t1, t1, a1
    sltu a6, t1, a1
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    li a0, 0
    add t2, t2, a0
    sltu a6, t2, a0
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a0
    sltu a6, t3, a0
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv a0, t6
    mv a1, a4
    lw ra, 0(s1)
    addi s1, s1, 4
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_sqrmod:
    addi s1, s1, -76
    sw ra, 72(s1)
    sw a0, 68(s1)
    sw a1, 4*0(s1)
    lw t0, 0(a1)
    lw t1, 4(a1)
    lw t2, 8(a1)
    lw t3, 12(a1)
    addi a1, a1, 16
    jal P256_sqr128
    addi s1, s1, -4*4
    sw t3, 4*3(s1)
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
    addi t0, s1, 20
    sw a3, 4*3(t0)
    sw a2, 4*2(t0)
    sw a1, 4*1(t0)
    sw a0, 4*0(t0)
    addi t0, t0, 16
    lw t0, 16(s1)
    li a6, 16
    add t0, t0, a6
    sltu a7, t0, a6
    lw t1, 4(t0)
    lw t2, 8(t0)
    lw t3, 12(t0)
    lw t0, 0(t0)
    jal P256_sqr128
    mv t4, t0
    mv t5, t1
    mv t6, t2
    mv a4, t3
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    addi s1, s1, 4*4
    add a0, a0, t0
    sltu a7, a0, t0
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv t0, t4
    mv t1, t5
    mv t2, t6
    mv t3, a4
    mv t4, a0
    li a0, 0
    add t0, t0, a0
    sltu a6, t0, a0
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    add t1, t1, a0
    sltu a6, t1, a0
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a0
    sltu a6, t2, a0
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a0
    sltu a6, t3, a0
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv a0, t4
    addi s1, s1, -4*8
    sw t3, 4*7(s1)
    sw t2, 4*6(s1)
    sw t1, 4*5(s1)
    sw t0, 4*4(s1)
    sw a3, 4*3(s1)
    sw a2, 4*2(s1)
    sw a1, 4*1(s1)
    sw a0, 4*0(s1)
    lw t0, 32(s1)
    lw a0, 0(t0)
    lw a1, 4(t0)
    lw a2, 8(t0)
    lw a3, 12(t0)
    lw t1, 20(t0)
    lw t2, 24(t0)
    lw t3, 28(t0)
    lw t0, 16(t0)
    sltu a7, t0, a0
    sub t0, t0, a0
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a1
    sub t1, t1, a1
    or a7, a7, a6
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a2
    sub t2, t2, a2
    or a7, a7, a6
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a3
    sub t3, t3, a3
    or a7, a7, a6
    sub a0, x0, a7
    xor t0, t0, a0
    xor t1, t1, a0
    xor t2, t2, a0
    xor t3, t3, a0
    sltu a7, t0, a0
    sub t0, t0, a0
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a0
    sub t1, t1, a0
    or a7, a7, a6
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a0
    sub t2, t2, a0
    or a7, a7, a6
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a0
    sub t3, t3, a0
    or a7, a7, a6
    jal P256_sqr128
    not a0, a0
    not a1, a1
    not a2, a2
    not a3, a3
    not t4, t0
    not t5, t1
	not t6, t2
    not a4, t3
    li a7, 1
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    addi s1, s1, 4*4
    add a0, a0, t0
    sltu a6, a0, t0
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv a5, t0
    addi t0, s1, 36
    sw a3, 12(t0)
    sw a2, 8(t0)
    sw a1, 4(t0)
    sw a0, 0(t0)
    mv t0, a5
    mv a0, t4
    add a0, a0, t0
    sltu a6, a0, t0
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    mv t4, a0
    mv a1, t5
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    mv t5, a1
    mv a2, t6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    mv t6, a2
    mv a3, a4
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    mv a4, a3
    mv a0, a7
    li a7, 0
    mv a5, a0
    addi a0, s1, 20
    lw a1, 4(a0)
    lw a2, 8(a0)
    lw a3, 12(a0)
    lw t0, 16(a0)
    lw t1, 20(a0)
    lw t2, 24(a0)
    lw t3, 28(a0)
    lw a0, 0(a0)
    add a0, a0, t0
    sltu a7, a0, t0
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t3
    sltu a6, a3, t3
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    addi t0, s1, 36
    sw a3, 12(t0)
    sw a2, 8(t0)
    sw a1, 4(t0)
    sw a0, 0(t0)
    addi t0, t0, 16
    mv a0, s1
    lw t0, 0(a0)
    lw t1, 4(a0)
    lw t2, 8(a0)
    lw t3, 12(a0)
    addi a0, a0, 16
    mv a1, t4
    add t0, t0, a1
    sltu a6, t0, a1
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    mv a1, t5
    add t1, t1, a1
    sltu a6, t1, a1
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    mv a1, t6
    add t2, t2, a1
    sltu a6, t2, a1
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    mv a1, a4
    add t3, t3, a1
    sltu a6, t3, a1
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    addi a0, s1, 52
    sw t3, 12(a0)
    sw t2, 8(a0)
    sw t1, 4(a0)
    sw t0, 0(a0)
    addi a0, a0, 16
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    addi s1, s1, 4*4
    mv a1, a5
    addi a2, x0, -1
    add a1, a1, a2
    sltu a6, a1, a2
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    srai a2, a1, 3
    andi a7, a2, 1
    srai a2, a2, 1
    add t0, t0, a1
    sltu a7, t0, a1
    add t1, t1, a2
    sltu a6, t1, a2
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, a2
    sltu a6, t2, a2
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    add t3, t3, a2
    sltu a6, t3, a2
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    sw t3, 12(a0)
    sw t2, 8(a0)
    sw t1, 4(a0)
    sw t0, 0(a0)
    addi a0, a0, 16
    addi s1, s1, 4
    j reduce
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_addmod:
    addi s1, s1, -4*2
    sw ra, 4*1(s1)
    sw a0, 4*0(s1)
    lw a0, 0(a1)
    lw a3, 4(a1)
    lw t0, 8(a1)
    addi a1, a1, 12
    lw t1, 0(a2)
    lw t2, 4(a2)
    lw t3, 8(a2)
    addi a2, a2, 12
    add a0, a0, t1
    sltu a7, a0, t1
    add a3, a3, t2
    sltu a6, a3, t2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    add t0, t0, t3
    sltu a6, t0, t3
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    mv t4, a0
    mv t5, a3
    mv t6, t0
    lw t1, 0(a1)
    lw t2, 4(a1)
    addi a1, a1, 8
    lw a3, 0(a2)
    lw t0, 4(a2)
    addi a2, a2, 8
    add t1, t1, a3
    sltu a6, t1, a3
    add t1, t1, a7
    sltu a7, t1, a7
    or a7, a7, a6
    add t2, t2, t0
    sltu a6, t2, t0
    add t2, t2, a7
    sltu a7, t2, a7
    or a7, a7, a6
    lw t0, 8(a1)
    lw a3, 4(a1)
    lw a1, 0(a1)
    lw t3, 8(a2)
    lw a0, 0(a2)
    lw a2, 4(a2)
    add a1, a1, a0
    sltu a6, a1, a0
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a3, a3, a2
    sltu a6, a3, a2
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    add t0, t0, t3
    sltu a6, t0, t3
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    mv t3, a7
    li a0, 0
    li a7, 1
    mv a2, t4
    mv t4, t3
    mv t3, t5
    mv t5, t0
    mv t0, t6
    li a6, 0
    add a2, a2, a7
    sltu a7, a2, a7
    mv t6, a2
    add t3, t3, a7
    sltu a7, t3, a7
    or a7, a7, a6
    mv a4, t3
    add t0, t0, a7
    sltu a7, t0, a7
    or a7, a7, a6
    xori a7, a7, 1
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a0
    sub t1, t1, a0
    or a7, a7, a6
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, a0
    sub t2, t2, a0
    or a7, a7, a6
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, a0
    sub a1, a1, a0
    or a7, a7, a6
    addi a0, x0, 1
    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, a0
    sub a3, a3, a0
    or a7, a7, a6
    mv a0, x0
    mv a2, t5
    xori a7, a7, 1
    add a2, a2, a0
    sltu a6, a2, a0
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    mv t3, t4
    xori a7, a7, 1
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, a0
    sub t3, t3, a0
    or a7, a7, a6
    mv t4, a3
    mv a3, a4
    mv a4, a2
    mv a2, t6
    j reduce2
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_submod:
    addi s1, s1, -4*2
    sw ra, 4*1(s1)
    sw a0, 4*0(s1)
    lw a0, 0(a1)
    lw a3, 4(a1)
    lw t0, 8(a1)
    addi a1, a1, 12
    lw t1, 0(a2)
    lw t2, 4(a2)
    lw t3, 8(a2)
    addi a2, a2, 12
    sltu a7, a0, t1
    sub a0, a0, t1
    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, t2
    sub a3, a3, t2
    or a7, a7, a6
    sltu a6, t0, a7
    sub t0, t0, a7
    sltu a7, t0, t3
    sub t0, t0, t3
    or a7, a7, a6
    mv t4, a0
    mv t5, a3
    mv t6, t0
    lw t1, 0(a1)
    lw t2, 4(a1)
    addi a1, a1, 8
    lw a3, 0(a2)
    lw t0, 4(a2)
    addi a2, a2, 8
    sltu a6, t1, a7
    sub t1, t1, a7
    sltu a7, t1, a3
    sub t1, t1, a3
    or a7, a7, a6
    sltu a6, t2, a7
    sub t2, t2, a7
    sltu a7, t2, t0
    sub t2, t2, t0
    or a7, a7, a6
    lw t0, 8(a1)
    lw a3, 4(a1)
    lw a1, 0(a1)
    lw a0, 0(a2)
    lw t3, 8(a2)
    lw a2, 4(a2)
    sltu a6, a1, a7
    sub a1, a1, a7
    sltu a7, a1, a0
    sub a1, a1, a0
    or a7, a7, a6
    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, a2
    sub a3, a3, a2
    or a7, a7, a6
    sltu a6, t0, a7
    sub t0, t0, a7
    sltu a7, t0, t3
    sub t0, t0, t3
    or a7, a7, a6
    sub t3, x0, a7
    mv a7, x0
    mv a2, t4
    mv t4, a3
    mv a4, t0
    mv a3, t5
    mv t0, t6
    j reduce2
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_load_1:
    addi a1, zero, 1
    sw a1, 0(a0)
    addi a1, zero, 0
    sw zero, 4(a0)
    sw zero, 8(a0)
    sw zero, 12(a0)
    sw zero, 16(a0)
    sw zero, 20(a0)
    sw zero, 24(a0)
    sw zero, 28(a0)
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_to_montgomery:
    addi s1, s1, -20
    sw ra, 16(s1)
    sw t3, 12(s1)
    sw t2, 8(s1)
    sw t1, 4(s1)
    sw t0, 0(s1)
    la a2, P256_R2_mod_p
    jal P256_mulmod
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    lw ra, 4*4(s1)
    addi s1, s1, 20
    ret
    .endfunc

    .align 2
P256_R2_mod_p:
    .word 3
    .word 0
    .word 0xffffffff
    .word 0xfffffffb
    .word 0xfffffffe
    .word 0xffffffff
    .word 0xfffffffd
    .word 4

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_from_montgomery:
    addi s1, s1, -20
    sw ra, 16(s1)
    sw t3, 12(s1)
    sw t2, 8(s1)
    sw t1, 4(s1)
    sw t0, 0(s1)
	li a2, 1
	li a3, 0
    addi s1, s1, -4*8
    sw zero, 4*7(s1)
    sw zero, 4*6(s1)
    sw zero, 4*5(s1)
    sw zero, 4*4(s1)
    sw zero, 4*3(s1)
    sw zero, 4*2(s1)
    sw zero, 4*1(s1)
    sw a2, 4*0(s1)
    mv a2, s1
    jal P256_mulmod
    addi s1, s1, 32
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    lw ra, 4*4(s1)
    addi s1, s1, 20
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_point_is_on_curve:
    addi s1, s1, -4*2
    sw ra, 4*1(s1)
    sw a0, 4*0(s1)
    la a2, P256_point_is_on_curve_program
    jal P256_interpreter
    lw a0, 0(s1)
    addi a0, a0, 64
    la a1, P256_b_mont
    jal P256_greater_or_equal_than
    beqz a0, 0f
    la a0, P256_b_mont
    lw a1, 0(s1)
    addi a1, a1, 64
    jal P256_greater_or_equal_than
0:
    lw a1, 4*0(s1)
    lw ra, 4*1(s1)
    addi s1, s1, 4*2
    ret
    .endfunc

    .align 2
P256_b_mont:
    .word 0x29c4bddf
    .word 0xd89cdf62
    .word 0x78843090
    .word 0xacf005cd
    .word 0xf7212ed6
    .word 0xe5a220ab
    .word 0x04874834
    .word 0xdc30061d

P256_point_is_on_curve_program:
    .short 0x2040
    .short 0x2130
    .short 0x1113
    .short 0x4113
    .short 0x4113
    .short 0x4113
    .short 0x4501
    .short 0x0000

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_greater_or_equal_than:
    addi s1, s1, -4*1
    sw t0, 4*0(s1)
    addi a2, x0, 8
    addi a7, x0, 0
0:
    lw a3, 0(a0)
    addi a0, a0, 4
    lw t0, 0(a1)
    addi a1, a1, 4

    sltu a6, a3, a7
    sub a3, a3, a7
    sltu a7, a3, t0
    sub a3, a3, t0
    or a7, a7, a6

    addi a2, a2, -1
    bnez a2, 0b
    xori a0, a7, 1
    lw t0, 4*0(s1)
    addi s1, s1, 4*1
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_negate_mod_m_if:
    addi s1, s1, -4*4
    sw t3, 4*3(s1)
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
    addi t4, x0, -1
    xori t0, a2, 1
    addi a7, x0, 0
    addi t2, x0, 8
0:
    lw t1, 0(a1)
    addi a1, a1, 4
    lw t3, 0(a3)
    addi a3, a3, 4
    sltu a6, t3, a7
    sub t3, t3, a7
    sltu a7, t3, t1
    sub t3, t3, t1
    or a7, a7, a6
    mul t3, a2, t3
    mul t1, t0, t1
    add t3, t3, t1
    sw t3, 0(a0)
    addi a0, a0, 4
    addi t2, t2, -1
    bnez t2, 0b
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    addi s1, s1, 4*4
    ret
    .endfunc

#if qingke_v3c

#else

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_copy32:
    lw a6, 0(a1)
    sw a6, 0(a0)
    lw a6, 4(a1)
    sw a6, 4(a0)
    lw a6, 8(a1)
    sw a6, 8(a0)
    lw a6, 12(a1)
    sw a6, 12(a0)
    lw a6, 16(a1)
    sw a6, 16(a0)
    lw a6, 20(a1)
    sw a6, 20(a0)
    lw a6, 24(a1)
    sw a6, 24(a0)
    lw a6, 28(a1)
    sw a6, 28(a0)
    addi a0, a0, 32
    addi a1, a1, 32
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_copy32_unaligned:
    lb a6, 0(a1)
    sb a6, 0(a0)
    lb a6, 1(a1)
    sb a6, 1(a0)
    lb a6, 2(a1)
    sb a6, 2(a0)
    lb a6, 3(a1)
    sb a6, 3(a0)
    lb a6, 4(a1)
    sb a6, 4(a0)
    lb a6, 5(a1)
    sb a6, 5(a0)
    lb a6, 6(a1)
    sb a6, 6(a0)
    lb a6, 7(a1)
    sb a6, 7(a0)
    lb a6, 8(a1)
    sb a6, 8(a0)
    lb a6, 9(a1)
    sb a6, 9(a0)
    lb a6, 10(a1)
    sb a6, 10(a0)
    lb a6, 11(a1)
    sb a6, 11(a0)
    lb a6, 12(a1)
    sb a6, 12(a0)
    lb a6, 13(a1)
    sb a6, 13(a0)
    lb a6, 14(a1)
    sb a6, 14(a0)
    lb a6, 15(a1)
    sb a6, 15(a0)
    lb a6, 16(a1)
    sb a6, 16(a0)
    lb a6, 17(a1)
    sb a6, 17(a0)
    lb a6, 18(a1)
    sb a6, 18(a0)
    lb a6, 19(a1)
    sb a6, 19(a0)
    lb a6, 20(a1)
    sb a6, 20(a0)
    lb a6, 21(a1)
    sb a6, 21(a0)
    lb a6, 22(a1)
    sb a6, 22(a0)
    lb a6, 23(a1)
    sb a6, 23(a0)
    lb a6, 24(a1)
    sb a6, 24(a0)
    lb a6, 25(a1)
    sb a6, 25(a0)
    lb a6, 26(a1)
    sb a6, 26(a0)
    lb a6, 27(a1)
    sb a6, 27(a0)
    lb a6, 28(a1)
    sb a6, 28(a0)
    lb a6, 29(a1)
    sb a6, 29(a0)
    lb a6, 30(a1)
    sb a6, 30(a0)
    lb a6, 31(a1)
    sb a6, 31(a0)
    addi a0, a0, 32
    addi a1, a1, 32
    ret
    .endfunc

#endif

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_select:
    addi s1, s1, -4*6
    sw ra, 5*4(s1)
    sw t3, 4*4(s1)
    sw t2, 4*3(s1)
    sw t1, 4*2(s1)
    sw t0, 4*1(s1)
    sw a2, 4*0(s1)
    addi t2, x0, 4
0:
    addi s1, s1, -4*2
    sw t2, 1*4(s1)
    sw a0, 0*4(s1)
    addi t3, x0, 0
    addi t4, x0, 0
    addi t5, x0, 0
    addi t6, x0, 0
    addi a4, x0, 0
    addi a5, x0, 0
    addi ra, x0, 0
1:
    lw a0, 8(s1)
    xor a0, a0, t3
    srli a7, a0, 30
    ori a7, a7, 1
    beqz a0, 2f
    andi a7, a7, 2
2:
    mv a0, a7
    lw a2, 0(a1)
    lw a3, 4(a1)
    lw t0, 8(a1)
    addi a1, a1, 12
    mul a2, a0, a2
    mul a3, a0, a3
    mul t0, a0, t0
    add t4, t4, a2
    add t5, t5, a3
    add t6, t6, t0
    lw a2, 0(a1)
    lw a3, 4(a1)
    lw t0, 8(a1)
    addi a1, a1, 12
    mul a2, a0, a2
    mul a3, a0, a3
    mul t0, a0, t0
    add a4, a4, a2
    add a5, a5, a3
    add ra, ra, t0
    addi a1, a1, 72
    addi t3, t3, 1
    addi a7, t3, -8
    bnez a7, 1b
    lw a0, 4*0(s1)
    lw t2, 4*1(s1)
    addi s1, s1, 4*2
    mv a2, t4
    mv a3, t5
    mv t0, t6
    sw t0, 8(a0)
    sw a3, 4(a0)
    sw a2, 0(a0)
    addi a0, a0, 4*3
    mv a2, a4
    mv a3, a5
    mv t0, ra
    sw t0, 8(a0)
    sw a3, 4(a0)
    sw a2, 0(a0)
    addi a0, a0, 4*3
    addi a1, a1, -744
    addi t2, t2, -1
    bnez t2, 0b
    lw a0, 4*0(s1)
    lw t0, 4*1(s1)
    lw t1, 4*2(s1)
    lw t2, 4*3(s1)
    lw t3, 4*4(s1)
    lw ra, 4*5(s1)
    addi s1, s1, 4*6
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_double_j:
    la a2, P256_double_j_prog
    j P256_interpreter
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_add_j:
    la a2, P256_add_j_prog
    j P256_interpreter
    .endfunc

.align 2
P256_add_j_prog:
    .short 0x2080
    .short 0x1330
    .short 0x1080
    .short 0x1440
    .short 0x2150
    .short 0x1061
    .short 0x1151
    .short 0x1171
    .short 0x4330
    .short 0x2230
    .short 0x1553
    .short 0x1585
    .short 0x1332
    .short 0x4441
    .short 0x1002
    .short 0x2240
    .short 0x1113
    .short 0x4323
    .short 0x3200
    .short 0x4332
    .short 0x4203
    .short 0x1242
    .short 0x4421
    .short 0x0000

    .align 2
P256_double_j_prog:
    .short 0x2080
    .short 0x1578
    .short 0x3160
    .short 0x4060
    .short 0x1001
    .short 0x5100
    .short 0x3001
    .short 0x2100
    .short 0x2470
    .short 0x2240
    .short 0x1464
    .short 0x3344
    .short 0x4313
    .short 0x4143
    .short 0x1001
    .short 0x4402
    .short 0x0000

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_div2mod:
    mv t5, a0
    mv t3, a1
    lw a0, 0(t3)
    lw a1, 4(t3)
    lw a2, 8(t3)
    lw a3, 12(t3)
    addi t3, t3, 16
    slli t2, a0, 31
    srai t1, t2, 31
    srli t2, t2, 31
    addi t0, x0, 0
    add a0, a0, t1
    sltu a7, a0, t1
    add a1, a1, t1
    sltu a6, a1, t1
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t1
    sltu a6, a2, t1
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t0
    sltu a6, a3, t0
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    addi s1, s1, -4*4
    sw a3, 4*3(s1)
    sw a2, 4*2(s1)
    sw a1, 4*1(s1)
    sw a0, 4*0(s1)
    lw a0, 0(t3)
    lw a1, 4(t3)
    lw a2, 8(t3)
    lw a3, 12(t3)
    addi t3, t3, 16
    add a0, a0, t0
    sltu a6, a0, t0
    add a0, a0, a7
    sltu a7, a0, a7
    or a7, a7, a6
    add a1, a1, t0
    sltu a6, a1, t0
    add a1, a1, a7
    sltu a7, a1, a7
    or a7, a7, a6
    add a2, a2, t2
    sltu a6, a2, t2
    add a2, a2, a7
    sltu a7, a2, a7
    or a7, a7, a6
    add a3, a3, t1
    sltu a6, a3, t1
    add a3, a3, a7
    sltu a7, a3, a7
    or a7, a7, a6
    slli t3, a7, 31
    srli t2, a3, 1
    or t3, t3, t2
    slli t2, a3, 31
    srli t1, a2, 1
    or t2, t2, t1
    slli t1, a2, 31
    srli t0, a1, 1
    or t1, t1, t0
    slli t0, a1, 31
    srli a3, a0, 1
    or t0, t0, a3
    slli a3, a0, 31
    mv a0, t5
    sw t3, 28(a0)
    sw t2, 24(a0)
    sw t1, 20(a0)
    sw t0, 16(a0)
    addi a0, a0, 32
    mv t3, a3
    lw a0, 4*0(s1)
    lw a1, 4*1(s1)
    lw a2, 4*2(s1)
    lw a3, 4*3(s1)
    addi s1, s1, 16
    srli t2, a3, 1
    or t3, t3, t2
    slli t2, a3, 31
    srli t1, a2, 1
    or t2, t2, t1
    slli t1, a2, 31
    srli t0, a1, 1
    or t1, t1, t0
    slli t0, a1, 31
    srli a3, a0, 1
    or t0, t0, a3
    mv a0, t5
    sw t3, 12(a0)
    sw t2, 8(a0)
    sw t1, 4(a0)
    sw t0, 0(a0)
    addi a0, a0, 16
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_interpreter:
    addi s1, s1, -20
    sw ra, 4*4(s1)
    sw t3, 4*3(s1)
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
    addi s1, s1, -96
    addi a3, x0, 32
    mv t0, a1
    add t1, a1, a3
    add t2, t1, a3
    sltu a7, t2, a3
    addi s1, s1, -4*3
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
    mv t0, a0
    add t1, a0, a3
    add t2, t1, a3
    addi s1, s1, -4*3
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
    addi t0, s1, 24
    add t1, t0, a3
    add t2, t1, a3
    addi s1, s1, -4*3
    sw t2, 4*2(s1)
    sw t1, 4*1(s1)
    sw t0, 4*0(s1)
0:
    addi t0, x0, 0x3c
    mv t1, s1
    lh a3, 0(a2)
    addi a2, a2, 2
    addi s1, s1, -4
    sw a2, 4*0(s1)
    slli a2, a3, 2
    and a2, a2, t0
    add a2, a2, t1
    lw a2, 0(a2)
    srli a1, a3, 2
    and a1, a1, t0
    add a1, a1, t1
    lw a1, 0(a1)
    srli a0, a3, 6
    and a0, a0, t0
    add a0, a0, t1
    lw a0, 0(a0)
    la t1, P256_functions
    addi t1, t1, -4
    srli t2, a3, 10
    and t2, t2, t0
    beqz t2, 1f
    add t2, t2, t1
    lw t2, 0(t2)
    jalr ra, 0(t2)
    lw a2, 4*0(s1)
    addi s1, s1, 4
    j 0b
1:
    addi s1, s1, 136
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    lw ra, 4*4(s1)
    addi s1, s1, 4*5
    ret
    .endfunc

    .align 2
P256_functions:
    .word P256_mulmod
    .word P256_sqrmod
    .word P256_addmod
    .word P256_submod
    .word P256_div2mod

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_sqrmod_many_and_mulmod:
    addi s1, s1, -4*3
    sw ra, 4*2(s1)
    sw a2, 4*1(s1)
    sw a0, 4*0(s1)
    beqz a1, 1f
0:
    addi s1, s1, -4*1
    sw a1, 4*0(s1)
    lw a0, 4(s1)
    mv a1, a0
    jal P256_sqrmod
    lw a1, 4*0(s1)
    addi s1, s1, 4*1
    addi a1, a1, -1
    bnez a1, 0b
1:
    lw a0, 4*0(s1)
    lw a1, 4*1(s1)
    addi s1, s1, 4*2
    mv a2, a0
    jal P256_mulmod
    lw ra, 4*0(s1)
    addi s1, s1, 4*1
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_modinv:
    addi s1, s1, -4*2
    sw ra, 4*1(s1)
    sw a0, 4*0(s1)
    lw t3, 28(a0)
    lw t2, 24(a0)
    lw t1, 20(a0)
    lw t0, 16(a0)
    lw a3, 12(a0)
    lw a2, 8(a0)
    lw a1, 4(a0)
    lw a0, 0(a0)
    addi s1, s1, -4*8
    sw t3, 28(s1)
    sw t2, 24(s1)
    sw t1, 20(s1)
    sw t0, 16(s1)
    sw a3, 12(s1)
    sw a2, 8(s1)
    sw a1, 4(s1)
    sw a0, 0(s1)
    lw a0, 32(s1)
    addi a1, x0, 1
    mv a2, s1
    jal P256_sqrmod_many_and_mulmod
    lw a0, 32(s1)
    lw t3, 28(a0)
    lw t2, 24(a0)
    lw t1, 20(a0)
    lw t0, 16(a0)
    lw a3, 12(a0)
    lw a2, 8(a0)
    lw a1, 4(a0)
    lw a0, 0(a0)
    addi s1, s1, -4*8
    sw t3, 28(s1)
    sw t2, 24(s1)
    sw t1, 20(s1)
    sw t0, 16(s1)
    sw a3, 12(s1)
    sw a2, 8(s1)
    sw a1, 4(s1)
    sw a0, 0(s1)
    lw a0, 64(s1)
    mv a1, a0
    jal P256_sqrmod
    lw a0, 64(s1)
    mv a1, a0
    jal P256_sqrmod
    lw a0, 64(s1)
    lw t3, 28(a0)
    lw t2, 24(a0)
    lw t1, 20(a0)
    lw t0, 16(a0)
    lw a3, 12(a0)
    lw a2, 8(a0)
    lw a1, 4(a0)
    lw a0, 0(a0)
    addi s1, s1, -4*8
    sw t3, 28(s1)
    sw t2, 24(s1)
    sw t1, 20(s1)
    sw t0, 16(s1)
    sw a3, 12(s1)
    sw a2, 8(s1)
    sw a1, 4(s1)
    sw a0, 0(s1)
    lw a0, 96(s1)
    mv a1, s1
    addi a2, s1, 32
    jal P256_mulmod
    addi a0, s1, 32
    lw a1, 96(s1)
#if qingke_v3c
	addi a6, a1, 32
	mcpy a6, a1, a0
#else
    jal P256_copy32
#endif
    lw t3, 96(s1)
    addi t0, x0, 0
0:
    la a2, P256_invtbl
    add a0, a2, t0
    lb a0, 0(a0)
    addi a2, a2, 1
    add t1, a2, t0
    lbu t1, 0(t1)
    slli t2, a0, 2
    bgez t2, 1f
    addi s1, s1, -32
    mv a0, s1
    mv a1, t3
#if qingke_v3c
	addi a6, a1, 32
	mcpy a6, a1, a0
#else
    jal P256_copy32
#endif
1:
    mv a0, t3
    addi a1, x0, 255
    and a1, a1, t2
    mv a2, t1
    add a2, a2, s1
    addi s1, s1, -4*2
    sw t3, 4*1(s1)
    sw t0, 4*0(s1)
    jal P256_sqrmod_many_and_mulmod
    lw t0, 4*0(s1)
    lw t3, 4*1(s1)
    addi s1, s1, 4*2
    addi t0, t0, 2
    addi a7, x0, 22
    bne a7, t0, 0b
    lw ra, 196(s1)
    addi s1, s1, 200
    ret
    .endfunc

.align 1
P256_invtbl:
    .byte ((8-4)>>2)
    .byte 32
    .byte ((16-8)>>2)+128
    .byte 0
    .byte (16>>2)+128
    .byte 0
    .byte (32>>2)+128
    .byte 5*32
    .byte (192-64)>>2
    .byte 0
    .byte (224-192)>>2
    .byte 0
    .byte (240-224)>>2
    .byte 32
    .byte (248-240)>>2
    .byte 64
    .byte (252-248)>>2
    .byte 128
    .byte (256-252)>>2
    .byte 96
    .byte 0
    .byte 5*32

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_jacobian_to_affine:
    addi s1, s1, -4*6
    sw ra, 4*5(s1)
    sw t3, 4*4(s1)
    sw t2, 4*3(s1)
    sw t1, 4*2(s1)
    sw t0, 4*1(s1)
    sw a0, 4*0(s1)
    addi a0, a0, 64
    lw t3, 4*7(a0)
    lw t2, 4*6(a0)
    lw t1, 4*5(a0)
    lw t0, 4*4(a0)
    lw a3, 4*3(a0)
    lw a2, 4*2(a0)
    lw a1, 4*1(a0)
    lw a0, 4*0(a0)
    addi s1, s1, -4*8
    sw t3, 4*7(s1)
    sw t2, 4*6(s1)
    sw t1, 4*5(s1)
    sw t0, 4*4(s1)
    sw a3, 4*3(s1)
    sw a2, 4*2(s1)
    sw a1, 4*1(s1)
    sw a0, 4*0(s1)
    mv a0, s1
    jal P256_modinv
    mv a1, s1
    addi s1, s1, -32
    mv a0, s1
    jal P256_sqrmod
    addi a1, s1, 32
    mv a2, s1
    mv a0, a1
    jal P256_mulmod
    mv a1, s1
    lw a0, 64(s1)
    mv a2, a0
    jal P256_mulmod
    addi a1, s1, 32
    lw a0, 64(s1)
    addi a0, a0, 32
    mv a2, a0
    jal P256_mulmod
    addi s1, s1, 68
    lw t0, 4*0(s1)
    lw t1, 4*1(s1)
    lw t2, 4*2(s1)
    lw t3, 4*3(s1)
    lw ra, 4*4(s1)
    addi s1, s1, 4*5
    ret
    .endfunc

.section    .p256_ecdh,"ax",@progbits
.align 2
.func
P256_abs_int:
	bgez a0, 0f
    sub a0, zero, a0
0:
    ret
    .endfunc

.section    .p256_ecdh.P256_pointmult,"ax",@progbits
.align 2
.func
P256_pointmult:
    addi sp, sp, -4*14
    sw t0, 4*4(sp)
    sw s1, 4*12(sp)
	la t0, P256_ecdh_memory
	lw s1, 0(t0)
	bnez s1, HAS_P256_ECDH_MEMORY
	li a0, 0
    j NO_P256_ECDH_MEMORY
HAS_P256_ECDH_MEMORY:
	sw a7, 4*11(sp)
    sw a6, 4*10(sp)
    sw a5, 4*9(sp)
    sw ra, 4*8(sp)
    sw t3, 4*7(sp)
    sw t2, 4*6(sp)
    sw t1, 4*5(sp)
    sw a4, 4*3(sp)
    sw t6, 4*2(sp)
    sw t5, 4*1(sp)
    sw t4, 4*0(sp)
    addi s1, s1, -4*2
    sw a1, 4*1(s1)
    sw a0, 4*0(s1)
    addi s1, s1, -256
    slli t2, a3, 16
    addi a0, s1, 32
    mv a1, a2
#if qingke_v3c
	addi a6, a1, 32
	mcpy a6, a1, a0
#else
    jal P256_copy32_unaligned
#endif
    mv a0, s1
    jal P256_load_1
    addi a0, s1, 32
    mv a1, s1
    jal P256_greater_or_equal_than
    bnez a0, 1f
0:
    addi s1, s1, 264
    j 10f
1:
    addi a0, s1, 32
    la a1, P256_order
    jal P256_greater_or_equal_than
    bnez a0, 0b
    mv a0, s1
    addi a1, s1, 32
    lw a2, 0(a1)
    andi a2, a2, 1
    xori a2, a2, 1
    add t2, t2, a2
    la a3, P256_order
    jal P256_negate_mod_m_if
    addi a1, s1, 96
    lw a0, 0(s1)
    slli a0, a0, 28
    srli a0, a0, 28
    addi a2, x0, 1
    mv t0, s1
    addi t1, x0, 1
2:
    srli a3, a2, 1
    add a3, a3, t0
    lb a3, 0(a3)
    slli t3, a2, 31
    srli t3, t3, 29
    srl a3, a3, t3
    slli a3, a3, 28
    srli a3, a3, 28
    addi t3, x0, 1
    and t3, t3, a3
    xor t3, t3, t1
    slli t3, t3, 4
    sub a0, a0, t3
    sb a0, 0(a1)
    addi a1, a1, 1
    or a3, a3, t1
    mv a0, a3
    addi a2, a2, 1
    addi a7, x0, 64
    bne a2, a7, 2b
    sb a0, 0(a1)
    lw a1, 260(s1)
    addi s1, s1, -768
    mv a0, s1
#if qingke_v3c
	addi a6, a1, 64
	mcpy a6, a1, a0
#else
    jal P256_copy32_unaligned
    jal P256_copy32_unaligned
#endif
    mv a0, s1
    la a1, P256_p
    jal P256_greater_or_equal_than
    addi a0, a0, -1
    bnez a0, 4f
3:
    addi s1, s1, 768
    j 0b
4:
    addi a0, s1, 32
    la a1, P256_p
    jal P256_greater_or_equal_than
    bnez a0, 3b
    mv a0, s1
    mv a1, s1
    jal P256_to_montgomery
    addi a0, s1, 32
    addi a1, s1, 32
    jal P256_to_montgomery
    mv a0, s1
    jal P256_point_is_on_curve
    beqz a0, 3b
    addi a0, s1, 64
    jal P256_load_1
    mv a1, a0
    jal P256_to_montgomery
    addi a0, s1, 7*96
    mv a1, s1
    jal P256_double_j
    addi t0, s1, 96
    addi t1, x0, 7
5:
    mv a0, t0
    addi a1, s1, 672
#if qingke_v3c
	addi a6, a1, 96
	mcpy a6, a1, a0
#else
    jal P256_copy32
    jal P256_copy32
    jal P256_copy32
#endif
    mv a0, t0
    mv a1, a0
    addi a1, a1, -96
    jal P256_add_j
    addi t0, t0, 96
    addi t1, t1, -1
    bne t1, x0, 5b
    addi t3, s1, 928
    addi t3, t3, -1
    lb a0, 0(t3)
    addi t3, t3, -1
    jal P256_abs_int
    srli a2, a0, 1
    addi a0, s1, 768
    mv a1, s1
    jal P256_select
    addi t1, s1, 864
6:
    li t0, 4
7:
    addi a0, s1, 768
    mv a1, a0
    jal P256_double_j
    addi t0, t0, -1
    bnez t0, 7b
    lb a0, 0(t3)
    addi t3, t3, -1
    srli t0, a0, 31
    jal P256_abs_int
    srli a2, a0, 1
    addi a0, s1, 928
    mv a1, s1
    jal P256_select
    addi a0, s1, 960
    mv a1, a0
    mv a2, t0
    la a3, P256_p
    jal P256_negate_mod_m_if
    bge t3, t1, 8f
    addi a0, s1, 672
    addi a1, s1, 768
    jal P256_double_j
8:
    addi a0, s1, 768
    addi a1, s1, 928
    jal P256_add_j
    bge t3, t1, 6b
    mv a0, s1
    jal P256_load_1
    addi a0, s1, (768 + 64)
    mv a1, s1
    jal P256_greater_or_equal_than
    addi a2, a0, 6
    addi a0, s1, 928
    addi a1, s1, 96
    jal P256_select
    addi s1, s1, 928
    mv a0, s1
    jal P256_jacobian_to_affine
    mv a0, s1
    mv a1, s1
    jal P256_from_montgomery
    addi a0, s1, 32
    addi a1, s1, 32
    jal P256_from_montgomery
    addi a0, s1, 32
    addi a1, s1, 32
    andi a2, t2, 255
    la a3, P256_p
    jal P256_negate_mod_m_if
    lw a0, 96(s1)
    mv a1, s1
#if qingke_v3c
	addi a6, a1, 32
	mcpy a6, a1, a0
#else
    jal P256_copy32_unaligned
#endif
    srli t2, t2, 16
    beqz t2, 9f
#if qingke_v3c
	addi a6, a1, 32
	mcpy a6, a1, a0
#else
    jal P256_copy32_unaligned
#endif
9:
    addi a0, x0, 1
    addi s1, s1, 104
10:
    lw a7, 4*11(sp)
    lw a6, 4*10(sp)
    lw a5, 4*9(sp)
   	lw ra, 4*8(sp)
    lw t3, 4*7(sp)
    lw t2, 4*6(sp)
    lw t1, 4*5(sp)
    lw a4, 4*3(sp)
    lw t6, 4*2(sp)
    lw t5, 4*1(sp)
    lw t4, 4*0(sp)
NO_P256_ECDH_MEMORY:
	lw s1, 4*12(sp)
    lw t0, 4*4(sp)
    addi sp, sp, 4*14
    ret
    .endfunc

.section    .p256_ecdh.P256_ecdh_keygen,"ax",@progbits
.align 2
.func
P256_ecdh_keygen:
	addi sp, sp, -4*4
	sw ra, 4*2(sp)
    sw a3, 4*1(sp)
    sw a2, 4*0(sp)
    mv a2, a1
    la a1, P256_basepoint
    addi a3, x0, 1
    jal P256_pointmult
    lw ra, 4*2(sp)
 	lw a3, 4*1(sp)
    lw a2, 4*0(sp)
    addi sp, sp, 4*4
    ret
    .endfunc

.section    .p256_ecdh.P256_ecdh_shared_secret,"ax",@progbits
.align 2
.func
P256_ecdh_shared_secret:
	addi sp, sp, -4*2
	sw ra, 4*1(sp)
    sw a3, 4*0(sp)
    addi a3, x0, 0
    jal P256_pointmult
    lw ra, 4*1(sp)
 	lw a3, 4*0(sp)
    addi sp, sp, 4*2
    ret
    .endfunc

.section    .p256_ecdh
.align 2
P256_p:
    .word 0xffffffff
    .word 0xffffffff
    .word 0xffffffff
    .word 0
    .word 0
    .word 0
    .word 1
    .word 0xffffffff

P256_order:
    .word 0xFC632551
    .word 0xF3B9CAC2
    .word 0xA7179E84
    .word 0xBCE6FAAD
    .word 0xFFFFFFFF
    .word 0xFFFFFFFF
    .word 0
    .word 0xFFFFFFFF

P256_basepoint:
    .word 0xD898C296
    .word 0xF4A13945
    .word 0x2DEB33A0
    .word 0x77037D81
    .word 0x63A440F2
    .word 0xF8BCE6E5
    .word 0xE12C4247
    .word 0x6B17D1F2
    .word 0x37BF51F5
    .word 0xCBB64068
    .word 0x6B315ECE
    .word 0x2BCE3357
    .word 0x7C0F9E16
    .word 0x8EE7EB4A
    .word 0xFE1A7F9B
    .word 0x4FE342E2
