; Sample a time/value log: clamp outside its key range and linearly
; interpolate between adjacent values. Unequal or empty arrays return
; the invalid DmeTime sentinel.
; The unit scalar is independently matched to the SDK literal.
.686p
.xmm
.model flat
EXTERN interpolation_unit:DWORD
.code
PUBLIC particle_sample_log
particle_sample_log PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 010h]
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [eax + 0ch]
    push edi
    test ecx, ecx
    je near ptr L0E1
    mov edx, dword ptr [ebp + 014h]
    mov edi, dword ptr [edx]
    cmp ecx, dword ptr [edi + 0ch]
    jne near ptr L0E1
    mov edx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [edx]
    push esi
    mov esi, dword ptr [eax]
    movss xmm1, dword ptr [esi]
    comiss xmm1, xmm0
    jbe short L042
    mov eax, dword ptr [edi]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp + 8]
    pop esi
    mov dword ptr [eax], ecx
    pop edi
    pop ebp
    ret
L042:
    mov eax, 1
    cmp ecx, eax
    jle short L061
    lea edx, [esi + 4]
    mov edi, edi
L050:
    movss xmm1, dword ptr [edx]
    comiss xmm1, xmm0
    ja short L070
    inc eax
    add edx, 4
    cmp eax, ecx
    jl short L050
L061:
    mov edx, dword ptr [edi]
    mov ecx, dword ptr [edx + ecx*4 - 4]
    mov eax, dword ptr [ebp + 8]
    pop esi
    mov dword ptr [eax], ecx
    pop edi
    pop ebp
    ret
L070:
    mov edx, dword ptr [edi]
    movss xmm2, dword ptr [esi + eax*4 - 4]
    movss xmm1, dword ptr [esi + eax*4]
    movss xmm3, dword ptr [interpolation_unit]
    ucomiss xmm2, xmm1
    lea ecx, [edx + eax*4]
    lahf
    test ah, 044h
    jp short L0A0
    comiss xmm2, xmm0
    jb short L09B
    xorps xmm0, xmm0
    jmp short L0AC
L09B:
    movaps xmm0, xmm3
    jmp short L0AC
L0A0:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
L0AC:
    movd xmm2, dword ptr [ecx - 4]
    mov eax, dword ptr [ebp + 8]
    cvtdq2pd xmm2, xmm2
    subss xmm3, xmm0
    cvtps2pd xmm1, xmm3
    mulsd xmm1, xmm2
    movd xmm2, dword ptr [ecx]
    cvtdq2pd xmm2, xmm2
    cvtss2sd xmm0, xmm0
    mulsd xmm2, xmm0
    addsd xmm1, xmm2
    pop esi
    cvttsd2si ecx, xmm1
    mov dword ptr [eax], ecx
    pop edi
    pop ebp
    ret
L0E1:
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [eax], 080000000h
    pop edi
    pop ebp
    ret
particle_sample_log ENDP
END
