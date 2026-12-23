; Vector BuildNormalizedLayer; three-byte long-form LEA is alignment padding.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ExtractAnimValue:NEAR
EXTERN SetBoolValue:NEAR
EXTERN SetFloatValue:NEAR
EXTERN SetInteger:NEAR
EXTERN SetFloat:NEAR
EXTERN SetTime:NEAR
EXTERN GetCompressedVector:NEAR
EXTERN FindOrAddKey:NEAR
EXTERN GetLayer:NEAR
EXTERN FloatOne:BYTE
EXTERN FloatHalf:BYTE
EXTERN FloatTen:BYTE
EXTERN FloatMax:BYTE
EXTERN FloatNegativeMax:BYTE
EXTERN DataModel:BYTE
EXTERN LayerClass:BYTE
EXTERN VectorThreshold:BYTE
EXTERN FloatScratch:BYTE
EXTERN VectorScratch:BYTE
EXTERN VectorGuard:BYTE
.code
PUBLIC _MovieObjectsBuildNormalizedVector
_MovieObjectsBuildNormalizedVector PROC
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0FFFFFFF0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 068h
    cmp dword ptr [ebx + 8], 3
    push esi
    mov esi, ecx
    push edi
    mov dword ptr [ebp - 030h], esi
    jne NEAR PTR L_05c7
    mov eax, dword ptr [esi + 05Ch]
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov edi, eax
    test edi, edi
    je NEAR PTR L_05c7
    push ecx
    mov ecx, dword ptr [LayerClass]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, edi
    call eax
    test al, al
    je NEAR PTR L_05c7
    mov ecx, dword ptr [ebx + 010h]
    push ecx
    mov ecx, esi
    call GetLayer
    xor esi, esi
    mov dword ptr [ebp - 8], eax
    cmp eax, esi
    je NEAR PTR L_05c7
    movss xmm1, dword ptr [FloatNegativeMax]
    mov ecx, dword ptr [edi + 074h]
    movss xmm0, dword ptr [FloatMax]
    movaps xmm4, xmm1
    movaps xmm2, xmm1
    movss dword ptr [ebp - 03Ch], xmm0
    movss dword ptr [ebp - 038h], xmm0
    movss dword ptr [ebp - 034h], xmm0
    movss dword ptr [ebp - 048h], xmm4
    movss dword ptr [ebp - 044h], xmm1
    movss dword ptr [ebp - 040h], xmm2
    mov dword ptr [ebp - 014h], ecx
    cmp ecx, esi
    jle NEAR PTR L_0192
    mov dword ptr [ebp - 0Ch], esi
L_00c0:
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 0D0h]
    mov ecx, edi
    call eax
    test al, al
    jne SHORT L_00db
    mov eax, dword ptr [edi + 098h]
    add eax, dword ptr [ebp - 0Ch]
    jmp SHORT L_0100
L_00db:
    mov eax, 1
    test byte ptr [VectorGuard], al
    jne SHORT L_00ee
    or dword ptr [VectorGuard], eax
L_00ee:
    push OFFSET VectorScratch
    push esi
    mov ecx, edi
    call GetCompressedVector
    mov eax, OFFSET VectorScratch
L_0100:
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [eax + 8]
    movss xmm1, dword ptr [ebp - 03Ch]
    movq qword ptr [ebp - 05Ch], xmm0
    movss xmm0, dword ptr [ebp - 05Ch]
    comiss xmm1, xmm0
    mov dword ptr [ebp - 054h], ecx
    jbe SHORT L_0123
    movss dword ptr [ebp - 03Ch], xmm0
L_0123:
    movss xmm4, dword ptr [ebp - 048h]
    comiss xmm0, xmm4
    jbe SHORT L_0135
    movaps xmm4, xmm0
    movss dword ptr [ebp - 048h], xmm4
L_0135:
    movss xmm0, dword ptr [ebp - 058h]
    movss xmm1, dword ptr [ebp - 038h]
    comiss xmm1, xmm0
    jbe SHORT L_0149
    movss dword ptr [ebp - 038h], xmm0
L_0149:
    movss xmm1, dword ptr [ebp - 044h]
    comiss xmm0, xmm1
    jbe SHORT L_015b
    movaps xmm1, xmm0
    movss dword ptr [ebp - 044h], xmm1
L_015b:
    movss xmm0, dword ptr [ebp - 054h]
    movss xmm2, dword ptr [ebp - 034h]
    comiss xmm2, xmm0
    jbe SHORT L_016f
    movss dword ptr [ebp - 034h], xmm0
L_016f:
    movss xmm2, dword ptr [ebp - 040h]
    comiss xmm0, xmm2
    jbe SHORT L_0181
    movaps xmm2, xmm0
    movss dword ptr [ebp - 040h], xmm2
L_0181:
    add dword ptr [ebp - 0Ch], 0Ch
    inc esi
    cmp esi, dword ptr [ebp - 014h]
    jl NEAR PTR L_00c0
    mov eax, dword ptr [ebp - 8]
L_0192:
    movss xmm3, dword ptr [FloatHalf]
    movss xmm0, dword ptr [VectorThreshold]
    mulss xmm0, dword ptr [FloatTen]
    addss xmm1, dword ptr [ebp - 038h]
    addss xmm2, dword ptr [ebp - 034h]
    mulss xmm0, xmm3
    movaps xmm5, xmm0
    movaps xmm7, xmm0
    movaps xmm6, xmm0
    movss xmm0, dword ptr [ebp - 03Ch]
    addss xmm0, xmm4
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    mulss xmm0, xmm3
    movaps xmm3, xmm0
    movaps xmm4, xmm1
    movss dword ptr [ebp - 058h], xmm5
    subss xmm4, xmm5
    subss xmm3, xmm6
    comiss xmm3, dword ptr [ebp - 03Ch]
    movaps xmm5, xmm2
    subss xmm5, xmm7
    addss xmm0, xmm6
    addss xmm1, xmm7
    addss xmm2, xmm7
    ja SHORT L_0207
    movss dword ptr [ebp - 03Ch], xmm3
L_0207:
    comiss xmm4, dword ptr [ebp - 038h]
    ja SHORT L_0212
    movss dword ptr [ebp - 038h], xmm4
L_0212:
    comiss xmm5, dword ptr [ebp - 034h]
    ja SHORT L_021d
    movss dword ptr [ebp - 034h], xmm5
L_021d:
    movss xmm3, dword ptr [ebp - 048h]
    comiss xmm3, xmm0
    ja SHORT L_022c
    movss dword ptr [ebp - 048h], xmm0
L_022c:
    movss xmm0, dword ptr [ebp - 044h]
    comiss xmm0, xmm1
    ja SHORT L_023b
    movss dword ptr [ebp - 044h], xmm1
L_023b:
    movss xmm0, dword ptr [ebp - 040h]
    comiss xmm0, xmm2
    ja SHORT L_024a
    movss dword ptr [ebp - 040h], xmm2
L_024a:
    mov ecx, dword ptr [eax + 074h]
    xor edi, edi
    mov dword ptr [ebp - 014h], ecx
    mov dword ptr [ebp - 0Ch], edi
    cmp ecx, edi
    jle NEAR PTR L_0417
    mov ecx, dword ptr [ebx + 0Ch]
    lea edx, [ebp - 05Ch]
    sub ecx, edx
    mov dword ptr [ebp - 028h], ecx
    mov dword ptr [ebp - 010h], edi
    jmp SHORT L_0276
    db 08dh, 049h, 0 ; alignment nop
L_0270:
    mov edi, dword ptr [ebp - 0Ch]
    mov eax, dword ptr [ebp - 8]
L_0276:
    mov ecx, dword ptr [eax + 068h]
    mov edx, dword ptr [ecx + edi*4]
    mov dword ptr [ebp - 024h], edx
    mov edx, dword ptr [eax]
    mov ecx, eax
    mov eax, dword ptr [edx + 0D0h]
    call eax
    test al, al
    jne SHORT L_02a0
    mov ecx, dword ptr [ebp - 8]
    mov eax, dword ptr [ecx + 098h]
    add eax, dword ptr [ebp - 010h]
    jmp NEAR PTR L_035a
L_02a0:
    mov eax, 1
    test byte ptr [VectorGuard], al
    jne SHORT L_02b3
    or dword ptr [VectorGuard], eax
L_02b3:
    mov edx, dword ptr [ebp - 8]
    mov esi, dword ptr [edx + 0B0h]
    movss xmm0, dword ptr [esi]
    push OFFSET VectorScratch
    push ecx
    movss dword ptr [esp], xmm0
    lea eax, [esi + 020h]
    push eax
    push edi
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 4]
    add esp, 010h
    push OFFSET VectorScratch+4
    push ecx
    mov ecx, dword ptr [esi + 018h]
    movss dword ptr [esp], xmm0
    add ecx, esi
    push ecx
    push edi
    call ExtractAnimValue
    mov edx, dword ptr [esi + 01Ch]
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    push OFFSET VectorScratch+8
    push ecx
    movss dword ptr [esp], xmm0
    add edx, esi
    push edx
    push edi
    call ExtractAnimValue
    movss xmm0, dword ptr [VectorScratch]
    addss xmm0, dword ptr [esi + 0Ch]
    movss dword ptr [VectorScratch], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [VectorScratch+4]
    movss dword ptr [VectorScratch+4], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [VectorScratch+8]
    add esp, 010h
    movss dword ptr [VectorScratch+8], xmm0
    mov eax, OFFSET VectorScratch
L_035a:
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 05Ch], xmm0
    mov eax, dword ptr [eax + 8]
    mov dword ptr [ebp - 054h], eax
    lea edi, [ebp - 05Ch]
    mov dword ptr [ebp - 020h], 3
L_0373:
    mov edx, dword ptr [ebp - 028h]
    mov esi, dword ptr [edx + edi*1]
    mov ecx, dword ptr [ebp - 024h]
    mov dword ptr [ebp - 018h], ecx
    mov dword ptr [ebp - 02Ch], 0
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0CCh]
    mov ecx, esi
    call edx
    push 0
    push edi
    xor eax, eax
    push eax
    mov eax, dword ptr [ebp - 018h]
    push eax
    mov ecx, esi
    call FindOrAddKey
    lea ecx, [ebp - 018h]
    push ecx
    push eax
    lea ecx, [esi + 068h]
    mov dword ptr [ebp - 01Ch], eax
    call SetTime
    mov edx, dword ptr [ebp - 01Ch]
    push edi
    push edx
    lea ecx, [esi + 098h]
    call SetFloat
    mov eax, dword ptr [esi + 05Ch]
    test eax, eax
    je SHORT L_03f7
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je SHORT L_03f7
    mov ecx, dword ptr [ebp - 01Ch]
    lea eax, [ebp - 02Ch]
    push eax
    push ecx
    lea ecx, [esi + 080h]
    call SetInteger
L_03f7:
    add edi, 4
    dec dword ptr [ebp - 020h]
    jne NEAR PTR L_0373
    mov eax, dword ptr [ebp - 0Ch]
    add dword ptr [ebp - 010h], 0Ch
    inc eax
    mov dword ptr [ebp - 0Ch], eax
    cmp eax, dword ptr [ebp - 014h]
    jl NEAR PTR L_0270
L_0417:
    xor esi, esi
    mov dword ptr [ebp - 0Ch], esi
L_041c:
    mov edx, dword ptr [ebx + 0Ch]
    mov eax, dword ptr [esi + edx*1]
    mov eax, dword ptr [eax + 074h]
    xor edi, edi
    mov dword ptr [ebp - 020h], eax
    test eax, eax
    jle NEAR PTR L_04e6
    movss xmm0, dword ptr [ebp + esi*1 - 03Ch]
    movss dword ptr [ebp - 028h], xmm0
    movss xmm0, dword ptr [ebp + esi*1 - 048h]
    movss dword ptr [ebp - 024h], xmm0
L_0448:
    mov ecx, dword ptr [ebx + 0Ch]
    mov ecx, dword ptr [esi + ecx*1]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0D0h]
    mov dword ptr [ebp - 02Ch], ecx
    call eax
    test al, al
    jne SHORT L_046d
    mov ecx, dword ptr [ebp - 02Ch]
    mov edx, dword ptr [ecx + 098h]
    lea eax, [edx + edi*4]
    jmp SHORT L_0472
L_046d:
    mov eax, OFFSET FloatScratch
L_0472:
    movss xmm1, dword ptr [ebp - 028h]
    movss xmm2, dword ptr [ebp - 024h]
    movss xmm0, dword ptr [eax]
    ucomiss xmm1, xmm2
    lahf 
    test ah, 044h
    jp SHORT L_04a6
    xorps xmm1, xmm1
    subss xmm0, xmm2
    comiss xmm0, xmm1
    jb SHORT L_049f
    movss xmm0, dword ptr [FloatOne]
    jmp SHORT L_04b2
L_049f:
    movss dword ptr [ebp - 014h], xmm1
    jmp SHORT L_04b7
L_04a6:
    subss xmm0, xmm1
    subss xmm2, xmm1
    divss xmm0, xmm2
L_04b2:
    movss dword ptr [ebp - 014h], xmm0
L_04b7:
    mov eax, dword ptr [ebx + 0Ch]
    mov esi, dword ptr [esi + eax*1]
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0CCh]
    mov ecx, esi
    call eax
    lea ecx, [ebp - 014h]
    push ecx
    push edi
    lea ecx, [esi + 098h]
    call SetFloat
    mov esi, dword ptr [ebp - 0Ch]
    inc edi
    cmp edi, dword ptr [ebp - 020h]
    jl NEAR PTR L_0448
L_04e6:
    mov edi, dword ptr [ebp - 030h]
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 0F0h]
    mov ecx, edi
    call eax
    test al, al
    je NEAR PTR L_05b8
    mov ecx, dword ptr [ebx + 0Ch]
    mov ecx, dword ptr [esi + ecx*1]
    cmp dword ptr [ecx + 05Ch], 0
    je NEAR PTR L_05b8
    movss xmm0, dword ptr [edi + 0F4h]
    movss xmm1, dword ptr [edi + 0F0h]
    movss xmm2, dword ptr [edi + 0ECh]
    mulss xmm0, xmm0
    mulss xmm2, xmm2
    mulss xmm1, xmm1
    addss xmm2, xmm1
    movss xmm1, dword ptr [ebp + esi*1 - 03Ch]
    addss xmm2, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm2
    sqrtss xmm0, xmm0
    movaps xmmword ptr [ebp - 060h], xmm0
    movss xmm0, dword ptr [ebp + esi*1 - 048h]
    ucomiss xmm1, xmm0
    lahf 
    test ah, 044h
    jp SHORT L_057d
    movss xmm1, dword ptr [ebp - 060h]
    subss xmm1, xmm0
    xorps xmm0, xmm0
    comiss xmm1, xmm0
    jb SHORT L_0576
    movss xmm0, dword ptr [FloatOne]
L_0576:
    movss dword ptr [ebp - 010h], xmm0
    jmp SHORT L_0593
L_057d:
    movss xmm2, dword ptr [ebp - 060h]
    subss xmm2, xmm1
    subss xmm0, xmm1
    divss xmm2, xmm0
    movss dword ptr [ebp - 010h], xmm2
L_0593:
    mov edi, dword ptr [ecx + 05Ch]
    mov ecx, dword ptr [edi + 0E8h]
    lea edx, [ebp - 1]
    push edx
    mov byte ptr [ebp - 1], 1
    call SetBoolValue
    mov ecx, dword ptr [edi + 0F0h]
    lea eax, [ebp - 010h]
    push eax
    call SetFloatValue
L_05b8:
    add esi, 4
    mov dword ptr [ebp - 0Ch], esi
    cmp esi, 0Ch
    jl NEAR PTR L_041c
L_05c7:
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0Ch
_MovieObjectsBuildNormalizedVector ENDP
END
