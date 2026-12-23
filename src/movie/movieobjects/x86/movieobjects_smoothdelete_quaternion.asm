; Quaternion log operation; see the paired verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN time_vector_grow:NEAR
EXTERN quat_vector_grow:NEAR
EXTERN quat_vector_insert:NEAR
EXTERN quat_vector_insert_multiple:NEAR
EXTERN quat_swap_array:NEAR
EXTERN quat_normalize:NEAR
EXTERN quat_slerp:NEAR
EXTERN quat_is_wide:NEAR
EXTERN quat_boundary_step:NEAR
EXTERN quat_get_key_value:NEAR
EXTERN quat_get_value:NEAR
EXTERN quat_bezier_sample:NEAR
EXTERN quat_set_all_keys:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_scale:NEAR
EXTERN time_fraction:NEAR
EXTERN check_cookie:NEAR
EXTERN time_vector_destroy:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_half:DWORD
EXTERN double_half:DWORD
EXTERN float_three:DWORD
EXTERN double_third_a:DWORD
EXTERN double_twothirds_b:DWORD
EXTERN double_third_b:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN security_cookie:DWORD
.code
PUBLIC quaternion_smooth_delete
quaternion_smooth_delete PROC
    push ebp
    mov ebp, esp
    sub esp, 0120h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    push ebx
    mov ebx, dword ptr [ebp + 8]
    push esi
    mov esi, dword ptr [ebp + 010h]
    push edi
    mov dword ptr [ebp - 084h], ebx
    mov dword ptr [ebp - 0c8h], ecx
    mov dword ptr [ebp - 0d0h], eax
    test esi, esi
    je near ptr L0E07
    test ecx, ecx
    je near ptr L0E07
    cmp dword ptr [esi + 074h], 2
    jl near ptr L0E07
    cmp byte ptr [ebx + 044h], 0
    je short L007B
    cmp byte ptr [ebx + 045h], 0
    je short L007B
    test eax, eax
    je short L0060
    mov esi, eax
L0060:
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 038h]
    push esi
    call edx
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
L007B:
    mov ecx, dword ptr [ebp + 01ch]
    mov edi, dword ptr [ebx]
    lea eax, [ebx + 0ch]
    mov dword ptr [ebp - 08ch], eax
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 068h], eax
    lea eax, [ecx + edi]
    push eax
    mov ecx, esi
    call quat_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0e0h], xmm0
    movq xmm0, qword ptr [eax + 8]
    mov eax, dword ptr [ebp - 068h]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movq qword ptr [ebp - 0d8h], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0f0h], xmm0
    movq xmm0, qword ptr [eax + 8]
    lea eax, [ebx + 4]
    mov dword ptr [ebp - 064h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movq qword ptr [ebp - 0e8h], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0110h], xmm0
    movq xmm0, qword ptr [eax + 8]
    lea eax, [ebx + 8]
    mov dword ptr [ebp - 088h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movq qword ptr [ebp - 0108h], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    movq qword ptr [ebp - 0120h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0118h], xmm0
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 078h], 8
    mov dword ptr [ebp - 074h], 0
    call eax
    xor ecx, ecx
    mov dword ptr [ebp - 070h], ecx
    mov dword ptr [ebp - 098h], ecx
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov dword ptr [ebp - 07ch], eax
    mov dword ptr [ebp - 06ch], eax
    mov eax, dword ptr [edx + 4]
    push 080h
    mov dword ptr [ebp - 09ch], 8
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 058h]
    mov dword ptr [ebp - 0cch], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 0cch]
    mov dword ptr [ebp - 0a0h], eax
    mov dword ptr [ebp - 094h], 0
    mov dword ptr [ebp - 090h], eax
    call time_scale
    mov eax, dword ptr [ebp - 064h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [ebx]
    jle near ptr L0633
    cmp byte ptr [ebx + 044h], 0
    jne near ptr L0633
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [edx + edi - 1]
    lea ecx, [edi + 2]
    mov dword ptr [ebp - 080h], eax
    cmp eax, ecx
    jg short L01E9
    mov dword ptr [ebp - 080h], ecx
L01E9:
    mov ecx, dword ptr [ebp + 01ch]
    lea eax, [ebp - 080h]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 080h], eax
    lea eax, [ecx + edi + 1]
    push eax
    mov ecx, esi
    call quat_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 014h], xmm0
    movq xmm0, qword ptr [eax + 8]
    mov eax, dword ptr [ebp - 080h]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movq qword ptr [ebp - 0ch], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [ebp - 064h]
    movd xmm1, dword ptr [ecx]
    mov ecx, dword ptr [ebp - 0cch]
    movq qword ptr [ebp - 0b0h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0a8h], xmm0
    movd xmm0, dword ptr [ebx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    add ecx, edi
    mov dword ptr [ebp - 060h], edx
    cmp edx, ecx
    jge short L0279
    lea ecx, [ebp - 060h]
    jmp short L027F
L0279:
    mov dword ptr [ebp - 05ch], ecx
    lea ecx, [ebp - 05ch]
L027F:
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ebp - 080h]
    movq xmm0, qword ptr [eax]
    push ecx
    push edx
    mov dword ptr [ebp - 05ch], ecx
    lea ecx, [edi + 1]
    push ecx
    push edi
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [ebp - 014h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0ch]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 0e0h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0d8h]
    movq qword ptr [eax + 8], xmm0
    lea eax, [ebp - 0c0h]
    push eax
    call quat_boundary_step
    mov ecx, dword ptr [ebp - 060h]
    add esp, 044h
    cmp dword ptr [ebp - 05ch], ecx
    jge near ptr L0429
    jmp short L0306
    jmp short L0300
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; alignment no-op
L0300:
    mov ebx, dword ptr [ebp - 084h]
L0306:
    mov eax, dword ptr [ebp - 05ch]
    add eax, dword ptr [ebx + 018h]
    cmp dword ptr [ebp - 060h], eax
    jge short L0316
    lea eax, [ebp - 060h]
    jmp short L031C
L0316:
    mov dword ptr [ebp - 058h], eax
    lea eax, [ebp - 058h]
L031C:
    mov ebx, dword ptr [eax]
    mov ecx, dword ptr [ebp - 080h]
    movq xmm0, qword ptr [ebp - 0b0h]
    push ebx
    push ecx
    lea eax, [edi + 1]
    push eax
    push edi
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0a8h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 014h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0ch]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 0e0h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0d8h]
    lea edx, [ebp - 0100h]
    push edx
    movq qword ptr [eax + 8], xmm0
    call quat_boundary_step
    mov eax, dword ptr [ebp + 01ch]
    add esp, 044h
    add eax, ebx
    push eax
    mov ecx, esi
    call quat_get_value
    movq xmm0, qword ptr [ebp - 0e0h]
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [ebp - 0d8h]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [eax]
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [ebp - 0100h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0f8h]
    movq qword ptr [eax + 8], xmm0
    call quat_is_wide
    add esp, 030h
    test al, al
    je short L0423
    movq xmm0, qword ptr [ebp - 0100h]
    movq qword ptr [ebp - 0c0h], xmm0
    movq xmm0, qword ptr [ebp - 0f8h]
    mov dword ptr [ebp - 05ch], ebx
    movq qword ptr [ebp - 0b8h], xmm0
    cmp ebx, dword ptr [ebp - 060h]
    jl near ptr L0300
L0423:
    mov ebx, dword ptr [ebp - 084h]
L0429:
    mov al, byte ptr [ebx + 045h]
    mov ecx, dword ptr [ebp - 05ch]
    mov edx, dword ptr [ebp - 064h]
    mov dword ptr [ebp - 014h], edi
    mov dword ptr [ebp - 010h], ecx
    test al, al
    je short L046C
    movd xmm0, dword ptr [ebx]
    movd xmm1, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_b]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_b]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 058h], ecx
    lea ecx, [ebp - 058h]
    jmp short L046E
L046C:
    mov ecx, edx
L046E:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 0ch], ecx
    test al, al
    je short L047B
    mov ecx, edx
    jmp short L04A7
L047B:
    mov ecx, dword ptr [ebp - 088h]
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 058h], edx
    lea ecx, [ebp - 058h]
L04A7:
    movq xmm0, qword ptr [ebp - 0e0h]
    mov ecx, dword ptr [ecx]
    movq qword ptr [ebp - 054h], xmm0
    movq xmm0, qword ptr [ebp - 0d8h]
    movq qword ptr [ebp - 04ch], xmm0
    movq xmm0, qword ptr [ebp - 0c0h]
    movq qword ptr [ebp - 044h], xmm0
    movq xmm0, qword ptr [ebp - 0b8h]
    movq qword ptr [ebp - 03ch], xmm0
    movq xmm0, qword ptr [ebp - 0110h]
    movq qword ptr [ebp - 034h], xmm0
    movq xmm0, qword ptr [ebp - 0108h]
    mov dword ptr [ebp - 8], ecx
    movq qword ptr [ebp - 02ch], xmm0
    test al, al
    je short L0506
    lea eax, [ebp - 0110h]
    jmp short L0545
L0506:
    movss xmm0, dword ptr [float_half]
    lea edx, [ebp - 0b0h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    lea eax, [ebp - 0120h]
    push eax
    lea ecx, [ebp - 0110h]
    push ecx
    call quat_slerp
    lea edx, [ebp - 0b0h]
    push edx
    call quat_normalize
    fstp st(0)
    add esp, 014h
    lea eax, [ebp - 0b0h]
L0545:
    cmp byte ptr [ebp + 020h], 0
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 024h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 01ch], xmm0
    jne short L0582
    lea eax, [ebp - 0a0h]
    push eax
    lea ecx, [ebp - 07ch]
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea edx, [ebp - 054h]
    push edx
    lea eax, [ebp - 014h]
    push eax
    push ecx
    call quat_bezier_sample
    add esp, 014h
    jmp near ptr L0666
L0582:
    mov ecx, dword ptr [ebp - 07ch]
    mov edx, 4
    mov dword ptr [ebp - 070h], edx
    mov dword ptr [ebp - 06ch], ecx
    test ecx, ecx
    je short L0596
    mov dword ptr [ecx], edi
L0596:
    lea eax, [ecx + 4]
    test eax, eax
    je short L05A2
    mov edi, dword ptr [ebp - 05ch]
    mov dword ptr [eax], edi
L05A2:
    lea eax, [ecx + 8]
    test eax, eax
    je short L05AE
    mov edi, dword ptr [ebp - 0ch]
    mov dword ptr [eax], edi
L05AE:
    lea eax, [ecx + 0ch]
    test eax, eax
    je short L05BA
    mov edi, dword ptr [ebp - 8]
    mov dword ptr [eax], edi
L05BA:
    mov dword ptr [ebp - 094h], edx
    mov edx, dword ptr [ebp - 0a0h]
    mov dword ptr [ebp - 090h], edx
    test edx, edx
    je short L05E3
    movq xmm0, qword ptr [ebp - 054h]
    movq qword ptr [edx], xmm0
    movq xmm0, qword ptr [ebp - 04ch]
    movq qword ptr [edx + 8], xmm0
L05E3:
    lea eax, [edx + 010h]
    test eax, eax
    je short L05FD
    movq xmm0, qword ptr [ebp - 044h]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 03ch]
    movq qword ptr [eax + 8], xmm0
L05FD:
    lea eax, [edx + 020h]
    test eax, eax
    je short L0617
    movq xmm0, qword ptr [ebp - 034h]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 02ch]
    movq qword ptr [eax + 8], xmm0
L0617:
    lea eax, [edx + 030h]
    test eax, eax
    je short L0669
    movq xmm0, qword ptr [ebp - 024h]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 01ch]
    movq qword ptr [eax + 8], xmm0
    jmp short L0669
L0633:
    mov eax, dword ptr [ebp - 07ch]
    mov dword ptr [ebp - 070h], 1
    mov dword ptr [ebp - 06ch], eax
    test eax, eax
    je short L0646
    mov dword ptr [eax], edi
L0646:
    cmp byte ptr [ebx + 044h], 0
    lea eax, [ebp - 0120h]
    jne short L0658
    lea eax, [ebp - 0e0h]
L0658:
    push eax
    push 0
    lea ecx, [ebp - 0a0h]
    call quat_vector_insert
L0666:
    mov ecx, dword ptr [ebp - 07ch]
L0669:
    mov edx, dword ptr [ebp - 08ch]
    mov eax, dword ptr [edx]
    mov edx, dword ptr [ebp - 088h]
    cmp eax, dword ptr [edx]
    jle near ptr L0B9F
    cmp byte ptr [ebx + 045h], 0
    jne near ptr L0B9F
    mov eax, dword ptr [ebp - 068h]
    lea ecx, [eax - 2]
    sub eax, dword ptr [ebp + 0ch]
    inc eax
    mov dword ptr [ebp - 058h], eax
    cmp eax, ecx
    jl short L069D
    mov dword ptr [ebp - 058h], ecx
L069D:
    lea eax, [ebp - 058h]
    mov edi, dword ptr [eax]
    mov eax, dword ptr [ebp - 068h]
    dec eax
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 084h], edi
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [ebp + 01ch]
    movq qword ptr [ebp - 014h], xmm0
    movq xmm0, qword ptr [eax + 8]
    lea eax, [edx + edi]
    push eax
    mov ecx, esi
    movq qword ptr [ebp - 0ch], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [ebp - 08ch]
    mov edx, dword ptr [ebp - 088h]
    movd xmm1, dword ptr [edx]
    movq qword ptr [ebp - 0b0h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0a8h], xmm0
    movd xmm0, dword ptr [ecx]
    mov ecx, dword ptr [ebp - 068h]
    sub ecx, dword ptr [ebp - 0cch]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si edi, xmm0
    mov dword ptr [ebp - 060h], edi
    cmp edi, ecx
    jle short L073A
    lea ecx, [ebp - 060h]
    jmp short L0740
L073A:
    mov dword ptr [ebp - 058h], ecx
    lea ecx, [ebp - 058h]
L0740:
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ebp - 068h]
    movq xmm0, qword ptr [eax]
    push ecx
    mov dword ptr [ebp - 05ch], ecx
    mov ecx, dword ptr [ebp - 084h]
    push ecx
    lea ecx, [edx - 1]
    push ecx
    push edx
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [ebp - 014h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0ch]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 0f0h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0e8h]
    lea edx, [ebp - 0100h]
    push edx
    movq qword ptr [eax + 8], xmm0
    call quat_boundary_step
    add esp, 044h
    cmp dword ptr [ebp - 05ch], edi
    jle near ptr L08E6
    jmp short L07C3
    db 08dh, 064h, 024h, 00h ; alignment no-op
L07C0:
    mov edi, dword ptr [ebp - 060h]
L07C3:
    mov eax, dword ptr [ebp - 05ch]
    sub eax, dword ptr [ebx + 018h]
    cmp edi, eax
    jle short L07D2
    lea eax, [ebp - 060h]
    jmp short L07D8
L07D2:
    mov dword ptr [ebp - 058h], eax
    lea eax, [ebp - 058h]
L07D8:
    mov edi, dword ptr [eax]
    mov eax, dword ptr [ebp - 084h]
    mov ecx, dword ptr [ebp - 068h]
    movq xmm0, qword ptr [ebp - 0b0h]
    push edi
    push eax
    lea eax, [ecx - 1]
    push eax
    push ecx
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0a8h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 014h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0ch]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 0f0h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0e8h]
    lea ecx, [ebp - 0c0h]
    push ecx
    movq qword ptr [eax + 8], xmm0
    call quat_boundary_step
    mov edx, dword ptr [ebp + 01ch]
    add esp, 044h
    lea eax, [edx + edi]
    push eax
    mov ecx, esi
    call quat_get_value
    movq xmm0, qword ptr [ebp - 0f0h]
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [ebp - 0e8h]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [eax]
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [ebp - 0c0h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0b8h]
    movq qword ptr [eax + 8], xmm0
    call quat_is_wide
    add esp, 030h
    test al, al
    je short L08E6
    movq xmm0, qword ptr [ebp - 0c0h]
    movq qword ptr [ebp - 0100h], xmm0
    movq xmm0, qword ptr [ebp - 0b8h]
    mov dword ptr [ebp - 05ch], edi
    movq qword ptr [ebp - 0f8h], xmm0
    cmp edi, dword ptr [ebp - 060h]
    jg near ptr L07C0
L08E6:
    mov cl, byte ptr [ebx + 044h]
    mov eax, dword ptr [ebp - 088h]
    test cl, cl
    je short L08F7
    mov edx, eax
    jmp short L0920
L08F7:
    mov edx, dword ptr [ebp - 064h]
    movd xmm1, dword ptr [edx]
    movd xmm0, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 058h], edx
    lea edx, [ebp - 058h]
L0920:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 014h], edx
    test cl, cl
    je short L095D
    mov edx, dword ptr [ebp - 08ch]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 058h], eax
    lea eax, [ebp - 058h]
L095D:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 05ch]
    mov dword ptr [ebp - 010h], edx
    mov edx, dword ptr [ebp - 068h]
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 8], edx
    test cl, cl
    je short L097A
    lea eax, [ebp - 0120h]
    jmp short L09B9
L097A:
    movss xmm0, dword ptr [float_half]
    lea eax, [ebp - 0b0h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [ebp - 0120h]
    push ecx
    lea edx, [ebp - 0110h]
    push edx
    call quat_slerp
    lea eax, [ebp - 0b0h]
    push eax
    call quat_normalize
    fstp st(0)
    add esp, 014h
    lea eax, [ebp - 0b0h]
L09B9:
    cmp byte ptr [ebp + 020h], 0
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 054h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 04ch], xmm0
    movq xmm0, qword ptr [ebp - 0120h]
    movq qword ptr [ebp - 044h], xmm0
    movq xmm0, qword ptr [ebp - 0118h]
    movq qword ptr [ebp - 03ch], xmm0
    movq xmm0, qword ptr [ebp - 0100h]
    movq qword ptr [ebp - 034h], xmm0
    movq xmm0, qword ptr [ebp - 0f8h]
    movq qword ptr [ebp - 02ch], xmm0
    movq xmm0, qword ptr [ebp - 0f0h]
    movq qword ptr [ebp - 024h], xmm0
    movq xmm0, qword ptr [ebp - 0e8h]
    movq qword ptr [ebp - 01ch], xmm0
    jne short L0A44
    lea ecx, [ebp - 0a0h]
    push ecx
    lea edx, [ebp - 07ch]
    push edx
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp - 054h]
    push eax
    lea ecx, [ebp - 014h]
    push ecx
    push edx
    call quat_bezier_sample
    add esp, 014h
    jmp near ptr L0C1C
L0A44:
    mov eax, dword ptr [ebp - 070h]
    mov ecx, dword ptr [ebp - 078h]
    lea ebx, [eax + 4]
    mov esi, eax
    cmp ebx, ecx
    jle short L0A64
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 07ch]
    call time_vector_grow
    mov eax, dword ptr [ebp - 070h]
L0A64:
    mov edi, dword ptr [ebp - 07ch]
    add eax, 4
    mov dword ptr [ebp - 070h], eax
    sub eax, esi
    sub eax, 4
    mov dword ptr [ebp - 06ch], edi
    test eax, eax
    jle short L0A8E
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [edi + esi*4]
    push ecx
    lea edx, [edi + ebx*4]
    push edx
    call vector_memmove
    add esp, 0ch
L0A8E:
    lea eax, [edi + esi*4]
    test eax, eax
    je short L0A9A
    mov ecx, dword ptr [ebp - 014h]
    mov dword ptr [eax], ecx
L0A9A:
    add eax, 4
    je short L0AA4
    mov edx, dword ptr [ebp - 010h]
    mov dword ptr [eax], edx
L0AA4:
    lea eax, [edi + esi*4 + 8]
    test eax, eax
    je short L0AB1
    mov ecx, dword ptr [ebp - 05ch]
    mov dword ptr [eax], ecx
L0AB1:
    lea esi, [edi + esi*4 + 0ch]
    test esi, esi
    je short L0ABE
    mov edx, dword ptr [ebp - 068h]
    mov dword ptr [esi], edx
L0ABE:
    mov eax, dword ptr [ebp - 094h]
    mov edx, dword ptr [ebp - 09ch]
    lea ecx, [eax + 4]
    mov ebx, eax
    mov dword ptr [ebp - 058h], ecx
    cmp ecx, edx
    jle short L0AED
    sub eax, edx
    add eax, 4
    push eax
    lea ecx, [ebp - 0a0h]
    call quat_vector_grow
    mov eax, dword ptr [ebp - 094h]
L0AED:
    mov esi, dword ptr [ebp - 0a0h]
    add eax, 4
    mov dword ptr [ebp - 094h], eax
    sub eax, ebx
    sub eax, 4
    mov dword ptr [ebp - 090h], esi
    test eax, eax
    jle short L0B28
    shl eax, 4
    push eax
    mov eax, ebx
    shl eax, 4
    add eax, esi
    push eax
    mov eax, dword ptr [ebp - 058h]
    shl eax, 4
    add eax, esi
    push eax
    call vector_memmove
    add esp, 0ch
L0B28:
    mov eax, ebx
    shl eax, 4
    add eax, esi
    je short L0B44
    movq xmm0, qword ptr [ebp - 054h]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 04ch]
    movq qword ptr [eax + 8], xmm0
L0B44:
    add eax, 010h
    je short L0B5C
    movq xmm0, qword ptr [ebp - 044h]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 03ch]
    movq qword ptr [eax + 8], xmm0
L0B5C:
    lea eax, [ebx + 2]
    shl eax, 4
    add eax, esi
    je short L0B79
    movq xmm0, qword ptr [ebp - 034h]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 02ch]
    movq qword ptr [eax + 8], xmm0
L0B79:
    add ebx, 3
    shl ebx, 4
    add ebx, esi
    je near ptr L0C1F
    movq xmm0, qword ptr [ebp - 024h]
    movq qword ptr [ebx], xmm0
    movq xmm0, qword ptr [ebp - 01ch]
    movq qword ptr [ebx + 8], xmm0
    jmp near ptr L0C1F
L0B9F:
    mov eax, dword ptr [ebp - 070h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, dword ptr [ebp - 078h]
    jle short L0BBF
    sub eax, dword ptr [ebp - 078h]
    lea ecx, [ebp - 07ch]
    inc eax
    push eax
    call time_vector_grow
    mov ecx, dword ptr [ebp - 07ch]
    mov eax, dword ptr [ebp - 070h]
L0BBF:
    inc eax
    mov dword ptr [ebp - 070h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 06ch], ecx
    test eax, eax
    jle short L0BEB
    mov ecx, dword ptr [ebp - 07ch]
    lea edx, [eax*4]
    lea ecx, [ecx + esi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 07ch]
    add esp, 0ch
L0BEB:
    lea eax, [ecx + esi*4]
    test eax, eax
    je short L0BF7
    mov ecx, dword ptr [ebp - 068h]
    mov dword ptr [eax], ecx
L0BF7:
    cmp byte ptr [ebx + 045h], 0
    lea eax, [ebp - 0110h]
    jne short L0C09
    lea eax, [ebp - 0f0h]
L0C09:
    mov edx, dword ptr [ebp - 094h]
    push eax
    push edx
    lea ecx, [ebp - 0a0h]
    call quat_vector_insert
L0C1C:
    mov edi, dword ptr [ebp - 07ch]
L0C1F:
    mov eax, dword ptr [ebp - 0d0h]
    test eax, eax
    je near ptr L0DDE
    cmp byte ptr [ebp + 020h], 0
    jne near ptr L0DDE
    mov ecx, dword ptr [ebp - 0c8h]
    mov ebx, dword ptr [eax + 074h]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 038h]
    mov dword ptr [ebp - 08ch], ebx
    xor esi, esi
    call eax
    xor eax, eax
    cmp dword ptr [ebp - 070h], eax
    jle near ptr L0DF4
    push ebx
    push eax
    lea ecx, [ebp - 0c4h]
    mov dword ptr [ebp - 0c4h], eax
    mov dword ptr [ebp - 0c0h], eax
    mov dword ptr [ebp - 0bch], eax
    mov dword ptr [ebp - 0b4h], eax
    mov dword ptr [ebp - 0b8h], eax
    call quat_vector_insert_multiple
    mov dword ptr [ebp - 064h], esi
    test ebx, ebx
    jle near ptr L0DB9
    mov edx, dword ptr [ebp - 070h]
    xor ebx, ebx
    jmp short L0CA0
    db 08dh, 0a4h, 024h, 00h, 00h, 00h, 00h ; alignment no-op
    nop 
L0CA0:
    mov ecx, dword ptr [ebp - 0d0h]
    mov eax, dword ptr [ecx + 068h]
    mov ecx, dword ptr [ebp - 064h]
    mov eax, dword ptr [eax + ecx*4]
    mov ecx, dword ptr [edi]
    cmp eax, ecx
    jle short L0CCA
    cmp esi, edx
    jge short L0CCA
    db 08dh, 0a4h, 024h, 00h, 00h, 00h, 00h ; alignment no-op
L0CC0:
    cmp eax, dword ptr [edi + esi*4]
    jle short L0CCA
    inc esi
    cmp esi, edx
    jl short L0CC0
L0CCA:
    test esi, esi
    jle near ptr L0D4C
    cmp esi, edx
    jge short L0D4A
    mov edx, dword ptr [edi + esi*4]
    mov ecx, dword ptr [edi + esi*4 - 4]
    push 1
    push edx
    push ecx
    push eax
    call time_fraction
    fstp dword ptr [ebp - 058h]
    mov eax, dword ptr [ebp - 0a0h]
    movss xmm0, dword ptr [ebp - 058h]
    add esp, 010h
    lea ecx, [ebp - 0b0h]
    push ecx
    mov edx, esi
    push ecx
    shl edx, 4
    add eax, edx
    movss dword ptr [esp], xmm0
    push eax
    add eax, -010h
    push eax
    call quat_slerp
    lea edx, [ebp - 0b0h]
    push edx
    call quat_normalize
    fstp st(0)
    mov eax, dword ptr [ebp - 0c4h]
    movq xmm0, qword ptr [ebp - 0b0h]
    movq qword ptr [ebx + eax], xmm0
    movq xmm0, qword ptr [ebp - 0a8h]
    add esp, 014h
    movq qword ptr [ebx + eax + 8], xmm0
    jmp short L0DA0
L0D4A:
    test esi, esi
L0D4C:
    jne short L0D74
    cmp eax, ecx
    jne short L0D74
    mov ecx, dword ptr [ebp - 0a0h]
    mov eax, dword ptr [ebp - 0c4h]
    movq xmm0, qword ptr [ecx]
    movq qword ptr [ebx + eax], xmm0
    movq xmm0, qword ptr [ecx + 8]
    movq qword ptr [ebx + eax + 8], xmm0
    jmp short L0DA3
L0D74:
    mov eax, dword ptr [ebp - 064h]
    mov ecx, dword ptr [ebp - 0d0h]
    mov edi, dword ptr [ebp - 0c4h]
    push eax
    call quat_get_key_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebx + edi], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebx + edi + 8], xmm0
    mov edi, dword ptr [ebp - 07ch]
L0DA0:
    mov edx, dword ptr [ebp - 070h]
L0DA3:
    mov eax, dword ptr [ebp - 064h]
    inc eax
    add ebx, 010h
    mov dword ptr [ebp - 064h], eax
    cmp eax, dword ptr [ebp - 08ch]
    jl near ptr L0CA0
L0DB9:
    lea ecx, [ebp - 0c4h]
    push ecx
    mov ecx, dword ptr [ebp - 0c8h]
    add ecx, 098h
    call quat_swap_array
    lea ecx, [ebp - 0c4h]
    call time_vector_destroy
    jmp short L0DF4
L0DDE:
    mov ecx, dword ptr [ebp - 0c8h]
    lea edx, [ebp - 0a0h]
    push edx
    lea eax, [ebp - 07ch]
    push eax
    call quat_set_all_keys
L0DF4:
    lea ecx, [ebp - 0a0h]
    call time_vector_destroy
    lea ecx, [ebp - 07ch]
    call time_vector_destroy
L0E07:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
quaternion_smooth_delete ENDP
END
