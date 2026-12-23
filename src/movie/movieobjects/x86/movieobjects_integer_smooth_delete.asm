.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN __imp__g_pMemAlloc:DWORD
EXTERN double_half:DWORD
EXTERN float_three:DWORD
EXTERN double_approx_one_third:DWORD
EXTERN double_approx_two_thirds_high:DWORD
EXTERN double_approx_one_third_low:DWORD
EXTERN double_approx_two_thirds:DWORD
EXTERN security_cookie:DWORD
EXTERN get_integer_value:NEAR
EXTERN integer_scaled_tangent:NEAR
EXTERN integer_bezier_sample:NEAR
EXTERN scale_dme_time:NEAR
EXTERN grow_key_vector:NEAR
EXTERN move_key_vector:NEAR
EXTERN insert_integer_key_slots:NEAR
EXTERN get_time_fraction:NEAR
EXTERN get_integer_key:NEAR
EXTERN swap_integer_keys:NEAR
EXTERN destroy_key_vector:NEAR
EXTERN set_integer_keys:NEAR
EXTERN check_security_cookie:NEAR

.code
PUBLIC integer_smooth_delete
integer_smooth_delete PROC

; Smooth the boundary between the integer key ranges around the selection.
    push ebp
    mov ebp, esp
    sub esp, 90h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 14h]
    mov eax, dword ptr [ebp + 18h]
    push esi
    mov esi, dword ptr [ebp + 10h]
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 8ch], ecx
    mov dword ptr [ebp - 7ch], eax
    test esi, esi
    je near ptr block_838
    test ecx, ecx
    je near ptr block_838
    cmp dword ptr [esi + 74h], 2
    jl near ptr block_838
    cmp byte ptr [edi + 44h], 0
    je short block_070
    cmp byte ptr [edi + 45h], 0
    je short block_070
    test eax, eax
    je short block_056
    mov esi, eax
block_056:
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 38h]
    push esi
    call edx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call check_security_cookie
    mov esp, ebp
    pop ebp
    ret 1ch
block_070:
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [ebp + 1ch]
    push ebx
    mov ebx, dword ptr [edi]
    mov dword ptr [ebp - 3ch], eax
    lea eax, [ebx + ecx*1]
    push eax
    mov ecx, esi
    call get_integer_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + 1ch]
    add eax, dword ptr [ebp - 3ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 34h], edx
    call get_integer_value
    mov edx, dword ptr [eax]
    lea eax, [edi + 4]
    mov dword ptr [ebp - 74h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 1ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 80h], edx
    call get_integer_value
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 78h], eax
    mov eax, dword ptr [edi + 8]
    add eax, dword ptr [ebp + 1ch]
    mov ecx, esi
    push eax
    call get_integer_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 84h], ecx
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 20h
    mov dword ptr [ebp - 54h], 8
    mov dword ptr [ebp - 50h], 0
    call edx
    xor ecx, ecx
    mov dword ptr [ebp - 58h], eax
    mov dword ptr [ebp - 48h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 4ch], ecx
    mov dword ptr [ebp - 64h], ecx
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 20h
    mov dword ptr [ebp - 68h], 8
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 70h]
    mov dword ptr [ebp - 88h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 88h]
    mov dword ptr [ebp - 6ch], eax
    mov dword ptr [ebp - 60h], 0
    mov dword ptr [ebp - 5ch], eax
    call scale_dme_time
    mov eax, dword ptr [ebp - 74h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [edi]
    jle near ptr block_34f
    cmp byte ptr [edi + 44h], 0
    jne near ptr block_34f
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebx + edx*1 - 1]
    lea ecx, [ebx + 2]
    mov dword ptr [ebp - 2ch], eax
    cmp eax, ecx
    jg short block_16f
    mov dword ptr [ebp - 2ch], ecx
block_16f:
    mov ecx, dword ptr [ebp + 1ch]
    lea eax, [ebp - 2ch]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 2ch], eax
    lea eax, [ebx + ecx*1 + 1]
    push eax
    mov ecx, esi
    call get_integer_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + 1ch]
    add eax, dword ptr [ebp - 2ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 30h], edx
    call get_integer_value
    mov edx, dword ptr [ebp - 74h]
    mov ecx, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [edi]
    mov eax, dword ptr [ebp - 88h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_approx_one_third]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_approx_two_thirds]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    add eax, ebx
    mov dword ptr [ebp - 40h], edx
    cmp edx, eax
    jge short block_1da
    lea eax, [ebp - 40h]
    jmp short block_1e0
block_1da:
    mov dword ptr [ebp - 38h], eax
    lea eax, [ebp - 38h]
block_1e0:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 2ch]
    push eax
    push edx
    mov dword ptr [ebp - 38h], eax
    lea eax, [ebx + 1]
    push eax
    mov eax, dword ptr [ebp - 30h]
    push ebx
    push ecx
    mov ecx, dword ptr [ebp - 34h]
    push eax
    push ecx
    call integer_scaled_tangent
    mov edx, dword ptr [ebp - 40h]
    add esp, 1ch
    mov dword ptr [ebp - 2ch], eax
    cmp dword ptr [ebp - 38h], edx
    jge short block_22d
    mov eax, dword ptr [edi + 18h]
    add eax, dword ptr [ebp - 38h]
    cmp edx, eax
    jge short block_21a
    lea eax, [ebp - 40h]
    jmp short block_220
block_21a:
    mov dword ptr [ebp - 30h], eax
    lea eax, [ebp - 30h]
block_220:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 1ch]
    mov ecx, esi
    push eax
    call get_integer_value
block_22d:
    mov eax, dword ptr [ebp - 38h]
    mov cl, byte ptr [edi + 45h]
    mov dword ptr [ebp - 10h], eax
    mov eax, dword ptr [ebp - 74h]
    mov dword ptr [ebp - 14h], ebx
    test cl, cl
    je short block_270
    movd xmm0, dword ptr [eax]
    movd xmm1, dword ptr [edi]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_approx_two_thirds_high]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_approx_one_third_low]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 30h], edx
    lea edx, [ebp - 30h]
    jmp short block_272
block_270:
    mov edx, eax
block_272:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 0ch], edx
    test cl, cl
    jne short block_2a2
    movd xmm0, dword ptr [eax]
    movd xmm1, dword ptr [edi + 8]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 30h], eax
    lea eax, [ebp - 30h]
block_2a2:
    cmp byte ptr [ebp + 20h], 0
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 2ch]
    mov ecx, dword ptr [ebp - 34h]
    mov dword ptr [ebp - 24h], eax
    mov eax, dword ptr [ebp - 78h]
    mov dword ptr [ebp - 8], edx
    mov dword ptr [ebp - 28h], ecx
    mov dword ptr [ebp - 20h], eax
    mov dword ptr [ebp - 1ch], eax
    jne short block_2e3
    lea ecx, [ebp - 6ch]
    push ecx
    lea edx, [ebp - 58h]
    push edx
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp - 28h]
    push eax
    lea ecx, [ebp - 14h]
    push ecx
    push edx
    call integer_bezier_sample
    add esp, 14h
    jmp near ptr block_383
block_2e3:
    mov eax, dword ptr [ebp - 58h]
    mov dword ptr [ebp - 4ch], 4
    mov dword ptr [ebp - 48h], eax
    test eax, eax
    je short block_2f6
    mov dword ptr [eax], ebx
block_2f6:
    lea ecx, [eax + 4]
    test ecx, ecx
    je short block_302
    mov ebx, dword ptr [ebp - 38h]
    mov dword ptr [ecx], ebx
block_302:
    lea ecx, [eax + 8]
    test ecx, ecx
    je short block_30e
    mov ebx, dword ptr [ebp - 0ch]
    mov dword ptr [ecx], ebx
block_30e:
    add eax, 0ch
    je short block_315
    mov dword ptr [eax], edx
block_315:
    mov eax, dword ptr [ebp - 6ch]
    mov dword ptr [ebp - 60h], 4
    mov dword ptr [ebp - 5ch], eax
    test eax, eax
    je short block_32b
    mov ecx, dword ptr [ebp - 34h]
    mov dword ptr [eax], ecx
block_32b:
    lea ecx, [eax + 4]
    test ecx, ecx
    je short block_337
    mov edx, dword ptr [ebp - 2ch]
    mov dword ptr [ecx], edx
block_337:
    lea ecx, [eax + 8]
    test ecx, ecx
    je short block_343
    mov edx, dword ptr [ebp - 78h]
    mov dword ptr [ecx], edx
block_343:
    add eax, 0ch
    je short block_383
    mov ecx, dword ptr [ebp - 78h]
    mov dword ptr [eax], ecx
    jmp short block_383
block_34f:
    mov eax, dword ptr [ebp - 58h]
    mov edx, 1
    mov dword ptr [ebp - 4ch], edx
    mov dword ptr [ebp - 48h], eax
    test eax, eax
    je short block_363
    mov dword ptr [eax], ebx
block_363:
    cmp byte ptr [edi + 44h], 0
    lea ecx, [ebp - 84h]
    jne short block_372
    lea ecx, [ebp - 34h]
block_372:
    mov eax, dword ptr [ebp - 6ch]
    mov dword ptr [ebp - 60h], edx
    mov dword ptr [ebp - 5ch], eax
    test eax, eax
    je short block_383
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
block_383:
    mov eax, dword ptr [edi + 0ch]
    cmp eax, dword ptr [edi + 8]
    jle near ptr block_659
    cmp byte ptr [edi + 45h], 0
    jne near ptr block_659
    mov eax, dword ptr [ebp - 3ch]
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 2ch], ecx
    inc eax
    dec ecx
    mov dword ptr [ebp - 30h], eax
    cmp eax, ecx
    jl short block_3b1
    mov dword ptr [ebp - 30h], ecx
block_3b1:
    lea eax, [ebp - 30h]
    mov ebx, dword ptr [eax]
    mov eax, dword ptr [ebp - 2ch]
    add eax, dword ptr [ebp + 1ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 90h], ebx
    call get_integer_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp + 1ch]
    mov dword ptr [ebp - 44h], eax
    lea eax, [ebx + ecx*1]
    push eax
    mov ecx, esi
    call get_integer_value
    mov ecx, dword ptr [eax]
    movd xmm0, dword ptr [edi + 0ch]
    movd xmm1, dword ptr [edi + 8]
    lea eax, [edi + 0ch]
    mov dword ptr [ebp - 70h], eax
    lea eax, [edi + 8]
    mov dword ptr [ebp - 40h], eax
    mov eax, dword ptr [ebp - 3ch]
    sub eax, dword ptr [ebp - 88h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_approx_two_thirds]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_approx_one_third]
    addsd xmm0, xmm1
    cvttsd2si ebx, xmm0
    mov dword ptr [ebp - 38h], ebx
    cmp ebx, eax
    jle short block_42a
    lea eax, [ebp - 38h]
    jmp short block_430
block_42a:
    mov dword ptr [ebp - 30h], eax
    lea eax, [ebp - 30h]
block_430:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 90h]
    push eax
    push edx
    mov edx, dword ptr [ebp - 3ch]
    mov dword ptr [ebp - 34h], eax
    mov eax, dword ptr [ebp - 2ch]
    push eax
    mov eax, dword ptr [ebp - 44h]
    push edx
    push ecx
    mov ecx, dword ptr [ebp - 80h]
    push eax
    push ecx
    call integer_scaled_tangent
    add esp, 1ch
    mov dword ptr [ebp - 2ch], eax
    cmp dword ptr [ebp - 34h], ebx
    jle short block_480
    mov eax, dword ptr [ebp - 34h]
    sub eax, dword ptr [edi + 18h]
    cmp ebx, eax
    jle short block_46d
    lea eax, [ebp - 38h]
    jmp short block_473
block_46d:
    mov dword ptr [ebp - 44h], eax
    lea eax, [ebp - 44h]
block_473:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 1ch]
    mov ecx, esi
    push eax
    call get_integer_value
block_480:
    mov cl, byte ptr [edi + 44h]
    test cl, cl
    je short block_48e
    mov eax, dword ptr [ebp - 40h]
    mov edx, eax
    jmp short block_4ba
block_48e:
    mov eax, dword ptr [ebp - 74h]
    movd xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 40h]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 44h], edx
    lea edx, [ebp - 44h]
block_4ba:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 28h], edx
    test cl, cl
    je short block_4f4
    mov edx, dword ptr [ebp - 70h]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_approx_one_third]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_approx_two_thirds]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 70h], eax
    lea eax, [ebp - 70h]
block_4f4:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 34h]
    mov dword ptr [ebp - 24h], edx
    mov edx, dword ptr [ebp - 3ch]
    mov dword ptr [ebp - 20h], eax
    mov dword ptr [ebp - 1ch], edx
    test cl, cl
    je short block_514
    mov eax, dword ptr [ebp - 84h]
    mov dword ptr [ebp - 14h], eax
    jmp short block_51a
block_514:
    mov ecx, dword ptr [ebp - 78h]
    mov dword ptr [ebp - 14h], ecx
block_51a:
    cmp byte ptr [ebp + 20h], 0
    mov edx, dword ptr [ebp - 84h]
    mov eax, dword ptr [ebp - 2ch]
    mov ecx, dword ptr [ebp - 80h]
    mov dword ptr [ebp - 10h], edx
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 8], ecx
    jne short block_556
    lea edx, [ebp - 6ch]
    push edx
    lea eax, [ebp - 58h]
    push eax
    mov eax, dword ptr [ebp + 0ch]
    lea ecx, [ebp - 14h]
    push ecx
    lea edx, [ebp - 28h]
    push edx
    push eax
    call integer_bezier_sample
    add esp, 14h
    jmp near ptr block_711
block_556:
    mov eax, dword ptr [ebp - 4ch]
    mov ecx, dword ptr [ebp - 54h]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short block_576
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 58h]
    call grow_key_vector
    mov eax, dword ptr [ebp - 4ch]
block_576:
    mov esi, dword ptr [ebp - 58h]
    add eax, 4
    mov dword ptr [ebp - 4ch], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 48h], esi
    test eax, eax
    jle short block_5a3
    lea ecx, [eax*4]
    push ecx
    lea edx, [esi + edi*4]
    push edx
    lea eax, [esi + ebx*4]
    push eax
    call move_key_vector
    add esp, 0ch
block_5a3:
    lea eax, [esi + edi*4]
    test eax, eax
    je short block_5af
    mov ecx, dword ptr [ebp - 28h]
    mov dword ptr [eax], ecx
block_5af:
    add eax, 4
    je short block_5b9
    mov edx, dword ptr [ebp - 24h]
    mov dword ptr [eax], edx
block_5b9:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short block_5c6
    mov ecx, dword ptr [ebp - 34h]
    mov dword ptr [eax], ecx
block_5c6:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je short block_5d3
    mov edx, dword ptr [ebp - 3ch]
    mov dword ptr [eax], edx
block_5d3:
    mov eax, dword ptr [ebp - 60h]
    mov ecx, dword ptr [ebp - 68h]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short block_5f3
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 6ch]
    call grow_key_vector
    mov eax, dword ptr [ebp - 60h]
block_5f3:
    mov esi, dword ptr [ebp - 6ch]
    add eax, 4
    mov dword ptr [ebp - 60h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 5ch], esi
    test eax, eax
    jle short block_61d
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [esi + edi*4]
    push ecx
    lea edx, [esi + ebx*4]
    push edx
    call move_key_vector
    add esp, 0ch
block_61d:
    lea eax, [esi + edi*4]
    test eax, eax
    je short block_629
    mov ecx, dword ptr [ebp - 14h]
    mov dword ptr [eax], ecx
block_629:
    add eax, 4
    je short block_636
    mov edx, dword ptr [ebp - 84h]
    mov dword ptr [eax], edx
block_636:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short block_643
    mov ecx, dword ptr [ebp - 2ch]
    mov dword ptr [eax], ecx
block_643:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je near ptr block_711
    mov edx, dword ptr [ebp - 80h]
    mov dword ptr [eax], edx
    jmp near ptr block_711
block_659:
    mov eax, dword ptr [ebp - 4ch]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 54h]
    jle short block_678
    mov edx, eax
    sub edx, dword ptr [ebp - 54h]
    lea ecx, [ebp - 58h]
    inc edx
    push edx
    call grow_key_vector
    mov eax, dword ptr [ebp - 4ch]
block_678:
    mov ecx, dword ptr [ebp - 58h]
    inc eax
    mov dword ptr [ebp - 4ch], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 48h], ecx
    test eax, eax
    jle short block_6a0
    add eax, eax
    mov edx, ecx
    add eax, eax
    lea ecx, [edx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call move_key_vector
    add esp, 0ch
block_6a0:
    mov ecx, dword ptr [ebp - 58h]
    lea eax, [ecx + esi*4]
    test eax, eax
    je short block_6af
    mov edx, dword ptr [ebp - 3ch]
    mov dword ptr [eax], edx
block_6af:
    cmp byte ptr [edi + 45h], 0
    lea edi, [ebp - 78h]
    jne short block_6bb
    lea edi, [ebp - 80h]
block_6bb:
    mov eax, dword ptr [ebp - 60h]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 68h]
    jle short block_6d8
    sub eax, dword ptr [ebp - 68h]
    lea ecx, [ebp - 6ch]
    inc eax
    push eax
    call grow_key_vector
    mov eax, dword ptr [ebp - 60h]
block_6d8:
    mov edx, dword ptr [ebp - 6ch]
    inc eax
    mov dword ptr [ebp - 60h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 5ch], edx
    test eax, eax
    jle short block_703
    mov ecx, edx
    lea edx, [eax*4]
    lea ecx, [ecx + esi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call move_key_vector
    add esp, 0ch
block_703:
    mov eax, dword ptr [ebp - 6ch]
    lea eax, [eax + esi*4]
    test eax, eax
    je short block_711
    mov ecx, dword ptr [edi]
    mov dword ptr [eax], ecx
block_711:
    cmp dword ptr [ebp - 7ch], 0
    je near ptr block_814
    cmp byte ptr [ebp + 20h], 0
    jne near ptr block_814
    mov eax, dword ptr [ebp - 7ch]
    mov ecx, dword ptr [ebp - 8ch]
    mov ebx, dword ptr [eax + 74h]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 38h]
    mov dword ptr [ebp - 44h], ebx
    xor esi, esi
    call eax
    cmp dword ptr [ebp - 4ch], esi
    jle near ptr block_827
    push ebx
    push esi
    lea ecx, [ebp - 18h]
    mov dword ptr [ebp - 18h], esi
    mov dword ptr [ebp - 14h], esi
    mov dword ptr [ebp - 10h], esi
    mov dword ptr [ebp - 8], esi
    mov dword ptr [ebp - 0ch], esi
    call insert_integer_key_slots
    xor edi, edi
    cmp ebx, esi
    jle near ptr block_7f5
    mov ebx, dword ptr [ebp - 58h]
    mov edx, dword ptr [ebp - 4ch]
block_770:
    mov ecx, dword ptr [ebp - 7ch]
    mov eax, dword ptr [ecx + 68h]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short block_78d
    cmp esi, edx
    jge short block_78d
block_783:
    cmp eax, dword ptr [ebx + esi*4]
    jle short block_78d
    inc esi
    cmp esi, edx
    jl short block_783
block_78d:
    test esi, esi
    jle short block_7bc
    cmp esi, edx
    jge short block_7ba
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call get_time_fraction
    fstp st
    mov eax, dword ptr [ebp - 6ch]
    mov ecx, dword ptr [eax + esi*4 - 4]
    mov edx, dword ptr [ebp - 18h]
    add esp, 10h
    mov dword ptr [edx + edi*4], ecx
    jmp short block_7e8
block_7ba:
    test esi, esi
block_7bc:
    jne short block_7cf
    cmp eax, ecx
    jne short block_7cf
    mov eax, dword ptr [ebp - 6ch]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 18h]
    mov dword ptr [eax + edi*4], ecx
    jmp short block_7eb
block_7cf:
    mov ecx, dword ptr [ebp - 18h]
    lea edx, [ecx + edi*4]
    mov ecx, dword ptr [ebp - 7ch]
    push edi
    mov dword ptr [ebp - 70h], edx
    call get_integer_key
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 70h]
    mov dword ptr [ecx], eax
block_7e8:
    mov edx, dword ptr [ebp - 4ch]
block_7eb:
    inc edi
    cmp edi, dword ptr [ebp - 44h]
    jl near ptr block_770
block_7f5:
    mov ecx, dword ptr [ebp - 8ch]
    lea edx, [ebp - 18h]
    push edx
    add ecx, 98h
    call swap_integer_keys
    lea ecx, [ebp - 18h]
    call destroy_key_vector
    jmp short block_827
block_814:
    lea eax, [ebp - 6ch]
    push eax
    lea ecx, [ebp - 58h]
    push ecx
    mov ecx, dword ptr [ebp - 8ch]
    call set_integer_keys
block_827:
    lea ecx, [ebp - 6ch]
    call destroy_key_vector
    lea ecx, [ebp - 58h]
    call destroy_key_vector
    pop ebx
block_838:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call check_security_cookie
    mov esp, ebp
    pop ebp
    ret 1ch
integer_smooth_delete ENDP
END
