.686p
.xmm
.model flat
EXTERN one:DWORD
EXTERN zero:DWORD
EXTERN manager:DWORD
.code
PUBLIC particle_visibility_66bef0
particle_visibility_66bef0 PROC
    push ebp
    mov ebp, esp
    sub esp, 020h
    movss xmm0, dword ptr [ecx + 07ch]
    movss xmm1, dword ptr [ecx + 080h]
    movss xmm2, dword ptr [one]
    xorps xmm3, xmm3
    mov dword ptr [ebp - 014h], ecx
    mov ecx, dword ptr [ecx + 070h]
    mov eax, 1
    shl eax, cl
    movss dword ptr [ebp - 8], xmm0
    movss dword ptr [ebp - 4], xmm1
    test eax, 010080h
    je L1066bf66
    comiss xmm0, xmm2
    jbe L1066bf38
    movss dword ptr [ebp - 8], xmm2
    jmp L1066bf49
L1066bf38:
    comiss xmm3, xmm0
    jbe L1066bf44
    movss dword ptr [ebp - 8], xmm3
    jmp L1066bf49
L1066bf44:
    movss dword ptr [ebp - 8], xmm0
L1066bf49:
    comiss xmm1, xmm2
    jbe L1066bf55
    movss dword ptr [ebp - 4], xmm2
    jmp L1066bf66
L1066bf55:
    comiss xmm3, xmm1
    jbe L1066bf61
    movss dword ptr [ebp - 4], xmm3
    jmp L1066bf66
L1066bf61:
    movss dword ptr [ebp - 4], xmm1
L1066bf66:
    push ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    xor ebx, ebx
    mov dword ptr [ebp - 0ch], ebx
    cmp dword ptr [esi + 044h], ebx
    jle L1066c0ac
    push edi
    jmp L1066bf83
    db 08dh, 064h, 024h, 000h ; four-byte alignment NOP
L1066bf80:
    mov ebx, dword ptr [ebp - 0ch]
L1066bf83:
    mov ecx, dword ptr [esi + 0158h]
    mov eax, ebx
    cdq 
    and edx, 3
    lea edi, [eax + edx]
    mov edx, dword ptr [esi + 0f8h]
    sar edi, 2
    imul ecx, edi
    and ebx, 3
    add ecx, ebx
    movss xmm0, dword ptr [edx + ecx*4]
    lea eax, [edx + ecx*4]
    mov ecx, dword ptr [esi + 0104h]
    mov edx, dword ptr [manager]
    movss dword ptr [ebp - 020h], xmm0
    movss xmm0, dword ptr [eax + 010h]
    movss dword ptr [ebp - 01ch], xmm0
    movss xmm0, dword ptr [eax + 020h]
    mov eax, dword ptr [esi + 0164h]
    imul eax, edi
    add eax, ebx
    movss dword ptr [ebp - 018h], xmm0
    movss xmm0, dword ptr [ecx + eax*4]
    movss dword ptr [ebp - 010h], xmm0
    mov ecx, dword ptr [edx + 013ch]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    lea edx, [ebp - 010h]
    push edx
    lea edx, [ebp - 020h]
    push edx
    call eax
    fstp dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp - 014h]
    mov eax, dword ptr [ecx + 070h]
    mov edx, dword ptr [esi + eax*4 + 0158h]
    mov eax, dword ptr [esi + eax*4 + 0f8h]
    imul edx, edi
    movss xmm2, dword ptr [ecx + 074h]
    movss xmm1, dword ptr [ecx + 078h]
    movss xmm0, dword ptr [ebp + 8]
    add edx, ebx
    ucomiss xmm2, xmm1
    lea edx, [eax + edx*4]
    lahf 
    test ah, 044h
    jp L1066c04c
    subss xmm0, xmm1
    comiss xmm0, dword ptr [zero]
    jb L1066c045
    movss xmm0, dword ptr [ebp - 4]
    jmp L1066c086
L1066c045:
    movss xmm0, dword ptr [ebp - 8]
    jmp L1066c086
L1066c04c:
    subss xmm1, xmm2
    subss xmm0, xmm2
    divss xmm0, xmm1
    xorps xmm1, xmm1
    comiss xmm1, xmm0
    ja L1066c070
    movss xmm1, dword ptr [one]
    comiss xmm0, xmm1
    ja L1066c070
    movaps xmm1, xmm0
L1066c070:
    movss xmm2, dword ptr [ebp - 8]
    movss xmm0, dword ptr [ebp - 4]
    subss xmm0, xmm2
    mulss xmm0, xmm1
    addss xmm0, xmm2
L1066c086:
    movss xmm1, dword ptr [edx]
    mov eax, dword ptr [ebp - 0ch]
    subss xmm0, xmm1
    mulss xmm0, dword ptr [ebp + 0ch]
    inc eax
    addss xmm0, xmm1
    movss dword ptr [edx], xmm0
    mov dword ptr [ebp - 0ch], eax
    cmp eax, dword ptr [esi + 044h]
    jl L1066bf80
    pop edi
L1066c0ac:
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 0ch
particle_visibility_66bef0 ENDP
END
