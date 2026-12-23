.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_one:DWORD
EXTERN float_four:DWORD
EXTERN insert_integer_key:NEAR
EXTERN grow_key_vector:NEAR
EXTERN move_key_vector:NEAR

.code
PUBLIC integer_bezier_sample
integer_bezier_sample PROC

; Sample the integer curve and append the resulting times and values.
    push ebp
    mov ebp, esp
    sub esp, 10h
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
    mov esi, dword ptr [ebp + 14h]
    mov eax, dword ptr [esi + 0ch]
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [float_four]
    cvttss2si ecx, xmm0
    lea eax, [eax + ecx*1 + 2]
    push edi
    mov dword ptr [ebp - 4], ecx
    cmp dword ptr [esi + 4], eax
    jge short block_07e
    cmp dword ptr [esi + 8], 0
    jl short block_07e
    mov edx, dword ptr [esi]
    mov dword ptr [esi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    push eax
    test edx, edx
    je short block_072
    mov edi, dword ptr [ecx]
    push edx
    mov edx, dword ptr [edi + 0ch]
    call edx
    jmp short block_079
block_072:
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    call eax
block_079:
    mov ecx, dword ptr [ebp - 4]
    mov dword ptr [esi], eax
block_07e:
    mov edx, dword ptr [esi]
    mov edi, dword ptr [ebp + 18h]
    mov dword ptr [esi + 10h], edx
    mov eax, dword ptr [edi + 0ch]
    lea eax, [ecx + eax*1 + 2]
    cmp dword ptr [edi + 4], eax
    jge short block_0c3
    cmp dword ptr [edi + 8], 0
    jl short block_0c3
    mov dword ptr [edi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    cmp dword ptr [edi], 0
    push eax
    je short block_0b9
    mov eax, dword ptr [edi]
    mov edx, dword ptr [edx + 0ch]
    push eax
    call edx
    jmp short block_0be
block_0b9:
    mov eax, dword ptr [edx + 4]
    call eax
block_0be:
    mov ecx, dword ptr [ebp - 4]
    mov dword ptr [edi], eax
block_0c3:
    mov edx, dword ptr [edi]
    mov dword ptr [edi + 10h], edx
    mov eax, dword ptr [esi + 0ch]
    test eax, eax
    jle short block_0d7
    mov edx, dword ptr [esi]
    lea edx, [edx + eax*4 - 4]
    jmp short block_0e1
block_0d7:
    mov dword ptr [ebp + 14h], 80000001h
    lea edx, [ebp + 14h]
block_0e1:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp + 14h], edx
    cmp ecx, 2
    jge short block_13a
    cmp dword ptr [ebx], edx
    jle short block_10a
    push ebx
    push eax
    mov ecx, esi
    call insert_integer_key
    mov eax, dword ptr [ebp - 8]
    mov ecx, dword ptr [esi + 0ch]
    push eax
    push ecx
    mov ecx, esi
    call insert_integer_key
    mov edx, dword ptr [ebp + 14h]
block_10a:
    mov eax, dword ptr [ebp - 8]
    cmp dword ptr [eax], edx
    jle near ptr block_3e7
    mov esi, dword ptr [ebp + 10h]
    mov ecx, dword ptr [edi + 0ch]
    push esi
    push ecx
    mov ecx, edi
    call insert_integer_key
    mov edx, dword ptr [edi + 0ch]
    add esi, 0ch
    push esi
    push edx
    mov ecx, edi
    call insert_integer_key
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
block_13a:
    movss xmm5, dword ptr [float_one]
    lea eax, [ecx - 1]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, eax
    divss xmm5, xmm0
    movss dword ptr [ebp - 10h], xmm5
    mov dword ptr [ebp + 14h], 1
    cmp ecx, 1
    jle near ptr block_339
    jmp short block_170
    ALIGN 16
block_170:
    movd xmm0, dword ptr [ebp + 14h]
    movss xmm1, dword ptr [float_one]
    movd xmm2, dword ptr [ebx + 4]
    movd xmm3, dword ptr [ebx + 8]
    cvtdq2pd xmm3, xmm3
    cvtdq2ps xmm0, xmm0
    mulss xmm0, xmm5
    subss xmm1, xmm0
    cvtps2pd xmm6, xmm1
    cvtdq2pd xmm2, xmm2
    mulsd xmm6, xmm2
    xorps xmm4, xmm4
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
    cvttsd2si eax, xmm3
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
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
    cvtss2sd xmm0, xmm0
    mulsd xmm0, xmm4
    cvtps2pd xmm6, xmm1
    mulsd xmm2, xmm6
    addsd xmm2, xmm0
    cvttsd2si eax, xmm2
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    cvtps2pd xmm1, xmm1
    mulsd xmm0, xmm1
    addsd xmm3, xmm0
    cvttsd2si eax, xmm3
    mov dword ptr [ebp + 18h], eax
    cmp eax, edx
    jle near ptr block_328
    mov ecx, dword ptr [ebp + 10h]
    mov edx, dword ptr [ecx]
    mov ebx, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [ebx + 1]
    mov dword ptr [ebp - 0ch], edx
    cmp ecx, eax
    jle short block_296
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call grow_key_vector
block_296:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, ebx
    dec eax
    mov dword ptr [esi + 10h], ecx
    test eax, eax
    jle short block_2bd
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call move_key_vector
    add esp, 0ch
block_2bd:
    mov ecx, dword ptr [esi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short block_2cb
    mov edx, dword ptr [ebp + 18h]
    mov dword ptr [ebx], edx
block_2cb:
    mov ebx, dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short block_2e5
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, edi
    call grow_key_vector
block_2e5:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [edi]
    sub eax, ebx
    dec eax
    mov dword ptr [edi + 10h], ecx
    test eax, eax
    jle short block_30c
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call move_key_vector
    add esp, 0ch
block_30c:
    mov ecx, dword ptr [edi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short block_31a
    mov edx, dword ptr [ebp - 0ch]
    mov dword ptr [ebx], edx
block_31a:
    mov edx, dword ptr [ebp + 18h]
    movss xmm5, dword ptr [ebp - 10h]
    mov ebx, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [ebp - 4]
block_328:
    mov eax, dword ptr [ebp + 14h]
    add eax, 2
    mov dword ptr [ebp + 14h], eax
    cmp eax, ecx
    jl near ptr block_170
block_339:
    mov eax, dword ptr [ebp - 8]
    cmp dword ptr [eax], edx
    jle near ptr block_3e7
    mov ebx, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short block_35e
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call grow_key_vector
block_35e:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, ebx
    dec eax
    mov dword ptr [esi + 10h], ecx
    test eax, eax
    jle short block_385
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call move_key_vector
    add esp, 0ch
block_385:
    mov ecx, dword ptr [esi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short block_395
    mov edx, dword ptr [ebp - 8]
    mov eax, dword ptr [edx]
    mov dword ptr [ebx], eax
block_395:
    mov esi, dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 4]
    lea ecx, [esi + 1]
    cmp ecx, eax
    jle short block_3af
    mov edx, esi
    sub edx, eax
    inc edx
    push edx
    mov ecx, edi
    call grow_key_vector
block_3af:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [edi]
    sub eax, esi
    dec eax
    mov dword ptr [edi + 10h], ecx
    test eax, eax
    jle short block_3d6
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call move_key_vector
    add esp, 0ch
block_3d6:
    mov ecx, dword ptr [edi]
    lea esi, [ecx + esi*4]
    test esi, esi
    je short block_3e7
    mov edx, dword ptr [ebp + 10h]
    mov eax, dword ptr [edx + 0ch]
    mov dword ptr [esi], eax
block_3e7:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
integer_bezier_sample ENDP
END
