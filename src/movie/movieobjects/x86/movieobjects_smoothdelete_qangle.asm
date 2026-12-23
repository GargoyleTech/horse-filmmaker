; QAngle log operation; see the paired verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN angles_vector_grow:NEAR
EXTERN angles_vector_insert:NEAR
EXTERN time_vector_grow:NEAR
EXTERN angles_vector_insert_multiple:NEAR
EXTERN angles_swap_array:NEAR
EXTERN interpolate_angles:NEAR
EXTERN scaled_tangent:NEAR
EXTERN angles_get_key_value:NEAR
EXTERN angles_get_value:NEAR
EXTERN angles_bezier_sample:NEAR
EXTERN angles_set_all_keys:NEAR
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
PUBLIC qangle_smooth_delete
qangle_smooth_delete PROC
    push ebp
    mov ebp, esp
    sub esp, 0d8h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 010h]
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 0a8h], ecx
    mov dword ptr [ebp - 0a4h], eax
    test esi, esi
    je near ptr L0B3D
    test ecx, ecx
    je near ptr L0B3D
    cmp dword ptr [esi + 074h], 2
    jl near ptr L0B3D
    cmp byte ptr [edi + 044h], 0
    je short L0075
    cmp byte ptr [edi + 045h], 0
    je short L0075
    test eax, eax
    je short L005A
    mov esi, eax
L005A:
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
L0075:
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [ebp + 01ch]
    mov ebx, dword ptr [edi]
    mov dword ptr [ebp - 070h], eax
    lea eax, [ecx + ebx]
    push eax
    mov ecx, esi
    call angles_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [eax + 8]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 070h]
    mov ecx, esi
    push eax
    movq qword ptr [ebp - 0cch], xmm0
    mov dword ptr [ebp - 0c4h], edx
    call angles_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [eax + 8]
    lea eax, [edi + 4]
    mov dword ptr [ebp - 054h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movq qword ptr [ebp - 0d8h], xmm0
    mov dword ptr [ebp - 0d0h], edx
    call angles_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0c0h], xmm0
    mov eax, dword ptr [eax + 8]
    mov dword ptr [ebp - 0b8h], eax
    mov eax, dword ptr [edi + 8]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call angles_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    movq qword ptr [ebp - 0b4h], xmm0
    mov ecx, dword ptr [eax + 8]
    mov dword ptr [ebp - 0ach], ecx
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 068h], 8
    mov dword ptr [ebp - 064h], 0
    call edx
    xor ecx, ecx
    mov dword ptr [ebp - 06ch], eax
    mov dword ptr [ebp - 05ch], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 060h], ecx
    mov dword ptr [ebp - 098h], ecx
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 060h
    mov dword ptr [ebp - 09ch], 8
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 078h]
    mov dword ptr [ebp - 058h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 058h]
    mov dword ptr [ebp - 0a0h], eax
    mov dword ptr [ebp - 094h], 0
    mov dword ptr [ebp - 090h], eax
    call time_scale
    mov eax, dword ptr [ebp - 054h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [edi]
    jle near ptr L04D2
    cmp byte ptr [edi + 044h], 0
    jne near ptr L04D2
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [edx + ebx - 1]
    lea ecx, [ebx + 2]
    mov dword ptr [ebp - 04ch], eax
    cmp eax, ecx
    jg short L01B9
    mov dword ptr [ebp - 04ch], ecx
L01B9:
    mov ecx, dword ptr [ebp + 01ch]
    lea eax, [ebp - 04ch]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 08ch], eax
    lea eax, [ecx + ebx + 1]
    push eax
    mov ecx, esi
    call angles_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [eax + 8]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 08ch]
    mov ecx, esi
    push eax
    movq qword ptr [ebp - 088h], xmm0
    mov dword ptr [ebp - 080h], edx
    call angles_get_value
    mov edx, dword ptr [ebp - 054h]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [edi]
    mov ecx, dword ptr [ebp - 058h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    add ecx, ebx
    mov dword ptr [ebp - 074h], edx
    cmp edx, ecx
    jge short L0232
    lea ecx, [ebp - 074h]
    jmp short L0238
L0232:
    mov dword ptr [ebp - 04ch], ecx
    lea ecx, [ebp - 04ch]
L0238:
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ebp - 08ch]
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    push ecx
    push edx
    mov edx, dword ptr [ebp - 0c4h]
    mov dword ptr [ebp - 050h], ecx
    lea ecx, [ebx + 1]
    push ecx
    push ebx
    sub esp, 0ch
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [ebp - 088h]
    mov dword ptr [ecx + 8], eax
    mov ecx, dword ptr [ebp - 080h]
    sub esp, 0ch
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0cch]
    mov dword ptr [eax + 8], ecx
    sub esp, 0ch
    mov eax, esp
    movq qword ptr [eax], xmm0
    mov dword ptr [eax + 8], edx
    lea eax, [ebp - 088h]
    push eax
    call scaled_tangent
    mov ecx, dword ptr [ebp - 074h]
    add esp, 038h
    cmp dword ptr [ebp - 050h], ecx
    jge short L02C7
    mov eax, dword ptr [ebp - 050h]
    add eax, dword ptr [edi + 018h]
    cmp ecx, eax
    jge short L02B4
    lea eax, [ebp - 074h]
    jmp short L02BA
L02B4:
    mov dword ptr [ebp - 04ch], eax
    lea eax, [ebp - 04ch]
L02BA:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call angles_get_value
L02C7:
    mov al, byte ptr [edi + 045h]
    mov edx, dword ptr [ebp - 050h]
    mov ecx, dword ptr [ebp - 054h]
    mov dword ptr [ebp - 014h], ebx
    mov dword ptr [ebp - 010h], edx
    test al, al
    je short L030A
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [edi]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_b]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_b]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 04ch], edx
    lea edx, [ebp - 04ch]
    jmp short L030C
L030A:
    mov edx, ecx
L030C:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 0ch], edx
    test al, al
    jne short L033C
    movd xmm1, dword ptr [ecx]
    movd xmm0, dword ptr [edi + 8]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 04ch], ecx
    lea ecx, [ebp - 04ch]
L033C:
    movss xmm0, dword ptr [ebp - 0cch]
    mov edx, dword ptr [ecx]
    movss dword ptr [ebp - 048h], xmm0
    movss xmm0, dword ptr [ebp - 0c8h]
    movss dword ptr [ebp - 044h], xmm0
    movss xmm0, dword ptr [ebp - 0c4h]
    movss dword ptr [ebp - 040h], xmm0
    movss xmm0, dword ptr [ebp - 088h]
    movss dword ptr [ebp - 03ch], xmm0
    movss xmm0, dword ptr [ebp - 084h]
    movss dword ptr [ebp - 038h], xmm0
    movss xmm0, dword ptr [ebp - 080h]
    movss dword ptr [ebp - 034h], xmm0
    movss xmm0, dword ptr [ebp - 0c0h]
    movss dword ptr [ebp - 030h], xmm0
    movss xmm0, dword ptr [ebp - 0bch]
    movss dword ptr [ebp - 02ch], xmm0
    movss xmm0, dword ptr [ebp - 0b8h]
    mov dword ptr [ebp - 8], edx
    movss dword ptr [ebp - 028h], xmm0
    test al, al
    je short L03BF
    lea eax, [ebp - 0c0h]
    jmp short L03EC
L03BF:
    movss xmm0, dword ptr [float_half]
    push 7
    lea eax, [ebp - 0b4h]
    push eax
    lea ecx, [ebp - 0c0h]
    push ecx
    push ecx
    lea edx, [ebp - 088h]
    movss dword ptr [esp], xmm0
    push edx
    call interpolate_angles
    add esp, 014h
L03EC:
    cmp byte ptr [ebp + 020h], 0
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 024h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 020h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 01ch], xmm0
    jne short L0433
    lea eax, [ebp - 0a0h]
    push eax
    lea ecx, [ebp - 06ch]
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea edx, [ebp - 048h]
    push edx
    lea eax, [ebp - 014h]
    push eax
    push ecx
    call angles_bezier_sample
    add esp, 014h
    jmp near ptr L0505
L0433:
    mov ecx, dword ptr [ebp - 06ch]
    mov edx, 4
    mov dword ptr [ebp - 060h], edx
    mov dword ptr [ebp - 05ch], ecx
    test ecx, ecx
    je short L0447
    mov dword ptr [ecx], ebx
L0447:
    lea eax, [ecx + 4]
    test eax, eax
    je short L0453
    mov ebx, dword ptr [ebp - 050h]
    mov dword ptr [eax], ebx
L0453:
    lea eax, [ecx + 8]
    test eax, eax
    je short L045F
    mov ebx, dword ptr [ebp - 0ch]
    mov dword ptr [eax], ebx
L045F:
    lea eax, [ecx + 0ch]
    test eax, eax
    je short L046B
    mov ebx, dword ptr [ebp - 8]
    mov dword ptr [eax], ebx
L046B:
    mov eax, dword ptr [ebp - 0a0h]
    mov dword ptr [ebp - 094h], edx
    mov dword ptr [ebp - 090h], eax
    test eax, eax
    je short L0490
    movq xmm0, qword ptr [ebp - 048h]
    movq qword ptr [eax], xmm0
    mov edx, dword ptr [ebp - 040h]
    mov dword ptr [eax + 8], edx
L0490:
    lea edx, [eax + 0ch]
    test edx, edx
    je short L04A6
    movq xmm0, qword ptr [ebp - 03ch]
    movq qword ptr [edx], xmm0
    mov ebx, dword ptr [ebp - 034h]
    mov dword ptr [edx + 8], ebx
L04A6:
    lea edx, [eax + 018h]
    test edx, edx
    je short L04BC
    movq xmm0, qword ptr [ebp - 030h]
    movq qword ptr [edx], xmm0
    mov ebx, dword ptr [ebp - 028h]
    mov dword ptr [edx + 8], ebx
L04BC:
    add eax, 024h
    je short L0508
    movq xmm0, qword ptr [ebp - 024h]
    movq qword ptr [eax], xmm0
    mov edx, dword ptr [ebp - 01ch]
    mov dword ptr [eax + 8], edx
    jmp short L0508
L04D2:
    mov eax, dword ptr [ebp - 06ch]
    mov dword ptr [ebp - 060h], 1
    mov dword ptr [ebp - 05ch], eax
    test eax, eax
    je short L04E5
    mov dword ptr [eax], ebx
L04E5:
    cmp byte ptr [edi + 044h], 0
    lea eax, [ebp - 0b4h]
    jne short L04F7
    lea eax, [ebp - 0cch]
L04F7:
    push eax
    push 0
    lea ecx, [ebp - 0a0h]
    call angles_vector_insert
L0505:
    mov ecx, dword ptr [ebp - 06ch]
L0508:
    mov eax, dword ptr [edi + 0ch]
    cmp eax, dword ptr [edi + 8]
    jle near ptr L0916
    cmp byte ptr [edi + 045h], 0
    jne near ptr L0916
    mov eax, dword ptr [ebp - 070h]
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 08ch], ecx
    inc eax
    dec ecx
    mov dword ptr [ebp - 04ch], eax
    cmp eax, ecx
    jl short L0539
    mov dword ptr [ebp - 04ch], ecx
L0539:
    lea eax, [ebp - 04ch]
    mov ebx, dword ptr [eax]
    mov eax, dword ptr [ebp - 08ch]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 07ch], ebx
    call angles_get_value
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    mov ecx, dword ptr [ebp + 01ch]
    mov dword ptr [ebp - 080h], eax
    lea eax, [ecx + ebx]
    push eax
    mov ecx, esi
    movq qword ptr [ebp - 088h], xmm0
    call angles_get_value
    movd xmm0, dword ptr [edi + 0ch]
    movd xmm1, dword ptr [edi + 8]
    lea ecx, [edi + 0ch]
    mov dword ptr [ebp - 078h], ecx
    lea ecx, [edi + 8]
    mov dword ptr [ebp - 04ch], ecx
    mov ecx, dword ptr [ebp - 070h]
    sub ecx, dword ptr [ebp - 058h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si ebx, xmm0
    mov dword ptr [ebp - 074h], ebx
    cmp ebx, ecx
    jle short L05BA
    lea ecx, [ebp - 074h]
    jmp short L05C0
L05BA:
    mov dword ptr [ebp - 058h], ecx
    lea ecx, [ebp - 058h]
L05C0:
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ebp - 07ch]
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    push ecx
    push edx
    mov edx, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 050h], ecx
    mov ecx, dword ptr [ebp - 08ch]
    push ecx
    push edx
    mov edx, dword ptr [ebp - 0d0h]
    sub esp, 0ch
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [ebp - 088h]
    mov dword ptr [ecx + 8], eax
    mov ecx, dword ptr [ebp - 080h]
    sub esp, 0ch
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0d8h]
    mov dword ptr [eax + 8], ecx
    sub esp, 0ch
    mov eax, esp
    movq qword ptr [eax], xmm0
    mov dword ptr [eax + 8], edx
    lea eax, [ebp - 088h]
    push eax
    call scaled_tangent
    add esp, 038h
    cmp dword ptr [ebp - 050h], ebx
    jle short L064F
    mov eax, dword ptr [ebp - 050h]
    sub eax, dword ptr [edi + 018h]
    cmp ebx, eax
    jle short L063C
    lea eax, [ebp - 074h]
    jmp short L0642
L063C:
    mov dword ptr [ebp - 07ch], eax
    lea eax, [ebp - 07ch]
L0642:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call angles_get_value
L064F:
    mov cl, byte ptr [edi + 044h]
    mov eax, dword ptr [ebp - 04ch]
    test cl, cl
    je short L065D
    mov edx, eax
    jmp short L0686
L065D:
    mov edx, dword ptr [ebp - 054h]
    movd xmm1, dword ptr [edx]
    movd xmm0, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 07ch], edx
    lea edx, [ebp - 07ch]
L0686:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 014h], edx
    test cl, cl
    je short L06C0
    mov edx, dword ptr [ebp - 078h]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 078h], eax
    lea eax, [ebp - 078h]
L06C0:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 050h]
    mov dword ptr [ebp - 010h], edx
    mov edx, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 8], edx
    lea eax, [ebp - 0b4h]
    test cl, cl
    jne short L0702
    movss xmm0, dword ptr [float_half]
    push 7
    push eax
    lea ecx, [ebp - 0c0h]
    push ecx
    push ecx
    lea edx, [ebp - 0cch]
    movss dword ptr [esp], xmm0
    push edx
    call interpolate_angles
    add esp, 014h
L0702:
    cmp byte ptr [ebp + 020h], 0
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 048h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 044h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 040h], xmm0
    movss xmm0, dword ptr [ebp - 0b4h]
    movss dword ptr [ebp - 03ch], xmm0
    movss xmm0, dword ptr [ebp - 0b0h]
    movss dword ptr [ebp - 038h], xmm0
    movss xmm0, dword ptr [ebp - 0ach]
    movss dword ptr [ebp - 034h], xmm0
    movss xmm0, dword ptr [ebp - 088h]
    movss dword ptr [ebp - 030h], xmm0
    movss xmm0, dword ptr [ebp - 084h]
    movss dword ptr [ebp - 02ch], xmm0
    movss xmm0, dword ptr [ebp - 080h]
    movss dword ptr [ebp - 028h], xmm0
    movss xmm0, dword ptr [ebp - 0d8h]
    movss dword ptr [ebp - 024h], xmm0
    movss xmm0, dword ptr [ebp - 0d4h]
    movss dword ptr [ebp - 020h], xmm0
    movss xmm0, dword ptr [ebp - 0d0h]
    movss dword ptr [ebp - 01ch], xmm0
    jne short L07BB
    lea eax, [ebp - 0a0h]
    push eax
    lea ecx, [ebp - 06ch]
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea edx, [ebp - 048h]
    push edx
    lea eax, [ebp - 014h]
    push eax
    push ecx
    call angles_bezier_sample
    add esp, 014h
    jmp near ptr L0993
L07BB:
    mov eax, dword ptr [ebp - 060h]
    mov ecx, dword ptr [ebp - 068h]
    lea edi, [eax + 4]
    mov esi, eax
    cmp edi, ecx
    jle short L07DB
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 06ch]
    call time_vector_grow
    mov eax, dword ptr [ebp - 060h]
L07DB:
    mov ebx, dword ptr [ebp - 06ch]
    add eax, 4
    mov dword ptr [ebp - 060h], eax
    sub eax, esi
    sub eax, 4
    mov dword ptr [ebp - 05ch], ebx
    test eax, eax
    jle short L0808
    lea edx, [eax*4]
    push edx
    lea eax, [ebx + esi*4]
    push eax
    lea ecx, [ebx + edi*4]
    push ecx
    call vector_memmove
    add esp, 0ch
L0808:
    lea eax, [ebx + esi*4]
    test eax, eax
    je short L0814
    mov edx, dword ptr [ebp - 014h]
    mov dword ptr [eax], edx
L0814:
    add eax, 4
    je short L081E
    mov ecx, dword ptr [ebp - 010h]
    mov dword ptr [eax], ecx
L081E:
    lea eax, [ebx + esi*4 + 8]
    test eax, eax
    je short L082B
    mov edx, dword ptr [ebp - 050h]
    mov dword ptr [eax], edx
L082B:
    lea esi, [ebx + esi*4 + 0ch]
    test esi, esi
    je short L0838
    mov eax, dword ptr [ebp - 070h]
    mov dword ptr [esi], eax
L0838:
    mov eax, dword ptr [ebp - 094h]
    mov ecx, dword ptr [ebp - 09ch]
    lea edi, [eax + 4]
    mov esi, eax
    cmp edi, ecx
    jle short L0864
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 0a0h]
    call angles_vector_grow
    mov eax, dword ptr [ebp - 094h]
L0864:
    mov ecx, dword ptr [ebp - 0a0h]
    add eax, 4
    mov dword ptr [ebp - 094h], eax
    sub eax, esi
    sub eax, 4
    mov dword ptr [ebp - 090h], ecx
    test eax, eax
    jle short L08AC
    lea ecx, [eax + eax*2]
    mov eax, dword ptr [ebp - 0a0h]
    add ecx, ecx
    add ecx, ecx
    push ecx
    lea edx, [esi + esi*2]
    lea ecx, [eax + edx*4]
    lea edx, [edi + edi*2]
    push ecx
    lea eax, [eax + edx*4]
    push eax
    call vector_memmove
    mov ecx, dword ptr [ebp - 0a0h]
    add esp, 0ch
L08AC:
    lea edx, [esi + esi*2]
    lea eax, [ecx + edx*4]
    test eax, eax
    je short L08C5
    movq xmm0, qword ptr [ebp - 048h]
    movq qword ptr [eax], xmm0
    mov edx, dword ptr [ebp - 040h]
    mov dword ptr [eax + 8], edx
L08C5:
    add eax, 0ch
    je short L08D9
    movq xmm0, qword ptr [ebp - 03ch]
    movq qword ptr [eax], xmm0
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [eax + 8], edx
L08D9:
    lea eax, [esi + esi*2 + 6]
    lea eax, [ecx + eax*4]
    test eax, eax
    je short L08F3
    movq xmm0, qword ptr [ebp - 030h]
    movq qword ptr [eax], xmm0
    mov edx, dword ptr [ebp - 028h]
    mov dword ptr [eax + 8], edx
L08F3:
    lea eax, [esi + esi*2 + 9]
    lea eax, [ecx + eax*4]
    test eax, eax
    je near ptr L0996
    movq xmm0, qword ptr [ebp - 024h]
    movq qword ptr [eax], xmm0
    mov ecx, dword ptr [ebp - 01ch]
    mov dword ptr [eax + 8], ecx
    jmp near ptr L0996
L0916:
    mov eax, dword ptr [ebp - 060h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, dword ptr [ebp - 068h]
    jle short L0936
    sub eax, dword ptr [ebp - 068h]
    lea ecx, [ebp - 06ch]
    inc eax
    push eax
    call time_vector_grow
    mov ecx, dword ptr [ebp - 06ch]
    mov eax, dword ptr [ebp - 060h]
L0936:
    inc eax
    mov dword ptr [ebp - 060h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 05ch], ecx
    test eax, eax
    jle short L0962
    mov ecx, dword ptr [ebp - 06ch]
    lea edx, [eax*4]
    lea ecx, [ecx + esi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 06ch]
    add esp, 0ch
L0962:
    lea ecx, [ecx + esi*4]
    test ecx, ecx
    je short L096E
    mov eax, dword ptr [ebp - 070h]
    mov dword ptr [ecx], eax
L096E:
    cmp byte ptr [edi + 045h], 0
    lea eax, [ebp - 0c0h]
    jne short L0980
    lea eax, [ebp - 0d8h]
L0980:
    mov ecx, dword ptr [ebp - 094h]
    push eax
    push ecx
    lea ecx, [ebp - 0a0h]
    call angles_vector_insert
L0993:
    mov ebx, dword ptr [ebp - 06ch]
L0996:
    cmp dword ptr [ebp - 0a4h], 0
    je near ptr L0B14
    cmp byte ptr [ebp + 020h], 0
    jne near ptr L0B14
    mov eax, dword ptr [ebp - 0a4h]
    mov edx, dword ptr [eax + 074h]
    mov ecx, dword ptr [ebp - 0a8h]
    mov dword ptr [ebp - 058h], edx
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 038h]
    xor esi, esi
    call eax
    mov edi, dword ptr [ebp - 060h]
    test edi, edi
    jle near ptr L0B2A
    mov ecx, dword ptr [ebp - 058h]
    xor eax, eax
    push ecx
    push eax
    lea ecx, [ebp - 018h]
    mov dword ptr [ebp - 018h], eax
    mov dword ptr [ebp - 014h], eax
    mov dword ptr [ebp - 010h], eax
    mov dword ptr [ebp - 8], eax
    mov dword ptr [ebp - 0ch], eax
    call angles_vector_insert_multiple
    mov dword ptr [ebp - 050h], esi
    cmp dword ptr [ebp - 058h], esi
    jle near ptr L0AF5
    mov edx, dword ptr [ebp - 0a0h]
    mov dword ptr [ebp - 054h], esi
    jmp short L0A10
    db 08dh, 0a4h, 024h, 00h, 00h, 00h, 00h ; alignment no-op
L0A10:
    mov eax, dword ptr [ebp - 0a4h]
    mov ecx, dword ptr [eax + 068h]
    mov eax, dword ptr [ebp - 050h]
    mov eax, dword ptr [ecx + eax*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L0A3A
    cmp esi, edi
    jge short L0A3A
    db 08dh, 0a4h, 024h, 00h, 00h, 00h, 00h ; alignment no-op
L0A30:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L0A3A
    inc esi
    cmp esi, edi
    jl short L0A30
L0A3A:
    test esi, esi
    jle short L0A92
    cmp esi, edi
    jge short L0A90
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fstp dword ptr [ebp - 078h]
    mov eax, dword ptr [ebp - 0a0h]
    mov ecx, dword ptr [ebp - 054h]
    mov edi, dword ptr [ebp - 018h]
    movss xmm0, dword ptr [ebp - 078h]
    add esp, 010h
    lea edx, [esi + esi*2]
    push 7
    lea eax, [eax + edx*4]
    push eax
    add eax, -0ch
    push eax
    push ecx
    add edi, ecx
    lea ecx, [ebp - 088h]
    movss dword ptr [esp], xmm0
    push ecx
    call interpolate_angles
    add esp, 014h
    jmp short L0AC8
L0A90:
    test esi, esi
L0A92:
    jne short L0AB3
    cmp eax, ecx
    jne short L0AB3
    mov eax, dword ptr [ebp - 018h]
    fld dword ptr [edx]
    mov ecx, dword ptr [ebp - 054h]
    fstp dword ptr [ecx + eax]
    fld dword ptr [edx + 4]
    fstp dword ptr [ecx + eax + 4]
    fld dword ptr [edx + 8]
    fstp dword ptr [ecx + eax + 8]
    jmp short L0AE1
L0AB3:
    mov ecx, dword ptr [ebp - 050h]
    mov edi, dword ptr [ebp - 018h]
    add edi, dword ptr [ebp - 054h]
    push ecx
    mov ecx, dword ptr [ebp - 0a4h]
    call angles_get_key_value
L0AC8:
    fld dword ptr [eax]
    mov edx, dword ptr [ebp - 0a0h]
    fstp dword ptr [edi]
    fld dword ptr [eax + 4]
    fstp dword ptr [edi + 4]
    fld dword ptr [eax + 8]
    fstp dword ptr [edi + 8]
    mov edi, dword ptr [ebp - 060h]
L0AE1:
    mov eax, dword ptr [ebp - 050h]
    add dword ptr [ebp - 054h], 0ch
    inc eax
    mov dword ptr [ebp - 050h], eax
    cmp eax, dword ptr [ebp - 058h]
    jl near ptr L0A10
L0AF5:
    mov ecx, dword ptr [ebp - 0a8h]
    lea edx, [ebp - 018h]
    push edx
    add ecx, 098h
    call angles_swap_array
    lea ecx, [ebp - 018h]
    call time_vector_destroy
    jmp short L0B2A
L0B14:
    lea eax, [ebp - 0a0h]
    push eax
    lea ecx, [ebp - 06ch]
    push ecx
    mov ecx, dword ptr [ebp - 0a8h]
    call angles_set_all_keys
L0B2A:
    lea ecx, [ebp - 0a0h]
    call time_vector_destroy
    lea ecx, [ebp - 06ch]
    call time_vector_destroy
L0B3D:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
qangle_smooth_delete ENDP
END
