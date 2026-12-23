; CDmeTypedLogLayer<Vector>::InsertKeysAndSteady
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
EXTERN ExtractAnimValue:NEAR
EXTERN ScaleTime:NEAR
EXTERN SetTime:NEAR
EXTERN ResolveDuplicateKeyTimes:NEAR
EXTERN StaticValue:DWORD
EXTERN StaticGuard:DWORD
EXTERN DoubleOne:QWORD
.code
PUBLIC _InsertKeysAndSteadyVector
_InsertKeysAndSteadyVector PROC
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 078h
    push esi
    push edi
    mov esi, ecx
    mov dword ptr [ebp - 4], esi
    mov ecx, dword ptr [ebx + 010h]
    mov eax, dword ptr [esi]
    mov eax, dword ptr [eax + 054h]
    push ecx
    lea edx, [ebp - 014h]
    push edx
    lea ecx, [ebp - 02ch]
    push ecx
    lea edx, [ebp - 030h]
    push edx
    mov edx, dword ptr [ebx + 8]
    lea ecx, [ebp - 018h]
    push ecx
    push edx
    mov ecx, esi
    call eax
    mov eax, dword ptr [ebp - 014h]
    mov edi, dword ptr [ebp - 018h]
    mov ecx, eax
    sub ecx, edi
    cmp ecx, 2
    jl near ptr L51bc34
    xorps xmm0, xmm0
    movsd qword ptr [ebp - 040h], xmm0
    cmp edi, eax
    jge near ptr L51bc34
    lea eax, [edi + edi*2]
    add eax, eax
    add eax, eax
    mov dword ptr [ebp - 8], eax
    jmp short L51b583
L51b580:
    mov esi, dword ptr [ebp - 4]
L51b583:
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0d0h]
    mov ecx, esi
    call eax
    test al, al
    jne short L51b5a4
    mov esi, dword ptr [esi + 098h]
    add esi, dword ptr [ebp - 8]
    mov dword ptr [ebp - 010h], esi
    jmp near ptr L51b663
L51b5a4:
    mov eax, 1
    test byte ptr [StaticGuard], al
    jne short L51b5b7
    or dword ptr [StaticGuard], eax
L51b5b7:
    mov ecx, dword ptr [ebp - 4]
    mov esi, dword ptr [ecx + 0b0h]
    movss xmm0, dword ptr [esi]
    push OFFSET StaticValue
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [esi + 020h]
    push edx
    push edi
    call ExtractAnimValue
    mov eax, dword ptr [esi + 018h]
    movss xmm0, dword ptr [esi + 4]
    add esp, 010h
    push OFFSET StaticValue + 4
    push ecx
    movss dword ptr [esp], xmm0
    add eax, esi
    push eax
    push edi
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    push OFFSET StaticValue + 8
    push ecx
    mov ecx, dword ptr [esi + 01ch]
    movss dword ptr [esp], xmm0
    add ecx, esi
    push ecx
    push edi
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 0ch]
    addss xmm0, dword ptr [StaticValue]
    movss dword ptr [StaticValue], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [StaticValue + 4]
    movss dword ptr [StaticValue + 4], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [StaticValue + 8]
    mov dword ptr [ebp - 010h], OFFSET StaticValue
    mov esi, dword ptr [ebp - 010h]
    add esp, 010h
    movss dword ptr [StaticValue + 8], xmm0
L51b663:
    mov ecx, dword ptr [ebp - 4]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0d0h]
    call eax
    test al, al
    jne short L51b689
    mov ecx, dword ptr [ebp - 4]
    mov edx, dword ptr [ecx + 098h]
    mov eax, dword ptr [ebp - 8]
    lea eax, [edx + eax*1 + 0ch]
    jmp near ptr L51b74f
L51b689:
    mov eax, 1
    test byte ptr [StaticGuard], al
    jne short L51b69c
    or dword ptr [StaticGuard], eax
L51b69c:
    mov ecx, dword ptr [ebp - 4]
    mov esi, dword ptr [ecx + 0b0h]
    movss xmm0, dword ptr [esi]
    push OFFSET StaticValue
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [esi + 020h]
    lea eax, [edi + 1]
    push edx
    push eax
    call ExtractAnimValue
    mov eax, dword ptr [esi + 018h]
    movss xmm0, dword ptr [esi + 4]
    add esp, 010h
    push OFFSET StaticValue + 4
    push ecx
    add eax, esi
    movss dword ptr [esp], xmm0
    push eax
    lea eax, [edi + 1]
    push eax
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    push OFFSET StaticValue + 8
    push ecx
    mov ecx, dword ptr [esi + 01ch]
    movss dword ptr [esp], xmm0
    add ecx, esi
    push ecx
    lea eax, [edi + 1]
    push eax
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 0ch]
    addss xmm0, dword ptr [StaticValue]
    movss dword ptr [StaticValue], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [StaticValue + 4]
    movss dword ptr [StaticValue + 4], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [StaticValue + 8]
    mov esi, dword ptr [ebp - 010h]
    add esp, 010h
    movss dword ptr [StaticValue + 8], xmm0
    mov eax, OFFSET StaticValue
L51b74f:
    movss xmm0, dword ptr [esi]
    subss xmm0, dword ptr [eax]
    movss xmm1, dword ptr [esi + 4]
    subss xmm1, dword ptr [eax + 4]
    movss xmm2, dword ptr [esi + 8]
    subss xmm2, dword ptr [eax + 8]
    mov ecx, dword ptr [ebp - 014h]
    add dword ptr [ebp - 8], 0ch
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    addss xmm0, xmm1
    mulss xmm2, xmm2
    addss xmm0, xmm2
    xorps xmm1, xmm1
    movss xmm1, xmm0
    sqrtss xmm1, xmm1
    movaps xmmword ptr [ebp - 060h], xmm1
    movss xmm0, dword ptr [ebp - 060h]
    inc edi
    cvtps2pd xmm0, xmm0
    addsd xmm0, qword ptr [ebp - 040h]
    movsd qword ptr [ebp - 040h], xmm0
    cmp edi, ecx
    jl near ptr L51b580
    xorps xmm1, xmm1
    ucomisd xmm0, xmm1
    lahf 
    test ah, 044h
    jnp near ptr L51bc34
    mov eax, dword ptr [ebp - 4]
    mov edx, dword ptr [ebp - 018h]
    add eax, 068h
    mov dword ptr [ebp - 01ch], eax
    mov eax, dword ptr [eax]
    mov esi, dword ptr [eax + edx*4]
    mov eax, dword ptr [eax + ecx*4]
    sub eax, esi
    lea edi, [edx + 1]
    mov dword ptr [ebp - 024h], esi
    mov dword ptr [ebp - 020h], eax
    movsd qword ptr [ebp - 048h], xmm1
    cmp edi, ecx
    jge near ptr L51bc2a
    movsd xmm1, qword ptr [DoubleOne]
    lea eax, [edi + edi*2]
    add eax, eax
    add eax, eax
    lea edx, [edi - 1]
    divsd xmm1, xmm0
    movsd qword ptr [ebp - 058h], xmm1
    mov dword ptr [ebp - 010h], eax
    mov dword ptr [ebp - 0ch], edx
L51b80e:
    mov esi, dword ptr [ebp - 4]
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    jne short L51b835
    mov edx, dword ptr [ebp - 010h]
    mov eax, esi
    mov ecx, dword ptr [eax + 098h]
    lea esi, [ecx + edx*1 - 0ch]
    jmp near ptr L51b9bb
L51b835:
    mov eax, 1
    test byte ptr [StaticGuard], al
    jne short L51b848
    or dword ptr [StaticGuard], eax
L51b848:
    mov ecx, dword ptr [esi + 0b0h]
    movss xmm0, dword ptr [ecx]
    mov esi, dword ptr [ebp - 0ch]
    lea eax, [ecx + 020h]
    mov dword ptr [ebp - 8], ecx
    test eax, eax
    jne short L51b867
    xorps xmm0, xmm0
    movaps xmm2, xmm0
    jmp short L51b8b7
L51b867:
    movzx ecx, byte ptr [eax + 1]
    mov edx, esi
    cmp ecx, esi
    jg short L51b888
L51b871:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51b89d
    movzx ecx, cl
    cmp ecx, edx
    jle short L51b871
L51b888:
    movzx ecx, byte ptr [eax]
    xorps xmm2, xmm2
    cmp ecx, edx
    jle short L51b8a5
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm2, edx
    jmp short L51b8ad
L51b89d:
    xorps xmm0, xmm0
    movaps xmm2, xmm0
    jmp short L51b8b4
L51b8a5:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm2, eax
L51b8ad:
    mulss xmm2, xmm0
    xorps xmm0, xmm0
L51b8b4:
    mov ecx, dword ptr [ebp - 8]
L51b8b7:
    movss dword ptr [StaticValue], xmm2
    mov eax, dword ptr [ecx + 018h]
    add eax, ecx
    movss xmm3, dword ptr [ecx + 4]
    jne short L51b8d0
    movaps xmm1, xmm0
    jmp short L51b920
L51b8d0:
    movzx ecx, byte ptr [eax + 1]
    mov edx, esi
    cmp ecx, esi
    jg short L51b8f7
    ALIGN 16
L51b8e0:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51b90c
    movzx ecx, cl
    cmp ecx, edx
    jle short L51b8e0
L51b8f7:
    movzx ecx, byte ptr [eax]
    xorps xmm1, xmm1
    cmp ecx, edx
    jle short L51b911
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm1, edx
    jmp short L51b919
L51b90c:
    movaps xmm1, xmm0
    jmp short L51b91d
L51b911:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm1, eax
L51b919:
    mulss xmm1, xmm3
L51b91d:
    mov ecx, dword ptr [ebp - 8]
L51b920:
    movss dword ptr [StaticValue + 4], xmm1
    mov eax, dword ptr [ecx + 01ch]
    add eax, ecx
    movss xmm3, dword ptr [ecx + 8]
    je short L51b97b
    movzx ecx, byte ptr [eax + 1]
    mov edx, esi
    cmp ecx, esi
    jg short L51b957
    mov edi, edi
L51b940:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51b978
    movzx ecx, cl
    cmp ecx, edx
    jle short L51b940
L51b957:
    movzx ecx, byte ptr [eax]
    xorps xmm0, xmm0
    cmp ecx, edx
    jle short L51b96c
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm0, edx
    jmp short L51b974
L51b96c:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm0, eax
L51b974:
    mulss xmm0, xmm3
L51b978:
    mov ecx, dword ptr [ebp - 8]
L51b97b:
    movss dword ptr [StaticValue + 8], xmm0
    movss xmm3, dword ptr [ecx + 0ch]
    addss xmm3, xmm2
    movss dword ptr [StaticValue], xmm3
    movss xmm2, dword ptr [ecx + 010h]
    addss xmm2, xmm1
    movss dword ptr [StaticValue + 4], xmm2
    movss xmm1, dword ptr [ecx + 014h]
    addss xmm1, xmm0
    movss dword ptr [StaticValue + 8], xmm1
    mov esi, OFFSET StaticValue
L51b9bb:
    mov ecx, dword ptr [ebp - 4]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0d0h]
    call eax
    test al, al
    jne short L51b9dd
    mov ecx, dword ptr [ebp - 4]
    mov eax, dword ptr [ecx + 098h]
    add eax, dword ptr [ebp - 010h]
    jmp near ptr L51bb5b
L51b9dd:
    mov eax, 1
    test byte ptr [StaticGuard], al
    jne short L51b9f0
    or dword ptr [StaticGuard], eax
L51b9f0:
    mov edx, dword ptr [ebp - 4]
    mov eax, dword ptr [edx + 0b0h]
    movss xmm0, dword ptr [eax]
    mov dword ptr [ebp - 8], eax
    add eax, 020h
    jne short L51ba0d
L51ba05:
    xorps xmm0, xmm0
    movaps xmm2, xmm0
    jmp short L51ba52
L51ba0d:
    movzx ecx, byte ptr [eax + 1]
    mov edx, edi
    cmp ecx, edi
    jg short L51ba2e
L51ba17:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51ba05
    movzx ecx, cl
    cmp ecx, edx
    jle short L51ba17
L51ba2e:
    movzx ecx, byte ptr [eax]
    xorps xmm2, xmm2
    cmp ecx, edx
    jle short L51ba43
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm2, edx
    jmp short L51ba4b
L51ba43:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm2, eax
L51ba4b:
    mulss xmm2, xmm0
    xorps xmm0, xmm0
L51ba52:
    mov ecx, dword ptr [ebp - 8]
    movss dword ptr [StaticValue], xmm2
    mov eax, dword ptr [ecx + 018h]
    add eax, ecx
    movss xmm3, dword ptr [ecx + 4]
    jne short L51ba6e
L51ba69:
    movaps xmm1, xmm0
    jmp short L51bab8
L51ba6e:
    movzx ecx, byte ptr [eax + 1]
    mov edx, edi
    cmp ecx, edi
    jg short L51ba97
    jmp short L51ba80
    ALIGN 16
L51ba80:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51ba69
    movzx ecx, cl
    cmp ecx, edx
    jle short L51ba80
L51ba97:
    movzx ecx, byte ptr [eax]
    xorps xmm1, xmm1
    cmp ecx, edx
    jle short L51baac
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm1, edx
    jmp short L51bab4
L51baac:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm1, eax
L51bab4:
    mulss xmm1, xmm3
L51bab8:
    mov ecx, dword ptr [ebp - 8]
    movss dword ptr [StaticValue + 4], xmm1
    mov eax, dword ptr [ecx + 01ch]
    add eax, ecx
    movss xmm3, dword ptr [ecx + 8]
    je short L51bb18
    movzx ecx, byte ptr [eax + 1]
    mov edx, edi
    cmp ecx, edi
    jg short L51baf7
    ALIGN 16
L51bae0:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51bb18
    movzx ecx, cl
    cmp ecx, edx
    jle short L51bae0
L51baf7:
    movzx ecx, byte ptr [eax]
    xorps xmm0, xmm0
    cmp ecx, edx
    jle short L51bb0c
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm0, edx
    jmp short L51bb14
L51bb0c:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm0, eax
L51bb14:
    mulss xmm0, xmm3
L51bb18:
    mov eax, dword ptr [ebp - 8]
    movss dword ptr [StaticValue + 8], xmm0
    movss xmm3, dword ptr [eax + 0ch]
    addss xmm3, xmm2
    movss dword ptr [StaticValue], xmm3
    movss xmm2, dword ptr [eax + 010h]
    addss xmm2, xmm1
    movss dword ptr [StaticValue + 4], xmm2
    movss xmm1, dword ptr [eax + 014h]
    addss xmm1, xmm0
    movss dword ptr [StaticValue + 8], xmm1
    mov eax, OFFSET StaticValue
L51bb5b:
    movss xmm1, dword ptr [esi + 4]
    subss xmm1, dword ptr [eax + 4]
    movss xmm0, dword ptr [esi]
    subss xmm0, dword ptr [eax]
    movss xmm2, dword ptr [esi + 8]
    subss xmm2, dword ptr [eax + 8]
    mov ecx, dword ptr [ebp - 020h]
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    mulss xmm2, xmm2
    addss xmm2, xmm1
    movsd xmm1, qword ptr [ebp - 058h]
    addss xmm2, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm2
    sqrtss xmm0, xmm0
    movaps xmmword ptr [ebp - 070h], xmm0
    movss xmm0, dword ptr [ebp - 070h]
    cvtps2pd xmm0, xmm0
    addsd xmm0, qword ptr [ebp - 048h]
    movsd qword ptr [ebp - 048h], xmm0
    mulsd xmm1, xmm0
    push ecx
    xorps xmm0, xmm0
    cvtpd2ps xmm0, xmm1
    lea edx, [ebp - 034h]
    mov dword ptr [ebp - 8], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 8]
    call ScaleTime
    mov eax, dword ptr [ebp - 01ch]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ebp - 8]
    sub edx, dword ptr [ecx + edi*4]
    movss xmm0, dword ptr [ebx + 0ch]
    add edx, dword ptr [ebp - 024h]
    lea esi, [ecx + edi*4]
    push ecx
    lea eax, [ebp - 03ch]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 8]
    mov dword ptr [ebp - 8], edx
    call ScaleTime
    mov esi, dword ptr [esi]
    add esi, dword ptr [ebp - 8]
    mov ecx, dword ptr [ebp - 01ch]
    lea edx, [ebp - 028h]
    push edx
    push edi
    mov dword ptr [ebp - 028h], esi
    call SetTime
    mov ecx, dword ptr [ebp - 014h]
    inc dword ptr [ebp - 0ch]
    add dword ptr [ebp - 010h], 0ch
    inc edi
    cmp edi, ecx
    jl near ptr L51b80e
    mov edx, dword ptr [ebp - 018h]
L51bc2a:
    push ecx
    mov ecx, dword ptr [ebp - 4]
    push edx
    call ResolveDuplicateKeyTimes
L51bc34:
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0ch
_InsertKeysAndSteadyVector ENDP
END
