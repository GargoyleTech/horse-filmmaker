; Float log operation; see paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN time_vector_grow:NEAR
EXTERN float_swap_array:NEAR
EXTERN float_scaled_tangent:NEAR
EXTERN float_get_key_value:NEAR
EXTERN float_insert_multiple:NEAR
EXTERN float_get_value:NEAR
EXTERN float_bezier_sample:NEAR
EXTERN float_set_all_keys:NEAR
EXTERN integer_insert_multiple:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_scale:NEAR
EXTERN time_fraction:NEAR
EXTERN check_cookie:NEAR
EXTERN time_vector_destroy:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_half:DWORD
EXTERN double_half:DWORD
EXTERN abs_float_mask:DWORD
EXTERN float_three:DWORD
EXTERN float_epsilon:DWORD
EXTERN float_cent:DWORD
EXTERN double_third_a:DWORD
EXTERN double_twothirds_b:DWORD
EXTERN double_third_b:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN security_cookie:DWORD
.code
PUBLIC float_smooth_delete
float_smooth_delete PROC
    push ebp
    mov ebp, esp
    sub esp, 098h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    push esi
    mov esi, dword ptr [ebp + 010h]
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 094h], ecx
    mov dword ptr [ebp - 084h], eax
    test esi, esi
    je near ptr L09D7
    test ecx, ecx
    je near ptr L09D7
    cmp dword ptr [esi + 074h], 2
    jl near ptr L09D7
    cmp byte ptr [edi + 044h], 0
    je short L0073
    cmp byte ptr [edi + 045h], 0
    je short L0073
    test eax, eax
    je short L0059
    mov esi, eax
L0059:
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
L0073:
    mov ecx, dword ptr [ebp + 01ch]
    lea eax, [edi + 0ch]
    mov dword ptr [ebp - 090h], eax
    mov eax, dword ptr [eax]
    push ebx
    mov ebx, dword ptr [edi]
    mov dword ptr [ebp - 044h], eax
    lea eax, [ecx + ebx]
    push eax
    mov ecx, esi
    call float_get_value
    movss xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 044h]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 034h], xmm0
    call float_get_value
    movss xmm0, dword ptr [eax]
    lea eax, [edi + 4]
    mov dword ptr [ebp - 060h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 06ch], xmm0
    call float_get_value
    movss xmm0, dword ptr [eax]
    lea eax, [edi + 8]
    mov dword ptr [ebp - 064h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 098h], xmm0
    call float_get_value
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    movss xmm0, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 020h
    movss dword ptr [ebp - 088h], xmm0
    mov dword ptr [ebp - 058h], 8
    mov dword ptr [ebp - 054h], 0
    call eax
    xor ecx, ecx
    mov dword ptr [ebp - 050h], ecx
    mov dword ptr [ebp - 078h], ecx
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov dword ptr [ebp - 05ch], eax
    mov dword ptr [ebp - 04ch], eax
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 07ch], 8
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 02ch]
    mov dword ptr [ebp - 08ch], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 08ch]
    mov dword ptr [ebp - 080h], eax
    mov dword ptr [ebp - 074h], 0
    mov dword ptr [ebp - 070h], eax
    call time_scale
    mov eax, dword ptr [ebp - 060h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [edi]
    jle near ptr L045C
    cmp byte ptr [edi + 044h], 0
    jne near ptr L045C
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [edx + ebx - 1]
    lea ecx, [ebx + 2]
    mov dword ptr [ebp - 030h], eax
    cmp eax, ecx
    jg short L0193
    mov dword ptr [ebp - 030h], ecx
L0193:
    mov ecx, dword ptr [ebp + 01ch]
    lea eax, [ebp - 030h]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ecx + ebx + 1]
    push eax
    mov ecx, esi
    call float_get_value
    movss xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 03ch]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 048h], xmm0
    call float_get_value
    mov ecx, dword ptr [ebp - 060h]
    movss xmm0, dword ptr [eax]
    movd xmm1, dword ptr [ecx]
    movd xmm2, dword ptr [edi]
    mov eax, dword ptr [ebp - 08ch]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    cvtdq2pd xmm2, xmm2
    mulsd xmm2, qword ptr [double_twothirds_a]
    addsd xmm1, xmm2
    cvttsd2si ecx, xmm1
    add eax, ebx
    movss dword ptr [ebp - 040h], xmm0
    mov dword ptr [ebp - 068h], ecx
    cmp ecx, eax
    jge short L0209
    lea eax, [ebp - 068h]
    jmp short L020F
L0209:
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
L020F:
    mov eax, dword ptr [eax]
    push eax
    mov dword ptr [ebp - 038h], eax
    mov eax, dword ptr [ebp - 03ch]
    push eax
    lea eax, [ebx + 1]
    push eax
    push ebx
    sub esp, 0ch
    movss dword ptr [esp + 8], xmm0
    movss xmm0, dword ptr [ebp - 048h]
    movss dword ptr [esp + 4], xmm0
    movss xmm0, dword ptr [ebp - 034h]
    movss dword ptr [esp], xmm0
    call float_scaled_tangent
    fstp dword ptr [ebp - 030h]
    mov ecx, dword ptr [ebp - 068h]
    movss xmm3, dword ptr [ebp - 034h]
    add esp, 01ch
    cmp dword ptr [ebp - 038h], ecx
    jge near ptr L032F
    mov eax, dword ptr [ebp - 03ch]
    movss xmm0, dword ptr [ebp - 040h]
    subss xmm0, dword ptr [ebp - 048h]
    lea ecx, [ebx + 1]
    sub eax, ecx
    xorps xmm1, xmm1
    cvtsi2ss xmm1, eax
    mulss xmm1, dword ptr [float_epsilon]
    divss xmm0, xmm1
    movss dword ptr [ebp - 048h], xmm0
L0282:
    mov eax, dword ptr [ebp - 038h]
    add eax, dword ptr [edi + 018h]
    cmp dword ptr [ebp - 068h], eax
    jge short L0292
    lea eax, [ebp - 068h]
    jmp short L0298
L0292:
    mov dword ptr [ebp - 040h], eax
    lea eax, [ebp - 040h]
L0298:
    mov eax, dword ptr [eax]
    mov ecx, eax
    xorps xmm0, xmm0
    sub ecx, ebx
    cvtsi2ss xmm0, ecx
    mulss xmm0, dword ptr [float_epsilon]
    mulss xmm0, dword ptr [ebp - 048h]
    mov dword ptr [ebp - 02ch], eax
    add eax, dword ptr [ebp + 01ch]
    addss xmm0, xmm3
    push eax
    mov ecx, esi
    movss dword ptr [ebp - 03ch], xmm0
    call float_get_value
    movss xmm1, dword ptr [eax]
    movss xmm3, dword ptr [ebp - 034h]
    movss xmm4, dword ptr [abs_float_mask]
    movss xmm2, dword ptr [float_cent]
    movaps xmm0, xmm1
    subss xmm0, xmm3
    andps xmm0, xmm4
    mulss xmm0, xmm2
    comiss xmm0, xmm2
    ja short L02F8
    movaps xmm0, xmm2
L02F8:
    movss xmm2, dword ptr [ebp - 03ch]
    movaps xmm5, xmm2
    subss xmm5, xmm1
    andps xmm5, xmm4
    comiss xmm0, xmm5
    ja short L031B
    movaps xmm1, xmm2
    subss xmm1, xmm3
    andps xmm1, xmm4
    comiss xmm0, xmm1
    jbe short L032F
L031B:
    mov eax, dword ptr [ebp - 02ch]
    mov dword ptr [ebp - 038h], eax
    movss dword ptr [ebp - 030h], xmm2
    cmp eax, dword ptr [ebp - 068h]
    jl near ptr L0282
L032F:
    mov eax, dword ptr [ebp - 038h]
    mov ecx, dword ptr [ebp - 060h]
    mov dword ptr [ebp - 010h], eax
    mov al, byte ptr [edi + 045h]
    mov dword ptr [ebp - 014h], ebx
    test al, al
    je short L0372
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [edi]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_b]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_b]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 02ch], edx
    lea edx, [ebp - 02ch]
    jmp short L0374
L0372:
    mov edx, ecx
L0374:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 0ch], edx
    test al, al
    jne short L03A6
    movd xmm0, dword ptr [ecx]
    mov ecx, dword ptr [ebp - 064h]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 02ch], edx
    lea ecx, [ebp - 02ch]
L03A6:
    movss xmm0, dword ptr [ebp - 030h]
    mov ecx, dword ptr [ecx]
    movss dword ptr [ebp - 024h], xmm0
    movss xmm0, dword ptr [ebp - 098h]
    mov dword ptr [ebp - 8], ecx
    movss dword ptr [ebp - 028h], xmm3
    movss dword ptr [ebp - 020h], xmm0
    test al, al
    je short L03D2
    movss dword ptr [ebp - 01ch], xmm0
    jmp short L03EB
L03D2:
    movss xmm1, dword ptr [ebp - 088h]
    addss xmm1, xmm0
    mulss xmm1, dword ptr [float_half]
    movss dword ptr [ebp - 01ch], xmm1
L03EB:
    cmp byte ptr [ebp + 020h], 0
    jne short L0415
    lea eax, [ebp - 080h]
    push eax
    lea ecx, [ebp - 05ch]
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea edx, [ebp - 028h]
    push edx
    lea eax, [ebp - 014h]
    push eax
    push ecx
    call float_bezier_sample
    mov ebx, dword ptr [ebp - 074h]
    add esp, 014h
    jmp near ptr L0494
L0415:
    mov eax, dword ptr [ebp - 05ch]
    mov dword ptr [ebp - 050h], 4
    mov dword ptr [ebp - 04ch], eax
    test eax, eax
    je short L0428
    mov dword ptr [eax], ebx
L0428:
    lea ebx, [eax + 4]
    test ebx, ebx
    je short L0434
    mov edx, dword ptr [ebp - 038h]
    mov dword ptr [ebx], edx
L0434:
    lea ebx, [eax + 8]
    test ebx, ebx
    je short L0440
    mov edx, dword ptr [ebp - 0ch]
    mov dword ptr [ebx], edx
L0440:
    add eax, 0ch
    je short L0447
    mov dword ptr [eax], ecx
L0447:
    lea eax, [ebp - 028h]
    push eax
    push 4
    push 0
    lea ecx, [ebp - 080h]
    call float_insert_multiple
    mov ebx, dword ptr [ebp - 074h]
    jmp short L0494
L045C:
    mov eax, dword ptr [ebp - 05ch]
    mov dword ptr [ebp - 050h], 1
    mov dword ptr [ebp - 04ch], eax
    test eax, eax
    je short L046F
    mov dword ptr [eax], ebx
L046F:
    cmp byte ptr [edi + 044h], 0
    lea eax, [ebp - 088h]
    jne short L047E
    lea eax, [ebp - 034h]
L047E:
    mov ecx, dword ptr [ebp - 080h]
    mov ebx, 1
    mov dword ptr [ebp - 074h], ebx
    mov dword ptr [ebp - 070h], ecx
    test ecx, ecx
    je short L0494
    fld dword ptr [eax]
    fstp dword ptr [ecx]
L0494:
    mov ecx, dword ptr [ebp - 090h]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 064h]
    cmp edx, dword ptr [eax]
    jle near ptr L07DD
    cmp byte ptr [edi + 045h], 0
    jne near ptr L07DD
    mov eax, dword ptr [ebp - 044h]
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 03ch], ecx
    inc eax
    dec ecx
    mov dword ptr [ebp - 02ch], eax
    cmp eax, ecx
    jl short L04C9
    mov dword ptr [ebp - 02ch], ecx
L04C9:
    lea eax, [ebp - 02ch]
    mov ebx, dword ptr [eax]
    mov eax, dword ptr [ebp - 03ch]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, esi
    push eax
    call float_get_value
    movss xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    add eax, ebx
    push eax
    mov ecx, esi
    movss dword ptr [ebp - 030h], xmm0
    call float_get_value
    mov edx, dword ptr [ebp - 064h]
    movd xmm2, dword ptr [edx]
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [ebp - 090h]
    mov edx, dword ptr [ebp - 044h]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    mov eax, edx
    sub eax, dword ptr [ebp - 08ch]
    cvtdq2pd xmm2, xmm2
    mulsd xmm2, qword ptr [double_third_a]
    addsd xmm1, xmm2
    cvttsd2si ecx, xmm1
    movss dword ptr [ebp - 040h], xmm0
    mov dword ptr [ebp - 034h], ecx
    cmp ecx, eax
    jle short L0543
    lea eax, [ebp - 034h]
    jmp short L0549
L0543:
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebp - 02ch]
L0549:
    mov eax, dword ptr [eax]
    push eax
    mov dword ptr [ebp - 038h], eax
    mov eax, dword ptr [ebp - 03ch]
    push ebx
    push eax
    push edx
    sub esp, 0ch
    movss dword ptr [esp + 8], xmm0
    movss xmm0, dword ptr [ebp - 030h]
    movss dword ptr [esp + 4], xmm0
    movss xmm0, dword ptr [ebp - 06ch]
    movss dword ptr [esp], xmm0
    call float_scaled_tangent
    fstp dword ptr [ebp - 048h]
    mov ecx, dword ptr [ebp - 034h]
    movss xmm3, dword ptr [ebp - 06ch]
    add esp, 01ch
    cmp dword ptr [ebp - 038h], ecx
    jle near ptr L065E
    sub ebx, dword ptr [ebp - 03ch]
    movss xmm0, dword ptr [ebp - 040h]
    subss xmm0, dword ptr [ebp - 030h]
    xorps xmm1, xmm1
    cvtsi2ss xmm1, ebx
    mulss xmm1, dword ptr [float_epsilon]
    divss xmm0, xmm1
    movss dword ptr [ebp - 040h], xmm0
L05B4:
    mov eax, dword ptr [ebp - 038h]
    sub eax, dword ptr [edi + 018h]
    cmp dword ptr [ebp - 034h], eax
    jle short L05C4
    lea eax, [ebp - 034h]
    jmp short L05CA
L05C4:
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebp - 02ch]
L05CA:
    mov ebx, dword ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    mov edx, ebx
    sub edx, dword ptr [ebp - 044h]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    mulss xmm0, dword ptr [float_epsilon]
    mulss xmm0, dword ptr [ebp - 040h]
    add eax, ebx
    addss xmm0, xmm3
    push eax
    mov ecx, esi
    movss dword ptr [ebp - 030h], xmm0
    call float_get_value
    movss xmm1, dword ptr [eax]
    movss xmm3, dword ptr [ebp - 06ch]
    movss xmm4, dword ptr [abs_float_mask]
    movss xmm2, dword ptr [float_cent]
    movaps xmm0, xmm1
    subss xmm0, xmm3
    andps xmm0, xmm4
    mulss xmm0, xmm2
    comiss xmm0, xmm2
    ja short L062A
    movaps xmm0, xmm2
L062A:
    movss xmm2, dword ptr [ebp - 030h]
    movaps xmm5, xmm2
    subss xmm5, xmm1
    andps xmm5, xmm4
    comiss xmm0, xmm5
    ja short L064D
    movaps xmm1, xmm2
    subss xmm1, xmm3
    andps xmm1, xmm4
    comiss xmm0, xmm1
    jbe short L065E
L064D:
    mov dword ptr [ebp - 038h], ebx
    movss dword ptr [ebp - 048h], xmm2
    cmp ebx, dword ptr [ebp - 034h]
    jg near ptr L05B4
L065E:
    mov cl, byte ptr [edi + 044h]
    mov eax, dword ptr [ebp - 064h]
    test cl, cl
    je short L066C
    mov edx, eax
    jmp short L0695
L066C:
    mov edx, dword ptr [ebp - 060h]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 02ch], edx
    lea edx, [ebp - 02ch]
L0695:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 028h], edx
    test cl, cl
    je short L06D2
    mov edx, dword ptr [ebp - 090h]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebp - 02ch]
L06D2:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 038h]
    movss xmm0, dword ptr [ebp - 088h]
    mov dword ptr [ebp - 024h], edx
    mov edx, dword ptr [ebp - 044h]
    mov dword ptr [ebp - 020h], eax
    mov dword ptr [ebp - 01ch], edx
    test cl, cl
    je short L06F6
    movss dword ptr [ebp - 014h], xmm0
    jmp short L070E
L06F6:
    movaps xmm1, xmm0
    addss xmm1, dword ptr [ebp - 098h]
    mulss xmm1, dword ptr [float_half]
    movss dword ptr [ebp - 014h], xmm1
L070E:
    cmp byte ptr [ebp + 020h], 0
    movss dword ptr [ebp - 010h], xmm0
    movss xmm0, dword ptr [ebp - 048h]
    movss dword ptr [ebp - 0ch], xmm0
    movss dword ptr [ebp - 8], xmm3
    jne short L0749
    lea eax, [ebp - 080h]
    push eax
    lea ecx, [ebp - 05ch]
    push ecx
    mov ecx, dword ptr [ebp + 0ch]
    lea edx, [ebp - 014h]
    push edx
    lea eax, [ebp - 028h]
    push eax
    push ecx
    call float_bezier_sample
    add esp, 014h
    jmp near ptr L0893
L0749:
    mov eax, dword ptr [ebp - 050h]
    mov ecx, dword ptr [ebp - 058h]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short L0769
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 05ch]
    call time_vector_grow
    mov eax, dword ptr [ebp - 050h]
L0769:
    mov esi, dword ptr [ebp - 05ch]
    add eax, 4
    mov dword ptr [ebp - 050h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 04ch], esi
    test eax, eax
    jle short L0796
    lea edx, [eax*4]
    push edx
    lea eax, [esi + edi*4]
    push eax
    lea ecx, [esi + ebx*4]
    push ecx
    call vector_memmove
    add esp, 0ch
L0796:
    lea eax, [esi + edi*4]
    test eax, eax
    je short L07A2
    mov edx, dword ptr [ebp - 028h]
    mov dword ptr [eax], edx
L07A2:
    add eax, 4
    je short L07AC
    mov ecx, dword ptr [ebp - 024h]
    mov dword ptr [eax], ecx
L07AC:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short L07B9
    mov edx, dword ptr [ebp - 038h]
    mov dword ptr [eax], edx
L07B9:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je short L07C6
    mov ecx, dword ptr [ebp - 044h]
    mov dword ptr [eax], ecx
L07C6:
    mov eax, dword ptr [ebp - 074h]
    lea edx, [ebp - 014h]
    push edx
    push 4
    push eax
    lea ecx, [ebp - 080h]
    call float_insert_multiple
    jmp near ptr L0893
L07DD:
    mov esi, dword ptr [ebp - 050h]
    lea ecx, [esi + 1]
    cmp ecx, dword ptr [ebp - 058h]
    jle short L07F7
    mov edx, esi
    sub edx, dword ptr [ebp - 058h]
    lea ecx, [ebp - 05ch]
    inc edx
    push edx
    call time_vector_grow
L07F7:
    mov eax, dword ptr [ebp - 050h]
    mov ecx, dword ptr [ebp - 05ch]
    inc eax
    mov dword ptr [ebp - 050h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 04ch], ecx
    test eax, eax
    jle short L0822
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
L0822:
    mov ecx, dword ptr [ebp - 05ch]
    lea eax, [ecx + esi*4]
    test eax, eax
    je short L0831
    mov edx, dword ptr [ebp - 044h]
    mov dword ptr [eax], edx
L0831:
    cmp byte ptr [edi + 045h], 0
    lea edi, [ebp - 098h]
    jne short L0840
    lea edi, [ebp - 06ch]
L0840:
    lea eax, [ebx + 1]
    mov esi, ebx
    cmp eax, dword ptr [ebp - 07ch]
    jle short L085A
    sub ebx, dword ptr [ebp - 07ch]
    lea ecx, [ebp - 080h]
    inc ebx
    push ebx
    call time_vector_grow
    mov ebx, dword ptr [ebp - 074h]
L085A:
    mov ecx, dword ptr [ebp - 080h]
    inc ebx
    mov dword ptr [ebp - 074h], ebx
    sub ebx, esi
    dec ebx
    mov dword ptr [ebp - 070h], ecx
    test ebx, ebx
    jle short L0885
    mov edx, ecx
    lea ecx, [ebx*4]
    lea eax, [edx + esi*4]
    push ecx
    push eax
    add eax, 4
    push eax
    call vector_memmove
    add esp, 0ch
L0885:
    mov edx, dword ptr [ebp - 080h]
    lea eax, [edx + esi*4]
    test eax, eax
    je short L0893
    fld dword ptr [edi]
    fstp dword ptr [eax]
L0893:
    cmp dword ptr [ebp - 084h], 0
    je near ptr L09B3
    cmp byte ptr [ebp + 020h], 0
    jne near ptr L09B3
    mov eax, dword ptr [ebp - 084h]
    mov ecx, dword ptr [ebp - 094h]
    mov ebx, dword ptr [eax + 074h]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 038h]
    mov dword ptr [ebp - 040h], ebx
    xor esi, esi
    call eax
    cmp dword ptr [ebp - 050h], esi
    jle near ptr L09C6
    push ebx
    push esi
    lea ecx, [ebp - 018h]
    mov dword ptr [ebp - 018h], esi
    mov dword ptr [ebp - 014h], esi
    mov dword ptr [ebp - 010h], esi
    mov dword ptr [ebp - 8], esi
    mov dword ptr [ebp - 0ch], esi
    call integer_insert_multiple
    xor edi, edi
    cmp ebx, esi
    jle near ptr L0994
    mov ebx, dword ptr [ebp - 05ch]
    mov edx, dword ptr [ebp - 050h]
    jmp short L0900
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; alignment no-op
L0900:
    mov ecx, dword ptr [ebp - 084h]
    mov eax, dword ptr [ecx + 068h]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L0920
    cmp esi, edx
    jge short L0920
L0916:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L0920
    inc esi
    cmp esi, edx
    jl short L0916
L0920:
    test esi, esi
    jle short L0958
    cmp esi, edx
    jge short L0956
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fld1 
    mov eax, dword ptr [ebp - 080h]
    fsub st(0), st(1)
    add esp, 010h
    fmul dword ptr [eax + esi*4 - 4]
    fld dword ptr [eax + esi*4]
    mov eax, dword ptr [ebp - 018h]
    fmulp st(2), st(0)
    faddp st(1), st(0)
    fstp dword ptr [eax + edi*4]
    jmp short L0987
L0956:
    test esi, esi
L0958:
    jne short L096B
    cmp eax, ecx
    jne short L096B
    mov ecx, dword ptr [ebp - 080h]
    fld dword ptr [ecx]
    mov eax, dword ptr [ebp - 018h]
    fstp dword ptr [eax + edi*4]
    jmp short L098A
L096B:
    mov ecx, dword ptr [ebp - 018h]
    lea edx, [ecx + edi*4]
    mov ecx, dword ptr [ebp - 084h]
    push edi
    mov dword ptr [ebp - 02ch], edx
    call float_get_key_value
    fld dword ptr [eax]
    mov eax, dword ptr [ebp - 02ch]
    fstp dword ptr [eax]
L0987:
    mov edx, dword ptr [ebp - 050h]
L098A:
    inc edi
    cmp edi, dword ptr [ebp - 040h]
    jl near ptr L0900
L0994:
    lea ecx, [ebp - 018h]
    push ecx
    mov ecx, dword ptr [ebp - 094h]
    add ecx, 098h
    call float_swap_array
    lea ecx, [ebp - 018h]
    call time_vector_destroy
    jmp short L09C6
L09B3:
    mov ecx, dword ptr [ebp - 094h]
    lea edx, [ebp - 080h]
    push edx
    lea eax, [ebp - 05ch]
    push eax
    call float_set_all_keys
L09C6:
    lea ecx, [ebp - 080h]
    call time_vector_destroy
    lea ecx, [ebp - 05ch]
    call time_vector_destroy
    pop ebx
L09D7:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
float_smooth_delete ENDP
END
