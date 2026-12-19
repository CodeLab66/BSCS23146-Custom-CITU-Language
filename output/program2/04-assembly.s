.intel_syntax noprefix

.data
.balign 4
.L_citu_mxcsr: .long 0x1f80
.balign 2
.globl citu_v0_i
citu_v0_i: .word 0    # int16
.balign 2
.globl citu_v1_sum
citu_v1_sum: .word 0    # int16
.balign 1
.L_citu_t1: .byte 0    # bool
.balign 8
.L_citu_t2: .quad 0    # integer
.balign 8
.L_citu_t3: .quad 0    # integer

.text
.globl citu_program
citu_program:
    sub rsp, 8
    stmxcsr DWORD PTR [rsp]
    ldmxcsr DWORD PTR [rip + .L_citu_mxcsr]

    # declare int16 i
    mov WORD PTR [rip + citu_v0_i], 0

    # i = 5
    mov rax, 5
    cmp rax, -32768
    jl .L_citu_error
    mov rcx, 32767
    cmp rax, rcx
    jg .L_citu_error
    mov WORD PTR [rip + citu_v0_i], ax

    # declare int16 sum
    mov WORD PTR [rip + citu_v1_sum], 0

    # i = 2
    mov rax, 2
    cmp rax, -32768
    jl .L_citu_error
    mov rcx, 32767
    cmp rax, rcx
    jg .L_citu_error
    mov WORD PTR [rip + citu_v0_i], ax

    # L1:
.L_citu_L1:

    # t1 = i > 0
    movsx rax, WORD PTR [rip + citu_v0_i]
    mov rcx, 0
    cmp rax, rcx
    setg al
    movzx eax, al
    mov BYTE PTR [rip + .L_citu_t1], al

    # ifFalse t1 goto L2
    movzx rax, BYTE PTR [rip + .L_citu_t1]
    test rax, rax
    je .L_citu_L2

    # t2 = sum + i
    movsx rax, WORD PTR [rip + citu_v1_sum]
    movsx rcx, WORD PTR [rip + citu_v0_i]
    add rax, rcx
    jo .L_citu_error
    mov QWORD PTR [rip + .L_citu_t2], rax

    # sum = t2
    mov rax, QWORD PTR [rip + .L_citu_t2]
    cmp rax, -32768
    jl .L_citu_error
    mov rcx, 32767
    cmp rax, rcx
    jg .L_citu_error
    mov WORD PTR [rip + citu_v1_sum], ax

    # t3 = i - 1
    movsx rax, WORD PTR [rip + citu_v0_i]
    mov rcx, 1
    sub rax, rcx
    jo .L_citu_error
    mov QWORD PTR [rip + .L_citu_t3], rax

    # i = t3
    mov rax, QWORD PTR [rip + .L_citu_t3]
    cmp rax, -32768
    jl .L_citu_error
    mov rcx, 32767
    cmp rax, rcx
    jg .L_citu_error
    mov WORD PTR [rip + citu_v0_i], ax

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
