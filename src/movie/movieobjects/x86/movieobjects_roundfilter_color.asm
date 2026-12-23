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
EXTERN color_subtract:NEAR
EXTERN color_add:NEAR
EXTERN color_set:NEAR
EXTERN float_one:DWORD
.code
PUBLIC color_round_filter
color_round_filter PROC
    push ebp
    mov ebp, esp
    sub esp, 094h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    sub eax, dword ptr [ebp + 8]
    movss xmm0, dword ptr [ebp + 018h]
    push ebx
    inc eax
    push esi
    mov esi, dword ptr [ebp + 014h]
    mov ebx, ecx
    movss dword ptr [ebp - 094h], xmm0
    mov dword ptr [ebp - 090h], eax
    cmp eax, 2
    jle near ptr L0891
    cmp dword ptr [esi], 080000001h
    lea ecx, [esi + 0ch]
    sete al
    cmp dword ptr [ecx], 07fffffffh
    mov dword ptr [ebp - 044h], ecx
    sete cl
    mov byte ptr [ebp - 04dh], al
    mov byte ptr [ebp - 04eh], cl
    test al, al
    je short L0067
    test cl, cl
    jne near ptr L0891
L0067:
    mov eax, dword ptr [esi]
    push edi
    push eax
    mov ecx, ebx
    call color_get_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [esi + 4]
    lea eax, [esi + 4]
    mov dword ptr [ebp - 014h], ecx
    push edx
    mov ecx, ebx
    mov dword ptr [ebp - 054h], eax
    call color_get_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [esi + 8]
    mov dword ptr [ebp - 010h], eax
    lea eax, [esi + 8]
    push ecx
    mov ecx, ebx
    mov dword ptr [ebp - 04ch], eax
    call color_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 044h]
    mov ecx, dword ptr [eax]
    push ecx
    mov ecx, ebx
    mov dword ptr [ebp - 0ch], edx
    call color_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp - 8], edx
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    xor edi, edi
    push 020h
    mov dword ptr [ebp - 074h], 8
    mov dword ptr [ebp - 070h], edi
    call eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov dword ptr [ebp - 078h], eax
    mov dword ptr [ebp - 068h], eax
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 06ch], edi
    mov dword ptr [ebp - 088h], 8
    mov dword ptr [ebp - 084h], edi
    call eax
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [float_three]
    push ecx
    mov edi, eax
    lea edx, [ebp - 03ch]
    mov dword ptr [ebp - 040h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 040h]
    mov dword ptr [ebp - 08ch], edi
    mov dword ptr [ebp - 080h], 0
    mov dword ptr [ebp - 07ch], edi
    call time_scale
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 054h]
    cmp dword ptr [ecx], eax
    jle near ptr L0302
    mov edx, dword ptr [ebp + 010h]
    lea ecx, [eax + 1]
    lea eax, [edx + eax - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 048h], eax
    cmp eax, edx
    jg short L0151
    mov dword ptr [ebp - 048h], edx
L0151:
    lea eax, [ebp - 048h]
    mov edi, dword ptr [eax]
    push ecx
    mov ecx, ebx
    call color_get_value
    mov eax, dword ptr [eax]
    push edi
    mov ecx, ebx
    mov dword ptr [ebp - 05ch], eax
    call color_get_value
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [esi]
    mov edx, dword ptr [ebp - 054h]
    movd xmm1, dword ptr [edx]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    mulsd xmm0, qword ptr [double_twothirds_a]
    add eax, dword ptr [ebp - 040h]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si edi, xmm0
    mov dword ptr [ebp - 048h], edi
    cmp edi, eax
    jge short L01A8
    lea eax, [ebp - 048h]
    jmp short L01AE
L01A8:
    mov dword ptr [ebp - 064h], eax
    lea eax, [ebp - 064h]
L01AE:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 014h]
    mov dword ptr [ebp - 060h], ecx
    mov ecx, dword ptr [ebp - 05ch]
    mov dword ptr [ebp - 064h], eax
    lea eax, [ebp - 05ch]
    mov dword ptr [ebp - 05ch], ecx
    push eax
    lea ecx, [ebp - 060h]
    mov dword ptr [ebp - 03ch], edx
    push ecx
    lea edx, [ebp - 058h]
    push edx
    call color_subtract
    mov eax, dword ptr [ebp - 058h]
    lea ecx, [ebp - 058h]
    push ecx
    lea edx, [ebp - 03ch]
    mov dword ptr [ebp - 058h], eax
    push edx
    lea eax, [ebp - 060h]
    push eax
    call color_add
    add esp, 018h
    cmp dword ptr [ebp - 064h], edi
    jge short L0214
    mov ecx, dword ptr [ebp + 010h]
    mov edx, dword ptr [ebp - 064h]
    lea eax, [ecx + edx]
    cmp edi, eax
    jge short L0204
    lea eax, [ebp - 048h]
    jmp short L020A
L0204:
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L020A:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, ebx
    call color_get_value
L0214:
    mov eax, dword ptr [ebp - 064h]
    mov dl, byte ptr [ebp - 04eh]
    mov esi, dword ptr [esi]
    mov dword ptr [ebp - 020h], eax
    mov eax, dword ptr [ebp - 054h]
    mov dword ptr [ebp - 024h], esi
    test dl, dl
    je short L0258
    movd xmm1, dword ptr [eax]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, esi
    mulsd xmm0, qword ptr [double_third_b]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_b]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 03ch], ecx
    lea ecx, [ebp - 03ch]
    jmp short L025A
L0258:
    mov ecx, eax
L025A:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 01ch], ecx
    test dl, dl
    jne short L028C
    mov ecx, dword ptr [ebp - 04ch]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L028C:
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 014h]
    mov dword ptr [ebp - 018h], ecx
    mov ecx, dword ptr [ebp - 060h]
    mov dword ptr [ebp - 038h], eax
    mov eax, dword ptr [ebp - 010h]
    mov dword ptr [ebp - 034h], ecx
    mov dword ptr [ebp - 030h], eax
    test dl, dl
    je short L02AC
    lea eax, [ebp - 010h]
    jmp short L02D0
L02AC:
    movss xmm0, dword ptr [float_half]
    push 7
    lea ecx, [ebp - 0ch]
    push ecx
    lea edx, [ebp - 010h]
    push edx
    push ecx
    lea eax, [ebp - 03ch]
    movss dword ptr [esp], xmm0
    push eax
    call color_interpolate
    add esp, 014h
L02D0:
    mov ecx, dword ptr [eax]
    lea edx, [ebp - 08ch]
    push edx
    lea eax, [ebp - 078h]
    push eax
    mov eax, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 038h]
    push ecx
    lea edx, [ebp - 024h]
    push edx
    push eax
    call color_bezier_sample
    mov esi, dword ptr [ebp - 080h]
    mov edi, dword ptr [ebp - 08ch]
    mov ecx, dword ptr [ebp - 06ch]
    add esp, 014h
    jmp short L0332
L0302:
    mov edx, dword ptr [ebp - 078h]
    mov ecx, 1
    mov dword ptr [ebp - 06ch], ecx
    mov dword ptr [ebp - 068h], edx
    test edx, edx
    je short L0316
    mov dword ptr [edx], eax
L0316:
    cmp byte ptr [ebp - 04dh], 0
    lea eax, [ebp - 0ch]
    jne short L0322
    lea eax, [ebp - 014h]
L0322:
    mov esi, ecx
    mov dword ptr [ebp - 080h], esi
    mov dword ptr [ebp - 07ch], edi
    test edi, edi
    je short L0332
    mov edx, dword ptr [eax]
    mov dword ptr [edi], edx
L0332:
    mov eax, dword ptr [ebp - 044h]
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 04ch]
    cmp eax, dword ptr [edx]
    jle near ptr L0502
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 010h]
    lea edx, [ecx - 1]
    inc eax
    mov dword ptr [ebp - 03ch], eax
    cmp eax, edx
    jl short L0356
    mov dword ptr [ebp - 03ch], edx
L0356:
    lea eax, [ebp - 03ch]
    mov edi, dword ptr [eax]
    push ecx
    mov ecx, ebx
    call color_get_value
    mov esi, dword ptr [eax]
    push edi
    mov ecx, ebx
    call color_get_value
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 044h]
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 04ch]
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtsi2sd xmm1, eax
    mulsd xmm1, qword ptr [double_twothirds_a]
    sub eax, dword ptr [ebp - 040h]
    addsd xmm0, xmm1
    cvttsd2si edi, xmm0
    mov dword ptr [ebp - 048h], edi
    cmp edi, eax
    jle short L03AD
    lea eax, [ebp - 048h]
    jmp short L03B3
L03AD:
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L03B3:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 058h], ecx
    lea ecx, [ebp - 03ch]
    push ecx
    lea edx, [ebp - 058h]
    mov dword ptr [ebp - 040h], eax
    mov dword ptr [ebp - 03ch], esi
    mov esi, dword ptr [ebp - 8]
    push edx
    lea eax, [ebp - 060h]
    push eax
    mov dword ptr [ebp - 05ch], esi
    call color_subtract
    mov ecx, dword ptr [ebp - 060h]
    lea edx, [ebp - 03ch]
    push edx
    lea eax, [ebp - 05ch]
    mov dword ptr [ebp - 03ch], ecx
    push eax
    lea ecx, [ebp - 058h]
    push ecx
    call color_add
    add esp, 018h
    cmp dword ptr [ebp - 040h], edi
    jle short L0413
    mov eax, dword ptr [ebp - 040h]
    sub eax, dword ptr [ebp + 010h]
    cmp edi, eax
    jle short L0403
    lea eax, [ebp - 048h]
    jmp short L0409
L0403:
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L0409:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, ebx
    call color_get_value
L0413:
    mov dl, byte ptr [ebp - 04dh]
    mov eax, dword ptr [ebp - 04ch]
    test dl, dl
    je short L0421
    mov ecx, eax
    jmp short L044A
L0421:
    mov ecx, dword ptr [ebp - 054h]
    movd xmm1, dword ptr [ecx]
    movd xmm0, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 03ch], ecx
    lea ecx, [ebp - 03ch]
L044A:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 038h], ecx
    test dl, dl
    je short L0484
    movd xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 044h]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 03ch], ecx
    lea eax, [ebp - 03ch]
L0484:
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 040h]
    mov dword ptr [ebp - 034h], eax
    mov eax, dword ptr [ebp - 044h]
    mov dword ptr [ebp - 030h], ecx
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp - 02ch], ecx
    test dl, dl
    je short L04A0
    lea eax, [ebp - 0ch]
    jmp short L04C4
L04A0:
    movss xmm0, dword ptr [float_half]
    push 7
    lea edx, [ebp - 0ch]
    push edx
    lea eax, [ebp - 010h]
    push eax
    push ecx
    lea ecx, [ebp - 03ch]
    movss dword ptr [esp], xmm0
    push ecx
    call color_interpolate
    add esp, 014h
L04C4:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp - 058h]
    mov dword ptr [ebp - 024h], edx
    mov dword ptr [ebp - 020h], eax
    lea edx, [ebp - 08ch]
    push edx
    lea eax, [ebp - 078h]
    push eax
    mov eax, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 01ch], ecx
    lea ecx, [ebp - 024h]
    push ecx
    lea edx, [ebp - 038h]
    push edx
    push eax
    mov dword ptr [ebp - 018h], esi
    call color_bezier_sample
    mov edi, dword ptr [ebp - 08ch]
    add esp, 014h
    jmp near ptr L05CC
L0502:
    mov eax, dword ptr [ebp - 074h]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 040h], ecx
    cmp edx, eax
    jle short L051E
    sub ecx, eax
    inc ecx
    push ecx
    lea ecx, [ebp - 078h]
    call time_vector_grow
    mov ecx, dword ptr [ebp - 06ch]
L051E:
    inc ecx
    mov eax, ecx
    sub eax, dword ptr [ebp - 040h]
    mov dword ptr [ebp - 06ch], ecx
    dec eax
    test eax, eax
    jle short L0547
    mov edx, dword ptr [ebp - 040h]
    mov ecx, dword ptr [ebp - 078h]
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L0547:
    mov ecx, dword ptr [ebp - 078h]
    mov edx, dword ptr [ebp - 040h]
    lea eax, [ecx + edx*4]
    test eax, eax
    je short L055B
    mov ecx, dword ptr [ebp - 044h]
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
L055B:
    cmp byte ptr [ebp - 04eh], 0
    je short L0569
    lea eax, [ebp - 010h]
    mov dword ptr [ebp - 048h], eax
    jmp short L056F
L0569:
    lea ecx, [ebp - 8]
    mov dword ptr [ebp - 048h], ecx
L056F:
    mov eax, dword ptr [ebp - 088h]
    lea edx, [esi + 1]
    mov dword ptr [ebp - 040h], esi
    cmp edx, eax
    jle short L0597
    sub esi, eax
    inc esi
    push esi
    lea ecx, [ebp - 08ch]
    call time_vector_grow
    mov esi, dword ptr [ebp - 080h]
    mov edi, dword ptr [ebp - 08ch]
L0597:
    inc esi
    sub esi, dword ptr [ebp - 040h]
    dec esi
    test esi, esi
    jle short L05BB
    mov eax, dword ptr [ebp - 040h]
    lea ecx, [esi*4]
    lea eax, [edi + eax*4]
    push ecx
    push eax
    add eax, 4
    push eax
    call vector_memmove
    add esp, 0ch
L05BB:
    mov edx, dword ptr [ebp - 040h]
    lea eax, [edi + edx*4]
    test eax, eax
    je short L05CC
    mov ecx, dword ptr [ebp - 048h]
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
L05CC:
    xor esi, esi
    mov dword ptr [ebp - 028h], esi
    cmp dword ptr [ebp - 090h], esi
    je short L05F5
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 090h]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    add eax, eax
    add eax, eax
    push eax
    call edx
    mov dword ptr [ebp - 028h], eax
L05F5:
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [ebp - 04ch], edx
    cmp edx, dword ptr [ebp + 0ch]
    jg near ptr L083C
L0604:
    mov eax, dword ptr [ebx + 068h]
    mov ecx, dword ptr [eax + edx*4]
    mov eax, dword ptr [ebp - 078h]
    cmp ecx, dword ptr [eax]
    jle short L0624
    cmp esi, dword ptr [ebp - 06ch]
    jge short L0624
L0616:
    mov eax, dword ptr [ebp - 078h]
    cmp ecx, dword ptr [eax + esi*4]
    jle short L0624
    inc esi
    cmp esi, dword ptr [ebp - 06ch]
    jl short L0616
L0624:
    test esi, esi
    jle near ptr L07F2
    cmp esi, dword ptr [ebp - 06ch]
    jge near ptr L07F0
    mov eax, dword ptr [ebp - 078h]
    mov edx, dword ptr [eax + esi*4]
    mov eax, dword ptr [eax + esi*4 - 4]
    push 1
    push edx
    push eax
    push ecx
    call time_fraction
    fstp dword ptr [ebp - 03ch]
    movss xmm1, dword ptr [ebp - 03ch]
    movzx ecx, byte ptr [edi + esi*4 - 4]
    movzx edx, byte ptr [edi + esi*4]
    movss xmm0, dword ptr [float_one]
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    movzx ecx, byte ptr [edi + esi*4 - 3]
    subss xmm0, xmm1
    mulss xmm3, xmm0
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    movzx edx, byte ptr [edi + esi*4 + 1]
    mulss xmm4, xmm1
    addss xmm3, xmm4
    cvttss2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    movzx ecx, byte ptr [edi + esi*4 - 2]
    mulss xmm3, xmm0
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    movzx edx, byte ptr [edi + esi*4 + 2]
    mulss xmm4, xmm1
    addss xmm3, xmm4
    mov byte ptr [ebp - 044h], al
    cvttss2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    movzx ecx, byte ptr [edi + esi*4 - 1]
    mulss xmm3, xmm0
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    movzx edx, byte ptr [edi + esi*4 + 3]
    mov byte ptr [ebp - 043h], al
    mulss xmm4, xmm1
    addss xmm3, xmm4
    cvttss2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    mulss xmm3, xmm0
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    mov edx, dword ptr [ebp - 04ch]
    mulss xmm0, xmm1
    movss xmm1, dword ptr [ebp - 094h]
    addss xmm3, xmm0
    movss xmm0, dword ptr [float_one]
    add edx, edx
    mov byte ptr [ebp - 042h], al
    cvttss2si eax, xmm3
    add edx, edx
    mov byte ptr [ebp - 041h], al
    mov eax, dword ptr [ebx + 098h]
    lea ecx, [ebx + 098h]
    add esp, 010h
    add eax, edx
    movzx edx, byte ptr [eax + 3]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, edx
    movzx edx, byte ptr [ebp - 041h]
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    subss xmm0, xmm1
    mulss xmm2, xmm0
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    mov dword ptr [ebp - 060h], edx
    movzx edx, byte ptr [eax + 2]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, edx
    mulss xmm2, xmm0
    movzx edx, byte ptr [ebp - 042h]
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    mov dword ptr [ebp - 058h], edx
    movzx edx, byte ptr [eax + 1]
    movzx eax, byte ptr [eax]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, edx
    movzx edx, byte ptr [ebp - 043h]
    mulss xmm2, xmm0
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    mov dword ptr [ebp - 03ch], edx
    movzx edx, byte ptr [ebp - 044h]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, edx
    mulss xmm2, xmm1
    xorps xmm1, xmm1
    cvtsi2ss xmm1, eax
    movzx eax, byte ptr [ebp - 03ch]
    mulss xmm1, xmm0
    addss xmm2, xmm1
    cvttss2si edx, xmm2
    mov byte ptr [ebp - 054h], dl
    mov dl, byte ptr [ebp - 058h]
    mov byte ptr [ebp - 053h], al
    movzx eax, byte ptr [ebp - 060h]
    mov byte ptr [ebp - 052h], dl
    mov byte ptr [ebp - 051h], al
    lea edx, [ebp - 054h]
    jmp short L0822
L07F0:
    test esi, esi
L07F2:
    jne short L082F
    mov eax, dword ptr [ebp - 078h]
    cmp ecx, dword ptr [eax]
    jne short L082F
    cmp dword ptr [ebp + 01ch], 0
    jne short L0812
    mov eax, dword ptr [ebx + 098h]
    lea ecx, [edx*4]
    add eax, ecx
    jmp short L0814
L0812:
    mov eax, edi
L0814:
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp - 05ch], ecx
    lea edx, [ebp - 05ch]
    lea ecx, [ebx + 098h]
L0822:
    mov eax, dword ptr [ebp - 04ch]
    push edx
    push eax
    call color_set
    mov edx, dword ptr [ebp - 04ch]
L082F:
    inc edx
    mov dword ptr [ebp - 04ch], edx
    cmp edx, dword ptr [ebp + 0ch]
    jle near ptr L0604
L083C:
    cmp dword ptr [ebp - 028h], 0
    je short L0855
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 028h]
    mov edx, dword ptr [edx + 014h]
    push eax
    call edx
L0855:
    cmp dword ptr [ebp - 084h], 0
    jl short L0871
    test edi, edi
    je short L0871
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 014h]
    push edi
    call eax
L0871:
    cmp dword ptr [ebp - 070h], 0
    pop edi
    jl short L0891
    cmp dword ptr [ebp - 078h], 0
    je short L0891
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 078h]
    mov edx, dword ptr [edx + 014h]
    push eax
    call edx
L0891:
    mov ecx, dword ptr [ebp - 4]
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
color_round_filter ENDP
END
