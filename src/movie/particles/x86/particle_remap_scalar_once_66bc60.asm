.686p
.xmm
.model flat
extern float_epsilon:DWORD
extern float_one:DWORD
.code
public remap_scalar_once
remap_scalar_once proc
    push ebp
    mov ebp, esp
    cmp byte ptr [ecx + 06ch], 0
    push ebx
    push esi
    push edi
    je L66bdd2
    mov esi, dword ptr [ebp + 8]
    xor ebx, ebx
    mov dword ptr [ebp + 010h], ebx
    cmp dword ptr [esi + 044h], ebx
    jle L66bee0
    movss xmm7, dword ptr [float_epsilon]
    movss xmm6, dword ptr [float_one]
    xorps xmm5, xmm5
L66bc94:
    mov edi, dword ptr [ecx + 074h]
    mov eax, ebx
    cdq 
    and edx, 3
    add eax, edx
    mov edx, ebx
    mov ebx, dword ptr [esi + edi*4 + 0158h]
    mov edi, dword ptr [esi + edi*4 + 0f8h]
    sar eax, 2
    imul ebx, eax
    and edx, 3
    add ebx, edx
    lea edi, [edi + ebx*4]
    mov ebx, dword ptr [esi + 0fch]
    mov dword ptr [ebp + 8], edi
    mov edi, dword ptr [esi + 015ch]
    imul edi, eax
    movss xmm2, dword ptr [ecx + 088h]
    add edi, edx
    movss xmm0, dword ptr [ebx + edi*4]
    lea edi, [ebx + edi*4]
    mov edi, dword ptr [esi + 0178h]
    mov ebx, dword ptr [esi + 0118h]
    imul edi, eax
    addss xmm0, xmm7
    movaps xmm1, xmm6
    divss xmm1, xmm0
    movss xmm0, dword ptr [esi + 034h]
    add edi, edx
    subss xmm0, dword ptr [ebx + edi*4]
    mulss xmm0, xmm1
    comiss xmm0, xmm2
    jbe L66bdbb
    movss xmm3, dword ptr [esi + 048h]
    mulss xmm3, xmm1
    addss xmm3, xmm2
    comiss xmm3, xmm0
    jbe L66bdbb
    mov edi, dword ptr [ecx + 070h]
    mov ebx, dword ptr [esi + edi*4 + 0158h]
    movss xmm2, dword ptr [ecx + 078h]
    imul ebx, eax
    mov eax, dword ptr [esi + edi*4 + 0f8h]
    movss xmm1, dword ptr [ecx + 07ch]
    movss xmm4, dword ptr [ecx + 080h]
    movss xmm3, dword ptr [ecx + 084h]
    add ebx, edx
    movss xmm0, dword ptr [eax + ebx*4]
    ucomiss xmm2, xmm1
    lahf 
    test ah, 044h
    jp L66bd76
    subss xmm0, xmm1
    comiss xmm0, xmm5
    jae L66bda0
    movaps xmm0, xmm4
    jmp L66bda3
L66bd76:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
    comiss xmm5, xmm0
    jbe L66bd8c
    movaps xmm0, xmm5
    jmp L66bd94
L66bd8c:
    comiss xmm0, xmm6
    jbe L66bd94
    movaps xmm0, xmm6
L66bd94:
    subss xmm3, xmm4
    mulss xmm3, xmm0
    addss xmm3, xmm4
L66bda0:
    movaps xmm0, xmm3
L66bda3:
    mov eax, dword ptr [ebp + 8]
    movss xmm1, dword ptr [eax]
    subss xmm0, xmm1
    mulss xmm0, dword ptr [ebp + 0ch]
    addss xmm0, xmm1
    movss dword ptr [eax], xmm0
L66bdbb:
    mov ebx, dword ptr [ebp + 010h]
    inc ebx
    mov dword ptr [ebp + 010h], ebx
    cmp ebx, dword ptr [esi + 044h]
    jl L66bc94
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret 0ch
L66bdd2:
    mov eax, dword ptr [ebp + 010h]
    cmp byte ptr [eax], 0
    jne L66bee0
    mov esi, dword ptr [ebp + 8]
    movss xmm0, dword ptr [esi + 034h]
    comiss xmm0, dword ptr [ecx + 088h]
    jbe L66bee0
    xor ebx, ebx
    mov byte ptr [eax], 1
    mov dword ptr [ebp + 8], ebx
    cmp dword ptr [esi + 044h], ebx
    jle L66bee0
    movss xmm7, dword ptr [ebp + 0ch]
    movss xmm6, dword ptr [float_one]
    xorps xmm5, xmm5
L66be14:
    mov edi, dword ptr [ecx + 074h]
    mov eax, ebx
    cdq 
    and edx, 3
    add eax, edx
    mov edx, ebx
    mov ebx, dword ptr [esi + edi*4 + 0158h]
    mov edi, dword ptr [esi + edi*4 + 0f8h]
    sar eax, 2
    imul ebx, eax
    movss xmm2, dword ptr [ecx + 078h]
    movss xmm1, dword ptr [ecx + 07ch]
    and edx, 3
    add ebx, edx
    movss xmm4, dword ptr [ecx + 080h]
    movss xmm3, dword ptr [ecx + 084h]
    lea edi, [edi + ebx*4]
    mov dword ptr [ebp + 0ch], edi
    mov edi, dword ptr [ecx + 070h]
    mov ebx, dword ptr [esi + edi*4 + 0158h]
    imul ebx, eax
    add ebx, edx
    mov edx, dword ptr [esi + edi*4 + 0f8h]
    movss xmm0, dword ptr [edx + ebx*4]
    ucomiss xmm2, xmm1
    lahf 
    test ah, 044h
    jp L66be8c
    subss xmm0, xmm1
    comiss xmm0, xmm5
    jae L66beb6
    movaps xmm0, xmm4
    jmp L66beb9
L66be8c:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
    comiss xmm5, xmm0
    jbe L66bea2
    movaps xmm0, xmm5
    jmp L66beaa
L66bea2:
    comiss xmm0, xmm6
    jbe L66beaa
    movaps xmm0, xmm6
L66beaa:
    subss xmm3, xmm4
    mulss xmm3, xmm0
    addss xmm3, xmm4
L66beb6:
    movaps xmm0, xmm3
L66beb9:
    mov eax, dword ptr [ebp + 0ch]
    movss xmm1, dword ptr [eax]
    mov ebx, dword ptr [ebp + 8]
    subss xmm0, xmm1
    mulss xmm0, xmm7
    inc ebx
    addss xmm0, xmm1
    movss dword ptr [eax], xmm0
    mov dword ptr [ebp + 8], ebx
    cmp ebx, dword ptr [esi + 044h]
    jl L66be14
L66bee0:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret 0ch
remap_scalar_once endp
end
