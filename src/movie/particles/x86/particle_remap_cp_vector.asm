.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN SecurityCookie:DWORD
EXTERN VectorOriginZ:DWORD
EXTERN VectorOrigin:DWORD
EXTERN MaxVector:DWORD
EXTERN MaxVectorY:DWORD
EXTERN MaxVectorZ:DWORD
EXTERN FloatOne:DWORD
EXTERN NegFloatMask:DWORD
EXTERN FloatNegOne:DWORD
EXTERN GetControlPointAtTime:NEAR
EXTERN GetControlPointTransformAtTime:NEAR
EXTERN VectorRotate:NEAR
EXTERN CheckSecurityCookie:NEAR

.code
PUBLIC _IfmRemapCPtoVectorOperate
_IfmRemapCPtoVectorOperate PROC
    push ebp
    mov ebp, esp
    sub esp, 074h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push ebx
    mov ebx, dword ptr [ebp + 010h]
    push esi
    push edi
    mov edi, dword ptr [ebp + 8]
    movss xmm0, dword ptr [edi + 034h]
    lea eax, [ebp - 040h]
    push eax
    push ecx
    mov esi, ecx
    mov ecx, dword ptr [esi + 06ch]
    movss dword ptr [esp], xmm0
    push ecx
    mov ecx, edi
    call GetControlPointAtTime
    mov eax, dword ptr [esi + 0a8h]
    movq xmm0, qword ptr [esi + 094h]
    mov edx, dword ptr [esi + 09ch]
    mov dword ptr [ebp - 060h], eax
    mov eax, dword ptr [esi + 078h]
    movq qword ptr [ebp - 05ch], xmm0
    movq xmm0, qword ptr [esi + 0a0h]
    mov dword ptr [ebp - 054h], edx
    movq qword ptr [ebp - 068h], xmm0
    cmp eax, -1
    je near ptr loc_0fb
    movss xmm0, dword ptr [edi + 034h]
    lea ecx, [ebp - 034h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    push eax
    mov ecx, edi
    call GetControlPointTransformAtTime
    mov edx, dword ptr [VectorOriginZ]
    movq xmm0, qword ptr [VectorOrigin]
    lea eax, [ebp - 050h]
    push eax
    lea ecx, [ebp - 034h]
    mov dword ptr [ebp - 048h], edx
    push ecx
    lea edx, [ebp - 05ch]
    push edx
    movq qword ptr [ebp - 050h], xmm0
    call VectorRotate
    movss xmm0, dword ptr [ebp - 050h]
    lea eax, [ebp - 050h]
    push eax
    movss dword ptr [ebp - 05ch], xmm0
    movss xmm0, dword ptr [ebp - 04ch]
    lea ecx, [ebp - 034h]
    push ecx
    lea edx, [ebp - 068h]
    movss dword ptr [ebp - 058h], xmm0
    movss xmm0, dword ptr [ebp - 048h]
    push edx
    movss dword ptr [ebp - 054h], xmm0
    call VectorRotate
    movss xmm0, dword ptr [ebp - 050h]
    movss dword ptr [ebp - 068h], xmm0
    movss xmm0, dword ptr [ebp - 04ch]
    movss dword ptr [ebp - 064h], xmm0
    movss xmm0, dword ptr [ebp - 048h]
    add esp, 018h
    movss dword ptr [ebp - 060h], xmm0
loc_0fb:
    xorps xmm2, xmm2
    movss xmm0, dword ptr [esi + 0b4h]
    comiss xmm0, xmm2
    movss xmm5, dword ptr [ebp - 038h]
    movss xmm1, dword ptr [ebp - 03ch]
    movss xmm3, dword ptr [ebp - 040h]
    movss dword ptr [ebp - 044h], xmm2
    jbe near ptr loc_233
    movss xmm4, dword ptr [ebx]
    movss xmm6, dword ptr [MaxVector]
    ucomiss xmm6, xmm4
    lahf 
    test ah, 044h
    jp short loc_196
    movss xmm6, dword ptr [MaxVectorY]
    ucomiss xmm6, dword ptr [ebx + 4]
    lahf 
    test ah, 044h
    jp short loc_196
    movss xmm6, dword ptr [MaxVectorZ]
    ucomiss xmm6, dword ptr [ebx + 8]
    lahf 
    test ah, 044h
    jp short loc_196
    movss xmm0, dword ptr [FloatOne]
    movss dword ptr [ebp - 044h], xmm0
    movss xmm0, dword ptr [NegFloatMask]
    movaps xmm4, xmm3
    movaps xmm6, xmm1
    movaps xmm7, xmm5
    xorps xmm4, xmm0
    xorps xmm6, xmm0
    xorps xmm7, xmm0
    movss dword ptr [ebx], xmm4
    movss dword ptr [ebx + 4], xmm6
    movss dword ptr [ebx + 8], xmm7
    jmp near ptr loc_233
loc_196:
    addss xmm0, dword ptr [ebx + 0ch]
    ucomiss xmm3, xmm4
    lahf 
    test ah, 044h
    jp short loc_1c2
    ucomiss xmm1, dword ptr [ebx + 4]
    lahf 
    test ah, 044h
    jp short loc_1c2
    ucomiss xmm5, dword ptr [ebx + 8]
    lahf 
    test ah, 044h
    jp short loc_1c2
    movss xmm4, dword ptr [edi + 034h]
    comiss xmm4, xmm0
    jbe short loc_1d6
loc_1c2:
    fld dword ptr [edi + 034h]
    movss dword ptr [ebx], xmm3
    fstp dword ptr [ebx + 0ch]
    movss dword ptr [ebx + 4], xmm1
    movss dword ptr [ebx + 8], xmm5
loc_1d6:
    movss xmm6, dword ptr [ebx + 0ch]
    movss xmm4, dword ptr [edi + 034h]
    ucomiss xmm6, xmm0
    lahf 
    test ah, 044h
    jp short loc_208
    subss xmm4, xmm0
    comiss xmm4, xmm2
    jb short loc_201
    movss xmm0, dword ptr [FloatOne]
    movss dword ptr [ebp - 044h], xmm0
    jmp short loc_233
loc_201:
    movss dword ptr [ebp - 044h], xmm2
    jmp short loc_233
loc_208:
    subss xmm4, xmm6
    subss xmm0, xmm6
    divss xmm4, xmm0
    comiss xmm2, xmm4
    jbe short loc_21e
    movaps xmm4, xmm2
    jmp short loc_22e
loc_21e:
    movss xmm0, dword ptr [FloatOne]
    comiss xmm4, xmm0
    jbe short loc_22e
    movaps xmm4, xmm0
loc_22e:
    movss dword ptr [ebp - 044h], xmm4
loc_233:
    xor ecx, ecx
    mov dword ptr [ebp - 070h], ecx
    cmp dword ptr [edi + 044h], ecx
    jle near ptr loc_6a3
loc_241:
    movss xmm0, dword ptr [esi + 0ach]
    mov eax, ecx
    cdq 
    and edx, 3
    lea ebx, [eax + edx]
    mov eax, dword ptr [edi + 0178h]
    sar ebx, 2
    imul eax, ebx
    mov edx, ecx
    mov ecx, dword ptr [edi + 0118h]
    and edx, 3
    add eax, edx
    movss xmm4, dword ptr [ecx + eax*4]
    comiss xmm0, xmm4
    mov dword ptr [ebp - 074h], ebx
    mov dword ptr [ebp - 06ch], edx
    ja short loc_284
    comiss xmm4, dword ptr [esi + 0b0h]
    jb short loc_2aa
loc_284:
    movss xmm4, dword ptr [FloatNegOne]
    ucomiss xmm0, xmm4
    lahf 
    test ah, 044h
    jnp short loc_2aa
    movss xmm0, dword ptr [esi + 0b0h]
    ucomiss xmm0, xmm4
    lahf 
    test ah, 044h
    jp near ptr loc_693
loc_2aa:
    mov ecx, dword ptr [esi + 070h]
    mov eax, dword ptr [edi + ecx*4 + 0158h]
    movss xmm6, dword ptr [esi + 07ch]
    imul eax, ebx
    movss xmm4, dword ptr [esi + 088h]
    add eax, edx
    mov edx, dword ptr [edi + ecx*4 + 0f8h]
    ucomiss xmm6, xmm4
    lea edx, [edx + eax*4]
    lahf 
    test ah, 044h
    jp short loc_2f0
    subss xmm3, xmm4
    comiss xmm3, xmm2
    jb short loc_2e9
    movss xmm2, dword ptr [ebp - 068h]
    jmp short loc_32c
loc_2e9:
    movss xmm2, dword ptr [ebp - 05ch]
    jmp short loc_32c
loc_2f0:
    subss xmm3, xmm6
    subss xmm4, xmm6
    divss xmm3, xmm4
    comiss xmm2, xmm3
    jbe short loc_306
    movaps xmm3, xmm2
    jmp short loc_316
loc_306:
    movss xmm0, dword ptr [FloatOne]
    comiss xmm3, xmm0
    jbe short loc_316
    movaps xmm3, xmm0
loc_316:
    movss xmm0, dword ptr [ebp - 05ch]
    movss xmm2, dword ptr [ebp - 068h]
    subss xmm2, xmm0
    mulss xmm2, xmm3
    addss xmm2, xmm0
loc_32c:
    movss xmm4, dword ptr [esi + 080h]
    movss xmm3, dword ptr [esi + 08ch]
    movss xmm6, dword ptr [FloatOne]
    ucomiss xmm4, xmm3
    lahf 
    test ah, 044h
    jp short loc_367
    xorps xmm7, xmm7
    subss xmm1, xmm3
    comiss xmm1, xmm7
    jb short loc_360
    movss xmm1, dword ptr [ebp - 064h]
    jmp short loc_3a4
loc_360:
    movss xmm1, dword ptr [ebp - 058h]
    jmp short loc_3a4
loc_367:
    xorps xmm0, xmm0
    subss xmm3, xmm4
    subss xmm1, xmm4
    divss xmm1, xmm3
    movaps xmm3, xmm1
    comiss xmm0, xmm3
    jbe short loc_383
    movaps xmm3, xmm0
    jmp short loc_38b
loc_383:
    comiss xmm3, xmm6
    jbe short loc_38b
    movaps xmm3, xmm6
loc_38b:
    movss xmm0, dword ptr [ebp - 058h]
    movss xmm1, dword ptr [ebp - 064h]
    xorps xmm7, xmm7
    subss xmm1, xmm0
    mulss xmm1, xmm3
    addss xmm1, xmm0
loc_3a4:
    movss xmm4, dword ptr [esi + 084h]
    movss xmm3, dword ptr [esi + 090h]
    ucomiss xmm4, xmm3
    lahf 
    test ah, 044h
    jp short loc_3d4
    subss xmm5, xmm3
    comiss xmm5, xmm7
    jb short loc_3cd
    movss xmm0, dword ptr [ebp - 060h]
    jmp short loc_40b
loc_3cd:
    movss xmm0, dword ptr [ebp - 054h]
    jmp short loc_40b
loc_3d4:
    subss xmm3, xmm4
    subss xmm5, xmm4
    divss xmm5, xmm3
    movaps xmm3, xmm5
    comiss xmm7, xmm3
    jbe short loc_3ed
    movaps xmm3, xmm7
    jmp short loc_3f5
loc_3ed:
    comiss xmm3, xmm6
    jbe short loc_3f5
    movaps xmm3, xmm6
loc_3f5:
    movss xmm4, dword ptr [ebp - 060h]
    subss xmm4, dword ptr [ebp - 054h]
    mulss xmm4, xmm3
    addss xmm4, dword ptr [ebp - 054h]
    movaps xmm0, xmm4
loc_40b:
    cmp byte ptr [esi + 0b8h], 0
    je short loc_455
    mov eax, dword ptr [edi + ecx*4 + 0218h]
    movss xmm6, dword ptr [FloatOne]
    imul eax, ebx
    add eax, dword ptr [ebp - 06ch]
    mov ebx, dword ptr [edi + ecx*4 + 01b8h]
    movss xmm3, dword ptr [ebx + eax*4]
    movss xmm4, dword ptr [ebx + eax*4 + 010h]
    mulss xmm0, dword ptr [ebx + eax*4 + 020h]
    lea eax, [ebx + eax*4]
    mov ebx, dword ptr [ebp - 074h]
    mulss xmm3, xmm2
    mulss xmm4, xmm1
    movaps xmm2, xmm3
    movaps xmm1, xmm4
loc_455:
    cmp byte ptr [esi + 0b9h], 0
    je short loc_477
    movss xmm3, dword ptr [edx]
    movaps xmm4, xmm3
    mulss xmm2, xmm4
    mulss xmm4, xmm1
    mulss xmm3, xmm0
    movaps xmm1, xmm4
    movaps xmm0, xmm3
loc_477:
    movss xmm3, dword ptr [esi + 0b4h]
    comiss xmm3, xmm7
    jbe short loc_4c0
    movss xmm3, dword ptr [edx]
    movss xmm4, dword ptr [edx + 010h]
    movss xmm5, dword ptr [ebp - 044h]
    subss xmm0, dword ptr [edx + 020h]
    movss xmm6, dword ptr [FloatOne]
    subss xmm2, xmm3
    subss xmm1, xmm4
    mulss xmm2, xmm5
    mulss xmm1, xmm5
    mulss xmm0, xmm5
    addss xmm0, dword ptr [edx + 020h]
    addss xmm2, xmm3
    addss xmm1, xmm4
loc_4c0:
    mov eax, 1
    shl eax, cl
    test eax, 0c100c0h
    je short loc_519
    comiss xmm6, xmm2
    jbe short loc_4dd
    comiss xmm7, xmm2
    jbe short loc_4e0
    movaps xmm2, xmm7
    jmp short loc_4e0
loc_4dd:
    movaps xmm2, xmm6
loc_4e0:
    comiss xmm6, xmm1
    movss dword ptr [edx], xmm2
    jbe short loc_4f3
    comiss xmm7, xmm1
    jbe short loc_4f6
    movaps xmm1, xmm7
    jmp short loc_4f6
loc_4f3:
    movaps xmm1, xmm6
loc_4f6:
    comiss xmm6, xmm0
    movss dword ptr [edx + 010h], xmm1
    jbe short loc_511
    comiss xmm7, xmm0
    jbe near ptr loc_67c
    movaps xmm0, xmm7
    jmp near ptr loc_67c
loc_511:
    movaps xmm0, xmm6
    jmp near ptr loc_67c
loc_519:
    test al, 5
    je near ptr loc_673
    mov ecx, dword ptr [edi + 0160h]
    mov eax, dword ptr [edi + 0100h]
    imul ecx, ebx
    add ecx, dword ptr [ebp - 06ch]
    cmp byte ptr [esi + 0bbh], 0
    lea eax, [eax + ecx*4]
    je near ptr loc_603
    cmp byte ptr [esi + 0bah], 0
    je near ptr loc_5dc
    movss xmm7, dword ptr [eax + 010h]
    movss xmm5, dword ptr [edx + 020h]
    movss xmm4, dword ptr [edx + 010h]
    movss xmm3, dword ptr [edx]
    movss xmm6, dword ptr [eax]
    addss xmm5, xmm0
    addss xmm4, xmm1
    movss dword ptr [ebp - 04ch], xmm7
    movss xmm0, dword ptr [ebp - 04ch]
    movss xmm7, dword ptr [eax + 020h]
    addss xmm0, xmm4
    addss xmm3, xmm2
    movss dword ptr [ebp - 04ch], xmm0
    movss xmm0, dword ptr [edi + 048h]
    movaps xmm1, xmm0
    movaps xmm2, xmm0
    mulss xmm0, xmm5
    addss xmm0, xmm5
    movss dword ptr [edx + 020h], xmm0
    movss xmm0, dword ptr [ebp - 04ch]
    mulss xmm1, xmm3
    mulss xmm2, xmm4
    addss xmm1, xmm3
    movss dword ptr [edx], xmm1
    addss xmm2, xmm4
    movss dword ptr [edx + 010h], xmm2
    addss xmm6, xmm3
    addss xmm7, xmm5
    movss dword ptr [eax], xmm6
    movss dword ptr [eax + 010h], xmm0
    movss dword ptr [eax + 020h], xmm7
    jmp near ptr loc_681
loc_5dc:
    movss xmm3, dword ptr [edi + 048h]
    movaps xmm4, xmm3
    mulss xmm4, xmm2
    movaps xmm2, xmm3
    mulss xmm2, xmm1
    mulss xmm3, xmm0
    movss dword ptr [edx], xmm4
    movss dword ptr [edx + 010h], xmm2
    movss dword ptr [edx + 020h], xmm3
    jmp short loc_681
loc_603:
    cmp byte ptr [esi + 0bah], 0
    movaps xmm6, xmm2
    movaps xmm3, xmm1
    movaps xmm7, xmm0
    je short loc_655
    movss xmm7, dword ptr [eax + 010h]
    movss xmm4, dword ptr [edx + 010h]
    movss xmm5, dword ptr [edx + 020h]
    movss xmm6, dword ptr [eax]
    addss xmm2, dword ptr [edx]
    movss dword ptr [ebp - 04ch], xmm7
    movss xmm7, dword ptr [eax + 020h]
    movss xmm3, dword ptr [ebp - 04ch]
    addss xmm4, xmm1
    addss xmm5, xmm0
    movaps xmm1, xmm4
    movaps xmm0, xmm5
    addss xmm6, xmm2
    addss xmm3, xmm1
    addss xmm7, xmm0
loc_655:
    movss dword ptr [edx], xmm2
    movss dword ptr [edx + 010h], xmm1
    movss dword ptr [edx + 020h], xmm0
    movss dword ptr [eax], xmm6
    movss dword ptr [eax + 010h], xmm3
    movss dword ptr [eax + 020h], xmm7
    jmp short loc_681
loc_673:
    movss dword ptr [edx], xmm2
    movss dword ptr [edx + 010h], xmm1
loc_67c:
    movss dword ptr [edx + 020h], xmm0
loc_681:
    movss xmm5, dword ptr [ebp - 038h]
    movss xmm1, dword ptr [ebp - 03ch]
    movss xmm3, dword ptr [ebp - 040h]
    xorps xmm2, xmm2
loc_693:
    mov ecx, dword ptr [ebp - 070h]
    inc ecx
    mov dword ptr [ebp - 070h], ecx
    cmp ecx, dword ptr [edi + 044h]
    jl near ptr loc_241
loc_6a3:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 0ch
_IfmRemapCPtoVectorOperate ENDP
END
