; x64 MASM. MSVC has no inline assembly on x64, so it lives in .asm files.
.code

; unsigned long long read_tsc(void)
read_tsc PROC
    rdtsc                   ; EDX:EAX = timestamp counter
    shl     rdx, 32
    or      rax, rdx
    ret
read_tsc ENDP

; void cpu_vendor(char out[13])      RCX = out
cpu_vendor PROC FRAME
    push    rbx             ; CPUID overwrites RBX, which we must preserve
    .pushreg rbx
    .endprolog
    mov     r8, rcx
    xor     eax, eax
    cpuid
    mov     dword ptr [r8], ebx
    mov     dword ptr [r8+4], edx
    mov     dword ptr [r8+8], ecx
    mov     byte ptr [r8+12], 0
    pop     rbx
    ret
cpu_vendor ENDP

END
