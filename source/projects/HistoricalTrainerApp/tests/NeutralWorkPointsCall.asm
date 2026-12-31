; Self-process synthetic test wrapper. Never attaches to a game process.
; RCX=local code, RDX=synthetic object, R8=arithmetic flags, R9=result.
.code
NeutralWorkPointsCall PROC FRAME
    push rsi
    .pushreg rsi
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    sub rsp, 32
    .allocstack 32
    .endprolog
    mov r10, rcx
    mov rcx, rdx
    mov r12, r9
    mov r13, r8
    mov rsi, 1122334455667788h
    pushfq
    pop r8
    and r8, NOT 08D5h
    or r8, r13
    push r8
    popfq
    mov [r12], rsp
    pushfq
    pop r8
    mov [r12+8], r8
    call r10
    mov [r12+16], rax
    mov [r12+24], rcx
    mov [r12+32], rsi
    mov [r12+40], rsp
    pushfq
    pop rax
    mov [r12+48], rax
    add rsp, 32
    pop r13
    pop r12
    pop rsi
    ret
NeutralWorkPointsCall ENDP
END
