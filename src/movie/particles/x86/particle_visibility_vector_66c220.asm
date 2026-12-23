.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN particle_manager:DWORD
EXTERN float_one:DWORD
.code
PUBLIC visibility_vector
visibility_vector PROC
    push ebp
    mov ebp, esp
    sub esp, 014h
    push ebx
    push esi
    push edi
    mov edi, dword ptr [ebp + 8]
    mov esi, ecx
    mov ecx, dword ptr [edi + 07ch]
    mov eax, dword ptr [esi + 070h]
    dec ecx
    cmp eax, ecx
    jl short L1066C23B
    mov eax, ecx
L1066C23B:
    mov ecx, dword ptr [particle_manager]
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [edi + 080h]
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 014h], xmm0
    mov eax, dword ptr [eax + 8]
    movss xmm0, dword ptr [esi + 098h]
    mov dword ptr [ebp - 0ch], eax
    movss dword ptr [ebp - 8], xmm0
    mov ecx, dword ptr [ecx + 013ch]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 078h]
    lea eax, [ebp - 8]
    push eax
    lea eax, [ebp - 014h]
    push eax
    call edx
    fstp dword ptr [ebp + 8]
    xor ebx, ebx
    mov dword ptr [ebp - 4], ebx
    cmp dword ptr [edi + 044h], ebx
    jle near ptr L1066C3F6
    movss xmm6, dword ptr [ebp + 0ch]
    xorps xmm7, xmm7
    jmp short L1066C2A0
    db 08dh, 0a4h, 024h, 0, 0, 0, 0
L1066C2A0:
    mov ecx, dword ptr [esi + 074h]
    movss xmm2, dword ptr [esi + 078h]
    movss xmm1, dword ptr [esi + 07ch]
    mov eax, ebx
    cdq 
    movss xmm0, dword ptr [ebp + 8]
    and edx, 3
    add edx, eax
    mov eax, dword ptr [edi + ecx*4 + 0158h]
    sar edx, 2
    imul eax, edx
    and ebx, 3
    add eax, ebx
    mov dword ptr [ebp + 0ch], ebx
    mov ebx, dword ptr [edi + ecx*4 + 0f8h]
    ucomiss xmm2, xmm1
    lea ebx, [ebx + eax*4]
    lahf 
    test ah, 044h
    jp short L1066C2FA
    subss xmm0, xmm1
    comiss xmm0, xmm7
    jb short L1066C2F5
    movss xmm3, dword ptr [float_one]
    jmp short L1066C323
L1066C2F5:
    movaps xmm3, xmm7
    jmp short L1066C323
L1066C2FA:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
    comiss xmm7, xmm0
    jbe short L1066C310
    movaps xmm0, xmm7
    jmp short L1066C320
L1066C310:
    movss xmm1, dword ptr [float_one]
    comiss xmm0, xmm1
    jbe short L1066C320
    movaps xmm0, xmm1
L1066C320:
    movaps xmm3, xmm0
L1066C323:
    cmp byte ptr [esi + 06ch], 0
    movss xmm1, dword ptr [esi + 080h]
    movss xmm0, dword ptr [esi + 08ch]
    movss xmm2, dword ptr [esi + 084h]
    movss xmm4, dword ptr [esi + 088h]
    subss xmm0, xmm1
    mulss xmm0, xmm3
    addss xmm0, xmm1
    movss xmm1, dword ptr [esi + 090h]
    subss xmm1, xmm2
    mulss xmm1, xmm3
    addss xmm1, xmm2
    movss xmm2, dword ptr [esi + 094h]
    subss xmm2, xmm4
    mulss xmm2, xmm3
    addss xmm2, xmm4
    je short L1066C3AC
    mov eax, dword ptr [edi + ecx*4 + 0218h]
    mov ecx, dword ptr [edi + ecx*4 + 01b8h]
    imul eax, edx
    add eax, dword ptr [ebp + 0ch]
    movss xmm3, dword ptr [ecx + eax*4 + 010h]
    mulss xmm0, dword ptr [ecx + eax*4]
    mulss xmm2, dword ptr [ecx + eax*4 + 020h]
    lea eax, [ecx + eax*4]
    mulss xmm3, xmm1
    movaps xmm1, xmm3
L1066C3AC:
    movss xmm3, dword ptr [ebx]
    subss xmm1, dword ptr [ebx + 010h]
    subss xmm2, dword ptr [ebx + 020h]
    subss xmm0, xmm3
    mulss xmm0, xmm6
    mulss xmm1, xmm6
    addss xmm1, dword ptr [ebx + 010h]
    mulss xmm2, xmm6
    addss xmm2, dword ptr [ebx + 020h]
    movss dword ptr [ebx + 010h], xmm1
    movss dword ptr [ebx + 020h], xmm2
    addss xmm0, xmm3
    movss dword ptr [ebx], xmm0
    mov ebx, dword ptr [ebp - 4]
    inc ebx
    mov dword ptr [ebp - 4], ebx
    cmp ebx, dword ptr [edi + 044h]
    jl near ptr L1066C2A0
L1066C3F6:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 0ch
visibility_vector ENDP
END
