.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN Ceil:NEAR
EXTERN VectorOrigin:DWORD
EXTERN VectorOriginY:DWORD
EXTERN VectorOriginZ:DWORD
EXTERN FloatSign:DWORD
EXTERN FloatIntegralLimit:DWORD
EXTERN FloatOne:DWORD
EXTERN RandomFloats:DWORD

.code
PUBLIC _IfmCreateFromParentScalar
_IfmCreateFromParentScalar PROC
    push ebp
    mov ebp, esp
    sub esp, 030h
    push ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    mov eax, dword ptr [esi + 0a0h]
    push edi
    mov dword ptr [ebp - 010h], ecx
    test eax, eax
    jne near ptr loc_00e8
    cmp dword ptr [ebp + 010h], eax
    je near ptr loc_0652
    mov ecx, dword ptr [ebp + 0ch]
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; alignment nop
loc_0030:
    mov edi, dword ptr [esi + 0f8h]
    mov ebx, dword ptr [esi + 0100h]
    movss xmm0, dword ptr [VectorOrigin]
    mov eax, ecx
    cdq 
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 0158h]
    sar eax, 2
    imul edx, eax
    and ecx, 3
    add edx, ecx
    lea edx, [edi + edx*4]
    mov edi, dword ptr [esi + 0160h]
    imul edi, eax
    movss dword ptr [edx], xmm0
    movss xmm0, dword ptr [VectorOriginY]
    movss dword ptr [edx + 010h], xmm0
    movss xmm0, dword ptr [VectorOriginZ]
    movss dword ptr [edx + 020h], xmm0
    movss xmm0, dword ptr [VectorOrigin]
    dec dword ptr [ebp + 010h]
    add edi, ecx
    movss dword ptr [ebx + edi*4], xmm0
    movss xmm0, dword ptr [VectorOriginY]
    lea edi, [ebx + edi*4]
    movss dword ptr [edi + 010h], xmm0
    movss xmm0, dword ptr [VectorOriginZ]
    movss dword ptr [edi + 020h], xmm0
    mov edx, dword ptr [esi + 015ch]
    imul edx, eax
    mov eax, dword ptr [esi + 0fch]
    add edx, ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea eax, [eax + edx*4]
    inc ecx
    cmp dword ptr [ebp + 010h], 0
    fld dword ptr [eax]
    mov dword ptr [ebp + 0ch], ecx
    fstp dword ptr [eax]
    jne near ptr loc_0030
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 014h
loc_00e8:
    mov eax, dword ptr [eax + 044h]
    test eax, eax
    jne near ptr loc_01b3
    cmp dword ptr [ebp + 010h], eax
    je near ptr loc_0652
    xorps xmm0, xmm0
    mov edi, dword ptr [ebp + 0ch]
loc_0102:
    mov ebx, dword ptr [esi + 0fch]
    mov eax, edi
    cdq 
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 015ch]
    sar eax, 2
    imul edx, eax
    mov ecx, edi
    and ecx, 3
    add edx, ecx
    movss dword ptr [ebx + edx*4], xmm0
    mov edx, dword ptr [esi + 0158h]
    mov ebx, dword ptr [esi + 0f8h]
    imul edx, eax
    movss xmm1, dword ptr [VectorOrigin]
    dec dword ptr [ebp + 010h]
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 0160h]
    imul ebx, eax
    mov eax, dword ptr [esi + 0100h]
    movss dword ptr [edx], xmm1
    movss xmm1, dword ptr [VectorOriginY]
    movss dword ptr [edx + 010h], xmm1
    movss xmm1, dword ptr [VectorOriginZ]
    movss dword ptr [edx + 020h], xmm1
    movss xmm1, dword ptr [VectorOrigin]
    add ebx, ecx
    lea eax, [eax + ebx*4]
    movss dword ptr [eax], xmm1
    movss xmm1, dword ptr [VectorOriginY]
    movss dword ptr [eax + 010h], xmm1
    movss xmm1, dword ptr [VectorOriginZ]
    inc edi
    cmp dword ptr [ebp + 010h], 0
    movss dword ptr [eax + 020h], xmm1
    jne near ptr loc_0102
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 014h
loc_01b3:
    movss xmm2, dword ptr [ecx + 078h]
    movss xmm0, dword ptr [FloatSign]
    movss xmm1, dword ptr [FloatIntegralLimit]
    movss xmm4, dword ptr [FloatOne]
    xorps xmm5, xmm5
    andps xmm0, xmm2
    movaps xmm3, xmm0
    xor edx, edx
    dec eax
    sets dl
    movaps xmm0, xmm2
    xorps xmm0, xmm3
    cmpltss xmm0, xmm1
    andps xmm1, xmm0
    orps xmm1, xmm3
    movaps xmm0, xmm2
    addss xmm0, xmm1
    subss xmm0, xmm1
    movaps xmm1, xmm0
    subss xmm1, xmm2
    dec edx
    and edx, eax
    cmpnless xmm1, xmm3
    andps xmm1, xmm4
    subss xmm0, xmm1
    subss xmm2, xmm0
    ucomiss xmm2, xmm5
    lahf 
    mov dword ptr [ebp - 8], edx
    mov byte ptr [ebp + 0bh], 1
    test ah, 044h
    jp short loc_0229
    mov byte ptr [ebp + 0bh], 0
loc_0229:
    cmp dword ptr [ebp + 010h], 0
    je near ptr loc_0652
    jmp short loc_024e
    jmp short loc_0240
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; alignment nop
    mov edi, edi
loc_0240:
    movss xmm4, dword ptr [FloatOne]
    xorps xmm5, xmm5
    mov edx, dword ptr [ebp - 8]
loc_024e:
    dec dword ptr [ebp + 010h]
    cmp byte ptr [ecx + 074h], 0
    xorps xmm0, xmm0
    je short loc_02b5
    mov eax, dword ptr [esi + 0364h]
    lea ecx, [eax + 1]
    mov dword ptr [esi + 0364h], ecx
    mov ecx, dword ptr [esi + 0368h]
    add ecx, eax
    and ecx, 0fffh
    cmp byte ptr [ebp + 0bh], 0
    je short loc_0293
    cvtsi2ss xmm0, edx
    mov edx, dword ptr [ebp + 018h]
    mulss xmm0, dword ptr [ecx*4 + RandomFloats]
    movss dword ptr [edx], xmm0
    jmp short loc_02cb
loc_0293:
    mov eax, dword ptr [ebp + 018h]
    inc edx
    cvtsi2ss xmm0, edx
    mulss xmm0, dword ptr [ecx*4 + RandomFloats]
    cvttss2si edx, xmm0
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    movss dword ptr [eax], xmm0
    jmp short loc_02cb
loc_02b5:
    mov ecx, dword ptr [ebp + 018h]
    movss xmm1, dword ptr [ecx]
    cvtsi2ss xmm0, edx
    comiss xmm1, xmm0
    jbe short loc_02cb
    mov edx, ecx
    movss dword ptr [edx], xmm5
loc_02cb:
    mov ebx, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [esi + 0f8h]
    mov eax, ebx
    cdq 
    and edx, 3
    lea edi, [edx + eax*1]
    mov eax, dword ptr [esi + 0158h]
    sar edi, 2
    imul eax, edi
    movss xmm0, dword ptr [FloatSign]
    movss xmm1, dword ptr [FloatIntegralLimit]
    and ebx, 3
    add eax, ebx
    lea edx, [ecx + eax*4]
    mov eax, dword ptr [esi + 0160h]
    mov ecx, dword ptr [esi + 0100h]
    imul eax, edi
    add eax, ebx
    mov dword ptr [ebp - 018h], edx
    lea edx, [ecx + eax*4]
    mov eax, dword ptr [ebp + 018h]
    movss xmm7, dword ptr [eax]
    movaps xmm2, xmm7
    andps xmm0, xmm2
    movaps xmm3, xmm0
    mov dword ptr [ebp - 014h], edx
    movaps xmm0, xmm2
    xorps xmm0, xmm3
    cmpltss xmm0, xmm1
    andps xmm1, xmm0
    orps xmm1, xmm3
    movaps xmm0, xmm2
    addss xmm0, xmm1
    subss xmm0, xmm1
    movaps xmm1, xmm0
    subss xmm1, xmm2
    cmpnless xmm1, xmm3
    andps xmm1, xmm4
    subss xmm0, xmm1
    cvttss2si ecx, xmm0
    mov eax, ecx
    cdq 
    and edx, 3
    add edx, eax
    mov eax, dword ptr [esi + 0a0h]
    sar edx, 2
    imul edx, dword ptr [eax + 0158h]
    mov eax, ecx
    and eax, 3
    add edx, eax
    mov eax, dword ptr [esi + 0a0h]
    mov eax, dword ptr [eax + 0f8h]
    lea edx, [eax + edx*4]
    mov dword ptr [ebp - 0ch], edx
    mov eax, ecx
    cdq 
    and edx, 3
    add edx, eax
    mov eax, dword ptr [esi + 0a0h]
    sar edx, 2
    imul edx, dword ptr [eax + 0160h]
    mov eax, dword ptr [eax + 0100h]
    movss xmm1, dword ptr [esi + 034h]
    and ecx, 3
    add edx, ecx
    lea ecx, [eax + edx*4]
    mov edx, dword ptr [esi + 0178h]
    mov eax, dword ptr [esi + 0118h]
    imul edx, edi
    add edx, ebx
    movss xmm2, dword ptr [eax + edx*4]
    movaps xmm0, xmm1
    subss xmm0, dword ptr [esi + 048h]
    ucomiss xmm0, xmm1
    lahf 
    test ah, 044h
    jp short loc_03ef
    subss xmm2, xmm1
    comiss xmm2, xmm5
    jb short loc_0400
    movaps xmm0, xmm4
    jmp short loc_0412
loc_03ef:
    subss xmm2, xmm0
    subss xmm1, xmm0
    divss xmm2, xmm1
    comiss xmm5, xmm2
    jbe short loc_0405
loc_0400:
    movaps xmm0, xmm5
    jmp short loc_0412
loc_0405:
    comiss xmm2, xmm4
    jbe short loc_040f
    movaps xmm0, xmm4
    jmp short loc_0412
loc_040f:
    movaps xmm0, xmm2
loc_0412:
    cmp byte ptr [ebp + 0bh], 0
    mov eax, dword ptr [ebp - 0ch]
    movss xmm1, dword ptr [eax]
    movss xmm2, dword ptr [eax + 010h]
    movss xmm3, dword ptr [eax + 020h]
    movss xmm4, dword ptr [ecx]
    movss xmm5, dword ptr [ecx + 010h]
    movss xmm6, dword ptr [ecx + 020h]
    movss dword ptr [ebp - 4], xmm0
    movss dword ptr [ebp - 024h], xmm1
    movss dword ptr [ebp - 020h], xmm2
    movss dword ptr [ebp - 01ch], xmm3
    movss dword ptr [ebp - 030h], xmm4
    movss dword ptr [ebp - 02ch], xmm5
    movss dword ptr [ebp - 028h], xmm6
    je near ptr loc_05c3
    fild dword ptr [ebp - 8]
    xorps xmm0, xmm0
    sub esp, 8
    cvtps2pd xmm0, xmm7
    fstp dword ptr [ebp - 0ch]
    movsd qword ptr [esp], xmm0
    call Ceil
    fld dword ptr [ebp - 0ch]
    fxch st(1)
    add esp, 8
    fcomip st, st(1)
    fstp st(0)
    jbe short loc_048c
    movss xmm0, dword ptr [ebp - 0ch]
    jmp short loc_04ae
loc_048c:
    mov ecx, dword ptr [ebp + 018h]
    movss xmm0, dword ptr [ecx]
    sub esp, 8
    cvtps2pd xmm0, xmm0
    movsd qword ptr [esp], xmm0
    call Ceil
    fstp dword ptr [ebp - 0ch]
    movss xmm0, dword ptr [ebp - 0ch]
    add esp, 8
loc_04ae:
    mov edx, dword ptr [ebp + 018h]
    mov ecx, dword ptr [esi + 0a0h]
    mov ebx, dword ptr [ecx + 0f8h]
    cvttss2si edi, xmm0
    movss xmm0, dword ptr [edx]
    movss xmm1, dword ptr [FloatSign]
    mov eax, edi
    movss xmm2, dword ptr [FloatIntegralLimit]
    cdq 
    and edx, 3
    add eax, edx
    mov edx, edi
    mov edi, dword ptr [ecx + 0158h]
    movss xmm4, dword ptr [FloatOne]
    sar eax, 2
    imul edi, eax
    movss xmm7, dword ptr [ebp - 028h]
    andps xmm1, xmm0
    movaps xmm3, xmm1
    and edx, 3
    add edi, edx
    lea edi, [ebx + edi*4]
    mov ebx, dword ptr [ecx + 0160h]
    imul ebx, eax
    mov eax, dword ptr [ecx + 0100h]
    movaps xmm1, xmm0
    xorps xmm1, xmm3
    cmpltss xmm1, xmm2
    andps xmm2, xmm1
    orps xmm2, xmm3
    movaps xmm1, xmm0
    addss xmm1, xmm2
    subss xmm1, xmm2
    movaps xmm2, xmm1
    subss xmm2, xmm0
    cmpnless xmm2, xmm3
    movss xmm3, dword ptr [edi + 020h]
    subss xmm3, dword ptr [ebp - 01ch]
    andps xmm2, xmm4
    subss xmm1, xmm2
    movss xmm2, dword ptr [edi + 010h]
    subss xmm2, dword ptr [ebp - 020h]
    subss xmm0, xmm1
    movss xmm1, dword ptr [edi]
    subss xmm1, dword ptr [ebp - 024h]
    add ebx, edx
    movss xmm4, dword ptr [eax + ebx*4]
    movss xmm5, dword ptr [eax + ebx*4 + 010h]
    movss xmm6, dword ptr [eax + ebx*4 + 020h]
    subss xmm4, dword ptr [ebp - 030h]
    subss xmm5, dword ptr [ebp - 02ch]
    lea eax, [eax + ebx*4]
    subss xmm6, xmm7
    mulss xmm1, xmm0
    addss xmm1, dword ptr [ebp - 024h]
    mulss xmm2, xmm0
    addss xmm2, dword ptr [ebp - 020h]
    mulss xmm3, xmm0
    addss xmm3, dword ptr [ebp - 01ch]
    mulss xmm4, xmm0
    addss xmm4, dword ptr [ebp - 030h]
    mulss xmm5, xmm0
    addss xmm5, dword ptr [ebp - 02ch]
    mulss xmm6, xmm0
    movss xmm0, dword ptr [ebp - 4]
    addss xmm6, xmm7
loc_05c3:
    mov ecx, dword ptr [ebp - 010h]
    mov eax, dword ptr [ebp - 014h]
    inc dword ptr [ebp + 0ch]
    cmp dword ptr [ebp + 010h], 0
    subss xmm1, xmm4
    subss xmm2, xmm5
    subss xmm3, xmm6
    mulss xmm1, xmm0
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    movss xmm0, dword ptr [ecx + 070h]
    addss xmm1, xmm4
    addss xmm2, xmm5
    addss xmm3, xmm6
    subss xmm4, xmm1
    mulss xmm4, xmm0
    subss xmm5, xmm2
    mulss xmm5, xmm0
    subss xmm6, xmm3
    mulss xmm6, xmm0
    addss xmm4, xmm1
    movss dword ptr [eax], xmm4
    addss xmm5, xmm2
    movss dword ptr [eax + 010h], xmm5
    addss xmm6, xmm3
    movss dword ptr [eax + 020h], xmm6
    mov eax, dword ptr [ebp - 018h]
    movss dword ptr [eax], xmm1
    movss dword ptr [eax + 010h], xmm2
    movss dword ptr [eax + 020h], xmm3
    mov eax, dword ptr [ebp + 018h]
    movss xmm0, dword ptr [ecx + 078h]
    addss xmm0, dword ptr [eax]
    movss dword ptr [eax], xmm0
    jne near ptr loc_0240
loc_0652:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 014h
_IfmCreateFromParentScalar ENDP
END
