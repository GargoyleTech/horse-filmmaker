; DmeTime_t helper; see paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN time_insert_before:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN float_four:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_one:DWORD
.code
PUBLIC time_bezier_sample
time_bezier_sample PROC
    push ebp
    mov ebp, esp
    sub esp, 010h
    movd xmm1, dword ptr [ebp + 8]
    push ebx
    mov ebx, dword ptr [ebp + 0ch]
    lea eax, [ebx + 0ch]
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [eax]
    sub eax, dword ptr [ebx]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    push esi
    mov esi, dword ptr [ebp + 014h]
    mov eax, dword ptr [esi + 0ch]
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [float_four]
    cvttss2si ecx, xmm0
    lea eax, [ecx + eax + 2]
    push edi
    mov dword ptr [ebp - 4], ecx
    cmp dword ptr [esi + 4], eax
    jge short L007E
    cmp dword ptr [esi + 8], 0
    jl short L007E
    mov edx, dword ptr [esi]
    mov dword ptr [esi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    push eax
    test edx, edx
    je short L0072
    mov edi, dword ptr [ecx]
    push edx
    mov edx, dword ptr [edi + 0ch]
    call edx
    jmp short L0079
L0072:
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    call eax
L0079:
    mov ecx, dword ptr [ebp - 4]
    mov dword ptr [esi], eax
L007E:
    mov edx, dword ptr [esi]
    mov edi, dword ptr [ebp + 018h]
    mov dword ptr [esi + 010h], edx
    mov eax, dword ptr [edi + 0ch]
    lea eax, [eax + ecx + 2]
    cmp dword ptr [edi + 4], eax
    jge short L00C3
    cmp dword ptr [edi + 8], 0
    jl short L00C3
    mov dword ptr [edi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    cmp dword ptr [edi], 0
    push eax
    je short L00B9
    mov eax, dword ptr [edi]
    mov edx, dword ptr [edx + 0ch]
    push eax
    call edx
    jmp short L00BE
L00B9:
    mov eax, dword ptr [edx + 4]
    call eax
L00BE:
    mov ecx, dword ptr [ebp - 4]
    mov dword ptr [edi], eax
L00C3:
    mov edx, dword ptr [edi]
    mov dword ptr [edi + 010h], edx
    mov eax, dword ptr [esi + 0ch]
    test eax, eax
    jle short L00D7
    mov edx, dword ptr [esi]
    lea edx, [edx + eax*4 - 4]
    jmp short L00E1
L00D7:
    mov dword ptr [ebp + 014h], 080000001h
    lea edx, [ebp + 014h]
L00E1:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp + 014h], edx
    cmp ecx, 2
    jge short L013A
    cmp dword ptr [ebx], edx
    jle short L010A
    push ebx
    push eax
    mov ecx, esi
    call time_insert_before
    mov eax, dword ptr [ebp - 8]
    mov ecx, dword ptr [esi + 0ch]
    push eax
    push ecx
    mov ecx, esi
    call time_insert_before
    mov edx, dword ptr [ebp + 014h]
L010A:
    mov eax, dword ptr [ebp - 8]
    cmp dword ptr [eax], edx
    jle near ptr L04BF
    mov esi, dword ptr [ebp + 010h]
    mov ecx, dword ptr [edi + 0ch]
    push esi
    push ecx
    mov ecx, edi
    call time_insert_before
    mov edx, dword ptr [edi + 0ch]
    add esi, 0ch
    push esi
    push edx
    mov ecx, edi
    call time_insert_before
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
L013A:
    movss xmm5, dword ptr [float_one]
    lea eax, [ecx - 1]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, eax
    divss xmm5, xmm0
    movss dword ptr [ebp - 010h], xmm5
    mov dword ptr [ebp + 014h], 1
    cmp ecx, 1
    jle near ptr L0411
L0165:
    movd xmm0, dword ptr [ebp + 014h]
    movd xmm2, dword ptr [ebx + 4]
    movss xmm1, dword ptr [float_one]
    movd xmm3, dword ptr [ebx + 8]
    cvtdq2pd xmm3, xmm3
    cvtdq2pd xmm2, xmm2
    xorps xmm4, xmm4
    cvtdq2ps xmm0, xmm0
    mulss xmm0, xmm5
    subss xmm1, xmm0
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm2
    cvtss2sd xmm4, xmm0
    mulsd xmm4, xmm3
    addsd xmm4, xmm6
    xorps xmm7, xmm7
    cvtss2sd xmm7, xmm0
    cvttsd2si eax, xmm4
    xorps xmm4, xmm4
    cvtsi2sd xmm4, eax
    mov eax, dword ptr [ebp - 8]
    movd xmm6, dword ptr [eax]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm1
    mulsd xmm7, xmm3
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    mulsd xmm3, xmm6
    cvtps2pd xmm7, xmm1
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm4
    addsd xmm3, xmm6
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
    cvttsd2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    mulsd xmm3, xmm6
    movd xmm6, dword ptr [ebx]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    xorps xmm7, xmm7
    cvtss2sd xmm7, xmm0
    mulsd xmm7, xmm2
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm2, xmm2
    cvtsi2sd xmm2, eax
    cvtps2pd xmm6, xmm1
    mulsd xmm2, xmm6
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
    mulsd xmm6, xmm4
    addsd xmm2, xmm6
    cvttsd2si eax, xmm2
    xorps xmm2, xmm2
    cvtsi2sd xmm2, eax
    cvtps2pd xmm4, xmm1
    mulsd xmm2, xmm4
    addsd xmm3, xmm2
    cvttsd2si eax, xmm3
    mov dword ptr [ebp + 018h], eax
    cmp eax, edx
    jle near ptr L0400
    mov eax, dword ptr [ebp + 010h]
    movd xmm2, dword ptr [eax + 4]
    movd xmm3, dword ptr [eax + 8]
    cvtps2pd xmm5, xmm1
    cvtdq2pd xmm3, xmm3
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
    cvtdq2pd xmm2, xmm2
    mulsd xmm5, xmm2
    xorps xmm4, xmm4
    cvtss2sd xmm4, xmm0
    mulsd xmm4, xmm3
    addsd xmm4, xmm5
    movd xmm5, dword ptr [eax + 0ch]
    cvtdq2pd xmm5, xmm5
    mulsd xmm5, xmm6
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm3
    addsd xmm5, xmm6
    cvttsd2si ecx, xmm4
    mov ebx, dword ptr [esi + 0ch]
    xorps xmm4, xmm4
    cvtsi2sd xmm4, ecx
    cvttsd2si ecx, xmm5
    xorps xmm5, xmm5
    cvtss2sd xmm5, xmm0
    xorps xmm3, xmm3
    cvtsi2sd xmm3, ecx
    mulsd xmm3, xmm5
    cvtps2pd xmm6, xmm1
    cvtps2pd xmm5, xmm1
    mulsd xmm5, xmm4
    addsd xmm3, xmm5
    xorps xmm5, xmm5
    cvtss2sd xmm5, xmm0
    cvttsd2si edx, xmm3
    xorps xmm3, xmm3
    cvtsi2sd xmm3, edx
    mulsd xmm3, xmm5
    movd xmm5, dword ptr [eax]
    cvtdq2pd xmm5, xmm5
    mulsd xmm5, xmm6
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
    mulsd xmm6, xmm2
    addsd xmm5, xmm6
    cvttsd2si eax, xmm5
    xorps xmm2, xmm2
    cvtss2sd xmm0, xmm0
    cvtsi2sd xmm2, eax
    mov eax, dword ptr [esi + 4]
    mulsd xmm0, xmm4
    xorps xmm5, xmm5
    cvtps2pd xmm5, xmm1
    mulsd xmm2, xmm5
    addsd xmm2, xmm0
    cvttsd2si ecx, xmm2
    xorps xmm0, xmm0
    cvtsi2sd xmm0, ecx
    cvtps2pd xmm1, xmm1
    mulsd xmm0, xmm1
    lea ecx, [ebx + 1]
    addsd xmm3, xmm0
    cvttsd2si edx, xmm3
    mov dword ptr [ebp - 0ch], edx
    cmp ecx, eax
    jle short L036E
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call time_vector_grow
L036E:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, ebx
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L0395
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L0395:
    mov ecx, dword ptr [esi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short L03A3
    mov edx, dword ptr [ebp + 018h]
    mov dword ptr [ebx], edx
L03A3:
    mov ebx, dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short L03BD
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, edi
    call time_vector_grow
L03BD:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [edi]
    sub eax, ebx
    dec eax
    mov dword ptr [edi + 010h], ecx
    test eax, eax
    jle short L03E4
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L03E4:
    mov ecx, dword ptr [edi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short L03F2
    mov edx, dword ptr [ebp - 0ch]
    mov dword ptr [ebx], edx
L03F2:
    mov edx, dword ptr [ebp + 018h]
    movss xmm5, dword ptr [ebp - 010h]
    mov ebx, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [ebp - 4]
L0400:
    mov eax, dword ptr [ebp + 014h]
    add eax, 2
    mov dword ptr [ebp + 014h], eax
    cmp eax, ecx
    jl near ptr L0165
L0411:
    mov eax, dword ptr [ebp - 8]
    cmp dword ptr [eax], edx
    jle near ptr L04BF
    mov ebx, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short L0436
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call time_vector_grow
L0436:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, ebx
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L045D
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L045D:
    mov ecx, dword ptr [esi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short L046D
    mov edx, dword ptr [ebp - 8]
    mov eax, dword ptr [edx]
    mov dword ptr [ebx], eax
L046D:
    mov esi, dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 4]
    lea ecx, [esi + 1]
    cmp ecx, eax
    jle short L0487
    mov edx, esi
    sub edx, eax
    inc edx
    push edx
    mov ecx, edi
    call time_vector_grow
L0487:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [edi]
    sub eax, esi
    dec eax
    mov dword ptr [edi + 010h], ecx
    test eax, eax
    jle short L04AE
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L04AE:
    mov ecx, dword ptr [edi]
    lea esi, [ecx + esi*4]
    test esi, esi
    je short L04BF
    mov edx, dword ptr [ebp + 010h]
    mov eax, dword ptr [edx + 0ch]
    mov dword ptr [esi], eax
L04BF:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
time_bezier_sample ENDP
END

