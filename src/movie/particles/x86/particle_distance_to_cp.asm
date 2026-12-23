.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN SecurityCookie:DWORD
EXTERN FourOnes:DWORD
EXTERN FourZeros:DWORD
EXTERN FloatOne:DWORD
EXTERN FourNegativeOnes:DWORD
EXTERN FloatNegOne:DWORD
EXTERN ParticleSystemMgr:DWORD
EXTERN CheckSecurityCookie:NEAR

.code
PUBLIC _IfmDistanceToCPOperate
_IfmDistanceToCPOperate PROC
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 01a8h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push esi
    push edi
    mov edi, dword ptr [ebx + 8]
    mov esi, ecx
    mov ecx, dword ptr [edi + 07ch]
    mov eax, dword ptr [esi + 080h]
    dec ecx
    cmp eax, ecx
    jl short loc_671bad
    mov eax, ecx
loc_671bad:
    lea ecx, [eax + eax*4]
    mov eax, dword ptr [edi + 080h]
    shl ecx, 5
    movq xmm0, qword ptr [ecx + eax]
    movq qword ptr [ebp - 0ach], xmm0
    mov edx, dword ptr [ecx + eax + 8]
    mov ecx, dword ptr [esi + 06ch]
    mov dword ptr [ebp - 0a4h], edx
    mov eax, 0aaaaaaabh
    mul dword ptr [edi + 0158h]
    movss xmm0, dword ptr [ebp - 0ach]
    mov eax, dword ptr [edi + 0f8h]
    movaps xmm2, xmmword ptr [FourOnes]
    movaps xmm3, xmmword ptr [FourZeros]
    shufps xmm0, xmm0, 0
    shr edx, 3
    movaps xmmword ptr [ebp - 0170h], xmm0
    movss xmm0, dword ptr [ebp - 0a8h]
    shufps xmm0, xmm0, 0
    mov dword ptr [ebp - 084h], edx
    mov edx, dword ptr [edi + ecx*4 + 0f8h]
    movaps xmmword ptr [ebp - 0160h], xmm0
    movss xmm0, dword ptr [ebp - 0a4h]
    mov dword ptr [ebp - 0b4h], edx
    mov edx, dword ptr [edi + ecx*4 + 0218h]
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 0150h], xmm0
    movss xmm0, dword ptr [ebx + 0ch]
    mov dword ptr [ebp - 088h], eax
    mov eax, dword ptr [edi + ecx*4 + 0158h]
    mov ecx, dword ptr [edi + ecx*4 + 01b8h]
    shr edx, 2
    shufps xmm0, xmm0, 0
    mov dword ptr [ebp - 08ch], edx
    movaps xmmword ptr [ebp - 0180h], xmm0
    movss xmm0, dword ptr [esi + 078h]
    mov dword ptr [ebp - 090h], ecx
    mov ecx, dword ptr [esi + 06ch]
    mov edx, 1
    shufps xmm0, xmm0, 0
    shl edx, cl
    movaps xmm1, xmm0
    movss xmm0, dword ptr [esi + 07ch]
    shr eax, 2
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 0110h], xmm1
    movaps xmmword ptr [ebp - 0140h], xmm0
    test edx, 010080h
    je short loc_671ccd
    maxps xmm1, xmm3
    maxps xmm0, xmm3
    minps xmm1, xmm2
    minps xmm0, xmm2
    movaps xmmword ptr [ebp - 0110h], xmm1
    movaps xmmword ptr [ebp - 0140h], xmm0
loc_671ccd:
    mov ecx, dword ptr [edi + 030h]
    movss xmm0, dword ptr [esi + 070h]
    movss xmm3, dword ptr [FloatOne]
    shl eax, 4
    mov dword ptr [ebp - 080h], ecx
    mov ecx, dword ptr [ebp - 084h]
    shufps xmm0, xmm0, 0
    mov dword ptr [ebp - 0b8h], eax
    mov eax, dword ptr [ebp - 08ch]
    lea edi, [ecx + ecx*2]
    movaps xmmword ptr [ebp - 0130h], xmm0
    movss xmm0, dword ptr [esi + 074h]
    shl edi, 4
    shl eax, 4
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 0120h], xmm0
    mov dword ptr [ebp - 0bch], eax
loc_671d1f:
    cmp byte ptr [esi + 0116h], 0
    mov eax, dword ptr [ebp - 088h]
    movaps xmm4, xmmword ptr [eax]
    movaps xmm5, xmmword ptr [eax + 010h]
    movaps xmm6, xmmword ptr [eax + 020h]
    movaps xmm2, xmm4
    subps xmm2, xmmword ptr [ebp - 0170h]
    movaps xmm0, xmm5
    subps xmm0, xmmword ptr [ebp - 0160h]
    movaps xmm1, xmm6
    subps xmm1, xmmword ptr [ebp - 0150h]
    mulps xmm2, xmm2
    mulps xmm0, xmm0
    addps xmm2, xmm0
    movaps xmm0, xmmword ptr [FourNegativeOnes]
    mulps xmm1, xmm1
    addps xmm2, xmm1
    sqrtps xmm1, xmm2
    movaps xmmword ptr [ebp - 01a0h], xmm1
    je short loc_671d90
    movaps xmm2, xmmword ptr [ebp - 0130h]
    movaps xmm0, xmm1
    cmpleps xmm0, xmmword ptr [ebp - 0120h]
    cmpleps xmm2, xmm1
    andps xmm0, xmm2
loc_671d90:
    movmskps ecx, xmm0
    mov dword ptr [ebp - 07ch], ecx
    test ecx, ecx
    je near ptr loc_6721c3
    cmp byte ptr [esi + 084h], 0
    je near ptr loc_672133
    movss xmm0, dword ptr [esi + 010ch]
    ucomiss xmm0, dword ptr [FloatNegOne]
    lahf 
    movaps xmmword ptr [ebp - 040h], xmm4
    movaps xmmword ptr [ebp - 030h], xmm5
    movaps xmmword ptr [ebp - 020h], xmm6
    test ah, 044h
    jnp near ptr loc_671e84
    xorps xmm2, xmm2
    movss xmm2, xmm0
    movaps xmm0, xmm2
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 0190h], xmm0
    cmpltps xmm0, xmm1
    movmskps edx, xmm0
    test edx, edx
    je near ptr loc_671e84
    movaps xmm1, xmm4
    mulps xmm1, xmm4
    movaps xmm2, xmm5
    mulps xmm2, xmm5
    addps xmm1, xmm2
    movaps xmm2, xmm6
    mulps xmm2, xmm6
    addps xmm1, xmm2
    rsqrtps xmm7, xmm1
    movaps xmm1, xmm7
    mulps xmm1, xmm4
    movaps xmm2, xmm5
    mulps xmm2, xmm7
    movaps xmm3, xmm6
    mulps xmm3, xmm7
    movaps xmm7, xmmword ptr [ebp - 0190h]
    mulps xmm1, xmm7
    addps xmm1, xmmword ptr [ebp - 0170h]
    mulps xmm3, xmm7
    addps xmm3, xmmword ptr [ebp - 0150h]
    mulps xmm2, xmm7
    addps xmm2, xmmword ptr [ebp - 0160h]
    movaps xmm7, xmm1
    movaps xmm1, xmm2
    movaps xmm2, xmm3
    movaps xmm3, xmm0
    andnps xmm3, xmm4
    andps xmm7, xmm0
    andps xmm1, xmm0
    movaps xmm4, xmm0
    andps xmm2, xmm0
    orps xmm3, xmm7
    andnps xmm4, xmm5
    andnps xmm0, xmm6
    orps xmm1, xmm4
    orps xmm2, xmm0
    movaps xmmword ptr [ebp - 040h], xmm3
    movss xmm3, dword ptr [FloatOne]
    movaps xmmword ptr [ebp - 030h], xmm1
    movaps xmmword ptr [ebp - 020h], xmm2
loc_671e84:
    movss dword ptr [ebp - 09ch], xmm3
    movss dword ptr [ebp - 0a0h], xmm3
    movss dword ptr [ebp - 098h], xmm3
    movss dword ptr [ebp - 094h], xmm3
    test cl, 1
    je near ptr loc_671f32
    mov eax, dword ptr [ParticleSystemMgr]
    mov ecx, dword ptr [eax + 013ch]
    movss xmm0, dword ptr [ebp - 040h]
    push 0
    lea eax, [ebp - 078h]
    push eax
    mov eax, dword ptr [esi + 0108h]
    push eax
    movss dword ptr [ebp - 0e0h], xmm0
    movss xmm0, dword ptr [ebp - 030h]
    push 0
    movss dword ptr [ebp - 0dch], xmm0
    movss xmm0, dword ptr [ebp - 020h]
    push 02004081h
    lea eax, [ebp - 0e0h]
    push eax
    movss dword ptr [ebp - 0d8h], xmm0
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 02ch]
    lea eax, [ebp - 0ach]
    push eax
    call edx
    movss xmm0, dword ptr [ebp - 04ch]
    movss xmm3, dword ptr [FloatOne]
    ucomiss xmm0, xmm3
    lahf 
    test ah, 044h
    jnp short loc_671f32
    movss xmm1, dword ptr [esi + 0110h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 094h], xmm1
loc_671f32:
    test byte ptr [ebp - 07ch], 2
    je near ptr loc_671fc1
    mov eax, dword ptr [ParticleSystemMgr]
    mov ecx, dword ptr [eax + 013ch]
    movss xmm0, dword ptr [ebp - 03ch]
    push 0
    lea eax, [ebp - 078h]
    push eax
    mov eax, dword ptr [esi + 0108h]
    push eax
    movss dword ptr [ebp - 0c8h], xmm0
    movss xmm0, dword ptr [ebp - 02ch]
    push 0
    movss dword ptr [ebp - 0c4h], xmm0
    movss xmm0, dword ptr [ebp - 01ch]
    push 02004081h
    lea eax, [ebp - 0c8h]
    push eax
    movss dword ptr [ebp - 0c0h], xmm0
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 02ch]
    lea eax, [ebp - 0ach]
    push eax
    call edx
    movss xmm0, dword ptr [ebp - 04ch]
    movss xmm3, dword ptr [FloatOne]
    ucomiss xmm0, xmm3
    lahf 
    test ah, 044h
    jnp short loc_671fc1
    movss xmm1, dword ptr [esi + 0110h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 098h], xmm1
loc_671fc1:
    test byte ptr [ebp - 07ch], 4
    je near ptr loc_672050
    mov eax, dword ptr [ParticleSystemMgr]
    mov ecx, dword ptr [eax + 013ch]
    movss xmm0, dword ptr [ebp - 038h]
    push 0
    lea eax, [ebp - 078h]
    push eax
    mov eax, dword ptr [esi + 0108h]
    push eax
    movss dword ptr [ebp - 0d4h], xmm0
    movss xmm0, dword ptr [ebp - 028h]
    push 0
    movss dword ptr [ebp - 0d0h], xmm0
    movss xmm0, dword ptr [ebp - 018h]
    push 02004081h
    lea eax, [ebp - 0d4h]
    push eax
    movss dword ptr [ebp - 0cch], xmm0
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 02ch]
    lea eax, [ebp - 0ach]
    push eax
    call edx
    movss xmm0, dword ptr [ebp - 04ch]
    movss xmm3, dword ptr [FloatOne]
    ucomiss xmm0, xmm3
    lahf 
    test ah, 044h
    jnp short loc_672050
    movss xmm1, dword ptr [esi + 0110h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 0a0h], xmm1
loc_672050:
    test byte ptr [ebp - 07ch], 8
    je near ptr loc_6720df
    mov eax, dword ptr [ParticleSystemMgr]
    mov ecx, dword ptr [eax + 013ch]
    movss xmm0, dword ptr [ebp - 034h]
    push 0
    lea eax, [ebp - 078h]
    push eax
    mov eax, dword ptr [esi + 0108h]
    push eax
    movss dword ptr [ebp - 0ech], xmm0
    movss xmm0, dword ptr [ebp - 024h]
    push 0
    movss dword ptr [ebp - 0e8h], xmm0
    movss xmm0, dword ptr [ebp - 014h]
    push 02004081h
    lea eax, [ebp - 0ech]
    push eax
    movss dword ptr [ebp - 0e4h], xmm0
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 02ch]
    lea eax, [ebp - 0ach]
    push eax
    call edx
    movss xmm0, dword ptr [ebp - 04ch]
    movss xmm3, dword ptr [FloatOne]
    ucomiss xmm0, xmm3
    lahf 
    test ah, 044h
    jnp short loc_6720df
    movss xmm1, dword ptr [esi + 0110h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 09ch], xmm1
loc_6720df:
    movss xmm0, dword ptr [ebp - 094h]
    mov eax, dword ptr [ebp - 088h]
    movss dword ptr [ebp - 0100h], xmm0
    movss xmm0, dword ptr [ebp - 098h]
    movss dword ptr [ebp - 0fch], xmm0
    movss xmm0, dword ptr [ebp - 0a0h]
    movss dword ptr [ebp - 0f8h], xmm0
    movss xmm0, dword ptr [ebp - 09ch]
    movss dword ptr [ebp - 0f4h], xmm0
    movaps xmm1, xmmword ptr [ebp - 0100h]
    mulps xmm1, xmmword ptr [ebp - 01a0h]
loc_672133:
    cmp byte ptr [esi + 0114h], 0
    movaps xmm2, xmmword ptr [ebp - 0120h]
    movaps xmm4, xmmword ptr [ebp - 0130h]
    movaps xmm0, xmm2
    cmpeqps xmm0, xmm4
    movaps xmm5, xmm0
    subps xmm2, xmm4
    andnps xmm5, xmm2
    movaps xmm2, xmmword ptr [FourOnes]
    andps xmm0, xmm2
    orps xmm5, xmm0
    movaps xmm0, xmmword ptr [FourZeros]
    subps xmm1, xmm4
    divps xmm1, xmm5
    minps xmm2, xmm1
    maxps xmm0, xmm2
    movaps xmm2, xmmword ptr [ebp - 0140h]
    subps xmm2, xmmword ptr [ebp - 0110h]
    mulps xmm0, xmm2
    addps xmm0, xmmword ptr [ebp - 0110h]
    je short loc_67219b
    mov ecx, dword ptr [ebp - 090h]
    mulps xmm0, xmmword ptr [ecx]
loc_67219b:
    cmp byte ptr [esi + 0115h], 0
    je short loc_6721ad
    mov edx, dword ptr [ebp - 0b4h]
    mulps xmm0, xmmword ptr [edx]
loc_6721ad:
    mov ecx, dword ptr [ebp - 0b4h]
    subps xmm0, xmmword ptr [ecx]
    mulps xmm0, xmmword ptr [ebp - 0180h]
    addps xmm0, xmmword ptr [ecx]
    movaps xmmword ptr [ecx], xmm0
loc_6721c3:
    mov ecx, dword ptr [ebp - 0bch]
    add dword ptr [ebp - 090h], ecx
    add eax, edi
    mov dword ptr [ebp - 088h], eax
    mov eax, dword ptr [ebp - 0b8h]
    add dword ptr [ebp - 0b4h], eax
    dec dword ptr [ebp - 080h]
    jne near ptr loc_671d1f
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0ch
_IfmDistanceToCPOperate ENDP
END
