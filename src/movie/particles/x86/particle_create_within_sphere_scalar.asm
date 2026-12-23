.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN GetHighestControlPoint:NEAR
EXTERN RandomVectorInUnitSphere:NEAR
EXTERN VectorNormalize:NEAR
EXTERN GetControlPointTransformAtTime:NEAR
EXTERN VectorTransform:NEAR
EXTERN GetControlPointAtTime:NEAR
EXTERN PowFloat:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN SecurityCookie:DWORD
EXTERN FloatOne:DWORD
EXTERN FloatZero:DWORD
EXTERN FloatSign:DWORD
EXTERN Float8388608:DWORD
EXTERN RandomFloats:DWORD
EXTERN AbsFloatMask:DWORD
EXTERN VectorOriginZ:DWORD
EXTERN VectorOrigin:DWORD
EXTERN NegFloatMask:DWORD

.code
PUBLIC _IfmCreateWithinSphereScalar
_IfmCreateWithinSphereScalar PROC
    push ebp
    mov ebp, esp
    sub esp, 090h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    movss xmm3, dword ptr [FloatOne]
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, ecx
    mov eax, dword ptr [edi + 094h]
    mov ecx, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 050h], ecx
    movss dword ptr [ebp - 070h], xmm3
    movss dword ptr [ebp - 064h], xmm3
    movss dword ptr [ebp - 06ch], xmm3
    cmp eax, -1
    jle short loc_085
    mov edx, dword ptr [esi + 07ch]
    dec edx
    cmp eax, edx
    jl short loc_04c
    mov eax, edx
loc_04c:
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [esi + 080h]
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    movq qword ptr [ebp - 05ch], xmm0
    movss xmm0, dword ptr [ebp - 05ch]
    movss dword ptr [ebp - 070h], xmm0
    movss xmm0, dword ptr [ebp - 058h]
    mov dword ptr [ebp - 054h], eax
    movss dword ptr [ebp - 064h], xmm0
    movss xmm0, dword ptr [ebp - 054h]
    movss dword ptr [ebp - 06ch], xmm0
loc_085:
    cmp dword ptr [ebp + 010h], 0
    je near ptr loc_6e0
    push ebx
    jmp short loc_09d
loc_092:
    movss xmm3, dword ptr [FloatOne]
    mov ecx, dword ptr [ebp - 050h]
loc_09d:
    mov ebx, dword ptr [esi + 0f8h]
    mov eax, ecx
    cdq 
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 0158h]
    sar eax, 2
    imul edx, eax
    movss xmm1, dword ptr [esi + 034h]
    dec dword ptr [ebp + 010h]
    and ecx, 3
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 0118h]
    mov dword ptr [ebp - 044h], edx
    mov edx, dword ptr [esi + 0178h]
    imul edx, eax
    add edx, ecx
    movss xmm2, dword ptr [ebx + edx*4]
    movaps xmm0, xmm1
    subss xmm0, dword ptr [esi + 048h]
    comiss xmm2, xmm0
    movss dword ptr [ebp - 04ch], xmm2
    ja short loc_0f7
    movss dword ptr [ebp - 04ch], xmm0
loc_0f7:
    mov edx, dword ptr [esi + 0160h]
    mov ebx, dword ptr [edi + 090h]
    imul edx, eax
    mov eax, dword ptr [esi + 0100h]
    add edx, ecx
    cmp byte ptr [edi + 0a6h], 0
    lea ecx, [eax + edx*4]
    mov dword ptr [ebp - 060h], ecx
    je near ptr loc_223
    movss xmm0, dword ptr [edi + 0a8h]
    ucomiss xmm0, dword ptr [FloatZero]
    lahf 
    movss dword ptr [ebp - 068h], xmm3
    test ah, 044h
    jnp short loc_14c
    comiss xmm0, xmm1
    ja short loc_143
    movaps xmm1, xmm0
loc_143:
    divss xmm1, xmm0
    movss dword ptr [ebp - 068h], xmm1
loc_14c:
    mov ecx, esi
    call GetHighestControlPoint
    cmp ebx, eax
    jle short loc_15b
    mov eax, ebx
    jmp short loc_162
loc_15b:
    mov ecx, esi
    call GetHighestControlPoint
loc_162:
    mov ecx, dword ptr [edi + 090h]
    movss xmm2, dword ptr [ebp - 068h]
    xorps xmm3, xmm3
    comiss xmm3, xmm2
    movss xmm4, dword ptr [FloatOne]
    xorps xmm1, xmm1
    xorps xmm0, xmm0
    cvtsi2ss xmm1, ecx
    cvtsi2ss xmm0, eax
    jbe short loc_190
    movaps xmm2, xmm3
    jmp short loc_198
loc_190:
    comiss xmm2, xmm4
    jbe short loc_198
    movaps xmm2, xmm4
loc_198:
    mov eax, dword ptr [esi + 0364h]
    subss xmm0, xmm1
    mulss xmm2, xmm0
    movss xmm0, dword ptr [FloatSign]
    addss xmm2, xmm1
    movss xmm1, dword ptr [Float8388608]
    andps xmm0, xmm2
    movaps xmm3, xmm0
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
    lea edx, [eax + 1]
    mov dword ptr [esi + 0364h], edx
    cmpnless xmm1, xmm3
    andps xmm1, xmm4
    subss xmm0, xmm1
    cvttss2si edx, xmm0
    sub edx, ecx
    inc edx
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    mov edx, dword ptr [esi + 0368h]
    add edx, eax
    and edx, 0fffh
    mulss xmm0, dword ptr [edx*4 + RandomFloats]
    cvttss2si ebx, xmm0
    add ebx, ecx
loc_223:
    mov ecx, dword ptr [esi + 0364h]
    lea eax, [ebp - 040h]
    push eax
    push ecx
    mov ecx, esi
    call RandomVectorInUnitSphere
    fstp dword ptr [ebp - 048h]
    add dword ptr [esi + 0364h], 3
    cmp byte ptr [edi + 0a5h], 0
    movss xmm2, dword ptr [ebp - 040h]
    je short loc_2a0
    movss xmm1, dword ptr [edi + 084h]
    xorps xmm0, xmm0
    movss xmm3, dword ptr [AbsFloatMask]
    ucomiss xmm1, xmm0
    lahf 
    test ah, 044h
    jnp short loc_26c
    andps xmm2, xmm3
loc_26c:
    movss xmm1, dword ptr [edi + 088h]
    ucomiss xmm1, xmm0
    movss xmm1, dword ptr [ebp - 03ch]
    lahf 
    test ah, 044h
    jnp short loc_285
    andps xmm1, xmm3
loc_285:
    movss xmm4, dword ptr [edi + 08ch]
    ucomiss xmm4, xmm0
    movss xmm0, dword ptr [ebp - 038h]
    lahf 
    test ah, 044h
    jnp short loc_2aa
    andps xmm0, xmm3
    jmp short loc_2aa
loc_2a0:
    movss xmm0, dword ptr [ebp - 038h]
    movss xmm1, dword ptr [ebp - 03ch]
loc_2aa:
    movss xmm3, dword ptr [edi + 078h]
    mulss xmm1, dword ptr [edi + 07ch]
    mulss xmm0, dword ptr [edi + 080h]
    lea edx, [ebp - 040h]
    mulss xmm3, xmm2
    push edx
    movss dword ptr [ebp - 040h], xmm3
    movss dword ptr [ebp - 03ch], xmm1
    movss dword ptr [ebp - 038h], xmm0
    call VectorNormalize
    fstp st(0)
    movss xmm0, dword ptr [edi + 074h]
    subss xmm0, dword ptr [edi + 070h]
    mulss xmm0, dword ptr [ebp - 048h]
    addss xmm0, dword ptr [edi + 070h]
    movss xmm2, dword ptr [ebp - 040h]
    movss xmm3, dword ptr [ebp - 03ch]
    movss xmm4, dword ptr [ebp - 038h]
    movaps xmm1, xmm0
    mulss xmm1, xmm2
    movss dword ptr [ebp - 05ch], xmm2
    movaps xmm2, xmm0
    mulss xmm2, xmm3
    movss dword ptr [ebp - 058h], xmm3
    movss xmm3, dword ptr [ebp - 070h]
    add esp, 4
    cmp byte ptr [edi + 0a7h], 0
    mulss xmm0, xmm4
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    mulss xmm0, xmm3
    movss dword ptr [ebp - 054h], xmm4
    movss dword ptr [ebp - 040h], xmm1
    movss dword ptr [ebp - 03ch], xmm2
    movss dword ptr [ebp - 038h], xmm0
    je short loc_3aa
    cmp byte ptr [edi + 0a4h], 0
    je short loc_3aa
    movss xmm0, dword ptr [ebp - 04ch]
    lea eax, [ebp - 034h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    push ebx
    mov ecx, esi
    call GetControlPointTransformAtTime
    mov ecx, dword ptr [VectorOriginZ]
    movq xmm0, qword ptr [VectorOrigin]
    lea edx, [ebp - 080h]
    push edx
    lea eax, [ebp - 034h]
    mov dword ptr [ebp - 078h], ecx
    push eax
    lea ecx, [ebp - 040h]
    push ecx
    movq qword ptr [ebp - 080h], xmm0
    call VectorTransform
    movss xmm1, dword ptr [ebp - 07ch]
    movss xmm0, dword ptr [ebp - 080h]
    movss dword ptr [ebp - 03ch], xmm1
    movss xmm1, dword ptr [ebp - 078h]
    add esp, 0ch
    jmp short loc_3f0
loc_3aa:
    movss xmm0, dword ptr [ebp - 04ch]
    lea edx, [ebp - 090h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    push ebx
    mov ecx, esi
    call GetControlPointAtTime
    movss xmm1, dword ptr [ebp - 08ch]
    addss xmm1, dword ptr [ebp - 03ch]
    movss xmm0, dword ptr [ebp - 090h]
    addss xmm0, dword ptr [ebp - 040h]
    movss dword ptr [ebp - 03ch], xmm1
    movss xmm1, dword ptr [ebp - 088h]
    addss xmm1, dword ptr [ebp - 038h]
loc_3f0:
    cmp dword ptr [ebp - 060h], 0
    mov eax, dword ptr [ebp - 044h]
    movss dword ptr [ebp - 040h], xmm0
    movss dword ptr [ebp - 038h], xmm1
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp - 03ch]
    movss dword ptr [eax + 010h], xmm0
    movss xmm0, dword ptr [ebp - 038h]
    movss dword ptr [eax + 020h], xmm0
    je near ptr loc_6d2
    test byte ptr [ebp + 014h], 4
    je near ptr loc_6d2
    xorps xmm4, xmm4
    movss xmm0, dword ptr [edi + 09ch]
    comiss xmm0, xmm4
    movaps xmm6, xmm4
    movaps xmm7, xmm4
    jbe near ptr loc_4d5
    mov eax, dword ptr [esi + 0364h]
    movss xmm1, dword ptr [edi + 098h]
    mov edx, dword ptr [esi + 0368h]
    add edx, eax
    movss dword ptr [ebp - 084h], xmm1
    movss xmm1, dword ptr [edi + 0a0h]
    lea ecx, [eax + 1]
    and edx, 0fffh
    movss dword ptr [ebp - 074h], xmm0
    mov dword ptr [esi + 0364h], ecx
    movss xmm0, dword ptr [edx*4 + RandomFloats]
    call PowFloat
    movss xmm2, dword ptr [ebp - 084h]
    movss xmm1, dword ptr [ebp - 074h]
    movss xmm4, dword ptr [ebp - 05ch]
    movss xmm6, dword ptr [ebp - 058h]
    movss xmm7, dword ptr [ebp - 054h]
    subss xmm1, xmm2
    mulss xmm0, xmm1
    movss xmm1, dword ptr [NegFloatMask]
    addss xmm0, xmm2
    mulss xmm0, dword ptr [ebp - 064h]
    mulss xmm4, xmm0
    mulss xmm6, xmm0
    mulss xmm7, xmm0
    xorps xmm4, xmm1
    xorps xmm6, xmm1
    xorps xmm7, xmm1
loc_4d5:
    mov eax, dword ptr [esi + 07ch]
    dec eax
    mov dword ptr [ebp - 048h], eax
    mov dword ptr [ebp - 044h], ebx
    cmp ebx, eax
    jl short loc_4e6
    mov dword ptr [ebp - 044h], eax
loc_4e6:
    mov eax, dword ptr [esi + 0364h]
    mov edx, dword ptr [esi + 0368h]
    movss xmm1, dword ptr [edi + 0ach]
    movss xmm0, dword ptr [edi + 0b8h]
    add edx, eax
    lea ecx, [eax + 1]
    mov eax, dword ptr [ebp - 044h]
    subss xmm0, xmm1
    mov dword ptr [esi + 0364h], ecx
    and edx, 0fffh
    mulss xmm0, dword ptr [edx*4 + RandomFloats]
    mov edx, dword ptr [esi + 080h]
    lea eax, [eax + eax*4]
    addss xmm0, xmm1
    shl eax, 5
    movss xmm1, dword ptr [eax + edx*1 + 018h]
    movss xmm2, dword ptr [eax + edx*1 + 01ch]
    movss xmm3, dword ptr [eax + edx*1 + 020h]
    lea eax, [eax + edx*1 + 018h]
    mov eax, dword ptr [ebp - 048h]
    mulss xmm1, xmm0
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    movss xmm0, dword ptr [ebp - 06ch]
    mulss xmm1, xmm0
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    subss xmm4, xmm1
    movaps xmm5, xmm4
    subss xmm6, xmm2
    subss xmm7, xmm3
    mov dword ptr [ebp - 044h], ebx
    cmp ebx, eax
    jl short loc_582
    mov dword ptr [ebp - 044h], eax
loc_582:
    mov eax, dword ptr [esi + 0368h]
    movss xmm2, dword ptr [edi + 0b0h]
    movss xmm1, dword ptr [edi + 0bch]
    add eax, ecx
    and eax, 0fffh
    subss xmm1, xmm2
    lea edx, [ecx + 1]
    mov ecx, dword ptr [esi + 080h]
    mov dword ptr [esi + 0364h], edx
    mulss xmm1, dword ptr [eax*4 + RandomFloats]
    mov eax, dword ptr [ebp - 044h]
    lea eax, [eax + eax*4]
    shl eax, 5
    movss xmm3, dword ptr [eax + ecx*1 + 034h]
    movss xmm4, dword ptr [eax + ecx*1 + 038h]
    addss xmm1, xmm2
    movss xmm2, dword ptr [eax + ecx*1 + 030h]
    lea eax, [eax + ecx*1 + 030h]
    mov eax, dword ptr [ebp - 048h]
    mulss xmm2, xmm1
    mulss xmm3, xmm1
    mulss xmm4, xmm1
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    mulss xmm4, xmm0
    subss xmm5, xmm2
    subss xmm6, xmm3
    subss xmm7, xmm4
    cmp ebx, eax
    jl short loc_60b
    mov ebx, eax
loc_60b:
    movss xmm2, dword ptr [edi + 0b4h]
    movss xmm1, dword ptr [edi + 0c0h]
    lea eax, [edx + 1]
    mov dword ptr [esi + 0364h], eax
    mov eax, dword ptr [esi + 0368h]
    subss xmm1, xmm2
    add eax, edx
    and eax, 0fffh
    mulss xmm1, dword ptr [eax*4 + RandomFloats]
    addss xmm1, xmm2
    lea edx, [ebx + ebx*4]
    shl edx, 5
    movss xmm2, dword ptr [edx + ecx*1 + 024h]
    movss xmm3, dword ptr [edx + ecx*1 + 028h]
    movss xmm4, dword ptr [edx + ecx*1 + 02ch]
    lea eax, [edx + ecx*1 + 024h]
    mov eax, dword ptr [ebp - 060h]
    mulss xmm2, xmm1
    mulss xmm2, xmm0
    mulss xmm3, xmm1
    mulss xmm3, xmm0
    mulss xmm4, xmm1
    mulss xmm4, xmm0
    movss xmm0, dword ptr [esi + 04ch]
    subss xmm5, xmm2
    movaps xmm1, xmm0
    movaps xmm2, xmm0
    subss xmm6, xmm3
    subss xmm7, xmm4
    mulss xmm0, xmm7
    addss xmm0, dword ptr [ebp - 038h]
    movss dword ptr [ebp - 038h], xmm0
    mulss xmm1, xmm5
    addss xmm1, dword ptr [ebp - 040h]
    mulss xmm2, xmm6
    addss xmm2, dword ptr [ebp - 03ch]
    movss dword ptr [ebp - 03ch], xmm2
    movss dword ptr [ebp - 040h], xmm1
    movss dword ptr [eax], xmm1
    movss xmm0, dword ptr [ebp - 03ch]
    movss dword ptr [eax + 010h], xmm0
    movss xmm0, dword ptr [ebp - 038h]
    movss dword ptr [eax + 020h], xmm0
loc_6d2:
    inc dword ptr [ebp - 050h]
    cmp dword ptr [ebp + 010h], 0
    jne near ptr loc_092
    pop ebx
loc_6e0:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 014h
_IfmCreateWithinSphereScalar ENDP
END
