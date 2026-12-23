.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN float_one:DWORD
EXTERN max_float:DWORD
EXTERN negative_mask:DWORD
EXTERN float_negative_one:DWORD
.code
PUBLIC remap_cp_scalar
remap_cp_scalar PROC
    push ebp
    mov ebp, esp
    xorps xmm3, xmm3
    movss xmm2, dword ptr [float_one]
    sub esp, 0ch
    push ebx
    push esi
    push edi
    mov edi, ecx
    mov ecx, dword ptr [edi + 070h]
    movss xmm0, dword ptr [edi + 080h]
    movss xmm1, dword ptr [edi + 084h]
    mov eax, 1
    shl eax, cl
    movaps xmm6, xmm0
    movaps xmm7, xmm1
    test eax, 010080h
    je short loc_674d2b
    comiss xmm0, xmm2
    jbe short loc_674d07
    movaps xmm6, xmm2
    jmp short loc_674d14
loc_674d07:
    comiss xmm3, xmm0
    jbe short loc_674d11
    movaps xmm6, xmm3
    jmp short loc_674d14
loc_674d11:
    movaps xmm6, xmm0
loc_674d14:
    comiss xmm1, xmm2
    jbe short loc_674d1e
    movaps xmm7, xmm2
    jmp short loc_674d2b
loc_674d1e:
    comiss xmm3, xmm1
    jbe short loc_674d28
    movaps xmm7, xmm3
    jmp short loc_674d2b
loc_674d28:
    movaps xmm7, xmm1
loc_674d2b:
    mov esi, dword ptr [ebp + 8]
    mov ecx, dword ptr [esi + 07ch]
    mov eax, dword ptr [edi + 06ch]
    dec ecx
    cmp eax, ecx
    jl short loc_674d3b
    mov eax, ecx
loc_674d3b:
    mov edx, dword ptr [edi + 074h]
    movss xmm1, dword ptr [edi + 090h]
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [esi + 080h]
    comiss xmm1, xmm3
    mov ecx, dword ptr [eax + 8]
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0ch], xmm0
    mov dword ptr [ebp - 4], ecx
    movss xmm4, dword ptr [ebp + edx*4 - 0ch]
    movaps xmm5, xmm3
    jbe near ptr loc_674e10
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [ecx]
    ucomiss xmm0, dword ptr [max_float]
    lahf 
    test ah, 044h
    jp short loc_674d9a
    movaps xmm0, xmm4
    xorps xmm0, xmmword ptr [negative_mask]
    movaps xmm5, xmm2
    movss dword ptr [ecx], xmm0
    jmp short loc_674e10
loc_674d9a:
    addss xmm1, dword ptr [ecx + 4]
    ucomiss xmm0, xmm4
    lahf 
    test ah, 044h
    jp short loc_674db2
    movss xmm0, dword ptr [esi + 034h]
    comiss xmm0, xmm1
    jbe short loc_674dbc
loc_674db2:
    fld dword ptr [esi + 034h]
    movss dword ptr [ecx], xmm4
    fstp dword ptr [ecx + 4]
loc_674dbc:
    movss xmm2, dword ptr [ecx + 4]
    movss xmm0, dword ptr [esi + 034h]
    ucomiss xmm2, xmm1
    lahf 
    test ah, 044h
    jp short loc_674de7
    subss xmm0, xmm1
    comiss xmm0, xmm3
    jb short loc_674de2
    movss xmm5, dword ptr [float_one]
    jmp short loc_674e10
loc_674de2:
    movaps xmm5, xmm3
    jmp short loc_674e10
loc_674de7:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
    comiss xmm3, xmm0
    jbe short loc_674dfd
    movaps xmm0, xmm3
    jmp short loc_674e0d
loc_674dfd:
    movss xmm1, dword ptr [float_one]
    comiss xmm0, xmm1
    jbe short loc_674e0d
    movaps xmm0, xmm1
loc_674e0d:
    movaps xmm5, xmm0
loc_674e10:
    xor ebx, ebx
    mov dword ptr [ebp + 8], ebx
    cmp dword ptr [esi + 044h], ebx
    jle near ptr loc_674f81
    mov edi, edi
loc_674e20:
    mov ecx, dword ptr [esi + 0118h]
    movss xmm0, dword ptr [edi + 088h]
    mov eax, ebx
    cdq 
    and edx, 3
    add edx, eax
    mov eax, dword ptr [esi + 0178h]
    sar edx, 2
    imul eax, edx
    and ebx, 3
    add eax, ebx
    movss xmm1, dword ptr [ecx + eax*4]
    comiss xmm0, xmm1
    mov dword ptr [ebp + 010h], ebx
    ja short loc_674e5d
    comiss xmm1, dword ptr [edi + 08ch]
    jb short loc_674e83
loc_674e5d:
    movss xmm1, dword ptr [float_negative_one]
    ucomiss xmm0, xmm1
    lahf 
    test ah, 044h
    jnp short loc_674e83
    movss xmm0, dword ptr [edi + 08ch]
    ucomiss xmm0, xmm1
    lahf 
    test ah, 044h
    jp near ptr loc_674f71
loc_674e83:
    mov ecx, dword ptr [edi + 070h]
    mov eax, dword ptr [esi + ecx*4 + 0158h]
    movss xmm2, dword ptr [edi + 078h]
    imul eax, edx
    movss xmm1, dword ptr [edi + 07ch]
    add eax, ebx
    mov ebx, dword ptr [esi + ecx*4 + 0f8h]
    ucomiss xmm2, xmm1
    lea ebx, [ebx + eax*4]
    lahf 
    movaps xmm0, xmm4
    test ah, 044h
    jp short loc_674ec5
    subss xmm0, xmm1
    comiss xmm0, xmm3
    jb short loc_674ec0
    movaps xmm0, xmm7
    jmp short loc_674efa
loc_674ec0:
    movaps xmm0, xmm6
    jmp short loc_674efa
loc_674ec5:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
    comiss xmm3, xmm0
    jbe short loc_674edb
    movaps xmm1, xmm3
    jmp short loc_674eeb
loc_674edb:
    movss xmm1, dword ptr [float_one]
    comiss xmm0, xmm1
    ja short loc_674eeb
    movaps xmm1, xmm0
loc_674eeb:
    movaps xmm0, xmm7
    subss xmm0, xmm6
    mulss xmm0, xmm1
    addss xmm0, xmm6
loc_674efa:
    cmp byte ptr [edi + 094h], 0
    je short loc_674f23
    mov eax, dword ptr [esi + ecx*4 + 0218h]
    imul eax, edx
    add eax, dword ptr [ebp + 010h]
    mov edx, dword ptr [esi + ecx*4 + 01b8h]
    movss xmm1, dword ptr [edx + eax*4]
    mulss xmm1, xmm0
    movaps xmm0, xmm1
loc_674f23:
    cmp byte ptr [edi + 095h], 0
    je short loc_674f37
    movss xmm1, dword ptr [ebx]
    mulss xmm1, xmm0
    movaps xmm0, xmm1
loc_674f37:
    movss xmm1, dword ptr [edi + 090h]
    comiss xmm1, xmm3
    jbe short loc_674f54
    movss xmm1, dword ptr [ebx]
    subss xmm0, xmm1
    mulss xmm0, xmm5
    addss xmm0, xmm1
loc_674f54:
    mov eax, 1
    shl eax, cl
    test eax, 04800h
    je short loc_674f6d
    cvttss2si ecx, xmm0
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
loc_674f6d:
    movss dword ptr [ebx], xmm0
loc_674f71:
    mov ebx, dword ptr [ebp + 8]
    inc ebx
    mov dword ptr [ebp + 8], ebx
    cmp ebx, dword ptr [esi + 044h]
    jl near ptr loc_674e20
loc_674f81:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 0ch
remap_cp_scalar ENDP
END
