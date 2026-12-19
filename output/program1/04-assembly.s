.intel_syntax noprefix

.data
.balign 4
.L_citu_mxcsr: .long 0x1f80
.balign 2
.globl citu_v0_x
citu_v0_x: .word 0    # int16
.balign 2
.globl citu_v1_a
citu_v1_a: .word 0    # int16
.balign 4
.globl citu_v2_f
citu_v2_f: .long 0    # float
.balign 8
.L_citu_t1: .quad 0    # integer
.balign 8
.L_citu_t2: .quad 0    # integer
.balign 8
.L_citu_t3: .quad 0    # integer
.balign 4
.L_citu_t4: .long 0    # float
.balign 1
.L_citu_t5: .byte 0    # bool

.text
.globl citu_program
citu_program:
    sub rsp, 8
    stmxcsr DWORD PTR [rsp]
    ldmxcsr DWORD PTR [rip + .L_citu_mxcsr]

    # declare int16 x
    mov WORD PTR [rip + citu_v0_x], 0

    # declare int16 a
    mov WORD PTR [rip + citu_v1_a], 0

    # declare float f
    mov DWORD PTR [rip + citu_v2_f], 0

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

    # t3 = x + 7
    movsx rax, WORD PTR [rip + citu_v0_x]
    mov rcx, 7
    add rax, rcx
    jo .L_citu_error
    mov QWORD PTR [rip + .L_citu_t3], rax

    # a = t3
    mov rax, QWORD PTR [rip + .L_citu_t3]
    cmp rax, -32768
    jl .L_citu_error
    mov rcx, 32767
    cmp rax, rcx
    jg .L_citu_error
    mov WORD PTR [rip + citu_v1_a], ax

    # t4 = 1.5 f+ 2.5
    mov eax, 1069547520
    movd xmm0, eax
    mov eax, 1075838976
    movd xmm1, eax
    addss xmm0, xmm1
    movd eax, xmm0
    and eax, 0x7f800000
    cmp eax, 0x7f800000
    je .L_citu_error
    movss DWORD PTR [rip + .L_citu_t4], xmm0

    # f = t4
    movss xmm0, DWORD PTR [rip + .L_citu_t4]
    movss DWORD PTR [rip + citu_v2_f], xmm0

    # L1:
.L_citu_L1:

    # t5 = 2 < 1
    mov rax, 2
    mov rcx, 1
    cmp rax, rcx
    setl al
    movzx eax, al
    mov BYTE PTR [rip + .L_citu_t5], al

    # ifFalse t5 goto L2
    movzx rax, BYTE PTR [rip + .L_citu_t5]
    test rax, rax
    je .L_citu_L2

    # x = 3
    mov rax, 3
    cmp rax, -32768
    jl .L_citu_error
    mov rcx, 32767
    cmp rax, rcx
    jg .L_citu_error
    mov WORD PTR [rip + citu_v0_x], ax

    # goto L1
    jmp .L_citu_L1

    # L2:
.L_citu_L2:

    xor eax, eax
    jmp .L_citu_return

.L_citu_error:
    mov eax, 1

.L_citu_return:
    ldmxcsr DWORD PTR [rsp]
    add rsp, 8
    ret
