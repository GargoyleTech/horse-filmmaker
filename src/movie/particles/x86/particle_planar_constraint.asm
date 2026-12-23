; C_OP_PlanarConstraint::EnforceConstraint.
.686p
.xmm
.model flat
option casemap:none

EXTERN GetControlPointAtTime:NEAR
EXTERN FourThrees:DWORD
EXTERN FourPointFives:DWORD
EXTERN FourZeros:DWORD

.code
PUBLIC EnforcePlanarConstraint
EnforcePlanarConstraint PROC
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 098h
    push esi
    mov esi, dword ptr [ebx + 010h]
    mov eax, 0aaaaaaabh
    mul dword ptr [esi + 0158h]
    mov eax, edx
    shr eax, 3
    mov dword ptr [ebp - 028h], eax
    imul eax, dword ptr [ebx + 8]
    mov edx, dword ptr [esi + 0104h]
    lea eax, [eax + eax*2]
    shl eax, 4
    push edi
    mov edi, dword ptr [esi + 0f8h]
    add edi, eax
    mov eax, dword ptr [esi + 0164h]
    shr eax, 2
    mov dword ptr [ebp - 014h], eax
    imul eax, dword ptr [ebx + 8]
    mov dword ptr [ebp - 018h], edx
    mov edx, dword ptr [ecx + 084h]
    shl eax, 4
    add dword ptr [ebp - 018h], eax
    cmp byte ptr [ecx + 089h], 0
    jne near ptr loc_116
    mov eax, dword ptr [esi + 07ch]
    dec eax
    cmp edx, eax
    jge short loc_082
    mov eax, edx
loc_082:
    movss xmm0, dword ptr [ecx + 080h]
    movss xmm7, dword ptr [ecx + 078h]
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [esi + 080h]
    movaps xmm3, xmm0
    movss xmm4, dword ptr [eax + 028h]
    movss xmm5, dword ptr [eax + 02ch]
    movss xmm1, dword ptr [eax + 01ch]
    movss xmm6, dword ptr [eax + 018h]
    movss xmm2, dword ptr [eax + 038h]
    mulss xmm3, dword ptr [eax + 024h]
    mulss xmm4, xmm0
    mulss xmm5, xmm0
    movss xmm0, dword ptr [ecx + 07ch]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 0ch], xmm1
    movss xmm1, dword ptr [eax + 020h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 8], xmm1
    movss xmm1, dword ptr [eax + 034h]
    mulss xmm6, xmm0
    movss xmm0, dword ptr [eax + 030h]
    mulss xmm0, xmm7
    mulss xmm1, xmm7
    addss xmm1, dword ptr [ebp - 0ch]
    mulss xmm2, xmm7
    addss xmm2, dword ptr [ebp - 8]
    addss xmm0, xmm6
    addss xmm0, xmm3
    addss xmm1, xmm4
    addss xmm2, xmm5
    jmp short loc_138
loc_116:
    movq xmm0, qword ptr [ecx + 078h]
    mov eax, dword ptr [ecx + 080h]
    movq qword ptr [ebp - 010h], xmm0
    movss xmm1, dword ptr [ebp - 0ch]
    movss xmm0, dword ptr [ebp - 010h]
    mov dword ptr [ebp - 8], eax
    movss xmm2, dword ptr [ebp - 8]
loc_138:
    cmp byte ptr [ecx + 088h], 0
    mov eax, dword ptr [ebp - 018h]
    xorps xmm3, xmm3
    movss xmm3, xmm0
    movaps xmm0, xmm3
    shufps xmm0, xmm0, 0
    movaps xmm3, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    movaps xmm1, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm2
    movaps xmm2, xmm0
    shufps xmm1, xmm1, 0
    movaps xmm4, xmm1
    mulps xmm4, xmm1
    shufps xmm2, xmm2, 0
    movaps xmm0, xmm3
    mulps xmm0, xmm3
    addps xmm0, xmm4
    movaps xmm4, xmm2
    mulps xmm4, xmm2
    addps xmm0, xmm4
    rsqrtps xmm4, xmm0
    movaps xmm5, xmm4
    mulps xmm5, xmm4
    mulps xmm5, xmm0
    movaps xmm0, xmmword ptr [FourThrees]
    subps xmm0, xmm5
    mulps xmm0, xmm4
    mulps xmm0, xmmword ptr [FourPointFives]
    movaps xmm7, xmm0
    mulps xmm7, xmm3
    mulps xmm1, xmm0
    mulps xmm2, xmm0
    movaps xmmword ptr [ebp - 090h], xmm7
    movaps xmmword ptr [ebp - 080h], xmm1
    movaps xmmword ptr [ebp - 070h], xmm2
    je short loc_1e8
    movss xmm0, dword ptr [ecx + 06ch]
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 060h], xmm0
    movss xmm0, dword ptr [ecx + 070h]
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 050h], xmm0
    movss xmm0, dword ptr [ecx + 074h]
    jmp near ptr loc_2f7
loc_1e8:
    mov eax, dword ptr [esi + 07ch]
    dec eax
    cmp edx, eax
    jge short loc_1f2
    mov eax, edx
loc_1f2:
    movss xmm0, dword ptr [ecx + 074h]
    movss xmm7, dword ptr [ecx + 06ch]
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [esi + 080h]
    movss xmm3, dword ptr [eax + 024h]
    movss xmm4, dword ptr [eax + 028h]
    movss xmm5, dword ptr [eax + 02ch]
    movss xmm1, dword ptr [eax + 01ch]
    movss xmm6, dword ptr [eax + 018h]
    movss xmm2, dword ptr [eax + 038h]
    mulss xmm4, xmm0
    mulss xmm5, xmm0
    mulss xmm3, xmm0
    movss xmm0, dword ptr [ecx + 070h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 0ch], xmm1
    movss xmm1, dword ptr [eax + 020h]
    mulss xmm1, xmm0
    mulss xmm6, xmm0
    movss dword ptr [ebp - 8], xmm1
    movss xmm1, dword ptr [eax + 034h]
    lea ecx, [ebp - 024h]
    movaps xmm0, xmm7
    mulss xmm0, dword ptr [eax + 030h]
    push ecx
    addss xmm0, xmm6
    addss xmm0, xmm3
    push ecx
    mulss xmm1, xmm7
    addss xmm1, dword ptr [ebp - 0ch]
    mulss xmm2, xmm7
    addss xmm2, dword ptr [ebp - 8]
    movss dword ptr [ebp - 010h], xmm0
    movss xmm0, dword ptr [esi + 034h]
    movss dword ptr [esp], xmm0
    addss xmm1, xmm4
    addss xmm2, xmm5
    push edx
    mov ecx, esi
    movss dword ptr [ebp - 0ch], xmm1
    movss dword ptr [ebp - 8], xmm2
    call GetControlPointAtTime
    movss xmm0, dword ptr [ebp - 010h]
    addss xmm0, dword ptr [ebp - 024h]
    movss xmm1, dword ptr [ebp - 020h]
    addss xmm1, dword ptr [ebp - 0ch]
    movss xmm2, dword ptr [ebp - 01ch]
    addss xmm2, dword ptr [ebp - 8]
    movaps xmm7, xmmword ptr [ebp - 090h]
    mov eax, dword ptr [ebp - 018h]
    xorps xmm3, xmm3
    movss xmm3, xmm0
    movaps xmm0, xmm3
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 060h], xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 050h], xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm2
loc_2f7:
    mov ecx, dword ptr [ebp - 028h]
    mov esi, dword ptr [ebp - 014h]
    lea ecx, [ecx + ecx*2]
    shufps xmm0, xmm0, 0
    shl ecx, 4
    movaps xmmword ptr [ebp - 040h], xmm0
    mov byte ptr [ebp - 1], 0
    shl esi, 4
loc_312:
    movaps xmm3, xmmword ptr [edi]
    movaps xmm4, xmmword ptr [edi + 010h]
    movaps xmm5, xmmword ptr [edi + 020h]
    movaps xmm6, xmmword ptr [ebp - 080h]
    movaps xmm0, xmm3
    subps xmm0, xmmword ptr [ebp - 060h]
    movaps xmm1, xmm4
    subps xmm1, xmmword ptr [ebp - 050h]
    mulps xmm0, xmm7
    movaps xmm2, xmm5
    subps xmm2, xmmword ptr [ebp - 040h]
    mulps xmm2, xmmword ptr [ebp - 070h]
    mulps xmm1, xmm6
    addps xmm0, xmm1
    movaps xmm1, xmmword ptr [FourZeros]
    addps xmm0, xmm2
    subps xmm0, xmmword ptr [eax]
    movaps xmm2, xmm0
    cmpltps xmm2, xmm1
    movmskps edx, xmm2
    test edx, edx
    je short loc_38c
    minps xmm1, xmm0
    movaps xmm2, xmm6
    movaps xmm6, xmmword ptr [ebp - 070h]
    movaps xmm0, xmm7
    mulps xmm0, xmm1
    mulps xmm2, xmm1
    mulps xmm6, xmm1
    subps xmm3, xmm0
    subps xmm4, xmm2
    subps xmm5, xmm6
    mov byte ptr [ebp - 1], 1
    movaps xmmword ptr [edi], xmm3
    movaps xmmword ptr [edi + 010h], xmm4
    movaps xmmword ptr [edi + 020h], xmm5
loc_38c:
    add edi, ecx
    add eax, esi
    dec dword ptr [ebx + 0ch]
    jne near ptr loc_312
    mov al, byte ptr [ebp - 1]
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 014h
EnforcePlanarConstraint ENDP
END
