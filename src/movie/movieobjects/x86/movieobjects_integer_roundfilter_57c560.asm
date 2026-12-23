; Integer log layer BlendTowardsRoundFilter.
 .686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN integer_get_value:NEAR
EXTERN time_scale:NEAR
EXTERN integer_bezier_sample:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_fraction:NEAR
EXTERN integer_set:NEAR
EXTERN check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_three:DWORD
EXTERN double_approx_one_third:DWORD
EXTERN double_approx_two_thirds:DWORD
EXTERN float_negative_tick_seconds:DWORD
EXTERN float_tick_seconds:DWORD
EXTERN double_approx_two_thirds_high:DWORD
EXTERN double_approx_one_third_low:DWORD
EXTERN double_half:DWORD
.code
PUBLIC integer_round_filter
integer_round_filter PROC
    push ebp
    mov ebp, esp
    sub esp, 08ch
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    sub eax, dword ptr [ebp + 8]
    push esi
    mov esi, dword ptr [ebp + 014h]
    inc eax
    push edi
    mov edi, ecx
    mov dword ptr [ebp - 074h], eax
    cmp eax, 2
    jle near ptr L0057cc25
    cmp dword ptr [esi], 080000001h
    push ebx
    sete al
    cmp dword ptr [esi + 0ch], 07fffffffh
    lea ebx, [esi + 0ch]
    sete cl
    mov byte ptr [ebp - 04dh], al
    mov dword ptr [ebp - 04ch], ebx
    mov byte ptr [ebp - 045h], cl
    test al, al
    je short L0057c5b9
    test cl, cl
    jne near ptr L0057cc24
L0057c5b9:
    mov eax, dword ptr [esi]
    push eax
    mov ecx, edi
    call integer_get_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [esi + 4]
    lea eax, [esi + 4]
    mov dword ptr [ebp - 014h], ecx
    push edx
    mov ecx, edi
    mov dword ptr [ebp - 058h], eax
    call integer_get_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [esi + 8]
    mov dword ptr [ebp - 010h], eax
    lea eax, [esi + 8]
    push ecx
    mov ecx, edi
    mov dword ptr [ebp - 054h], eax
    call integer_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebx]
    push eax
    mov ecx, edi
    mov dword ptr [ebp - 0ch], edx
    call integer_get_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 8], ecx
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 068h], 8
    mov dword ptr [ebp - 064h], 0
    call edx
    mov ebx, eax
    xor eax, eax
    mov dword ptr [ebp - 060h], eax
    mov dword ptr [ebp - 084h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 06ch], ebx
    mov dword ptr [ebp - 05ch], ebx
    mov dword ptr [ebp - 088h], 8
    call eax
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 03ch]
    mov dword ptr [ebp - 044h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 044h]
    mov dword ptr [ebp - 08ch], eax
    mov dword ptr [ebp - 080h], 0
    mov dword ptr [ebp - 07ch], eax
    call time_scale
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 058h]
    cmp dword ptr [ecx], eax
    jle near ptr L0057c834
    mov edx, dword ptr [ebp + 010h]
    lea ecx, [eax + 1]
    lea eax, [eax + edx*1 - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 03ch], ecx
    mov dword ptr [ebp - 040h], eax
    cmp eax, edx
    jg short L0057c6a6
    mov dword ptr [ebp - 040h], edx
L0057c6a6:
    lea eax, [ebp - 040h]
    mov ebx, dword ptr [eax]
    push ecx
    mov ecx, edi
    call integer_get_value
    mov eax, dword ptr [eax]
    push ebx
    mov ecx, edi
    mov dword ptr [ebp - 078h], eax
    call integer_get_value
    mov edx, dword ptr [ebp - 058h]
    movd xmm0, dword ptr [edx]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [esi]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_approx_one_third]
    cvtsi2sd xmm1, eax
    mulsd xmm1, qword ptr [double_approx_two_thirds]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 040h], edx
    mov edx, dword ptr [ebp - 044h]
    add edx, eax
    cmp dword ptr [ebp - 040h], edx
    jge short L0057c700
    lea edx, [ebp - 040h]
    jmp short L0057c706
L0057c700:
    mov dword ptr [ebp - 070h], edx
    lea edx, [ebp - 070h]
L0057c706:
    sub ecx, dword ptr [ebp - 078h]
    sub ebx, dword ptr [ebp - 03ch]
    mov edx, dword ptr [edx]
    xorps xmm1, xmm1
    cvtsi2ss xmm1, ebx
    mulss xmm1, dword ptr [float_negative_tick_seconds]
    mov ebx, dword ptr [ebp - 014h]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    divss xmm0, xmm1
    cvttss2si ecx, xmm0
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mov ecx, edx
    sub ecx, eax
    xorps xmm1, xmm1
    cvtsi2ss xmm1, ecx
    mulss xmm1, dword ptr [float_tick_seconds]
    mulss xmm0, xmm1
    cvttss2si eax, xmm0
    sub ebx, eax
    mov eax, dword ptr [ebp - 040h]
    mov dword ptr [ebp - 070h], edx
    cmp edx, eax
    jge short L0057c77e
    mov ecx, dword ptr [ebp + 010h]
    add ecx, edx
    cmp eax, ecx
    jge short L0057c76b
    lea eax, [ebp - 040h]
    jmp short L0057c771
L0057c76b:
    mov dword ptr [ebp - 03ch], ecx
    lea eax, [ebp - 03ch]
L0057c771:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, edi
    call integer_get_value
    mov edx, dword ptr [ebp - 070h]
L0057c77e:
    mov esi, dword ptr [esi]
    mov eax, dword ptr [ebp - 058h]
    mov dword ptr [ebp - 020h], edx
    mov dl, byte ptr [ebp - 045h]
    mov dword ptr [ebp - 024h], esi
    test dl, dl
    je short L0057c7bf
    movd xmm0, dword ptr [eax]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_approx_two_thirds_high]
    cvtsi2sd xmm1, esi
    mulsd xmm1, qword ptr [double_approx_one_third_low]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 03ch], ecx
    lea ecx, [ebp - 03ch]
    jmp short L0057c7c1
L0057c7bf:
    mov ecx, eax
L0057c7c1:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 01ch], ecx
    test dl, dl
    jne short L0057c7f3
    movd xmm0, dword ptr [eax]
    mov edx, dword ptr [ebp - 054h]
    movd xmm1, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L0057c7f3:
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 010h]
    mov edx, dword ptr [ebp - 014h]
    mov dword ptr [ebp - 030h], eax
    mov dword ptr [ebp - 02ch], eax
    mov dword ptr [ebp - 018h], ecx
    lea eax, [ebp - 08ch]
    push eax
    lea ecx, [ebp - 06ch]
    push ecx
    mov ecx, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 038h], edx
    lea edx, [ebp - 038h]
    push edx
    lea eax, [ebp - 024h]
    push eax
    push ecx
    mov dword ptr [ebp - 034h], ebx
    call integer_bezier_sample
    mov ebx, dword ptr [ebp - 06ch]
    mov esi, dword ptr [ebp - 080h]
    mov edx, dword ptr [ebp - 060h]
    add esp, 014h
    jmp short L0057c867
L0057c834:
    mov edx, 1
    mov dword ptr [ebp - 060h], edx
    mov dword ptr [ebp - 05ch], ebx
    test ebx, ebx
    je short L0057c845
    mov dword ptr [ebx], eax
L0057c845:
    cmp byte ptr [ebp - 04dh], 0
    lea ecx, [ebp - 0ch]
    jne short L0057c851
    lea ecx, [ebp - 014h]
L0057c851:
    mov eax, dword ptr [ebp - 08ch]
    mov esi, edx
    mov dword ptr [ebp - 080h], esi
    mov dword ptr [ebp - 07ch], eax
    test eax, eax
    je short L0057c867
    mov ecx, dword ptr [ecx]
    mov dword ptr [eax], ecx
L0057c867:
    mov eax, dword ptr [ebp - 04ch]
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 054h]
    cmp eax, dword ptr [ecx]
    jle near ptr L0057ca2c
    lea esi, [eax - 1]
    sub eax, dword ptr [ebp + 010h]
    lea ecx, [esi - 1]
    inc eax
    mov dword ptr [ebp - 03ch], eax
    cmp eax, ecx
    jl short L0057c88b
    mov dword ptr [ebp - 03ch], ecx
L0057c88b:
    lea eax, [ebp - 03ch]
    mov ebx, dword ptr [eax]
    push esi
    mov ecx, edi
    call integer_get_value
    mov edx, dword ptr [eax]
    push ebx
    mov ecx, edi
    mov dword ptr [ebp - 078h], edx
    call integer_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 04ch]
    mov ecx, dword ptr [ebp - 054h]
    movd xmm1, dword ptr [ecx]
    mov eax, dword ptr [eax]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    mulsd xmm0, qword ptr [double_approx_two_thirds]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_approx_one_third]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 040h], ecx
    mov ecx, eax
    sub ecx, dword ptr [ebp - 044h]
    cmp dword ptr [ebp - 040h], ecx
    jle short L0057c8e8
    lea ecx, [ebp - 040h]
    jmp short L0057c8ee
L0057c8e8:
    mov dword ptr [ebp - 03ch], ecx
    lea ecx, [ebp - 03ch]
L0057c8ee:
    sub edx, dword ptr [ebp - 078h]
    mov ecx, dword ptr [ecx]
    sub ebx, esi
    mov esi, dword ptr [ebp - 8]
    xorps xmm1, xmm1
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    cvtsi2ss xmm1, ebx
    mulss xmm1, dword ptr [float_negative_tick_seconds]
    divss xmm0, xmm1
    mov ebx, ecx
    mov dword ptr [ebp - 03ch], ecx
    cvttss2si edx, xmm0
    sub ecx, eax
    xorps xmm1, xmm1
    xorps xmm0, xmm0
    cvtsi2ss xmm1, ecx
    mulss xmm1, dword ptr [float_tick_seconds]
    mov ecx, dword ptr [ebp - 040h]
    cvtsi2ss xmm0, edx
    mulss xmm0, xmm1
    cvttss2si edx, xmm0
    sub esi, edx
    cmp ebx, ecx
    jle short L0057c962
    mov eax, ebx
    sub eax, dword ptr [ebp + 010h]
    cmp ecx, eax
    jle short L0057c952
    lea eax, [ebp - 040h]
    jmp short L0057c958
L0057c952:
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L0057c958:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, edi
    call integer_get_value
L0057c962:
    mov dl, byte ptr [ebp - 04dh]
    test dl, dl
    je short L0057c970
    mov eax, dword ptr [ebp - 054h]
    mov ecx, eax
    jmp short L0057c99f
L0057c970:
    mov eax, dword ptr [ebp - 058h]
    mov ecx, dword ptr [ebp - 054h]
    movd xmm0, dword ptr [eax]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 03ch], eax
    mov eax, dword ptr [ebp - 054h]
    lea ecx, [ebp - 03ch]
L0057c99f:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 038h], ecx
    test dl, dl
    je short L0057c9d9
    mov ecx, dword ptr [ebp - 04ch]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_approx_one_third]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_approx_two_thirds]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 03ch], eax
    lea eax, [ebp - 03ch]
L0057c9d9:
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 04ch]
    mov dword ptr [ebp - 034h], ecx
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 030h], ebx
    mov dword ptr [ebp - 02ch], ecx
    test dl, dl
    jne short L0057c9f3
    mov eax, dword ptr [ebp - 010h]
L0057c9f3:
    mov edx, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 024h], eax
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [ebp - 020h], edx
    lea ecx, [ebp - 08ch]
    push ecx
    lea edx, [ebp - 06ch]
    push edx
    mov edx, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 018h], eax
    lea eax, [ebp - 024h]
    push eax
    lea ecx, [ebp - 038h]
    push ecx
    push edx
    mov dword ptr [ebp - 01ch], esi
    call integer_bezier_sample
    mov ebx, dword ptr [ebp - 06ch]
    add esp, 014h
    jmp near ptr L0057cafd
L0057ca2c:
    lea eax, [edx + 1]
    mov ecx, edx
    mov dword ptr [ebp - 044h], ecx
    cmp eax, dword ptr [ebp - 068h]
    jle short L0057ca4f
    sub edx, dword ptr [ebp - 068h]
    lea ecx, [ebp - 06ch]
    inc edx
    push edx
    call time_vector_grow
    mov edx, dword ptr [ebp - 060h]
    mov ebx, dword ptr [ebp - 06ch]
    mov ecx, dword ptr [ebp - 044h]
L0057ca4f:
    inc edx
    mov eax, edx
    sub eax, ecx
    dec eax
    mov dword ptr [ebp - 060h], edx
    test eax, eax
    jle short L0057ca77
    lea edx, [eax*4]
    lea ecx, [ebx + ecx*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 044h]
    add esp, 0ch
L0057ca77:
    lea ecx, [ebx + ecx*4]
    test ecx, ecx
    je short L0057ca85
    mov eax, dword ptr [ebp - 04ch]
    mov edx, dword ptr [eax]
    mov dword ptr [ecx], edx
L0057ca85:
    cmp byte ptr [ebp - 045h], 0
    je short L0057ca93
    lea eax, [ebp - 010h]
    mov dword ptr [ebp - 040h], eax
    jmp short L0057ca99
L0057ca93:
    lea ecx, [ebp - 8]
    mov dword ptr [ebp - 040h], ecx
L0057ca99:
    mov ecx, dword ptr [ebp - 088h]
    lea edx, [esi + 1]
    mov eax, esi
    mov dword ptr [ebp - 044h], eax
    cmp edx, ecx
    jle short L0057cac0
    sub esi, ecx
    inc esi
    push esi
    lea ecx, [ebp - 08ch]
    call time_vector_grow
    mov esi, dword ptr [ebp - 080h]
    mov eax, dword ptr [ebp - 044h]
L0057cac0:
    inc esi
    sub esi, eax
    dec esi
    test esi, esi
    jle short L0057cae9
    mov ecx, dword ptr [ebp - 08ch]
    lea edx, [esi*4]
    lea eax, [ecx + eax*4]
    push edx
    push eax
    add eax, 4
    push eax
    call vector_memmove
    mov eax, dword ptr [ebp - 044h]
    add esp, 0ch
L0057cae9:
    mov ecx, dword ptr [ebp - 08ch]
    lea eax, [ecx + eax*4]
    test eax, eax
    je short L0057cafd
    mov edx, dword ptr [ebp - 040h]
    mov ecx, dword ptr [edx]
    mov dword ptr [eax], ecx
L0057cafd:
    mov eax, dword ptr [ebp - 074h]
    xor esi, esi
    mov dword ptr [ebp - 028h], esi
    test eax, eax
    je short L0057cb20
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    add eax, eax
    add eax, eax
    push eax
    call edx
    mov dword ptr [ebp - 028h], eax
L0057cb20:
    mov ecx, dword ptr [ebp + 8]
    mov dword ptr [ebp - 04ch], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jg near ptr L0057cbd0
    nop 
L0057cb30:
    mov eax, dword ptr [edi + 068h]
    mov eax, dword ptr [eax + ecx*4]
    mov edx, dword ptr [ebp - 060h]
    cmp eax, dword ptr [ebx]
    jle short L0057cb4b
    cmp esi, edx
    jge short L0057cb4b
L0057cb41:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L0057cb4b
    inc esi
    cmp esi, edx
    jl short L0057cb41
L0057cb4b:
    test esi, esi
    jle short L0057cb8e
    cmp esi, edx
    jge short L0057cb8c
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fstp st(0)
    mov edx, dword ptr [ebp - 04ch]
    mov eax, dword ptr [edi + 098h]
    add esp, 010h
    add edx, edx
    lea ecx, [edi + 098h]
    add edx, edx
    mov eax, dword ptr [eax + edx*1]
    lea edx, [ebp - 074h]
    mov dword ptr [ebp - 074h], eax
    mov eax, dword ptr [ebp - 04ch]
    push edx
    push eax
    jmp short L0057cbbb
L0057cb8c:
    test esi, esi
L0057cb8e:
    jne short L0057cbc3
    cmp eax, dword ptr [ebx]
    jne short L0057cbc3
    cmp dword ptr [ebp + 01ch], 0
    jne short L0057cba5
    mov edx, dword ptr [edi + 098h]
    mov eax, dword ptr [edx + ecx*4]
    jmp short L0057cbad
L0057cba5:
    mov edx, dword ptr [ebp - 08ch]
    mov eax, dword ptr [edx]
L0057cbad:
    lea edx, [ebp - 044h]
    push edx
    push ecx
    mov dword ptr [ebp - 044h], eax
    lea ecx, [edi + 098h]
L0057cbbb:
    call integer_set
    mov ecx, dword ptr [ebp - 04ch]
L0057cbc3:
    inc ecx
    mov dword ptr [ebp - 04ch], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jle near ptr L0057cb30
L0057cbd0:
    mov eax, dword ptr [ebp - 028h]
    test eax, eax
    je short L0057cbe7
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L0057cbe7:
    cmp dword ptr [ebp - 084h], 0
    jl short L0057cc0a
    mov eax, dword ptr [ebp - 08ch]
    test eax, eax
    je short L0057cc0a
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L0057cc0a:
    cmp dword ptr [ebp - 064h], 0
    jl short L0057cc24
    test ebx, ebx
    je short L0057cc24
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 014h]
    push ebx
    call eax
L0057cc24:
    pop ebx
L0057cc25:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
integer_round_filter ENDP
END
