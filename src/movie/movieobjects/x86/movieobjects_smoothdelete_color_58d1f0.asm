; Color SmoothDeleteUsingTimeSelection; addresses verified by paired recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN check_cookie:NEAR
EXTERN color_get_value:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_three:DWORD
EXTERN time_scale:NEAR
EXTERN double_third_a:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN color_scaled_tangent:NEAR
EXTERN double_twothirds_b:DWORD
EXTERN double_third_b:DWORD
EXTERN double_half:DWORD
EXTERN float_half:DWORD
EXTERN color_interpolate:NEAR
EXTERN color_bezier_sample:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN color_insert_multiple:NEAR
EXTERN time_fraction:NEAR
EXTERN color_get_key_value:NEAR
EXTERN color_swap_array:NEAR
EXTERN time_vector_destroy:NEAR
EXTERN color_set_all_keys:NEAR
.code
PUBLIC color_smooth_delete
color_smooth_delete PROC
    push ebp
    mov ebp, esp
    sub esp, 090h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    push esi
    mov esi, dword ptr [ebp + 010h]
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 08ch], ecx
    mov dword ptr [ebp - 080h], eax
    test esi, esi
    je near ptr L089D
    test ecx, ecx
    je near ptr L089D
    cmp dword ptr [esi + 074h], 2
    jl near ptr L089D
    cmp byte ptr [edi + 044h], 0
    je short L0070
    cmp byte ptr [edi + 045h], 0
    je short L0070
    test eax, eax
    je short L0056
    mov esi, eax
L0056:
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 038h]
    push esi
    call edx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
L0070:
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [ebp + 01ch]
    push ebx
    mov ebx, dword ptr [edi]
    mov dword ptr [ebp - 040h], eax
    lea eax, [ebx + ecx*1]
    push eax
    mov ecx, esi
    call color_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 040h]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 038h], edx
    call color_get_value
    mov edx, dword ptr [eax]
    lea eax, [edi + 4]
    mov dword ptr [ebp - 07ch], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 084h], edx
    call color_get_value
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 078h], eax
    mov eax, dword ptr [edi + 8]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call color_get_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 074h], ecx
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 058h], 8
    mov dword ptr [ebp - 054h], 0
    call edx
    xor ecx, ecx
    mov dword ptr [ebp - 05ch], eax
    mov dword ptr [ebp - 04ch], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 050h], ecx
    mov dword ptr [ebp - 068h], ecx
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 06ch], 8
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 034h]
    mov dword ptr [ebp - 088h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 088h]
    mov dword ptr [ebp - 070h], eax
    mov dword ptr [ebp - 064h], 0
    mov dword ptr [ebp - 060h], eax
    call time_scale
    mov eax, dword ptr [ebp - 07ch]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [edi]
    jle near ptr L037B
    cmp byte ptr [edi + 044h], 0
    jne near ptr L037B
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebx + edx*1 - 1]
    lea ecx, [ebx + 2]
    mov dword ptr [ebp - 02ch], eax
    cmp eax, ecx
    jg short L016F
    mov dword ptr [ebp - 02ch], ecx
L016F:
    mov ecx, dword ptr [ebp + 01ch]
    lea eax, [ebp - 02ch]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebx + ecx*1 + 1]
    push eax
    mov ecx, esi
    call color_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 02ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 030h], edx
    call color_get_value
    mov edx, dword ptr [ebp - 07ch]
    mov ecx, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [edi]
    mov eax, dword ptr [ebp - 088h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    add eax, ebx
    mov dword ptr [ebp - 044h], edx
    cmp edx, eax
    jge short L01DA
    lea eax, [ebp - 044h]
    jmp short L01E0
L01DA:
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L01E0:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 02ch]
    push eax
    push edx
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebx + 1]
    push eax
    mov eax, dword ptr [ebp - 030h]
    push ebx
    push ecx
    mov ecx, dword ptr [ebp - 038h]
    push eax
    push ecx
    lea edx, [ebp - 02ch]
    push edx
    call color_scaled_tangent
    mov eax, dword ptr [ebp - 044h]
    add esp, 020h
    cmp dword ptr [ebp - 03ch], eax
    jge short L022F
    mov eax, dword ptr [edi + 018h]
    add eax, dword ptr [ebp - 03ch]
    cmp dword ptr [ebp - 044h], eax
    jge short L021C
    lea eax, [ebp - 044h]
    jmp short L0222
L021C:
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
L0222:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call color_get_value
L022F:
    mov al, byte ptr [edi + 045h]
    mov edx, dword ptr [ebp - 03ch]
    mov ecx, dword ptr [ebp - 07ch]
    mov dword ptr [ebp - 028h], ebx
    mov dword ptr [ebp - 024h], edx
    test al, al
    je short L0272
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [edi]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_b]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_b]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 030h], edx
    lea edx, [ebp - 030h]
    jmp short L0274
L0272:
    mov edx, ecx
L0274:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 020h], edx
    test al, al
    jne short L02A4
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [edi + 8]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 030h], ecx
    lea ecx, [ebp - 030h]
L02A4:
    mov edx, dword ptr [ecx]
    mov ecx, dword ptr [ebp - 038h]
    mov dword ptr [ebp - 01ch], edx
    mov edx, dword ptr [ebp - 02ch]
    mov dword ptr [ebp - 014h], ecx
    mov ecx, dword ptr [ebp - 078h]
    test al, al
    mov dword ptr [ebp - 010h], edx
    mov dword ptr [ebp - 0ch], ecx
    lea eax, [ebp - 078h]
    jne short L02E3
    movss xmm0, dword ptr [float_half]
    push 7
    lea edx, [ebp - 074h]
    push edx
    push eax
    push ecx
    lea ecx, [ebp - 034h]
    movss dword ptr [esp], xmm0
    push ecx
    call color_interpolate
    add esp, 014h
L02E3:
    cmp byte ptr [ebp + 020h], 0
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 8], edx
    jne short L030F
    lea eax, [ebp - 070h]
    push eax
    lea ecx, [ebp - 05ch]
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea edx, [ebp - 014h]
    push edx
    lea eax, [ebp - 028h]
    push eax
    push ecx
    call color_bezier_sample
    add esp, 014h
    jmp near ptr L03AC
L030F:
    mov eax, dword ptr [ebp - 05ch]
    mov edx, 4
    mov dword ptr [ebp - 050h], edx
    mov dword ptr [ebp - 04ch], eax
    test eax, eax
    je short L0323
    mov dword ptr [eax], ebx
L0323:
    lea ecx, [eax + 4]
    test ecx, ecx
    je short L032F
    mov ebx, dword ptr [ebp - 03ch]
    mov dword ptr [ecx], ebx
L032F:
    lea ecx, [eax + 8]
    test ecx, ecx
    je short L033B
    mov ebx, dword ptr [ebp - 020h]
    mov dword ptr [ecx], ebx
L033B:
    add eax, 0ch
    je short L0345
    mov ecx, dword ptr [ebp - 01ch]
    mov dword ptr [eax], ecx
L0345:
    mov eax, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 064h], edx
    mov dword ptr [ebp - 060h], eax
    test eax, eax
    je short L0357
    mov edx, dword ptr [ebp - 038h]
    mov dword ptr [eax], edx
L0357:
    lea ecx, [eax + 4]
    test ecx, ecx
    je short L0363
    mov edx, dword ptr [ebp - 02ch]
    mov dword ptr [ecx], edx
L0363:
    lea ecx, [eax + 8]
    test ecx, ecx
    je short L036F
    mov edx, dword ptr [ebp - 078h]
    mov dword ptr [ecx], edx
L036F:
    add eax, 0ch
    je short L03AC
    mov ecx, dword ptr [ebp - 8]
    mov dword ptr [eax], ecx
    jmp short L03AC
L037B:
    mov eax, dword ptr [ebp - 05ch]
    mov edx, 1
    mov dword ptr [ebp - 050h], edx
    mov dword ptr [ebp - 04ch], eax
    test eax, eax
    je short L038F
    mov dword ptr [eax], ebx
L038F:
    cmp byte ptr [edi + 044h], 0
    lea ecx, [ebp - 074h]
    jne short L039B
    lea ecx, [ebp - 038h]
L039B:
    mov eax, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 064h], edx
    mov dword ptr [ebp - 060h], eax
    test eax, eax
    je short L03AC
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
L03AC:
    mov eax, dword ptr [edi + 0ch]
    cmp eax, dword ptr [edi + 8]
    jle near ptr L0698
    cmp byte ptr [edi + 045h], 0
    jne near ptr L0698
    mov eax, dword ptr [ebp - 040h]
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 02ch], ecx
    inc eax
    dec ecx
    mov dword ptr [ebp - 030h], eax
    cmp eax, ecx
    jl short L03DA
    mov dword ptr [ebp - 030h], ecx
L03DA:
    lea eax, [ebp - 030h]
    mov ebx, dword ptr [eax]
    mov eax, dword ptr [ebp - 02ch]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 090h], ebx
    call color_get_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp + 01ch]
    mov dword ptr [ebp - 048h], eax
    lea eax, [ebx + ecx*1]
    push eax
    mov ecx, esi
    call color_get_value
    mov ecx, dword ptr [eax]
    movd xmm0, dword ptr [edi + 0ch]
    movd xmm1, dword ptr [edi + 8]
    lea eax, [edi + 0ch]
    mov dword ptr [ebp - 034h], eax
    lea eax, [edi + 8]
    mov dword ptr [ebp - 044h], eax
    mov eax, dword ptr [ebp - 040h]
    sub eax, dword ptr [ebp - 088h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si ebx, xmm0
    mov dword ptr [ebp - 03ch], ebx
    cmp ebx, eax
    jle short L0453
    lea eax, [ebp - 03ch]
    jmp short L0459
L0453:
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
L0459:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 090h]
    push eax
    push edx
    mov edx, dword ptr [ebp - 040h]
    mov dword ptr [ebp - 038h], eax
    mov eax, dword ptr [ebp - 02ch]
    push eax
    mov eax, dword ptr [ebp - 048h]
    push edx
    push ecx
    mov ecx, dword ptr [ebp - 084h]
    push eax
    push ecx
    lea edx, [ebp - 02ch]
    push edx
    call color_scaled_tangent
    add esp, 020h
    cmp dword ptr [ebp - 038h], ebx
    jle short L04AD
    mov eax, dword ptr [ebp - 038h]
    sub eax, dword ptr [edi + 018h]
    cmp ebx, eax
    jle short L049A
    lea eax, [ebp - 03ch]
    jmp short L04A0
L049A:
    mov dword ptr [ebp - 048h], eax
    lea eax, [ebp - 048h]
L04A0:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call color_get_value
L04AD:
    mov cl, byte ptr [edi + 044h]
    mov eax, dword ptr [ebp - 044h]
    test cl, cl
    je short L04BB
    mov edx, eax
    jmp short L04E4
L04BB:
    mov edx, dword ptr [ebp - 07ch]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 048h], edx
    lea edx, [ebp - 048h]
L04E4:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 028h], edx
    test cl, cl
    je short L051E
    mov edx, dword ptr [ebp - 034h]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 034h], eax
    lea eax, [ebp - 034h]
L051E:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 038h]
    mov dword ptr [ebp - 024h], edx
    mov edx, dword ptr [ebp - 040h]
    mov dword ptr [ebp - 020h], eax
    mov dword ptr [ebp - 01ch], edx
    lea eax, [ebp - 074h]
    test cl, cl
    jne short L0557
    movss xmm0, dword ptr [float_half]
    push 7
    push eax
    lea ecx, [ebp - 078h]
    push ecx
    push ecx
    lea edx, [ebp - 034h]
    movss dword ptr [esp], xmm0
    push edx
    call color_interpolate
    add esp, 014h
L0557:
    cmp byte ptr [ebp + 020h], 0
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 074h]
    mov edx, dword ptr [ebp - 02ch]
    mov dword ptr [ebp - 014h], eax
    mov eax, dword ptr [ebp - 084h]
    mov dword ptr [ebp - 010h], ecx
    mov dword ptr [ebp - 0ch], edx
    mov dword ptr [ebp - 8], eax
    jne short L0598
    lea ecx, [ebp - 070h]
    push ecx
    lea edx, [ebp - 05ch]
    push edx
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp - 014h]
    push eax
    lea ecx, [ebp - 028h]
    push ecx
    push edx
    call color_bezier_sample
    add esp, 014h
    jmp near ptr L0753
L0598:
    mov eax, dword ptr [ebp - 050h]
    mov ecx, dword ptr [ebp - 058h]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short L05B8
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 05ch]
    call time_vector_grow
    mov eax, dword ptr [ebp - 050h]
L05B8:
    mov esi, dword ptr [ebp - 05ch]
    add eax, 4
    mov dword ptr [ebp - 050h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 04ch], esi
    test eax, eax
    jle short L05E2
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [esi + edi*4]
    push ecx
    lea edx, [esi + ebx*4]
    push edx
    call vector_memmove
    add esp, 0ch
L05E2:
    lea eax, [esi + edi*4]
    test eax, eax
    je short L05EE
    mov ecx, dword ptr [ebp - 028h]
    mov dword ptr [eax], ecx
L05EE:
    add eax, 4
    je short L05F8
    mov edx, dword ptr [ebp - 024h]
    mov dword ptr [eax], edx
L05F8:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short L0605
    mov ecx, dword ptr [ebp - 038h]
    mov dword ptr [eax], ecx
L0605:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je short L0612
    mov edx, dword ptr [ebp - 040h]
    mov dword ptr [eax], edx
L0612:
    mov eax, dword ptr [ebp - 064h]
    mov ecx, dword ptr [ebp - 06ch]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short L0632
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 070h]
    call time_vector_grow
    mov eax, dword ptr [ebp - 064h]
L0632:
    mov esi, dword ptr [ebp - 070h]
    add eax, 4
    mov dword ptr [ebp - 064h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 060h], esi
    test eax, eax
    jle short L065C
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [esi + edi*4]
    push ecx
    lea edx, [esi + ebx*4]
    push edx
    call vector_memmove
    add esp, 0ch
L065C:
    lea eax, [esi + edi*4]
    test eax, eax
    je short L0668
    mov ecx, dword ptr [ebp - 014h]
    mov dword ptr [eax], ecx
L0668:
    add eax, 4
    je short L0672
    mov edx, dword ptr [ebp - 074h]
    mov dword ptr [eax], edx
L0672:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short L067F
    mov ecx, dword ptr [ebp - 02ch]
    mov dword ptr [eax], ecx
L067F:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je near ptr L0753
    mov edx, dword ptr [ebp - 084h]
    mov dword ptr [eax], edx
    jmp near ptr L0753
L0698:
    mov eax, dword ptr [ebp - 050h]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 058h]
    jle short L06B7
    mov edx, eax
    sub edx, dword ptr [ebp - 058h]
    lea ecx, [ebp - 05ch]
    inc edx
    push edx
    call time_vector_grow
    mov eax, dword ptr [ebp - 050h]
L06B7:
    mov ecx, dword ptr [ebp - 05ch]
    inc eax
    mov dword ptr [ebp - 050h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 04ch], ecx
    test eax, eax
    jle short L06DF
    add eax, eax
    mov edx, ecx
    add eax, eax
    lea ecx, [edx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L06DF:
    mov ecx, dword ptr [ebp - 05ch]
    lea eax, [ecx + esi*4]
    test eax, eax
    je short L06EE
    mov edx, dword ptr [ebp - 040h]
    mov dword ptr [eax], edx
L06EE:
    cmp byte ptr [edi + 045h], 0
    lea edi, [ebp - 078h]
    jne short L06FD
    lea edi, [ebp - 084h]
L06FD:
    mov eax, dword ptr [ebp - 064h]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 06ch]
    jle short L071A
    sub eax, dword ptr [ebp - 06ch]
    lea ecx, [ebp - 070h]
    inc eax
    push eax
    call time_vector_grow
    mov eax, dword ptr [ebp - 064h]
L071A:
    mov edx, dword ptr [ebp - 070h]
    inc eax
    mov dword ptr [ebp - 064h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 060h], edx
    test eax, eax
    jle short L0745
    mov ecx, edx
    lea edx, [eax*4]
    lea ecx, [ecx + esi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L0745:
    mov eax, dword ptr [ebp - 070h]
    lea eax, [eax + esi*4]
    test eax, eax
    je short L0753
    mov ecx, dword ptr [edi]
    mov dword ptr [eax], ecx
L0753:
    cmp dword ptr [ebp - 080h], 0
    je near ptr L0879
    cmp byte ptr [ebp + 020h], 0
    jne near ptr L0879
    mov eax, dword ptr [ebp - 080h]
    mov ecx, dword ptr [ebp - 08ch]
    mov ebx, dword ptr [eax + 074h]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 038h]
    mov dword ptr [ebp - 048h], ebx
    xor esi, esi
    call eax
    cmp dword ptr [ebp - 050h], esi
    jle near ptr L088C
    push ebx
    push esi
    lea ecx, [ebp - 018h]
    mov dword ptr [ebp - 018h], esi
    mov dword ptr [ebp - 014h], esi
    mov dword ptr [ebp - 010h], esi
    mov dword ptr [ebp - 8], esi
    mov dword ptr [ebp - 0ch], esi
    call color_insert_multiple
    xor edi, edi
    cmp ebx, esi
    jle near ptr L085A
    mov ebx, dword ptr [ebp - 05ch]
    mov edx, dword ptr [ebp - 050h]
L07B2:
    mov ecx, dword ptr [ebp - 080h]
    mov eax, dword ptr [ecx + 068h]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L07CF
    cmp esi, edx
    jge short L07CF
L07C5:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L07CF
    inc esi
    cmp esi, edx
    jl short L07C5
L07CF:
    test esi, esi
    jle short L0821
    cmp esi, edx
    jge short L081F
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fstp dword ptr [ebp - 034h]
    mov eax, dword ptr [ebp - 070h]
    movss xmm0, dword ptr [ebp - 034h]
    add esp, 010h
    push 7
    lea eax, [eax + esi*4]
    push eax
    add eax, -4
    push eax
    push ecx
    lea ecx, [ebp - 090h]
    movss dword ptr [esp], xmm0
    push ecx
    call color_interpolate
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 018h]
    add esp, 014h
    mov dword ptr [eax + edi*4], edx
    jmp short L084D
L081F:
    test esi, esi
L0821:
    jne short L0834
    cmp eax, ecx
    jne short L0834
    mov ecx, dword ptr [ebp - 070h]
    mov eax, dword ptr [ecx]
    mov ecx, dword ptr [ebp - 018h]
    mov dword ptr [ecx + edi*4], eax
    jmp short L0850
L0834:
    mov edx, dword ptr [ebp - 018h]
    mov ecx, dword ptr [ebp - 080h]
    lea eax, [edx + edi*4]
    push edi
    mov dword ptr [ebp - 034h], eax
    call color_get_key_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [edx], ecx
L084D:
    mov edx, dword ptr [ebp - 050h]
L0850:
    inc edi
    cmp edi, dword ptr [ebp - 048h]
    jl near ptr L07B2
L085A:
    mov ecx, dword ptr [ebp - 08ch]
    lea eax, [ebp - 018h]
    push eax
    add ecx, 098h
    call color_swap_array
    lea ecx, [ebp - 018h]
    call time_vector_destroy
    jmp short L088C
L0879:
    lea ecx, [ebp - 070h]
    push ecx
    mov ecx, dword ptr [ebp - 08ch]
    lea edx, [ebp - 05ch]
    push edx
    call color_set_all_keys
L088C:
    lea ecx, [ebp - 070h]
    call time_vector_destroy
    lea ecx, [ebp - 05ch]
    call time_vector_destroy
    pop ebx
L089D:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
color_smooth_delete ENDP
END
