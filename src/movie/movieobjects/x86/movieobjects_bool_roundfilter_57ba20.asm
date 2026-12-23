; Boolean log layer round-filter, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN bool_get_value:NEAR
EXTERN time_scale:NEAR
EXTERN bool_bezier_sample:NEAR
EXTERN bool_vector_append:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_fraction:NEAR
EXTERN bool_set:NEAR
EXTERN check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_three:DWORD
EXTERN double_third_a:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN double_twothirds_b:DWORD
EXTERN double_third_b:DWORD
EXTERN double_half:DWORD
.code
PUBLIC bool_round_filter
bool_round_filter PROC
    push ebp
    mov ebp, esp
    sub esp, 068h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    sub eax, dword ptr [ebp + 8]
    push ebx
    inc eax
    push esi
    mov esi, dword ptr [ebp + 014h]
    mov ebx, ecx
    mov dword ptr [ebp - 068h], eax
    cmp eax, 2
    jle near ptr L_57bf95
    cmp dword ptr [esi], 080000001h
    push edi
    sete al
    cmp dword ptr [esi + 0ch], 07fffffffh
    lea edi, [esi + 0ch]
    sete cl
    mov byte ptr [ebp - 021h], al
    mov dword ptr [ebp - 038h], edi
    mov byte ptr [ebp - 019h], cl
    test al, al
    je short L_57ba76
    test cl, cl
    jne near ptr L_57bf94
L_57ba76:
    mov eax, dword ptr [esi]
    push eax
    mov ecx, ebx
    call bool_get_value
    movzx ecx, byte ptr [eax]
    mov edx, dword ptr [esi + 4]
    lea eax, [esi + 4]
    mov byte ptr [ebp - 02ch], cl
    push edx
    mov ecx, ebx
    mov dword ptr [ebp - 028h], eax
    call bool_get_value
    mov al, byte ptr [eax]
    mov ecx, dword ptr [esi + 8]
    mov byte ptr [ebp - 02bh], al
    lea eax, [esi + 8]
    push ecx
    mov ecx, ebx
    mov dword ptr [ebp - 03ch], eax
    call bool_get_value
    mov dl, byte ptr [eax]
    mov eax, dword ptr [edi]
    push eax
    mov ecx, ebx
    mov byte ptr [ebp - 02ah], dl
    call bool_get_value
    movzx ecx, byte ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov byte ptr [ebp - 029h], cl
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 04ch], 8
    mov dword ptr [ebp - 048h], 0
    call edx
    mov edi, eax
    xor eax, eax
    mov dword ptr [ebp - 044h], eax
    mov dword ptr [ebp - 05ch], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 8
    mov dword ptr [ebp - 050h], edi
    mov dword ptr [ebp - 040h], edi
    mov dword ptr [ebp - 060h], 8
    call eax
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 020h]
    mov dword ptr [ebp - 034h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 034h]
    mov dword ptr [ebp - 064h], eax
    mov dword ptr [ebp - 058h], 0
    mov dword ptr [ebp - 054h], eax
    call time_scale
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 028h]
    cmp dword ptr [ecx], eax
    jle near ptr L_57bc87
    mov edx, dword ptr [ebp + 010h]
    lea ecx, [eax + 1]
    lea eax, [edx + eax - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 030h], eax
    cmp eax, edx
    jg short L_57bb59
    mov dword ptr [ebp - 030h], edx
L_57bb59:
    lea eax, [ebp - 030h]
    mov edi, dword ptr [eax]
    push ecx
    mov ecx, ebx
    call bool_get_value
    push edi
    mov ecx, ebx
    call bool_get_value
    mov eax, dword ptr [esi]
    mov edx, dword ptr [ebp - 028h]
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtsi2sd xmm1, eax
    mulsd xmm1, qword ptr [double_twothirds_a]
    add eax, dword ptr [ebp - 034h]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 030h], ecx
    cmp ecx, eax
    jge short L_57bba9
    lea eax, [ebp - 030h]
    jmp short L_57bbaf
L_57bba9:
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L_57bbaf:
    mov edi, dword ptr [eax]
    cmp edi, ecx
    jge short L_57bbd6
    mov eax, dword ptr [ebp + 010h]
    add eax, edi
    cmp ecx, eax
    jge short L_57bbc3
    lea eax, [ebp - 030h]
    jmp short L_57bbc9
L_57bbc3:
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L_57bbc9:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, ebx
    call bool_get_value
    mov edx, dword ptr [ebp - 028h]
L_57bbd6:
    mov cl, byte ptr [ebp - 019h]
    mov esi, dword ptr [esi]
    mov dword ptr [ebp - 014h], esi
    mov dword ptr [ebp - 010h], edi
    test cl, cl
    je short L_57bc14
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_b]
    cvtsi2sd xmm1, esi
    mulsd xmm1, qword ptr [double_third_b]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
    jmp short L_57bc16
L_57bc14:
    mov eax, edx
L_57bc16:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 0ch], eax
    test cl, cl
    je short L_57bc23
    mov eax, edx
    jmp short L_57bc4c
L_57bc23:
    mov ecx, dword ptr [ebp - 03ch]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 020h], edx
    lea eax, [ebp - 020h]
L_57bc4c:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 8], eax
    mov al, byte ptr [ebp - 02ch]
    mov byte ptr [ebp - 030h], al
    mov byte ptr [ebp - 02fh], al
    mov al, byte ptr [ebp - 02bh]
    lea ecx, [ebp - 064h]
    push ecx
    lea edx, [ebp - 050h]
    push edx
    mov edx, dword ptr [ebp + 010h]
    mov byte ptr [ebp - 02eh], al
    mov byte ptr [ebp - 02dh], al
    lea eax, [ebp - 030h]
    push eax
    lea ecx, [ebp - 014h]
    push ecx
    push edx
    call bool_bezier_sample
    mov edi, dword ptr [ebp - 050h]
    mov esi, dword ptr [ebp - 044h]
    add esp, 014h
    jmp short L_57bcad
L_57bc87:
    mov esi, 1
    mov dword ptr [ebp - 044h], esi
    mov dword ptr [ebp - 040h], edi
    test edi, edi
    je short L_57bc98
    mov dword ptr [edi], eax
L_57bc98:
    cmp byte ptr [ebp - 021h], 0
    lea eax, [ebp - 02ah]
    jne short L_57bca4
    lea eax, [ebp - 02ch]
L_57bca4:
    push eax
    lea ecx, [ebp - 064h]
    call bool_vector_append
L_57bcad:
    mov eax, dword ptr [ebp - 038h]
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 03ch]
    cmp eax, dword ptr [ecx]
    jle near ptr L_57be0e
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 010h]
    lea edx, [ecx - 1]
    inc eax
    mov dword ptr [ebp - 020h], eax
    cmp eax, edx
    jl short L_57bcd1
    mov dword ptr [ebp - 020h], edx
L_57bcd1:
    lea eax, [ebp - 020h]
    mov edi, dword ptr [eax]
    push ecx
    mov ecx, ebx
    call bool_get_value
    push edi
    mov ecx, ebx
    call bool_get_value
    mov edi, dword ptr [ebp - 038h]
    mov eax, dword ptr [edi]
    mov esi, dword ptr [ebp - 03ch]
    movd xmm0, dword ptr [esi]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtsi2sd xmm1, eax
    mulsd xmm1, qword ptr [double_twothirds_a]
    sub eax, dword ptr [ebp - 034h]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 038h], ecx
    cmp ecx, eax
    jle short L_57bd24
    lea eax, [ebp - 038h]
    jmp short L_57bd2a
L_57bd24:
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L_57bd2a:
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 034h], edx
    cmp edx, ecx
    jle short L_57bd54
    mov eax, edx
    sub eax, dword ptr [ebp + 010h]
    cmp ecx, eax
    jle short L_57bd41
    lea eax, [ebp - 038h]
    jmp short L_57bd47
L_57bd41:
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L_57bd47:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, ebx
    call bool_get_value
    mov edx, dword ptr [ebp - 034h]
L_57bd54:
    mov cl, byte ptr [ebp - 021h]
    test cl, cl
    je short L_57bd5f
    mov eax, esi
    jmp short L_57bd88
L_57bd5f:
    mov eax, dword ptr [ebp - 028h]
    movd xmm0, dword ptr [eax]
    movd xmm1, dword ptr [esi]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L_57bd88:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 014h], eax
    test cl, cl
    je short L_57bdc1
    movd xmm0, dword ptr [edi]
    movd xmm1, dword ptr [esi]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
    jmp short L_57bdc3
L_57bdc1:
    mov eax, esi
L_57bdc3:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 0ch], edx
    mov edx, dword ptr [edi]
    mov dword ptr [ebp - 010h], eax
    mov al, byte ptr [ebp - 02ah]
    mov dword ptr [ebp - 8], edx
    test cl, cl
    jne short L_57bdda
    mov al, byte ptr [ebp - 02bh]
L_57bdda:
    mov byte ptr [ebp - 028h], al
    movzx eax, byte ptr [ebp - 02ah]
    mov byte ptr [ebp - 027h], al
    mov al, byte ptr [ebp - 029h]
    lea ecx, [ebp - 064h]
    push ecx
    lea edx, [ebp - 050h]
    push edx
    mov edx, dword ptr [ebp + 010h]
    mov byte ptr [ebp - 026h], al
    mov byte ptr [ebp - 025h], al
    lea eax, [ebp - 028h]
    push eax
    lea ecx, [ebp - 014h]
    push ecx
    push edx
    call bool_bezier_sample
    mov edi, dword ptr [ebp - 050h]
    add esp, 014h
    jmp short L_57be7a
L_57be0e:
    mov eax, dword ptr [ebp - 04ch]
    lea edx, [esi + 1]
    mov ecx, esi
    mov dword ptr [ebp - 034h], ecx
    cmp edx, eax
    jle short L_57be32
    sub esi, eax
    inc esi
    push esi
    lea ecx, [ebp - 050h]
    call time_vector_grow
    mov esi, dword ptr [ebp - 044h]
    mov edi, dword ptr [ebp - 050h]
    mov ecx, dword ptr [ebp - 034h]
L_57be32:
    inc esi
    mov eax, esi
    sub eax, ecx
    dec eax
    mov dword ptr [ebp - 044h], esi
    test eax, eax
    jle short L_57be57
    add eax, eax
    add eax, eax
    lea ecx, [edi + ecx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 034h]
    add esp, 0ch
L_57be57:
    lea ecx, [edi + ecx*4]
    test ecx, ecx
    je short L_57be65
    mov edx, dword ptr [ebp - 038h]
    mov eax, dword ptr [edx]
    mov dword ptr [ecx], eax
L_57be65:
    cmp byte ptr [ebp - 019h], 0
    lea eax, [ebp - 02bh]
    jne short L_57be71
    lea eax, [ebp - 029h]
L_57be71:
    push eax
    lea ecx, [ebp - 064h]
    call bool_vector_append
L_57be7a:
    mov eax, dword ptr [ebp - 068h]
    xor esi, esi
    mov dword ptr [ebp - 018h], esi
    test eax, eax
    je short L_57be99
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 4]
    call eax
    mov dword ptr [ebp - 018h], eax
L_57be99:
    mov ecx, dword ptr [ebp + 8]
    mov dword ptr [ebp - 028h], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jg near ptr L_57bf46
    jmp short L_57beb0
    db 08dh, 09bh, 0, 0, 0, 0 ; six-byte alignment nop
L_57beb0:
    mov edx, dword ptr [ebx + 068h]
    mov eax, dword ptr [edx + ecx*4]
    mov edx, dword ptr [ebp - 044h]
    cmp eax, dword ptr [edi]
    jle short L_57becb
    cmp esi, edx
    jge short L_57becb
L_57bec1:
    cmp eax, dword ptr [edi + esi*4]
    jle short L_57becb
    inc esi
    cmp esi, edx
    jl short L_57bec1
L_57becb:
    test esi, esi
    jle short L_57bf07
    cmp esi, edx
    jge short L_57bf05
    mov ecx, dword ptr [edi + esi*4]
    mov edx, dword ptr [edi + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fstp st(0)
    mov eax, dword ptr [ebx + 098h]
    mov edx, dword ptr [ebp - 028h]
    mov al, byte ptr [edx + eax]
    lea ecx, [ebx + 098h]
    add esp, 010h
    mov byte ptr [ebp - 021h], al
    lea eax, [ebp - 021h]
    push eax
    push edx
    jmp short L_57bf31
L_57bf05:
    test esi, esi
L_57bf07:
    jne short L_57bf39
    cmp eax, dword ptr [edi]
    jne short L_57bf39
    cmp dword ptr [ebp + 01ch], 0
    jne short L_57bf1e
    mov edx, dword ptr [ebx + 098h]
    mov al, byte ptr [edx + ecx]
    jmp short L_57bf23
L_57bf1e:
    mov edx, dword ptr [ebp - 064h]
    mov al, byte ptr [edx]
L_57bf23:
    lea edx, [ebp - 019h]
    push edx
    push ecx
    mov byte ptr [ebp - 019h], al
    lea ecx, [ebx + 098h]
L_57bf31:
    call bool_set
    mov ecx, dword ptr [ebp - 028h]
L_57bf39:
    inc ecx
    mov dword ptr [ebp - 028h], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jle near ptr L_57beb0
L_57bf46:
    mov eax, dword ptr [ebp - 018h]
    test eax, eax
    je short L_57bf5d
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_57bf5d:
    cmp dword ptr [ebp - 05ch], 0
    jl short L_57bf7a
    mov eax, dword ptr [ebp - 064h]
    test eax, eax
    je short L_57bf7a
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_57bf7a:
    cmp dword ptr [ebp - 048h], 0
    jl short L_57bf94
    test edi, edi
    je short L_57bf94
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 014h]
    push edi
    call eax
L_57bf94:
    pop edi
L_57bf95:
    mov ecx, dword ptr [ebp - 4]
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
bool_round_filter ENDP
END


