; CDmeTypedLogLayer<Quaternion>::InsertKeysAndSteady
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
EXTERN ExtractAnimValue:NEAR
EXTERN AngleQuaternion:NEAR
EXTERN ScaleTime:NEAR
EXTERN SetTime:NEAR
EXTERN ResolveDuplicateKeyTimes:NEAR
EXTERN StaticValue:DWORD
EXTERN StaticGuard:DWORD
EXTERN DoubleOne:QWORD
.code
PUBLIC _InsertKeysAndSteadyQuaternion
_InsertKeysAndSteadyQuaternion PROC
    push ebp
    mov ebp, esp
    sub esp, 070h
    push esi
    mov esi, ecx
    mov ecx, dword ptr [ebp + 010h]
    mov eax, dword ptr [esi]
    mov eax, dword ptr [eax + 054h]
    push ecx
    lea edx, [ebp + 8]
    push edx
    lea ecx, [ebp - 020h]
    push ecx
    lea edx, [ebp - 024h]
    push edx
    mov edx, dword ptr [ebp + 8]
    lea ecx, [ebp - 8]
    push ecx
    push edx
    mov ecx, esi
    mov dword ptr [ebp - 4], esi
    call eax
    mov ecx, dword ptr [ebp + 8]
    mov eax, dword ptr [ebp - 8]
    mov edx, ecx
    sub edx, eax
    cmp edx, 2
    jl near ptr L51c95a
    xorps xmm0, xmm0
    push ebx
    movsd qword ptr [ebp - 030h], xmm0
    mov ebx, eax
    cmp eax, ecx
    jge near ptr L51c959
    shl eax, 4
    mov dword ptr [ebp + 010h], eax
    push edi
    db 08dh, 09bh, 0, 0, 0, 0 ; lea ebx, [ebx + 0] (six-byte alignment)
L51c320:
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    jne short L51c33e
    mov edi, dword ptr [esi + 098h]
    add edi, dword ptr [ebp + 010h]
    jmp near ptr L51c3f1
L51c33e:
    test byte ptr [StaticGuard], 1
    jne short L51c34e
    or dword ptr [StaticGuard], 1
L51c34e:
    mov eax, dword ptr [ebp - 4]
    mov esi, dword ptr [eax + 0b0h]
    movss xmm0, dword ptr [esi]
    lea ecx, [ebp - 060h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [esi + 020h]
    push edx
    push ebx
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 4]
    add esp, 010h
    lea eax, [ebp - 05ch]
    push eax
    push ecx
    mov ecx, dword ptr [esi + 018h]
    movss dword ptr [esp], xmm0
    add ecx, esi
    push ecx
    push ebx
    call ExtractAnimValue
    mov eax, dword ptr [esi + 01ch]
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    lea edx, [ebp - 058h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    add eax, esi
    push eax
    push ebx
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 0ch]
    addss xmm0, dword ptr [ebp - 060h]
    movss dword ptr [ebp - 060h], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [ebp - 05ch]
    movss dword ptr [ebp - 05ch], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [ebp - 058h]
    lea ecx, [ebp - 060h]
    push OFFSET StaticValue
    push ecx
    movss dword ptr [ebp - 058h], xmm0
    call AngleQuaternion
    mov esi, dword ptr [ebp - 4]
    add esp, 018h
    mov edi, OFFSET StaticValue
L51c3f1:
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0d0h]
    mov ecx, esi
    call eax
    test al, al
    je near ptr L51c4bc
    test byte ptr [StaticGuard], 1
    jne short L51c415
    or dword ptr [StaticGuard], 1
L51c415:
    mov ecx, dword ptr [ebp - 4]
    mov esi, dword ptr [ecx + 0b0h]
    movss xmm0, dword ptr [esi]
    lea edx, [ebp - 054h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [esi + 020h]
    lea eax, [ebx + 1]
    push ecx
    push eax
    call ExtractAnimValue
    mov eax, dword ptr [esi + 018h]
    movss xmm0, dword ptr [esi + 4]
    add esp, 010h
    lea edx, [ebp - 050h]
    push edx
    push ecx
    add eax, esi
    movss dword ptr [esp], xmm0
    push eax
    lea eax, [ebx + 1]
    push eax
    call ExtractAnimValue
    mov edx, dword ptr [esi + 01ch]
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    lea ecx, [ebp - 04ch]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    add edx, esi
    push edx
    lea eax, [ebx + 1]
    push eax
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 0ch]
    addss xmm0, dword ptr [ebp - 054h]
    movss dword ptr [ebp - 054h], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [ebp - 050h]
    movss dword ptr [ebp - 050h], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [ebp - 04ch]
    lea eax, [ebp - 054h]
    push OFFSET StaticValue
    push eax
    movss dword ptr [ebp - 04ch], xmm0
    call AngleQuaternion
    mov esi, dword ptr [ebp - 4]
    add esp, 018h
L51c4bc:
    mov edx, dword ptr [edi + 4]
    mov ecx, dword ptr [edi]
    mov eax, dword ptr [edi + 8]
    add dword ptr [ebp + 010h], 010h
    mov dword ptr [ebp - 044h], edx
    movss xmm0, dword ptr [ebp - 044h]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 010h], xmm0
    movss xmm1, dword ptr [ebp - 010h]
    mov dword ptr [ebp - 048h], ecx
    movss xmm0, dword ptr [ebp - 048h]
    mov ecx, dword ptr [edi + 0ch]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    mov dword ptr [ebp - 040h], eax
    movss xmm0, dword ptr [ebp - 040h]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    mov dword ptr [ebp - 03ch], ecx
    mov ecx, dword ptr [ebp + 8]
    sqrtss xmm0, xmm1
    inc ebx
    cvtps2pd xmm0, xmm0
    addsd xmm0, qword ptr [ebp - 030h]
    movsd qword ptr [ebp - 030h], xmm0
    cmp ebx, ecx
    jl near ptr L51c320
    xorps xmm1, xmm1
    ucomisd xmm0, xmm1
    lahf
    test ah, 044h
    jnp near ptr L51c958
    mov eax, dword ptr [esi + 068h]
    mov edx, dword ptr [ebp - 8]
    add esi, 068h
    mov dword ptr [ebp - 010h], esi
    mov esi, dword ptr [eax + edx*4]
    mov eax, dword ptr [eax + ecx*4]
    sub eax, esi
    lea ebx, [edx + 1]
    mov dword ptr [ebp - 018h], esi
    mov dword ptr [ebp - 014h], eax
    movsd qword ptr [ebp - 038h], xmm1
    cmp ebx, ecx
    jge near ptr L51c94e
    movsd xmm1, qword ptr [DoubleOne]
    mov eax, ebx
    shl eax, 4
    lea edi, [ebx - 1]
    sub eax, 010h
    divsd xmm1, xmm0
    movsd qword ptr [ebp - 040h], xmm1
    mov dword ptr [ebp - 0ch], edi
    mov dword ptr [ebp + 010h], eax
    mov edi, edi
L51c580:
    mov ecx, dword ptr [ebp - 4]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0d0h]
    call eax
    test al, al
    jne short L51c5a2
    mov ecx, dword ptr [ebp - 4]
    mov esi, dword ptr [ecx + 098h]
    add esi, dword ptr [ebp + 010h]
    jmp near ptr L51c70b
L51c5a2:
    test byte ptr [StaticGuard], 1
    jne short L51c5b2
    or dword ptr [StaticGuard], 1
L51c5b2:
    mov edx, dword ptr [ebp - 4]
    mov esi, dword ptr [edx + 0b0h]
    movss xmm0, dword ptr [esi]
    lea eax, [esi + 020h]
    test eax, eax
    jne short L51c5ce
L51c5c6:
    xorps xmm0, xmm0
    movaps xmm2, xmm0
    jmp short L51c61b
L51c5ce:
    movzx ecx, byte ptr [eax + 1]
    mov edx, edi
    cmp ecx, edi
    jg short L51c5f7
    jmp short L51c5e0
    db 08dh, 09bh, 0, 0, 0, 0 ; lea ebx, [ebx + 0] (six-byte alignment)
L51c5e0:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51c5c6
    movzx ecx, cl
    cmp ecx, edx
    jle short L51c5e0
L51c5f7:
    movzx ecx, byte ptr [eax]
    xorps xmm2, xmm2
    cmp ecx, edx
    jle short L51c60c
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm2, edx
    jmp short L51c614
L51c60c:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm2, eax
L51c614:
    mulss xmm2, xmm0
    xorps xmm0, xmm0
L51c61b:
    mov eax, dword ptr [esi + 018h]
    add eax, esi
    movss xmm3, dword ptr [esi + 4]
    movss dword ptr [ebp - 054h], xmm2
    jne short L51c631
L51c62c:
    movaps xmm1, xmm0
    jmp short L51c678
L51c631:
    movzx ecx, byte ptr [eax + 1]
    mov edx, edi
    cmp ecx, edi
    jg short L51c657
    jmp short L51c640
    db 08dh, 049h, 0 ; lea ecx, [ecx + 0] (three-byte alignment)
L51c640:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51c62c
    movzx ecx, cl
    cmp ecx, edx
    jle short L51c640
L51c657:
    movzx ecx, byte ptr [eax]
    xorps xmm1, xmm1
    cmp ecx, edx
    jle short L51c66c
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm1, edx
    jmp short L51c674
L51c66c:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm1, eax
L51c674:
    mulss xmm1, xmm3
L51c678:
    mov eax, dword ptr [esi + 01ch]
    add eax, esi
    movss xmm3, dword ptr [esi + 8]
    movss dword ptr [ebp - 050h], xmm1
    je short L51c6cb
    movzx ecx, byte ptr [eax + 1]
    mov edx, edi
    cmp ecx, edi
    jg short L51c6aa
L51c693:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51c6cb
    movzx ecx, cl
    cmp ecx, edx
    jle short L51c693
L51c6aa:
    movzx ecx, byte ptr [eax]
    xorps xmm0, xmm0
    cmp ecx, edx
    jle short L51c6bf
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm0, edx
    jmp short L51c6c7
L51c6bf:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm0, eax
L51c6c7:
    mulss xmm0, xmm3
L51c6cb:
    movss xmm3, dword ptr [esi + 0ch]
    addss xmm3, xmm2
    movss xmm2, dword ptr [esi + 010h]
    addss xmm2, xmm1
    movss xmm1, dword ptr [esi + 014h]
    lea ecx, [ebp - 054h]
    push OFFSET StaticValue
    addss xmm1, xmm0
    push ecx
    movss dword ptr [ebp - 054h], xmm3
    movss dword ptr [ebp - 050h], xmm2
    movss dword ptr [ebp - 04ch], xmm1
    call AngleQuaternion
    add esp, 8
    mov esi, OFFSET StaticValue
L51c70b:
    mov ecx, dword ptr [ebp - 4]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0d0h]
    call eax
    test al, al
    je near ptr L51c87a
    test byte ptr [StaticGuard], 1
    jne short L51c730
    or dword ptr [StaticGuard], 1
L51c730:
    mov ecx, dword ptr [ebp - 4]
    mov edi, dword ptr [ecx + 0b0h]
    movss xmm0, dword ptr [edi]
    lea eax, [edi + 020h]
    test eax, eax
    jne short L51c74c
L51c744:
    xorps xmm0, xmm0
    movaps xmm2, xmm0
    jmp short L51c791
L51c74c:
    movzx ecx, byte ptr [eax + 1]
    mov edx, ebx
    cmp ecx, ebx
    jg short L51c76d
L51c756:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51c744
    movzx ecx, cl
    cmp ecx, edx
    jle short L51c756
L51c76d:
    movzx ecx, byte ptr [eax]
    xorps xmm2, xmm2
    cmp ecx, edx
    jle short L51c782
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm2, edx
    jmp short L51c78a
L51c782:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm2, eax
L51c78a:
    mulss xmm2, xmm0
    xorps xmm0, xmm0
L51c791:
    mov eax, dword ptr [edi + 018h]
    add eax, edi
    movss xmm3, dword ptr [edi + 4]
    movss dword ptr [ebp - 060h], xmm2
    jne short L51c7a7
L51c7a2:
    movaps xmm1, xmm0
    jmp short L51c7e9
L51c7a7:
    movzx ecx, byte ptr [eax + 1]
    mov edx, ebx
    cmp ecx, ebx
    jg short L51c7c8
L51c7b1:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51c7a2
    movzx ecx, cl
    cmp ecx, edx
    jle short L51c7b1
L51c7c8:
    movzx ecx, byte ptr [eax]
    xorps xmm1, xmm1
    cmp ecx, edx
    jle short L51c7dd
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm1, edx
    jmp short L51c7e5
L51c7dd:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm1, eax
L51c7e5:
    mulss xmm1, xmm3
L51c7e9:
    mov eax, dword ptr [edi + 01ch]
    add eax, edi
    movss xmm3, dword ptr [edi + 8]
    movss dword ptr [ebp - 05ch], xmm1
    je short L51c83c
    movzx ecx, byte ptr [eax + 1]
    mov edx, ebx
    cmp ecx, ebx
    jg short L51c81b
L51c804:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L51c83c
    movzx ecx, cl
    cmp ecx, edx
    jle short L51c804
L51c81b:
    movzx ecx, byte ptr [eax]
    xorps xmm0, xmm0
    cmp ecx, edx
    jle short L51c830
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm0, edx
    jmp short L51c838
L51c830:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm0, eax
L51c838:
    mulss xmm0, xmm3
L51c83c:
    movss xmm3, dword ptr [edi + 0ch]
    addss xmm3, xmm2
    movss xmm2, dword ptr [edi + 010h]
    addss xmm2, xmm1
    movss xmm1, dword ptr [edi + 014h]
    lea ecx, [ebp - 060h]
    push OFFSET StaticValue
    addss xmm1, xmm0
    push ecx
    movss dword ptr [ebp - 060h], xmm3
    movss dword ptr [ebp - 05ch], xmm2
    movss dword ptr [ebp - 058h], xmm1
    call AngleQuaternion
    mov edi, dword ptr [ebp - 0ch]
    add esp, 8
L51c87a:
    mov eax, dword ptr [esi + 4]
    mov edx, dword ptr [esi]
    mov ecx, dword ptr [esi + 8]
    mov dword ptr [ebp - 06ch], eax
    movss xmm0, dword ptr [ebp - 06ch]
    mov eax, dword ptr [ebp - 014h]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 0ch], xmm0
    movss xmm1, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 070h], edx
    movss xmm0, dword ptr [ebp - 070h]
    mov edx, dword ptr [esi + 0ch]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    mov dword ptr [ebp - 068h], ecx
    movss xmm0, dword ptr [ebp - 068h]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    sqrtss xmm0, xmm1
    movsd xmm1, qword ptr [ebp - 040h]
    cvtps2pd xmm0, xmm0
    addsd xmm0, qword ptr [ebp - 038h]
    push ecx
    movsd qword ptr [ebp - 038h], xmm0
    mulsd xmm1, xmm0
    xorps xmm0, xmm0
    cvtpd2ps xmm0, xmm1
    lea ecx, [ebp - 028h]
    movss dword ptr [esp], xmm0
    push ecx
    lea ecx, [ebp - 0ch]
    mov dword ptr [ebp - 064h], edx
    mov dword ptr [ebp - 0ch], eax
    call ScaleTime
    mov edx, dword ptr [ebp - 010h]
    mov eax, dword ptr [edx]
    mov ecx, dword ptr [ebp - 0ch]
    sub ecx, dword ptr [eax + ebx*4]
    movss xmm0, dword ptr [ebp + 0ch]
    add ecx, dword ptr [ebp - 018h]
    lea esi, [eax + ebx*4]
    push ecx
    lea edx, [ebp - 02ch]
    mov dword ptr [ebp - 0ch], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 0ch]
    call ScaleTime
    mov eax, dword ptr [esi]
    add eax, dword ptr [ebp - 0ch]
    lea ecx, [ebp - 01ch]
    push ecx
    mov ecx, dword ptr [ebp - 010h]
    push ebx
    mov dword ptr [ebp - 01ch], eax
    call SetTime
    mov ecx, dword ptr [ebp + 8]
    add dword ptr [ebp + 010h], 010h
    inc ebx
    inc edi
    mov dword ptr [ebp - 0ch], edi
    cmp ebx, ecx
    jl near ptr L51c580
    mov edx, dword ptr [ebp - 8]
L51c94e:
    push ecx
    mov ecx, dword ptr [ebp - 4]
    push edx
    call ResolveDuplicateKeyTimes
L51c958:
    pop edi
L51c959:
    pop ebx
L51c95a:
    pop esi
    mov esp, ebp
    pop ebp
    ret 0ch
_InsertKeysAndSteadyQuaternion ENDP
END



