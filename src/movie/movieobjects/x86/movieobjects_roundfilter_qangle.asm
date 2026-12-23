; QAngle round-filter operation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN angles_vector_insert:NEAR
EXTERN time_vector_grow:NEAR
EXTERN angles_array_set:NEAR
EXTERN angles_to_quat:NEAR
EXTERN quat_slerp:NEAR
EXTERN quat_to_angles:NEAR
EXTERN interpolate_angles:NEAR
EXTERN angles_get_value:NEAR
EXTERN angles_bezier_sample:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_scale:NEAR
EXTERN time_fraction:NEAR
EXTERN check_cookie:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_one:DWORD
EXTERN float_half:DWORD
EXTERN double_half:DWORD
EXTERN float_three:DWORD
EXTERN float_epsilon:DWORD
EXTERN double_third_a:DWORD
EXTERN double_twothirds_b:DWORD
EXTERN double_third_b:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN security_cookie:DWORD
.code
PUBLIC qangle_round_filter
qangle_round_filter PROC
    push ebp
    mov ebp, esp
    sub esp, 0150h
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
    movss dword ptr [ebp - 0d0h], xmm0
    mov dword ptr [ebp - 0a4h], eax
    cmp eax, 2
    jle near ptr L0A6F
    cmp dword ptr [esi], 080000001h
    push edi
    sete al
    cmp dword ptr [esi + 0ch], 07fffffffh
    lea edi, [esi + 0ch]
    sete cl
    mov byte ptr [ebp - 07dh], al
    mov dword ptr [ebp - 084h], edi
    mov byte ptr [ebp - 07eh], cl
    test al, al
    je short L006C
    test cl, cl
    jne near ptr L0A6E
L006C:
    mov eax, dword ptr [esi]
    push eax
    mov ecx, ebx
    call angles_get_value
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [esi + 4]
    movss dword ptr [ebp - 044h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 040h], xmm0
    movss xmm0, dword ptr [eax + 8]
    lea eax, [esi + 4]
    push ecx
    mov ecx, ebx
    movss dword ptr [ebp - 03ch], xmm0
    mov dword ptr [ebp - 09ch], eax
    call angles_get_value
    movss xmm0, dword ptr [eax]
    mov edx, dword ptr [esi + 8]
    movss dword ptr [ebp - 038h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 034h], xmm0
    movss xmm0, dword ptr [eax + 8]
    lea eax, [esi + 8]
    push edx
    mov ecx, ebx
    movss dword ptr [ebp - 030h], xmm0
    mov dword ptr [ebp - 098h], eax
    call angles_get_value
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 02ch], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 028h], xmm0
    movss xmm0, dword ptr [eax + 8]
    mov eax, dword ptr [edi]
    push eax
    mov ecx, ebx
    movss dword ptr [ebp - 024h], xmm0
    call angles_get_value
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    movss dword ptr [ebp - 020h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 01ch], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 018h], xmm0
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 0b4h], 8
    mov dword ptr [ebp - 0b0h], 0
    call eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov edi, eax
    xor eax, eax
    mov dword ptr [ebp - 0ach], eax
    mov dword ptr [ebp - 0c4h], eax
    mov eax, dword ptr [edx + 4]
    push 060h
    mov dword ptr [ebp - 0b8h], edi
    mov dword ptr [ebp - 0a8h], edi
    mov dword ptr [ebp - 0c8h], 8
    call eax
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 078h]
    mov dword ptr [ebp - 088h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 088h]
    mov dword ptr [ebp - 0cch], eax
    mov dword ptr [ebp - 0c0h], 0
    mov dword ptr [ebp - 0bch], eax
    call time_scale
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 09ch]
    cmp dword ptr [ecx], eax
    jle near ptr L048C
    mov edx, dword ptr [ebp + 010h]
    lea ecx, [eax + 1]
    lea eax, [edx + eax - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 078h], ecx
    mov dword ptr [ebp - 07ch], eax
    cmp eax, edx
    jg short L01DE
    mov dword ptr [ebp - 07ch], edx
L01DE:
    lea eax, [ebp - 07ch]
    mov edi, dword ptr [eax]
    push ecx
    mov ecx, ebx
    call angles_get_value
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    push edi
    mov ecx, ebx
    movq qword ptr [ebp - 010h], xmm0
    mov dword ptr [ebp - 8], eax
    call angles_get_value
    mov edx, dword ptr [ebp - 09ch]
    movd xmm1, dword ptr [edx]
    mov ecx, dword ptr [esi]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, ecx
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 07ch], edx
    mov edx, dword ptr [ebp - 088h]
    add edx, ecx
    cmp dword ptr [ebp - 07ch], edx
    jge short L0246
    lea edx, [ebp - 07ch]
    jmp short L0252
L0246:
    mov dword ptr [ebp - 0a0h], edx
    lea edx, [ebp - 0a0h]
L0252:
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    sub edi, dword ptr [ebp - 078h]
    mov edx, dword ptr [edx]
    movss xmm3, dword ptr [float_one]
    movq qword ptr [ebp - 094h], xmm0
    movss xmm0, dword ptr [ebp - 094h]
    subss xmm0, dword ptr [ebp - 010h]
    movss xmm1, dword ptr [ebp - 090h]
    subss xmm1, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 08ch], eax
    movss xmm2, dword ptr [ebp - 08ch]
    subss xmm2, dword ptr [ebp - 8]
    xorps xmm5, xmm5
    cvtsi2ss xmm5, edi
    mulss xmm5, dword ptr [float_epsilon]
    divss xmm3, xmm5
    mulss xmm0, xmm3
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    mov eax, edx
    sub eax, ecx
    mov ecx, dword ptr [ebp - 07ch]
    xorps xmm3, xmm3
    cvtsi2ss xmm3, eax
    mulss xmm3, dword ptr [float_epsilon]
    mulss xmm0, xmm3
    addss xmm0, dword ptr [ebp - 044h]
    mulss xmm1, xmm3
    addss xmm1, dword ptr [ebp - 040h]
    mulss xmm2, xmm3
    addss xmm2, dword ptr [ebp - 03ch]
    mov dword ptr [ebp - 0a0h], edx
    movss dword ptr [ebp - 094h], xmm0
    movss dword ptr [ebp - 090h], xmm1
    movss dword ptr [ebp - 08ch], xmm2
    cmp edx, ecx
    jge short L0331
    mov eax, dword ptr [ebp + 010h]
    add eax, edx
    cmp ecx, eax
    jge short L031B
    lea eax, [ebp - 07ch]
    jmp short L0321
L031B:
    mov dword ptr [ebp - 078h], eax
    lea eax, [ebp - 078h]
L0321:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, ebx
    call angles_get_value
    mov edx, dword ptr [ebp - 0a0h]
L0331:
    mov esi, dword ptr [esi]
    mov eax, dword ptr [ebp - 09ch]
    mov dword ptr [ebp - 010h], edx
    mov dl, byte ptr [ebp - 07eh]
    mov dword ptr [ebp - 014h], esi
    test dl, dl
    je short L0375
    movd xmm1, dword ptr [eax]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, esi
    mulsd xmm0, qword ptr [double_third_b]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_b]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 078h], ecx
    lea ecx, [ebp - 078h]
    jmp short L0377
L0375:
    mov ecx, eax
L0377:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 0ch], ecx
    test dl, dl
    jne short L03AC
    mov ecx, dword ptr [ebp - 098h]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 078h], eax
    lea eax, [ebp - 078h]
L03AC:
    movss xmm0, dword ptr [ebp - 044h]
    mov ecx, dword ptr [eax]
    movss dword ptr [ebp - 074h], xmm0
    movss xmm0, dword ptr [ebp - 040h]
    movss dword ptr [ebp - 070h], xmm0
    movss xmm0, dword ptr [ebp - 03ch]
    movss dword ptr [ebp - 06ch], xmm0
    movss xmm0, dword ptr [ebp - 094h]
    movss dword ptr [ebp - 068h], xmm0
    movss xmm0, dword ptr [ebp - 090h]
    movss dword ptr [ebp - 064h], xmm0
    movss xmm0, dword ptr [ebp - 08ch]
    movss dword ptr [ebp - 060h], xmm0
    movss xmm0, dword ptr [ebp - 038h]
    movss dword ptr [ebp - 05ch], xmm0
    movss xmm0, dword ptr [ebp - 034h]
    movss dword ptr [ebp - 058h], xmm0
    movss xmm0, dword ptr [ebp - 030h]
    mov dword ptr [ebp - 8], ecx
    movss dword ptr [ebp - 054h], xmm0
    lea eax, [ebp - 038h]
    test dl, dl
    jne short L043F
    movss xmm0, dword ptr [float_half]
    push 7
    lea edx, [ebp - 02ch]
    push edx
    push eax
    push ecx
    lea ecx, [ebp - 0dch]
    movss dword ptr [esp], xmm0
    push ecx
    call interpolate_angles
    add esp, 014h
L043F:
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 050h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 04ch], xmm0
    movss xmm0, dword ptr [eax + 8]
    lea edx, [ebp - 0cch]
    push edx
    lea eax, [ebp - 0b8h]
    push eax
    mov eax, dword ptr [ebp + 010h]
    lea ecx, [ebp - 074h]
    push ecx
    lea edx, [ebp - 014h]
    push edx
    push eax
    movss dword ptr [ebp - 048h], xmm0
    call angles_bezier_sample
    mov edi, dword ptr [ebp - 0b8h]
    mov esi, dword ptr [ebp - 0ach]
    add esp, 014h
    jmp short L04BD
L048C:
    mov esi, 1
    mov dword ptr [ebp - 0ach], esi
    mov dword ptr [ebp - 0a8h], edi
    test edi, edi
    je short L04A3
    mov dword ptr [edi], eax
L04A3:
    cmp byte ptr [ebp - 07dh], 0
    lea eax, [ebp - 02ch]
    jne short L04AF
    lea eax, [ebp - 044h]
L04AF:
    push eax
    push 0
    lea ecx, [ebp - 0cch]
    call angles_vector_insert
L04BD:
    mov ecx, dword ptr [ebp - 084h]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [ebp - 098h]
    cmp eax, dword ptr [edx]
    jle near ptr L07B3
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 010h]
    lea edx, [ecx - 1]
    inc eax
    mov dword ptr [ebp - 0a0h], ecx
    mov dword ptr [ebp - 078h], eax
    cmp eax, edx
    jl short L04ED
    mov dword ptr [ebp - 078h], edx
L04ED:
    lea eax, [ebp - 078h]
    mov edi, dword ptr [eax]
    push ecx
    mov ecx, ebx
    call angles_get_value
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    push edi
    mov ecx, ebx
    movq qword ptr [ebp - 094h], xmm0
    mov dword ptr [ebp - 08ch], eax
    call angles_get_value
    mov ecx, dword ptr [ebp - 084h]
    mov edx, dword ptr [ebp - 098h]
    mov ecx, dword ptr [ecx]
    movd xmm1, dword ptr [edx]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, ecx
    mulsd xmm0, qword ptr [double_twothirds_a]
    mov edx, ecx
    sub edx, dword ptr [ebp - 088h]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    mov esi, eax
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 07ch], eax
    cmp eax, edx
    jle short L0562
    lea edx, [ebp - 07ch]
    jmp short L0568
L0562:
    mov dword ptr [ebp - 078h], edx
    lea edx, [ebp - 078h]
L0568:
    movq xmm0, qword ptr [esi]
    mov esi, dword ptr [esi + 8]
    sub edi, dword ptr [ebp - 0a0h]
    mov edx, dword ptr [edx]
    movss xmm3, dword ptr [float_one]
    movq qword ptr [ebp - 010h], xmm0
    movss xmm0, dword ptr [ebp - 010h]
    subss xmm0, dword ptr [ebp - 094h]
    movss xmm1, dword ptr [ebp - 0ch]
    subss xmm1, dword ptr [ebp - 090h]
    mov dword ptr [ebp - 8], esi
    movss xmm2, dword ptr [ebp - 8]
    subss xmm2, dword ptr [ebp - 08ch]
    xorps xmm5, xmm5
    cvtsi2ss xmm5, edi
    mulss xmm5, dword ptr [float_epsilon]
    divss xmm3, xmm5
    mulss xmm0, xmm3
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    mov esi, edx
    sub esi, ecx
    xorps xmm3, xmm3
    cvtsi2ss xmm3, esi
    mulss xmm3, dword ptr [float_epsilon]
    mulss xmm0, xmm3
    addss xmm0, dword ptr [ebp - 020h]
    mulss xmm1, xmm3
    addss xmm1, dword ptr [ebp - 01ch]
    mulss xmm2, xmm3
    addss xmm2, dword ptr [ebp - 018h]
    mov dword ptr [ebp - 088h], edx
    movss dword ptr [ebp - 094h], xmm0
    movss dword ptr [ebp - 090h], xmm1
    movss dword ptr [ebp - 08ch], xmm2
    cmp edx, eax
    jle short L063F
    sub edx, dword ptr [ebp + 010h]
    cmp eax, edx
    jle short L0629
    lea eax, [ebp - 07ch]
    jmp short L062F
L0629:
    mov dword ptr [ebp - 078h], edx
    lea eax, [ebp - 078h]
L062F:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, ebx
    call angles_get_value
    mov edx, dword ptr [ebp - 088h]
L063F:
    mov cl, byte ptr [ebp - 07dh]
    mov edi, dword ptr [ebp - 098h]
    test cl, cl
    je short L0650
    mov esi, edi
    jmp short L0682
L0650:
    mov eax, dword ptr [ebp - 098h]
    movd xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 09ch]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 078h], eax
    lea esi, [ebp - 078h]
L0682:
    mov eax, dword ptr [esi]
    mov dword ptr [ebp - 014h], eax
    test cl, cl
    je short L06C1
    mov eax, dword ptr [ebp - 084h]
    movd xmm0, dword ptr [eax]
    movd xmm1, dword ptr [edi]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 078h], eax
    lea eax, [ebp - 078h]
    jmp short L06C3
L06C1:
    mov eax, edi
L06C3:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 0ch], edx
    mov edx, dword ptr [ebp - 084h]
    mov dword ptr [ebp - 010h], eax
    mov eax, dword ptr [edx]
    mov dword ptr [ebp - 8], eax
    test cl, cl
    je short L06DF
    lea eax, [ebp - 02ch]
    jmp short L0706
L06DF:
    movss xmm0, dword ptr [float_half]
    push 7
    lea ecx, [ebp - 02ch]
    push ecx
    lea edx, [ebp - 038h]
    push edx
    push ecx
    lea eax, [ebp - 0dch]
    movss dword ptr [esp], xmm0
    push eax
    call interpolate_angles
    add esp, 014h
L0706:
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 074h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 070h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 06ch], xmm0
    movss xmm0, dword ptr [ebp - 02ch]
    movss dword ptr [ebp - 068h], xmm0
    movss xmm0, dword ptr [ebp - 028h]
    movss dword ptr [ebp - 064h], xmm0
    movss xmm0, dword ptr [ebp - 024h]
    movss dword ptr [ebp - 060h], xmm0
    movss xmm0, dword ptr [ebp - 094h]
    movss dword ptr [ebp - 05ch], xmm0
    movss xmm0, dword ptr [ebp - 090h]
    movss dword ptr [ebp - 058h], xmm0
    movss xmm0, dword ptr [ebp - 08ch]
    lea ecx, [ebp - 0cch]
    push ecx
    lea edx, [ebp - 0b8h]
    push edx
    mov edx, dword ptr [ebp + 010h]
    movss dword ptr [ebp - 054h], xmm0
    movss xmm0, dword ptr [ebp - 020h]
    lea eax, [ebp - 074h]
    push eax
    movss dword ptr [ebp - 050h], xmm0
    movss xmm0, dword ptr [ebp - 01ch]
    lea ecx, [ebp - 014h]
    push ecx
    movss dword ptr [ebp - 04ch], xmm0
    movss xmm0, dword ptr [ebp - 018h]
    push edx
    movss dword ptr [ebp - 048h], xmm0
    call angles_bezier_sample
    mov edi, dword ptr [ebp - 0b8h]
    add esp, 014h
    jmp near ptr L0844
L07B3:
    mov eax, dword ptr [ebp - 0b4h]
    lea edx, [esi + 1]
    mov ecx, esi
    mov dword ptr [ebp - 088h], ecx
    cmp edx, eax
    jle short L07E9
    sub esi, eax
    inc esi
    push esi
    lea ecx, [ebp - 0b8h]
    call time_vector_grow
    mov esi, dword ptr [ebp - 0ach]
    mov edi, dword ptr [ebp - 0b8h]
    mov ecx, dword ptr [ebp - 088h]
L07E9:
    inc esi
    mov eax, esi
    sub eax, ecx
    dec eax
    mov dword ptr [ebp - 0ach], esi
    test eax, eax
    jle short L0814
    add eax, eax
    add eax, eax
    lea ecx, [edi + ecx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 088h]
    add esp, 0ch
L0814:
    lea ecx, [edi + ecx*4]
    test ecx, ecx
    je short L0825
    mov edx, dword ptr [ebp - 084h]
    mov eax, dword ptr [edx]
    mov dword ptr [ecx], eax
L0825:
    cmp byte ptr [ebp - 07eh], 0
    lea eax, [ebp - 038h]
    jne short L0831
    lea eax, [ebp - 020h]
L0831:
    mov ecx, dword ptr [ebp - 0c0h]
    push eax
    push ecx
    lea ecx, [ebp - 0cch]
    call angles_vector_insert
L0844:
    mov eax, dword ptr [ebp - 0a4h]
    xor esi, esi
    mov dword ptr [ebp - 0f0h], esi
    test eax, eax
    je short L0873
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    lea eax, [eax + eax*2]
    add eax, eax
    add eax, eax
    push eax
    call edx
    mov dword ptr [ebp - 0f0h], eax
L0873:
    mov ecx, dword ptr [ebp + 8]
    mov dword ptr [ebp - 07ch], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jg near ptr L0A14
    lea eax, [ecx + ecx*2]
    add eax, eax
    add eax, eax
    mov dword ptr [ebp - 084h], eax
    nop 
L0890:
    mov eax, dword ptr [ebx + 068h]
    mov eax, dword ptr [eax + ecx*4]
    mov edx, dword ptr [ebp - 0ach]
    cmp eax, dword ptr [edi]
    jle short L08AE
    cmp esi, edx
    jge short L08AE
L08A4:
    cmp eax, dword ptr [edi + esi*4]
    jle short L08AE
    inc esi
    cmp esi, edx
    jl short L08A4
L08AE:
    test esi, esi
    jle near ptr L09BE
    cmp esi, edx
    jge near ptr L09BC
    mov ecx, dword ptr [edi + esi*4]
    mov edx, dword ptr [edi + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fstp dword ptr [ebp - 078h]
    mov ecx, dword ptr [ebp - 0cch]
    lea eax, [esi + esi*2]
    lea eax, [ecx + eax*4]
    lea edx, [ebp - 0100h]
    mov dword ptr [ebp - 0a4h], eax
    push edx
    add eax, -0ch
    push eax
    call angles_to_quat
    mov ecx, dword ptr [ebp - 0a4h]
    lea eax, [ebp - 0120h]
    push eax
    push ecx
    call angles_to_quat
    movss xmm0, dword ptr [ebp - 078h]
    add esp, 020h
    lea edx, [ebp - 0140h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    lea eax, [ebp - 0120h]
    push eax
    lea ecx, [ebp - 0100h]
    push ecx
    call quat_slerp
    lea edx, [ebp - 094h]
    push edx
    lea eax, [ebp - 0140h]
    push eax
    call quat_to_angles
    mov edx, dword ptr [ebx + 098h]
    add edx, dword ptr [ebp - 084h]
    lea ecx, [ebp - 0130h]
    push ecx
    push edx
    call angles_to_quat
    lea eax, [ebp - 0110h]
    push eax
    lea ecx, [ebp - 094h]
    push ecx
    call angles_to_quat
    movss xmm0, dword ptr [ebp - 0d0h]
    add esp, 028h
    lea edx, [ebp - 0150h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    lea eax, [ebp - 0110h]
    push eax
    lea ecx, [ebp - 0130h]
    push ecx
    call quat_slerp
    lea edx, [ebp - 0dch]
    push edx
    lea eax, [ebp - 0150h]
    push eax
    call quat_to_angles
    mov edx, dword ptr [ebp - 07ch]
    add esp, 018h
    lea ecx, [ebp - 0dch]
    push ecx
    push edx
    jmp short L09F2
L09BC:
    test esi, esi
L09BE:
    jne short L0A00
    cmp eax, dword ptr [edi]
    jne short L0A00
    cmp dword ptr [ebp + 01ch], 0
    jne short L09D8
    mov eax, dword ptr [ebx + 098h]
    add eax, dword ptr [ebp - 084h]
    jmp short L09DE
L09D8:
    mov eax, dword ptr [ebp - 0cch]
L09DE:
    movq xmm0, qword ptr [eax]
    lea edx, [ebp - 010h]
    movq qword ptr [ebp - 010h], xmm0
    mov eax, dword ptr [eax + 8]
    push edx
    mov dword ptr [ebp - 8], eax
    push ecx
L09F2:
    lea ecx, [ebx + 098h]
    call angles_array_set
    mov ecx, dword ptr [ebp - 07ch]
L0A00:
    add dword ptr [ebp - 084h], 0ch
    inc ecx
    mov dword ptr [ebp - 07ch], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jle near ptr L0890
L0A14:
    mov eax, dword ptr [ebp - 0f0h]
    test eax, eax
    je short L0A2E
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L0A2E:
    cmp dword ptr [ebp - 0c4h], 0
    jl short L0A51
    mov eax, dword ptr [ebp - 0cch]
    test eax, eax
    je short L0A51
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L0A51:
    cmp dword ptr [ebp - 0b0h], 0
    jl short L0A6E
    test edi, edi
    je short L0A6E
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 014h]
    push edi
    call eax
L0A6E:
    pop edi
L0A6F:
    mov ecx, dword ptr [ebp - 4]
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
qangle_round_filter ENDP
END
