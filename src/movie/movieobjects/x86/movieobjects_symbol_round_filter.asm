.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN FloatThree_value:DWORD
EXTERN ThirdA_value:DWORD
EXTERN TwoThirdA_value:DWORD
EXTERN TwoThirdB_value:DWORD
EXTERN ThirdB_value:DWORD
EXTERN DoubleHalf_value:DWORD
EXTERN get_symbol_value:NEAR
EXTERN scale_time:NEAR
EXTERN symbol_bezier_sample:NEAR
EXTERN grow_value_vector:NEAR
EXTERN move_key_memory:NEAR
EXTERN get_fraction:NEAR
EXTERN set_symbol_value:NEAR
EXTERN check_security_cookie:NEAR

.code
PUBLIC symbol_round_filter
symbol_round_filter PROC
    push ebp
    mov ebp, esp
    sub esp, 80h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    sub eax, dword ptr [ebp + 8]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 14h]
    inc eax
    push edi
    mov edi, ecx
    mov dword ptr [ebp - 54h], eax
    cmp eax, 2
    jle near ptr block_5f5
    cmp dword ptr [esi], 80000001h
    lea ecx, [esi + 0ch]
    sete al
    cmp dword ptr [ecx], 7fffffffh
    mov dword ptr [ebp - 50h], ecx
    sete cl
    mov byte ptr [ebp - 4ah], al
    mov byte ptr [ebp - 49h], cl
    test al, al
    je short block_058
    test cl, cl
    jne near ptr block_5f5
block_058:
    mov eax, dword ptr [esi]
    push eax
    mov ecx, edi
    call get_symbol_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [esi + 4]
    lea eax, [esi + 4]
    mov dword ptr [ebp - 14h], ecx
    push edx
    mov ecx, edi
    mov dword ptr [ebp - 48h], eax
    call get_symbol_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [esi + 8]
    mov dword ptr [ebp - 10h], eax
    lea eax, [esi + 8]
    push ecx
    mov ecx, edi
    mov dword ptr [ebp - 6ch], eax
    call get_symbol_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 50h]
    mov ecx, dword ptr [eax]
    push ecx
    mov ecx, edi
    mov dword ptr [ebp - 0ch], edx
    call get_symbol_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp - 8], edx
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 20h
    mov dword ptr [ebp - 7ch], 8
    mov dword ptr [ebp - 78h], 0
    call eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov ebx, eax
    xor eax, eax
    mov dword ptr [ebp - 74h], eax
    mov dword ptr [ebp - 60h], eax
    mov eax, dword ptr [edx + 4]
    push 20h
    mov dword ptr [ebp - 80h], ebx
    mov dword ptr [ebp - 70h], ebx
    mov dword ptr [ebp - 64h], 8
    call eax
    mov ecx, dword ptr [ebp + 10h]
    movss xmm0, dword ptr [FloatThree_value]
    push ecx
    lea edx, [ebp - 3ch]
    mov dword ptr [ebp - 40h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 40h]
    mov dword ptr [ebp - 68h], eax
    mov dword ptr [ebp - 5ch], 0
    mov dword ptr [ebp - 58h], eax
    call scale_time
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 48h]
    cmp dword ptr [ecx], eax
    jle near ptr block_271
    mov edx, dword ptr [ebp + 10h]
    lea ecx, [eax + 1]
    lea eax, [eax + edx*1 - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 44h], eax
    cmp eax, edx
    jg short block_13c
    mov dword ptr [ebp - 44h], edx
block_13c:
    lea eax, [ebp - 44h]
    mov ebx, dword ptr [eax]
    push ecx
    mov ecx, edi
    call get_symbol_value
    push ebx
    mov ecx, edi
    call get_symbol_value
    mov eax, dword ptr [esi]
    mov edx, dword ptr [ebp - 48h]
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [ThirdA_value]
    cvtsi2sd xmm1, eax
    mulsd xmm1, qword ptr [TwoThirdA_value]
    add eax, dword ptr [ebp - 40h]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 44h], ecx
    cmp ecx, eax
    jge short block_18c
    lea eax, [ebp - 44h]
    jmp short block_192
block_18c:
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebp - 3ch]
block_192:
    mov ebx, dword ptr [eax]
    cmp ebx, ecx
    jge short block_1b9
    mov eax, dword ptr [ebp + 10h]
    add eax, ebx
    cmp ecx, eax
    jge short block_1a6
    lea eax, [ebp - 44h]
    jmp short block_1ac
block_1a6:
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebp - 3ch]
block_1ac:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, edi
    call get_symbol_value
    mov edx, dword ptr [ebp - 48h]
block_1b9:
    mov cl, byte ptr [ebp - 49h]
    mov esi, dword ptr [esi]
    mov dword ptr [ebp - 24h], esi
    mov dword ptr [ebp - 20h], ebx
    test cl, cl
    je short block_1f7
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TwoThirdB_value]
    cvtsi2sd xmm1, esi
    mulsd xmm1, qword ptr [ThirdB_value]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebp - 3ch]
    jmp short block_1f9
block_1f7:
    mov eax, edx
block_1f9:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 1ch], eax
    test cl, cl
    jne short block_22b
    movd xmm0, dword ptr [edx]
    mov edx, dword ptr [ebp - 6ch]
    movd xmm1, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [DoubleHalf_value]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 3ch], eax
    lea edx, [ebp - 3ch]
block_22b:
    mov eax, dword ptr [ebp - 14h]
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 38h], eax
    mov dword ptr [ebp - 34h], eax
    mov eax, dword ptr [ebp - 10h]
    mov dword ptr [ebp - 30h], eax
    mov dword ptr [ebp - 3ch], eax
    mov dword ptr [ebp - 18h], edx
    lea eax, [ebp - 3ch]
    mov eax, dword ptr [eax]
    lea ecx, [ebp - 68h]
    push ecx
    lea edx, [ebp - 80h]
    push edx
    mov edx, dword ptr [ebp + 10h]
    mov dword ptr [ebp - 2ch], eax
    lea eax, [ebp - 38h]
    push eax
    lea ecx, [ebp - 24h]
    push ecx
    push edx
    call symbol_bezier_sample
    mov ebx, dword ptr [ebp - 80h]
    mov esi, dword ptr [ebp - 5ch]
    mov ecx, dword ptr [ebp - 74h]
    add esp, 14h
    jmp short block_2a1
block_271:
    mov ecx, 1
    mov dword ptr [ebp - 74h], ecx
    mov dword ptr [ebp - 70h], ebx
    test ebx, ebx
    je short block_282
    mov dword ptr [ebx], eax
block_282:
    cmp byte ptr [ebp - 4ah], 0
    lea edx, [ebp - 0ch]
    jne short block_28e
    lea edx, [ebp - 14h]
block_28e:
    mov eax, dword ptr [ebp - 68h]
    mov esi, ecx
    mov dword ptr [ebp - 5ch], esi
    mov dword ptr [ebp - 58h], eax
    test eax, eax
    je short block_2a1
    mov edx, dword ptr [edx]
    mov dword ptr [eax], edx
block_2a1:
    mov eax, dword ptr [ebp - 50h]
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 6ch]
    cmp eax, dword ptr [edx]
    jle near ptr block_411
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 10h]
    lea edx, [ecx - 1]
    inc eax
    mov dword ptr [ebp - 3ch], eax
    cmp eax, edx
    jl short block_2c5
    mov dword ptr [ebp - 3ch], edx
block_2c5:
    lea eax, [ebp - 3ch]
    mov esi, dword ptr [eax]
    push ecx
    mov ecx, edi
    call get_symbol_value
    push esi
    mov ecx, edi
    call get_symbol_value
    mov ebx, dword ptr [ebp - 50h]
    mov eax, dword ptr [ebx]
    mov esi, dword ptr [ebp - 6ch]
    movd xmm1, dword ptr [esi]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    mulsd xmm0, qword ptr [TwoThirdA_value]
    sub eax, dword ptr [ebp - 40h]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [ThirdA_value]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 44h], ecx
    cmp ecx, eax
    jle short block_318
    lea eax, [ebp - 44h]
    jmp short block_31e
block_318:
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebp - 3ch]
block_31e:
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 40h], edx
    cmp edx, ecx
    jle short block_348
    mov eax, edx
    sub eax, dword ptr [ebp + 10h]
    cmp ecx, eax
    jle short block_335
    lea eax, [ebp - 44h]
    jmp short block_33b
block_335:
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebp - 3ch]
block_33b:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, edi
    call get_symbol_value
    mov edx, dword ptr [ebp - 40h]
block_348:
    mov cl, byte ptr [ebp - 4ah]
    test cl, cl
    je short block_353
    mov eax, esi
    jmp short block_37c
block_353:
    mov eax, dword ptr [ebp - 48h]
    movd xmm0, dword ptr [eax]
    movd xmm1, dword ptr [esi]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [DoubleHalf_value]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebp - 3ch]
block_37c:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 38h], eax
    test cl, cl
    je short block_3b5
    movd xmm0, dword ptr [ebx]
    movd xmm1, dword ptr [esi]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [ThirdA_value]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [TwoThirdA_value]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebp - 3ch]
    jmp short block_3b7
block_3b5:
    mov eax, esi
block_3b7:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 30h], edx
    mov edx, dword ptr [ebx]
    mov dword ptr [ebp - 34h], eax
    mov dword ptr [ebp - 2ch], edx
    test cl, cl
    je short block_3d0
    mov eax, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 3ch], eax
    jmp short block_3d6
block_3d0:
    mov ecx, dword ptr [ebp - 10h]
    mov dword ptr [ebp - 3ch], ecx
block_3d6:
    lea eax, [ebp - 3ch]
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 20h], eax
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [ebp - 24h], edx
    lea ecx, [ebp - 68h]
    push ecx
    lea edx, [ebp - 80h]
    push edx
    mov edx, dword ptr [ebp + 10h]
    mov dword ptr [ebp - 1ch], eax
    mov dword ptr [ebp - 18h], eax
    lea eax, [ebp - 24h]
    push eax
    lea ecx, [ebp - 38h]
    push ecx
    push edx
    call symbol_bezier_sample
    mov ebx, dword ptr [ebp - 80h]
    add esp, 14h
    jmp near ptr block_4d5
block_411:
    mov eax, dword ptr [ebp - 7ch]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 40h], ecx
    cmp edx, eax
    jle short block_430
    sub ecx, eax
    inc ecx
    push ecx
    lea ecx, [ebp - 80h]
    call grow_value_vector
    mov ecx, dword ptr [ebp - 74h]
    mov ebx, dword ptr [ebp - 80h]
block_430:
    inc ecx
    mov eax, ecx
    sub eax, dword ptr [ebp - 40h]
    mov dword ptr [ebp - 74h], ecx
    dec eax
    test eax, eax
    jle short block_459
    mov ecx, dword ptr [ebp - 40h]
    lea edx, [eax*4]
    lea ecx, [ebx + ecx*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call move_key_memory
    add esp, 0ch
block_459:
    mov eax, dword ptr [ebp - 40h]
    lea eax, [ebx + eax*4]
    test eax, eax
    je short block_46a
    mov ecx, dword ptr [ebp - 50h]
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
block_46a:
    cmp byte ptr [ebp - 49h], 0
    je short block_478
    lea eax, [ebp - 10h]
    mov dword ptr [ebp - 44h], eax
    jmp short block_47e
block_478:
    lea ecx, [ebp - 8]
    mov dword ptr [ebp - 44h], ecx
block_47e:
    mov eax, dword ptr [ebp - 64h]
    lea edx, [esi + 1]
    mov dword ptr [ebp - 40h], esi
    cmp edx, eax
    jle short block_49a
    sub esi, eax
    inc esi
    push esi
    lea ecx, [ebp - 68h]
    call grow_value_vector
    mov esi, dword ptr [ebp - 5ch]
block_49a:
    inc esi
    sub esi, dword ptr [ebp - 40h]
    dec esi
    test esi, esi
    jle short block_4c1
    mov ecx, dword ptr [ebp - 40h]
    mov eax, dword ptr [ebp - 68h]
    lea edx, [esi*4]
    lea eax, [eax + ecx*4]
    push edx
    push eax
    add eax, 4
    push eax
    call move_key_memory
    add esp, 0ch
block_4c1:
    mov eax, dword ptr [ebp - 68h]
    mov ecx, dword ptr [ebp - 40h]
    lea eax, [eax + ecx*4]
    test eax, eax
    je short block_4d5
    mov edx, dword ptr [ebp - 44h]
    mov ecx, dword ptr [edx]
    mov dword ptr [eax], ecx
block_4d5:
    mov eax, dword ptr [ebp - 54h]
    xor esi, esi
    mov dword ptr [ebp - 28h], esi
    cmp eax, esi
    je short block_4f8
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    add eax, eax
    add eax, eax
    push eax
    call edx
    mov dword ptr [ebp - 28h], eax
block_4f8:
    mov ecx, dword ptr [ebp + 8]
    mov dword ptr [ebp - 48h], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jg near ptr block_5a5
block_507:
    mov eax, dword ptr [edi + 68h]
    mov eax, dword ptr [eax + ecx*4]
    mov edx, dword ptr [ebp - 74h]
    cmp eax, dword ptr [ebx]
    jle short block_522
    cmp esi, edx
    jge short block_522
block_518:
    cmp eax, dword ptr [ebx + esi*4]
    jle short block_522
    inc esi
    cmp esi, edx
    jl short block_518
block_522:
    test esi, esi
    jle short block_560
    cmp esi, edx
    jge short block_55e
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call get_fraction
    fstp st(0)
    mov edx, dword ptr [ebp - 48h]
    mov eax, dword ptr [edi + 98h]
    add edx, edx
    lea ecx, [edi + 98h]
    add esp, 10h
    add edx, edx
    mov eax, dword ptr [eax + edx*1]
    mov dword ptr [ebp - 54h], eax
    lea edx, [ebp - 54h]
    jmp short block_58b
block_55e:
    test esi, esi
block_560:
    jne short block_598
    cmp eax, dword ptr [ebx]
    jne short block_598
    cmp dword ptr [ebp + 1ch], 0
    jne short block_57a
    mov eax, dword ptr [edi + 98h]
    add ecx, ecx
    add ecx, ecx
    add eax, ecx
    jmp short block_57d
block_57a:
    mov eax, dword ptr [ebp - 68h]
block_57d:
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp - 3ch], ecx
    lea edx, [ebp - 3ch]
    lea ecx, [edi + 98h]
block_58b:
    mov eax, dword ptr [ebp - 48h]
    push edx
    push eax
    call set_symbol_value
    mov ecx, dword ptr [ebp - 48h]
block_598:
    inc ecx
    mov dword ptr [ebp - 48h], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jle near ptr block_507
block_5a5:
    cmp dword ptr [ebp - 28h], 0
    je short block_5be
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 28h]
    mov edx, dword ptr [edx + 14h]
    push eax
    call edx
block_5be:
    cmp dword ptr [ebp - 60h], 0
    jl short block_5dc
    cmp dword ptr [ebp - 68h], 0
    je short block_5dc
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 68h]
    mov edx, dword ptr [edx + 14h]
    push eax
    call edx
block_5dc:
    cmp dword ptr [ebp - 78h], 0
    jl short block_5f5
    test ebx, ebx
    je short block_5f5
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 14h]
    push ebx
    call eax
block_5f5:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call check_security_cookie
    mov esp, ebp
    pop ebp
    ret 18h
symbol_round_filter ENDP
END
