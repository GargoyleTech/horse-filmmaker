; C_OP_OscillateVectorSimple::Operate; reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN simd_zero:DWORD
EXTERN simd_one:DWORD
EXTERN simd_two:DWORD
EXTERN simd_four:DWORD
EXTERN simd_two_to_the_23:DWORD
EXTERN simd_clear_sign:DWORD
EXTERN simd_sign:DWORD
EXTERN simd_clear_lsb:DWORD
EXTERN particle_random_floats:DWORD
.code
PUBLIC particle_oscillate_vector_simple
particle_oscillate_vector_simple PROC
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 0c8h
    xorps xmm1, xmm1
    push esi
    push edi
    mov edi, ecx
    mov ecx, dword ptr [ebx + 8]
    movss xmm0, dword ptr [ecx + 048h]
    mulss xmm0, dword ptr [ebx + 0ch]
    movss xmm2, dword ptr [edi + 07ch]
    movss xmm4, dword ptr [edi + 06ch]
    movss xmm5, dword ptr [edi + 070h]
    movss xmm3, dword ptr [edi + 080h]
    movss xmm1, xmm0
    movss xmm6, dword ptr [edi + 074h]
    mov esi, dword ptr [edi + 084h]
    movaps xmm0, xmm1
    movss xmm1, dword ptr [edi + 08ch]
    shufps xmm0, xmm0, 0
    movaps xmm7, xmm0
    movss xmm0, dword ptr [edi + 088h]
    shufps xmm0, xmm0, 0
    mulps xmm0, xmmword ptr [ecx + 020h]
    shufps xmm1, xmm1, 0
    addps xmm0, xmm1
    movss xmm1, dword ptr [edi + 078h]
    shufps xmm2, xmm2, 0
    mulps xmm2, xmm0
    shufps xmm1, xmm1, 0
    mulps xmm1, xmm0
    shufps xmm5, xmm5, 0
    shufps xmm4, xmm4, 0
    movaps xmmword ptr [ebp - 0b0h], xmm5
    mulps xmm4, xmm7
    shufps xmm3, xmm3, 0
    mulps xmm3, xmm0
    movaps xmm0, xmmword ptr [ebp - 0b0h]
    mulps xmm0, xmm7
    movaps xmmword ptr [ebp - 080h], xmm0
    shufps xmm6, xmm6, 0
    movaps xmmword ptr [ebp - 050h], xmm1
    movaps xmm5, xmm6
    mulps xmm5, xmm7
    movaps xmm7, xmmword ptr [simd_clear_sign]
    movaps xmmword ptr [ebp - 040h], xmm2
    movaps xmm0, xmm7
    andps xmm0, xmm1
    movaps xmm1, xmm0
    movaps xmmword ptr [ebp - 030h], xmm3
    movaps xmm3, xmmword ptr [simd_two_to_the_23]
    addps xmm1, xmm3
    andps xmm1, xmmword ptr [simd_clear_lsb]
    movaps xmmword ptr [ebp - 090h], xmm4
    subps xmm1, xmm3
    mov eax, 0aaaaaaabh
    mul dword ptr [ecx + esi*4 + 0158h]
    mov eax, dword ptr [ecx + 030h]
    movaps xmm2, xmm0
    cmpltps xmm2, xmm1
    movaps xmm4, xmm1
    subps xmm4, xmmword ptr [simd_two]
    andps xmm4, xmm2
    andnps xmm2, xmm1
    orps xmm4, xmm2
    subps xmm0, xmm4
    movaps xmmword ptr [ebp - 070h], xmm5
    movaps xmm5, xmmword ptr [simd_one]
    movaps xmm1, xmm5
    cmpleps xmm1, xmm0
    movaps xmm2, xmm1
    andps xmm2, xmm5
    subps xmm0, xmm2
    movaps xmm2, xmm0
    shr edx, 3
    movaps xmmword ptr [ebp - 060h], xmm0
    movaps xmm0, xmmword ptr [simd_four]
    mov dword ptr [ebp - 8], esi
    mov esi, dword ptr [ecx + esi*4 + 0f8h]
    mov dword ptr [ebp - 0ch], edx
    mov dword ptr [ebp - 4], eax
    movaps xmmword ptr [ebp - 020h], xmm7
    mulps xmm2, xmm0
    movaps xmm4, xmm0
    xorps xmm1, xmmword ptr [ebp - 050h]
    andps xmm1, xmmword ptr [simd_sign]
    subps xmm4, xmm2
    mulps xmm4, xmmword ptr [ebp - 060h]
    xorps xmm4, xmm1
    movaps xmm1, xmm7
    andps xmm1, xmmword ptr [ebp - 040h]
    movaps xmm2, xmm1
    addps xmm2, xmm3
    andps xmm2, xmmword ptr [simd_clear_lsb]
    subps xmm2, xmm3
    movaps xmm6, xmm2
    subps xmm6, xmmword ptr [simd_two]
    movaps xmm3, xmm1
    cmpltps xmm3, xmm2
    andps xmm6, xmm3
    andnps xmm3, xmm2
    orps xmm6, xmm3
    subps xmm1, xmm6
    mov ecx, dword ptr [ebp - 8]
    mulps xmm4, xmmword ptr [ebp - 090h]
    movaps xmm2, xmm5
    cmpleps xmm2, xmm1
    movaps xmm3, xmm2
    xorps xmm2, xmmword ptr [ebp - 040h]
    andps xmm2, xmmword ptr [simd_sign]
    andps xmm3, xmm5
    subps xmm1, xmm3
    movaps xmm6, xmm1
    mulps xmm6, xmm0
    movaps xmm3, xmm0
    subps xmm3, xmm6
    mulps xmm3, xmm1
    xorps xmm3, xmm2
    movaps xmm2, xmmword ptr [ebp - 020h]
    andps xmm2, xmmword ptr [ebp - 030h]
    mulps xmm3, xmmword ptr [ebp - 080h]
    movaps xmm1, xmm2
    addps xmm1, xmmword ptr [simd_two_to_the_23]
    andps xmm1, xmmword ptr [simd_clear_lsb]
    subps xmm1, xmmword ptr [simd_two_to_the_23]
    movaps xmmword ptr [ebp - 020h], xmm2
    cmpltps xmm2, xmm1
    movaps xmm6, xmm1
    subps xmm6, xmmword ptr [simd_two]
    andps xmm6, xmm2
    andnps xmm2, xmm1
    orps xmm6, xmm2
    movaps xmm2, xmmword ptr [ebp - 020h]
    subps xmm2, xmm6
    movaps xmm1, xmm5
    cmpleps xmm1, xmm2
    movaps xmm6, xmm1
    xorps xmm1, xmmword ptr [ebp - 030h]
    andps xmm1, xmmword ptr [simd_sign]
    andps xmm6, xmm5
    subps xmm2, xmm6
    mov eax, 1
    shl eax, cl
    movaps xmm6, xmm2
    mulps xmm6, xmm0
    subps xmm0, xmm6
    mulps xmm0, xmm2
    xorps xmm0, xmm1
    mulps xmm0, xmmword ptr [ebp - 070h]
    test eax, 0c100c0h
    je short L_66b52c
    mov ecx, dword ptr [ebp - 4]
    lea eax, [edx + edx*2]
    shl eax, 4
    jmp short L_66b4d7
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment nop
L_66b4d0:
    movaps xmm5, xmmword ptr [simd_one]
L_66b4d7:
    movaps xmm1, xmmword ptr [esi]
    movaps xmm2, xmmword ptr [esi + 010h]
    movaps xmm6, xmmword ptr [esi + 020h]
    addps xmm1, xmm4
    minps xmm1, xmm5
    maxps xmm1, xmmword ptr [simd_zero]
    movaps xmmword ptr [esi], xmm1
    addps xmm2, xmm3
    minps xmm2, xmmword ptr [simd_one]
    maxps xmm2, xmmword ptr [simd_zero]
    movaps xmmword ptr [esi + 010h], xmm2
    addps xmm6, xmm0
    minps xmm6, xmmword ptr [simd_one]
    maxps xmm6, xmmword ptr [simd_zero]
    movaps xmmword ptr [esi + 020h], xmm6
    add esi, eax
    dec ecx
    jne short L_66b4d0
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0ch
L_66b52c:
    cmp byte ptr [edi + 090h], 0
    je short L_66b5b2
    test ecx, ecx
    jne short L_66b5b2
    mov ecx, dword ptr [ebx + 8]
    mov eax, 0aaaaaaabh
    mul dword ptr [ecx + 0160h]
    mov eax, dword ptr [ecx + 0100h]
    mov ecx, dword ptr [ebp - 0ch]
    shr edx, 3
    lea ecx, [ecx + ecx*2]
    lea edx, [edx + edx*2]
    shl ecx, 4
    shl edx, 4
    nop 
L_66b560:
    movaps xmm1, xmmword ptr [esi]
    addps xmm1, xmm4
    movaps xmmword ptr [esi], xmm1
    movaps xmm1, xmm3
    addps xmm1, xmmword ptr [esi + 010h]
    movaps xmmword ptr [esi + 010h], xmm1
    movaps xmm1, xmm0
    addps xmm1, xmmword ptr [esi + 020h]
    movaps xmmword ptr [esi + 020h], xmm1
    movaps xmm1, xmmword ptr [eax]
    addps xmm1, xmm4
    movaps xmmword ptr [eax], xmm1
    movaps xmm1, xmmword ptr [eax + 010h]
    addps xmm1, xmm3
    movaps xmmword ptr [eax + 010h], xmm1
    movaps xmm1, xmmword ptr [eax + 020h]
    addps xmm1, xmm0
    movaps xmmword ptr [eax + 020h], xmm1
    add esi, ecx
    add eax, edx
    dec dword ptr [ebp - 4]
    jne short L_66b560
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0ch
L_66b5b2:
    mov ecx, dword ptr [ebp - 4]
    lea eax, [edx + edx*2]
    shl eax, 4
    jmp short L_66b5c0
    db 08dh, 049h, 0 ; three-byte alignment nop
L_66b5c0:
    movaps xmm1, xmmword ptr [esi]
    addps xmm1, xmm4
    movaps xmmword ptr [esi], xmm1
    movaps xmm1, xmm3
    addps xmm1, xmmword ptr [esi + 010h]
    movaps xmmword ptr [esi + 010h], xmm1
    movaps xmm1, xmm0
    addps xmm1, xmmword ptr [esi + 020h]
    movaps xmmword ptr [esi + 020h], xmm1
    add esi, eax
    dec ecx
    jne short L_66b5c0
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0ch
particle_oscillate_vector_simple ENDP
END

