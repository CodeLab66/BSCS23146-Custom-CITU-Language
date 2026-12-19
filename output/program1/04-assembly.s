.intel_syntax noprefix

.data
.balign 4
.L_citu_mxcsr: .long 0x1f80
.balign 2
.globl citu_v0_x
citu_v0_x: .word 0    # int16
.balign 4
.globl citu_v1_y
citu_v1_y: .long 0    # float
.balign 1
.globl citu_v2_c
citu_v2_c: .byte 0    # char
.balign 8
.L_citu_t1: .quad 0    # integer
.balign 8
.L_citu_t2: .quad 0    # integer
.balign 4
.L_citu_t3: .long 0    # float
.balign 4
.L_citu_t4: .long 0    # float

.text
.globl citu_program
citu_program:
    sub rsp, 8
    stmxcsr DWORD PTR [rsp]
    ldmxcsr DWORD PTR [rip + .L_citu_mxcsr]

    # declare int16 x
    mov WORD PTR [rip + citu_v0_x], 0

    # declare float y
    mov DWORD PTR [rip + citu_v1_y], 0

    # declare char c
    mov BYTE PTR [rip + citu_v2_c], 0

    # t1 = 3 * 4
    mov rax, 3
    mov rcx, 4
    imul rax, rcx
    jo .L_citu_error
    mov QWORD PTR [rip + .L_citu_t1], rax

    # t2 = 2 + t1
    mov rax, 2
    mov rcx, QWORD PTR [rip + .L_citu_t1]
    add rax, rcx
    jo .L_citu_error
    mov QWORD PTR [rip + .L_citu_t2], rax

    # x = t2
    mov rax, QWORD PTR [rip + .L_citu_t2]
    cmp rax, -32768
    jl .L_citu_error
    mov rcx, 32767
    cmp rax, rcx
    jg .L_citu_error
    mov WORD PTR [rip + citu_v0_x], ax

    # t3 = I2F x
    movsx rax, WORD PTR [rip + citu_v0_x]
    cvtsi2ss xmm0, rax
    movss DWORD PTR [rip + .L_citu_t3], xmm0

    # t4 = t3 f+ 2.5
    movss xmm0, DWORD PTR [rip + .L_citu_t3]
    mov eax, 1075838976
    movd xmm1, eax
    addss xmm0, xmm1
    movd eax, xmm0
    and eax, 0x7f800000
    cmp eax, 0x7f800000
    je .L_citu_error
    movss DWORD PTR [rip + .L_citu_t4], xmm0

    # y = t4
    movss xmm0, DWORD PTR [rip + .L_citu_t4]
    movss DWORD PTR [rip + citu_v1_y], xmm0

    # c = 'A'
    mov rax, 65
    cmp rax, 0
    jl .L_citu_error
    mov rcx, 127
    cmp rax, rcx
    jg .L_citu_error
    mov BYTE PTR [rip + citu_v2_c], al

    xor eax, eax
    jmp .L_citu_return

.L_citu_error:
    mov eax, 1

.L_citu_return:
    ldmxcsr DWORD PTR [rsp]
    add rsp, 8
    ret
