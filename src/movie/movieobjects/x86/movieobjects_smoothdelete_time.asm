; DmeTime_t smooth delete; stock RVA 0x5a31b0. See paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN check_cookie:NEAR
EXTERN time_get_value:NEAR
EXTERN time_scale:NEAR
EXTERN time_scaled_tangent:NEAR
EXTERN time_bezier_sample:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_insert_multiple:NEAR
EXTERN time_fraction:NEAR
EXTERN time_get_key:NEAR
EXTERN time_swap_array:NEAR
EXTERN time_vector_destroy:NEAR
EXTERN time_set_all_keys:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_three:DWORD
EXTERN double_3fe5555550000000:DWORD
EXTERN double_3fd5555560000000:DWORD
EXTERN double_3fd5555540000000:DWORD
EXTERN double_3fe5555560000000:DWORD
EXTERN double_half:DWORD
.code
PUBLIC time_smooth_delete
time_smooth_delete PROC
    push ebp
    mov ebp, esp
    sub esp, 08ch
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    push esi
    mov esi, dword ptr [ebp + 010h]
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 088h], ecx
    mov dword ptr [ebp - 080h], eax
    test esi, esi
    je near ptr L08AB
    test ecx, ecx
    je near ptr L08AB
    cmp dword ptr [esi + 074h], 2
    jl near ptr L08AB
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
    mov dword ptr [ebp - 034h], eax
    lea eax, [ecx + ebx]
    push eax
    mov ecx, esi
    call time_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 034h]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 038h], edx
    call time_get_value
    mov edx, dword ptr [eax]
    lea eax, [edi + 4]
    mov dword ptr [ebp - 074h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 07ch], edx
    call time_get_value
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 078h], eax
    mov eax, dword ptr [edi + 8]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call time_get_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 05ch], ecx
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 054h], 8
    mov dword ptr [ebp - 050h], 0
    call edx
    xor ecx, ecx
    mov dword ptr [ebp - 058h], eax
    mov dword ptr [ebp - 048h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 04ch], ecx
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
    lea edx, [ebp - 8]
    mov dword ptr [ebp - 084h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 084h]
    mov dword ptr [ebp - 070h], eax
    mov dword ptr [ebp - 064h], 0
    mov dword ptr [ebp - 060h], eax
    call time_scale
    mov eax, dword ptr [ebp - 074h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [edi]
    jle near ptr L037F
    cmp byte ptr [edi + 044h], 0
    jne near ptr L037F
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [edx + ebx - 1]
    lea ecx, [ebx + 2]
    mov dword ptr [ebp - 02ch], eax
    cmp eax, ecx
    jg short L016C
    mov dword ptr [ebp - 02ch], ecx
L016C:
    mov ecx, dword ptr [ebp + 01ch]
    lea eax, [ebp - 02ch]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ecx + ebx + 1]
    push eax
    mov ecx, esi
    call time_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 02ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 030h], edx
    call time_get_value
    mov edx, dword ptr [ebp - 074h]
    mov ecx, dword ptr [eax]
    movd xmm1, dword ptr [edx]
    movd xmm0, dword ptr [edi]
    mov eax, dword ptr [ebp - 084h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fe5555550000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fd5555560000000]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    add eax, ebx
    mov dword ptr [ebp - 044h], edx
    cmp edx, eax
    jge short L01D7
    lea eax, [ebp - 044h]
    jmp short L01DD
L01D7:
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L01DD:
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
    call time_scaled_tangent
    mov eax, dword ptr [ebp - 044h]
    add esp, 020h
    cmp dword ptr [ebp - 03ch], eax
    jge short L022C
    mov eax, dword ptr [edi + 018h]
    add eax, dword ptr [ebp - 03ch]
    cmp dword ptr [ebp - 044h], eax
    jge short L0219
    lea eax, [ebp - 044h]
    jmp short L021F
L0219:
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
L021F:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call time_get_value
L022C:
    mov al, byte ptr [edi + 045h]
    mov edx, dword ptr [ebp - 03ch]
    mov ecx, dword ptr [ebp - 074h]
    mov dword ptr [ebp - 024h], ebx
    mov dword ptr [ebp - 020h], edx
    test al, al
    je short L026F
    movd xmm0, dword ptr [edi]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fd5555540000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fe5555560000000]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 030h], edx
    lea edx, [ebp - 030h]
    jmp short L0271
L026F:
    mov edx, ecx
L0271:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 01ch], edx
    test al, al
    jne short L02A1
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [edi + 8]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 030h], ecx
    lea ecx, [ebp - 030h]
L02A1:
    mov edx, dword ptr [ebp - 038h]
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 014h], edx
    mov edx, dword ptr [ebp - 02ch]
    mov dword ptr [ebp - 010h], edx
    mov edx, dword ptr [ebp - 078h]
    mov dword ptr [ebp - 018h], ecx
    mov dword ptr [ebp - 0ch], edx
    test al, al
    je short L02C1
    lea eax, [ebp - 078h]
    jmp short L02E7
L02C1:
    movd xmm0, dword ptr [ebp - 05ch]
    cvtdq2pd xmm0, xmm0
    xorps xmm1, xmm1
    cvtsi2sd xmm1, edx
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
L02E7:
    cmp byte ptr [ebp + 020h], 0
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 8], edx
    jne short L0313
    lea eax, [ebp - 070h]
    push eax
    lea ecx, [ebp - 058h]
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea edx, [ebp - 014h]
    push edx
    lea eax, [ebp - 024h]
    push eax
    push ecx
    call time_bezier_sample
    add esp, 014h
    jmp near ptr L03B0
L0313:
    mov eax, dword ptr [ebp - 058h]
    mov dword ptr [ebp - 04ch], 4
    mov dword ptr [ebp - 048h], eax
    test eax, eax
    je short L0326
    mov dword ptr [eax], ebx
L0326:
    lea ebx, [eax + 4]
    test ebx, ebx
    je short L0332
    mov edx, dword ptr [ebp - 03ch]
    mov dword ptr [ebx], edx
L0332:
    lea ebx, [eax + 8]
    test ebx, ebx
    je short L033E
    mov edx, dword ptr [ebp - 01ch]
    mov dword ptr [ebx], edx
L033E:
    add eax, 0ch
    je short L0345
    mov dword ptr [eax], ecx
L0345:
    mov eax, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 064h], 4
    mov dword ptr [ebp - 060h], eax
    test eax, eax
    je short L035B
    mov ecx, dword ptr [ebp - 038h]
    mov dword ptr [eax], ecx
L035B:
    lea ecx, [eax + 4]
    test ecx, ecx
    je short L0367
    mov edx, dword ptr [ebp - 02ch]
    mov dword ptr [ecx], edx
L0367:
    lea ecx, [eax + 8]
    test ecx, ecx
    je short L0373
    mov edx, dword ptr [ebp - 078h]
    mov dword ptr [ecx], edx
L0373:
    add eax, 0ch
    je short L03B0
    mov ecx, dword ptr [ebp - 8]
    mov dword ptr [eax], ecx
    jmp short L03B0
L037F:
    mov eax, dword ptr [ebp - 058h]
    mov edx, 1
    mov dword ptr [ebp - 04ch], edx
    mov dword ptr [ebp - 048h], eax
    test eax, eax
    je short L0393
    mov dword ptr [eax], ebx
L0393:
    cmp byte ptr [edi + 044h], 0
    lea ecx, [ebp - 05ch]
    jne short L039F
    lea ecx, [ebp - 038h]
L039F:
    mov eax, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 064h], edx
    mov dword ptr [ebp - 060h], eax
    test eax, eax
    je short L03B0
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
L03B0:
    mov eax, dword ptr [edi + 0ch]
    cmp eax, dword ptr [edi + 8]
    jle near ptr L069F
    cmp byte ptr [edi + 045h], 0
    jne near ptr L069F
    mov eax, dword ptr [ebp - 034h]
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 02ch], ecx
    inc eax
    dec ecx
    mov dword ptr [ebp - 030h], eax
    cmp eax, ecx
    jl short L03DE
    mov dword ptr [ebp - 030h], ecx
L03DE:
    lea eax, [ebp - 030h]
    mov ebx, dword ptr [eax]
    mov eax, dword ptr [ebp - 02ch]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 08ch], ebx
    call time_get_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp + 01ch]
    mov dword ptr [ebp - 040h], eax
    lea eax, [ecx + ebx]
    push eax
    mov ecx, esi
    call time_get_value
    mov ecx, dword ptr [eax]
    movd xmm0, dword ptr [edi + 0ch]
    movd xmm1, dword ptr [edi + 8]
    lea eax, [edi + 0ch]
    mov dword ptr [ebp - 8], eax
    lea eax, [edi + 8]
    mov dword ptr [ebp - 044h], eax
    mov eax, dword ptr [ebp - 034h]
    sub eax, dword ptr [ebp - 084h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fe5555550000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fd5555560000000]
    addsd xmm0, xmm1
    cvttsd2si ebx, xmm0
    mov dword ptr [ebp - 03ch], ebx
    cmp ebx, eax
    jle short L0457
    lea eax, [ebp - 03ch]
    jmp short L045D
L0457:
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
L045D:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 08ch]
    push eax
    push edx
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [ebp - 038h], eax
    mov eax, dword ptr [ebp - 02ch]
    push eax
    mov eax, dword ptr [ebp - 040h]
    push edx
    push ecx
    mov ecx, dword ptr [ebp - 07ch]
    push eax
    push ecx
    lea edx, [ebp - 02ch]
    push edx
    call time_scaled_tangent
    add esp, 020h
    cmp dword ptr [ebp - 038h], ebx
    jle short L04AE
    mov eax, dword ptr [ebp - 038h]
    sub eax, dword ptr [edi + 018h]
    cmp ebx, eax
    jle short L049B
    lea eax, [ebp - 03ch]
    jmp short L04A1
L049B:
    mov dword ptr [ebp - 040h], eax
    lea eax, [ebp - 040h]
L04A1:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call time_get_value
L04AE:
    mov cl, byte ptr [edi + 044h]
    mov eax, dword ptr [ebp - 044h]
    test cl, cl
    je short L04BC
    mov edx, eax
    jmp short L04E5
L04BC:
    mov edx, dword ptr [ebp - 074h]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 040h], edx
    lea edx, [ebp - 040h]
L04E5:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 024h], edx
    test cl, cl
    je short L051F
    mov edx, dword ptr [ebp - 8]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fd5555560000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fe5555550000000]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 8], eax
    lea eax, [ebp - 8]
L051F:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 038h]
    mov dword ptr [ebp - 020h], edx
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [ebp - 01ch], eax
    mov dword ptr [ebp - 018h], edx
    test cl, cl
    je short L0539
    lea eax, [ebp - 05ch]
    jmp short L0561
L0539:
    movd xmm0, dword ptr [ebp - 05ch]
    movd xmm1, dword ptr [ebp - 078h]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 8], eax
    lea eax, [ebp - 8]
L0561:
    cmp byte ptr [ebp + 020h], 0
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ebp - 05ch]
    mov eax, dword ptr [ebp - 02ch]
    mov dword ptr [ebp - 014h], ecx
    mov ecx, dword ptr [ebp - 07ch]
    mov dword ptr [ebp - 010h], edx
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 8], ecx
    jne short L059F
    lea edx, [ebp - 070h]
    push edx
    lea eax, [ebp - 058h]
    push eax
    mov eax, dword ptr [ebp + 0ch]
    lea ecx, [ebp - 014h]
    push ecx
    lea edx, [ebp - 024h]
    push edx
    push eax
    call time_bezier_sample
    add esp, 014h
    jmp near ptr L0757
L059F:
    mov eax, dword ptr [ebp - 04ch]
    mov ecx, dword ptr [ebp - 054h]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short L05BF
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 058h]
    call time_vector_grow
    mov eax, dword ptr [ebp - 04ch]
L05BF:
    mov esi, dword ptr [ebp - 058h]
    add eax, 4
    mov dword ptr [ebp - 04ch], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 048h], esi
    test eax, eax
    jle short L05EC
    lea ecx, [eax*4]
    push ecx
    lea edx, [esi + edi*4]
    push edx
    lea eax, [esi + ebx*4]
    push eax
    call vector_memmove
    add esp, 0ch
L05EC:
    lea eax, [esi + edi*4]
    test eax, eax
    je short L05F8
    mov ecx, dword ptr [ebp - 024h]
    mov dword ptr [eax], ecx
L05F8:
    add eax, 4
    je short L0602
    mov edx, dword ptr [ebp - 020h]
    mov dword ptr [eax], edx
L0602:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short L060F
    mov ecx, dword ptr [ebp - 038h]
    mov dword ptr [eax], ecx
L060F:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je short L061C
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [eax], edx
L061C:
    mov eax, dword ptr [ebp - 064h]
    mov ecx, dword ptr [ebp - 06ch]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short L063C
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 070h]
    call time_vector_grow
    mov eax, dword ptr [ebp - 064h]
L063C:
    mov esi, dword ptr [ebp - 070h]
    add eax, 4
    mov dword ptr [ebp - 064h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 060h], esi
    test eax, eax
    jle short L0666
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [esi + edi*4]
    push ecx
    lea edx, [esi + ebx*4]
    push edx
    call vector_memmove
    add esp, 0ch
L0666:
    lea eax, [esi + edi*4]
    test eax, eax
    je short L0672
    mov ecx, dword ptr [ebp - 014h]
    mov dword ptr [eax], ecx
L0672:
    add eax, 4
    je short L067C
    mov edx, dword ptr [ebp - 05ch]
    mov dword ptr [eax], edx
L067C:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short L0689
    mov ecx, dword ptr [ebp - 02ch]
    mov dword ptr [eax], ecx
L0689:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je near ptr L0757
    mov edx, dword ptr [ebp - 07ch]
    mov dword ptr [eax], edx
    jmp near ptr L0757
L069F:
    mov eax, dword ptr [ebp - 04ch]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 054h]
    jle short L06BE
    mov edx, eax
    sub edx, dword ptr [ebp - 054h]
    lea ecx, [ebp - 058h]
    inc edx
    push edx
    call time_vector_grow
    mov eax, dword ptr [ebp - 04ch]
L06BE:
    mov ecx, dword ptr [ebp - 058h]
    inc eax
    mov dword ptr [ebp - 04ch], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 048h], ecx
    test eax, eax
    jle short L06E6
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
L06E6:
    mov ecx, dword ptr [ebp - 058h]
    lea eax, [ecx + esi*4]
    test eax, eax
    je short L06F5
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [eax], edx
L06F5:
    cmp byte ptr [edi + 045h], 0
    lea edi, [ebp - 078h]
    jne short L0701
    lea edi, [ebp - 07ch]
L0701:
    mov eax, dword ptr [ebp - 064h]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 06ch]
    jle short L071E
    sub eax, dword ptr [ebp - 06ch]
    lea ecx, [ebp - 070h]
    inc eax
    push eax
    call time_vector_grow
    mov eax, dword ptr [ebp - 064h]
L071E:
    mov edx, dword ptr [ebp - 070h]
    inc eax
    mov dword ptr [ebp - 064h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 060h], edx
    test eax, eax
    jle short L0749
    mov ecx, edx
    lea edx, [eax*4]
    lea ecx, [ecx + esi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L0749:
    mov eax, dword ptr [ebp - 070h]
    lea eax, [eax + esi*4]
    test eax, eax
    je short L0757
    mov ecx, dword ptr [edi]
    mov dword ptr [eax], ecx
L0757:
    cmp dword ptr [ebp - 080h], 0
    je near ptr L0887
    cmp byte ptr [ebp + 020h], 0
    jne near ptr L0887
    mov eax, dword ptr [ebp - 080h]
    mov ecx, dword ptr [ebp - 088h]
    mov ebx, dword ptr [eax + 074h]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 038h]
    mov dword ptr [ebp - 040h], ebx
    xor esi, esi
    call eax
    cmp dword ptr [ebp - 04ch], esi
    jle near ptr L089A
    push ebx
    push esi
    lea ecx, [ebp - 028h]
    mov dword ptr [ebp - 028h], esi
    mov dword ptr [ebp - 024h], esi
    mov dword ptr [ebp - 020h], esi
    mov dword ptr [ebp - 018h], esi
    mov dword ptr [ebp - 01ch], esi
    call time_insert_multiple
    xor edi, edi
    cmp ebx, esi
    jle near ptr L0868
    mov ebx, dword ptr [ebp - 058h]
    mov edx, dword ptr [ebp - 04ch]
L07B6:
    mov ecx, dword ptr [ebp - 080h]
    mov eax, dword ptr [ecx + 068h]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L07DA
    cmp esi, edx
    jge short L07DA
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment lea esp, [esp]
L07D0:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L07DA
    inc esi
    cmp esi, edx
    jl short L07D0
L07DA:
    test esi, esi
    jle short L082F
    cmp esi, edx
    jge short L082D
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fld1
    mov eax, dword ptr [ebp - 070h]
    fsub st(0), st(1)
    mov edx, dword ptr [ebp - 028h]
    fnstcw word ptr [ebp - 032h]
    fimul dword ptr [eax + esi*4 - 4]
    lea eax, [eax + esi*4]
    add esp, 010h
    fild dword ptr [eax]
    movzx eax, word ptr [ebp - 032h]
    or eax, 0c00h
    mov dword ptr [ebp - 8], eax
    fmulp st(2), st(0)
    faddp st(1), st(0)
    fldcw word ptr [ebp - 8]
    fistp qword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr [edx + edi*4], ecx
    fldcw word ptr [ebp - 032h]
    jmp short L085B
L082D:
    test esi, esi
L082F:
    jne short L0842
    cmp eax, ecx
    jne short L0842
    mov eax, dword ptr [ebp - 070h]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 028h]
    mov dword ptr [eax + edi*4], ecx
    jmp short L085E
L0842:
    mov ecx, dword ptr [ebp - 028h]
    lea edx, [ecx + edi*4]
    mov ecx, dword ptr [ebp - 080h]
    push edi
    mov dword ptr [ebp - 8], edx
    call time_get_key
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 8]
    mov dword ptr [ecx], eax
L085B:
    mov edx, dword ptr [ebp - 04ch]
L085E:
    inc edi
    cmp edi, dword ptr [ebp - 040h]
    jl near ptr L07B6
L0868:
    mov ecx, dword ptr [ebp - 088h]
    lea edx, [ebp - 028h]
    push edx
    add ecx, 098h
    call time_swap_array
    lea ecx, [ebp - 028h]
    call time_vector_destroy
    jmp short L089A
L0887:
    lea eax, [ebp - 070h]
    push eax
    lea ecx, [ebp - 058h]
    push ecx
    mov ecx, dword ptr [ebp - 088h]
    call time_set_all_keys
L089A:
    lea ecx, [ebp - 070h]
    call time_vector_destroy
    lea ecx, [ebp - 058h]
    call time_vector_destroy
    pop ebx
L08AB:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
time_smooth_delete ENDP
END

