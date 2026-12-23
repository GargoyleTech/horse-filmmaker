.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN SecurityCookie:DWORD
EXTERN FloatOne:DWORD
EXTERN AbsMask:DWORD
EXTERN Float100:DWORD
EXTERN FloatQuarterPercent:DWORD
EXTERN FloatFour:DWORD
EXTERN FloatMinusOne:DWORD
EXTERN Float2Pow32:DWORD
EXTERN FloatHalf:DWORD
EXTERN FloatTwoPi:DWORD
EXTERN FloatTenth:DWORD
EXTERN VectorOrigin:DWORD
EXTERN VectorOriginZ:DWORD
EXTERN FloatOne180:DWORD
EXTERN DoublePi:DWORD
EXTERN GetControlPointTransform:NEAR
EXTERN Bias:NEAR
EXTERN VectorRotate:NEAR
EXTERN CosFloat:NEAR
EXTERN SinFloat:NEAR
EXTERN CheckSecurityCookie:NEAR

.code
PUBLIC _IfmCreatePhyllotaxisScalar
_IfmCreatePhyllotaxisScalar PROC
; Scalar phyllotaxis initializer, transcribed from stock instructions.
    push ebp
    mov ebp, esp
    sub esp, 094h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 018h]
    push ebx
    mov ebx, dword ptr [ebp + 0ch]
    push esi
    mov esi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 060h], eax
    mov eax, dword ptr [esi + 07ch]
    push edi
    mov edi, ecx
    mov ecx, dword ptr [edi + 074h]
    dec eax
    mov dword ptr [ebp - 06ch], ebx
    cmp ecx, eax
    jge short L623F34
    mov eax, ecx
L623F34:
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [esi + 080h]
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [eax + 8]
    lea eax, [ebp - 034h]
    push eax
    push ecx
    mov ecx, esi
    movq qword ptr [ebp - 088h], xmm0
    mov dword ptr [ebp - 080h], edx
    call GetControlPointTransform
    mov ecx, dword ptr [ebp - 060h]
    mov eax, dword ptr [ecx]
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [edi + 09ch]
    movss xmm7, dword ptr [FloatOne]
    movss xmm6, dword ptr [edi + 090h]
    movss xmm3, dword ptr [AbsMask]
    add eax, ecx
    mov dword ptr [ebp - 048h], eax
    mov eax, dword ptr [edi + 078h]
    movss dword ptr [ebp - 078h], xmm0
    xorps xmm0, xmm0
    movss dword ptr [ebp - 038h], xmm7
    movss dword ptr [ebp - 05ch], xmm7
    andps xmm6, xmm3
    cmp eax, -1
    je near ptr L624045
    mov edx, dword ptr [esi + 07ch]
    dec edx
    cmp eax, edx
    jl short L623FB6
    mov eax, edx
L623FB6:
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [esi + 080h]
    movq xmm1, qword ptr [eax]
    mov edx, dword ptr [eax + 8]
    mov eax, dword ptr [edi + 07ch]
    movq qword ptr [ebp - 054h], xmm1
    mov dword ptr [ebp - 04ch], edx
    movss xmm1, dword ptr [ebp + eax*4 - 054h]
    movaps xmm4, xmm1
    subss xmm1, dword ptr [Float100]
    mulss xmm1, dword ptr [FloatQuarterPercent]
    comiss xmm0, xmm1
    jbe short L623FF7
    movaps xmm1, xmm0
    jmp short L623FFF
L623FF7:
    comiss xmm1, xmm7
    jbe short L623FFF
    movaps xmm1, xmm7
L623FFF:
    mulss xmm1, dword ptr [FloatFour]
    movss xmm2, dword ptr [edi + 084h]
    addss xmm1, xmm7
    movss dword ptr [ebp - 05ch], xmm1
    movss xmm1, dword ptr [edi + 088h]
    ucomiss xmm1, dword ptr [FloatMinusOne]
    lahf 
    movaps xmm5, xmm2
    andps xmm5, xmm3
    movss dword ptr [ebp - 044h], xmm5
    test ah, 044h
    jnp short L624085
    movaps xmm7, xmm1
    andps xmm7, xmm3
    movss dword ptr [ebp - 038h], xmm7
    jmp short L62408A
L624045:
    movss xmm1, dword ptr [edi + 088h]
    ucomiss xmm1, dword ptr [FloatMinusOne]
    movss xmm2, dword ptr [edi + 084h]
    lahf 
    movaps xmm5, xmm2
    andps xmm5, xmm3
    movss dword ptr [ebp - 044h], xmm5
    test ah, 044h
    jnp short L624078
    movaps xmm7, xmm1
    andps xmm7, xmm3
    movss dword ptr [ebp - 038h], xmm7
L624078:
    movss xmm3, dword ptr [FloatOne]
    movaps xmm4, xmm3
    jmp short L624092
L624085:
    movss xmm7, dword ptr [ebp - 038h]
L62408A:
    movss xmm3, dword ptr [FloatOne]
L624092:
    ucomiss xmm2, xmm0
    lahf 
    mulss xmm4, xmm6
    movss dword ptr [ebp - 070h], xmm4
    test ah, 044h
    jnp near ptr L624457
    ucomiss xmm1, xmm0
    lahf 
    test ah, 044h
    jnp near ptr L624457
    test ecx, ecx
    je near ptr L624457
    jmp short L6240D5
    nop 
L6240C0:
    movss xmm5, dword ptr [ebp - 044h]
    movss xmm7, dword ptr [ebp - 038h]
    xorps xmm0, xmm0
    movss xmm3, dword ptr [FloatOne]
L6240D5:
    mov eax, ebx
    cdq 
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 0164h]
    sar eax, 2
    imul edx, eax
    dec ecx
    mov dword ptr [ebp + 010h], ecx
    mov ecx, ebx
    mov ebx, dword ptr [esi + 0104h]
    and ecx, 3
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 0f8h]
    mov dword ptr [ebp - 068h], edx
    mov edx, dword ptr [esi + 0158h]
    imul edx, eax
    add edx, ecx
    lea ebx, [ebx + edx*4]
    mov edx, dword ptr [esi + 0160h]
    imul edx, eax
    mov eax, dword ptr [esi + 0100h]
    add edx, ecx
    lea ecx, [eax + edx*4]
    mov edx, dword ptr [ebp - 060h]
    mov eax, dword ptr [edx]
    mov dword ptr [ebp - 07ch], ecx
    fild dword ptr [edx]
    test eax, eax
    jns short L62413C
    fadd dword ptr [Float2Pow32]
L62413C:
    movss xmm2, dword ptr [edi + 094h]
    fstp dword ptr [ebp - 03ch]
    ucomiss xmm2, dword ptr [FloatHalf]
    movss xmm1, dword ptr [ebp - 03ch]
    lahf 
    test ah, 044h
    jnp short L62419F
    movd xmm0, dword ptr [ebp - 048h]
    cvtdq2ps xmm0, xmm0
    comiss xmm0, xmm3
    ja short L624169
    movaps xmm0, xmm3
L624169:
    sub esp, 8
    movss dword ptr [esp + 4], xmm2
    divss xmm1, xmm0
    movss dword ptr [esp], xmm1
    call Bias
    fstp dword ptr [ebp - 058h]
    movss xmm2, dword ptr [ebp - 058h]
    movss xmm1, dword ptr [ebp - 03ch]
    movss xmm5, dword ptr [ebp - 044h]
    movss xmm7, dword ptr [ebp - 038h]
    xorps xmm0, xmm0
    add esp, 8
    jmp short L6241A7
L62419F:
    movaps xmm2, xmm3
    movss dword ptr [ebp - 058h], xmm2
L6241A7:
    movss xmm3, dword ptr [edi + 09ch]
    ucomiss xmm3, dword ptr [FloatHalf]
    lahf 
    test ah, 044h
    jnp short L624207
    movd xmm0, dword ptr [ebp - 048h]
    movss xmm2, dword ptr [FloatOne]
    cvtdq2ps xmm0, xmm0
    comiss xmm0, xmm2
    ja short L6241D4
    movaps xmm0, xmm2
L6241D4:
    sub esp, 8
    movss dword ptr [esp + 4], xmm3
    divss xmm1, xmm0
    movss dword ptr [esp], xmm1
    call Bias
    fstp st(0)
    movss xmm2, dword ptr [ebp - 058h]
    movss xmm1, dword ptr [ebp - 03ch]
    movss xmm5, dword ptr [ebp - 044h]
    movss xmm7, dword ptr [ebp - 038h]
    xorps xmm0, xmm0
    add esp, 8
L624207:
    movss xmm4, dword ptr [edi + 090h]
    movss xmm3, dword ptr [FloatMinusOne]
    ucomiss xmm4, xmm3
    lahf 
    test ah, 044h
    jnp near ptr L624321
    cmp byte ptr [edi + 0a1h], 0
    jne near ptr L624321
    movss xmm4, dword ptr [edi + 088h]
    ucomiss xmm4, xmm3
    lahf 
    test ah, 044h
    jnp short L6242A2
    movd xmm3, dword ptr [ebp - 048h]
    movss xmm4, dword ptr [edi + 098h]
    cvtdq2ps xmm3, xmm3
    ucomiss xmm0, xmm3
    lahf 
    mulss xmm2, xmm1
    test ah, 044h
    jp short L624284
    subss xmm2, xmm3
    comiss xmm2, xmm0
    jb short L624276
    movaps xmm0, xmm7
    mulss xmm0, dword ptr [ebp - 05ch]
    mulss xmm0, xmm5
    jmp short L6242CE
L624276:
    movaps xmm0, xmm4
    mulss xmm0, dword ptr [ebp - 05ch]
    mulss xmm0, xmm5
    jmp short L6242CE
L624284:
    movaps xmm0, xmm7
    subss xmm0, xmm4
    mulss xmm0, xmm2
    divss xmm0, xmm3
    addss xmm0, xmm4
    mulss xmm0, dword ptr [ebp - 05ch]
    mulss xmm0, xmm5
    jmp short L6242CE
L6242A2:
    movaps xmm0, xmm1
    mulss xmm0, dword ptr [FloatTwoPi]
    mulss xmm0, xmm2
    mulss xmm0, dword ptr [FloatTenth]
    sqrtss xmm0, xmm0
    mulss xmm0, dword ptr [ebp - 05ch]
    mulss xmm0, xmm5
    addss xmm0, dword ptr [edi + 098h]
L6242CE:
    movss xmm2, dword ptr [FloatOne]
    movss dword ptr [ebp - 040h], xmm0
    movd xmm0, dword ptr [ebp - 048h]
    cvtdq2ps xmm0, xmm0
    comiss xmm0, xmm2
    ja short L6242EB
    movaps xmm0, xmm2
L6242EB:
    movss xmm2, dword ptr [ebp - 078h]
    sub esp, 8
    divss xmm1, xmm0
    movss dword ptr [esp + 4], xmm2
    sqrtss xmm0, xmm1
    movss dword ptr [esp], xmm0
    call Bias
    fmul dword ptr [ebp - 070h]
    movss xmm1, dword ptr [ebp - 03ch]
    add esp, 8
    fadd dword ptr [edi + 080h]
    fstp dword ptr [ebp - 064h]
    jmp short L62433A
L624321:
    movaps xmm0, xmm1
    mulss xmm0, dword ptr [FloatTwoPi]
    sqrtss xmm0, xmm0
    movss dword ptr [ebp - 040h], xmm0
    movss dword ptr [ebp - 064h], xmm1
L62433A:
    movq xmm0, qword ptr [VectorOrigin]
    mov ecx, dword ptr [VectorOriginZ]
    movq qword ptr [ebp - 054h], xmm0
    movss xmm0, dword ptr [edi + 08ch]
    mulss xmm0, xmm1
    mulss xmm0, dword ptr [FloatOne180]
    cvtps2pd xmm0, xmm0
    mulsd xmm0, qword ptr [DoublePi]
    cvtpd2ps xmm0, xmm0
    mov dword ptr [ebp - 04ch], ecx
    movss dword ptr [ebp - 074h], xmm0
    call CosFloat
    mulss xmm0, dword ptr [ebp - 064h]
    movss dword ptr [ebp - 054h], xmm0
    movss xmm0, dword ptr [ebp - 074h]
    call SinFloat
    cmp byte ptr [edi + 0a0h], 0
    mulss xmm0, dword ptr [ebp - 064h]
    movss dword ptr [ebp - 050h], xmm0
    je short L6243D6
    mov edx, dword ptr [ebp - 04ch]
    movq xmm0, qword ptr [ebp - 054h]
    lea eax, [ebp - 054h]
    push eax
    lea ecx, [ebp - 034h]
    mov dword ptr [ebp - 08ch], edx
    push ecx
    lea edx, [ebp - 094h]
    push edx
    movq qword ptr [ebp - 094h], xmm0
    call VectorRotate
    movss xmm0, dword ptr [ebp - 050h]
    add esp, 0ch
L6243D6:
    movss xmm1, dword ptr [ebp - 054h]
    addss xmm0, dword ptr [ebp - 084h]
    mov eax, dword ptr [ebp - 07ch]
    addss xmm1, dword ptr [ebp - 088h]
    movaps xmm2, xmm0
    movss xmm0, dword ptr [ebp - 04ch]
    addss xmm0, dword ptr [ebp - 080h]
    movaps xmm3, xmm1
    movss dword ptr [ebx], xmm3
    movaps xmm4, xmm2
    movss dword ptr [ebx + 010h], xmm4
    movaps xmm5, xmm0
    movss dword ptr [ebx + 020h], xmm5
    movss dword ptr [eax], xmm1
    movss dword ptr [eax + 010h], xmm2
    movss dword ptr [eax + 020h], xmm0
    cmp byte ptr [edi + 0a2h], 0
    mov eax, dword ptr [ebp - 068h]
    je short L624437
    movss xmm0, dword ptr [eax]
    mulss xmm0, dword ptr [ebp - 040h]
    jmp short L62443C
L624437:
    movss xmm0, dword ptr [ebp - 040h]
L62443C:
    mov ebx, dword ptr [ebp - 06ch]
    mov ecx, dword ptr [ebp + 010h]
    movss dword ptr [eax], xmm0
    mov eax, dword ptr [ebp - 060h]
    inc dword ptr [eax]
    inc ebx
    mov dword ptr [ebp - 06ch], ebx
    test ecx, ecx
    jne near ptr L6240C0
L624457:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 014h
_IfmCreatePhyllotaxisScalar ENDP
END
