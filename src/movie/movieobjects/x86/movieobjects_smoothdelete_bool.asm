; Boolean log operation; see paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN bool_vector_append:NEAR
EXTERN bool_vector_grow:NEAR
EXTERN time_vector_grow:NEAR
EXTERN bool_swap_array:NEAR
EXTERN bool_vector_set_count:NEAR
EXTERN bool_get_key_value:NEAR
EXTERN bool_get_value:NEAR
EXTERN bool_bezier_sample:NEAR
EXTERN bool_set_all_keys:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_scale:NEAR
EXTERN time_fraction:NEAR
EXTERN check_cookie:NEAR
EXTERN time_vector_destroy:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN double_half:DWORD
EXTERN float_three:DWORD
EXTERN double_third_a:DWORD
EXTERN double_twothirds_b:DWORD
EXTERN double_third_b:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN security_cookie:DWORD
.code
PUBLIC bool_smooth_delete
bool_smooth_delete PROC
    push ebp
    mov ebp, esp
    sub esp, 064h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 060h], ecx
    mov dword ptr [ebp - 064h], eax
    test edi, edi
    je near ptr L0749
    test ecx, ecx
    je near ptr L0749
    cmp dword ptr [edi + 074h], 2
    jl near ptr L0749
    cmp byte ptr [esi + 044h], 0
    je short L006A
    cmp byte ptr [esi + 045h], 0
    je short L006A
    test eax, eax
    je short L0050
    mov edi, eax
L0050:
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 038h]
    push edi
    call edx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
L006A:
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [ebp + 01ch]
    push ebx
    mov ebx, dword ptr [esi]
    mov dword ptr [ebp - 048h], eax
    lea eax, [ecx + ebx]
    push eax
    mov ecx, edi
    call bool_get_value
    movzx edx, byte ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 048h]
    mov ecx, edi
    push eax
    mov byte ptr [ebp - 01bh], dl
    call bool_get_value
    movzx edx, byte ptr [eax]
    lea eax, [esi + 4]
    mov dword ptr [ebp - 024h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    mov byte ptr [ebp - 01ch], dl
    call bool_get_value
    mov al, byte ptr [eax]
    mov byte ptr [ebp - 019h], al
    mov eax, dword ptr [esi + 8]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call bool_get_value
    mov cl, byte ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov byte ptr [ebp - 01ah], cl
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 040h], 8
    mov dword ptr [ebp - 03ch], 0
    call edx
    xor ecx, ecx
    mov dword ptr [ebp - 044h], eax
    mov dword ptr [ebp - 034h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 038h], ecx
    mov dword ptr [ebp - 054h], ecx
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 8
    mov dword ptr [ebp - 058h], 8
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 020h]
    mov dword ptr [ebp - 030h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 030h]
    mov dword ptr [ebp - 05ch], eax
    mov dword ptr [ebp - 050h], 0
    mov dword ptr [ebp - 04ch], eax
    call time_scale
    mov eax, dword ptr [ebp - 024h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [esi]
    jle near ptr L031E
    cmp byte ptr [esi + 044h], 0
    jne near ptr L031E
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [edx + ebx - 1]
    lea ecx, [ebx + 2]
    cmp eax, ecx
    jle short L0167
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebp - 02ch]
    mov dword ptr [ebp - 028h], eax
    jmp short L0170
L0167:
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 02ch]
    mov dword ptr [ebp - 028h], ecx
L0170:
    mov edx, dword ptr [ebp + 01ch]
    lea eax, [edx + ebx + 1]
    push eax
    mov ecx, edi
    call bool_get_value
    mov eax, dword ptr [ebp - 028h]
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call bool_get_value
    mov ecx, dword ptr [ebp - 024h]
    movd xmm1, dword ptr [ecx]
    movd xmm0, dword ptr [esi]
    mov ecx, dword ptr [ebp - 030h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    add ecx, ebx
    mov dword ptr [ebp - 028h], eax
    cmp eax, ecx
    jge short L01CB
    lea ecx, [ebp - 028h]
    jmp short L01D1
L01CB:
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 02ch]
L01D1:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 02ch], ecx
    cmp ecx, eax
    jge short L01FC
    add ecx, dword ptr [esi + 018h]
    cmp eax, ecx
    jge short L01E6
    lea eax, [ebp - 028h]
    jmp short L01EC
L01E6:
    mov dword ptr [ebp - 020h], ecx
    lea eax, [ebp - 020h]
L01EC:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call bool_get_value
    mov ecx, dword ptr [ebp - 02ch]
L01FC:
    mov al, byte ptr [esi + 045h]
    mov dword ptr [ebp - 010h], ecx
    mov ecx, dword ptr [ebp - 024h]
    mov dword ptr [ebp - 014h], ebx
    test al, al
    je short L023C
    movd xmm0, dword ptr [esi]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_b]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_b]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 020h], edx
    lea edx, [ebp - 020h]
    jmp short L023E
L023C:
    mov edx, ecx
L023E:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 0ch], edx
    test al, al
    je short L024B
    mov eax, ecx
    jmp short L0272
L024B:
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [esi + 8]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L0272:
    cmp byte ptr [ebp + 020h], 0
    mov dl, byte ptr [ebp - 01bh]
    mov cl, byte ptr [ebp - 019h]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 8], eax
    mov byte ptr [ebp - 028h], dl
    mov byte ptr [ebp - 027h], dl
    mov byte ptr [ebp - 026h], cl
    mov byte ptr [ebp - 025h], cl
    jne short L02B0
    lea ecx, [ebp - 05ch]
    push ecx
    lea edx, [ebp - 044h]
    push edx
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp - 028h]
    push eax
    lea ecx, [ebp - 014h]
    push ecx
    push edx
    call bool_bezier_sample
    add esp, 014h
    jmp near ptr L0346
L02B0:
    mov ecx, dword ptr [ebp - 044h]
    mov dword ptr [ebp - 038h], 4
    mov dword ptr [ebp - 034h], ecx
    test ecx, ecx
    je short L02C3
    mov dword ptr [ecx], ebx
L02C3:
    lea ebx, [ecx + 4]
    test ebx, ebx
    je short L02D2
    mov edx, dword ptr [ebp - 02ch]
    mov dword ptr [ebx], edx
    mov dl, byte ptr [ebp - 01bh]
L02D2:
    lea ebx, [ecx + 8]
    test ebx, ebx
    je short L02E1
    mov edx, dword ptr [ebp - 0ch]
    mov dword ptr [ebx], edx
    mov dl, byte ptr [ebp - 01bh]
L02E1:
    lea ebx, [ecx + 0ch]
    test ebx, ebx
    je short L02EA
    mov dword ptr [ebx], eax
L02EA:
    mov eax, dword ptr [ebp - 05ch]
    mov dword ptr [ebp - 050h], 4
    mov dword ptr [ebp - 04ch], eax
    test eax, eax
    je short L02FD
    mov byte ptr [eax], dl
L02FD:
    lea ebx, [eax + 1]
    test ebx, ebx
    je short L0306
    mov byte ptr [ebx], dl
L0306:
    lea ebx, [eax + 2]
    test ebx, ebx
    je short L0312
    mov dl, byte ptr [ebp - 019h]
    mov byte ptr [ebx], dl
L0312:
    add eax, 3
    je short L0349
    mov dl, byte ptr [ebp - 019h]
    mov byte ptr [eax], dl
    jmp short L0349
L031E:
    mov eax, dword ptr [ebp - 044h]
    mov dword ptr [ebp - 038h], 1
    mov dword ptr [ebp - 034h], eax
    test eax, eax
    je short L0331
    mov dword ptr [eax], ebx
L0331:
    cmp byte ptr [esi + 044h], 0
    lea eax, [ebp - 01ah]
    jne short L033D
    lea eax, [ebp - 01bh]
L033D:
    push eax
    lea ecx, [ebp - 05ch]
    call bool_vector_append
L0346:
    mov ecx, dword ptr [ebp - 044h]
L0349:
    mov eax, dword ptr [esi + 0ch]
    cmp eax, dword ptr [esi + 8]
    jle near ptr L05C5
    cmp byte ptr [esi + 045h], 0
    jne near ptr L05C5
    mov ecx, dword ptr [ebp - 048h]
    mov eax, ecx
    sub eax, dword ptr [ebp + 0ch]
    add ecx, -2
    inc eax
    lea ebx, [ebp - 020h]
    mov dword ptr [ebp - 020h], eax
    cmp eax, ecx
    jl short L0378
    mov dword ptr [ebp - 020h], ecx
L0378:
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [ebp - 048h]
    lea eax, [eax + ecx - 1]
    push eax
    mov ecx, edi
    call bool_get_value
    mov eax, dword ptr [ebx]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call bool_get_value
    movd xmm0, dword ptr [esi + 0ch]
    movd xmm1, dword ptr [esi + 8]
    lea eax, [esi + 0ch]
    mov dword ptr [ebp - 028h], eax
    mov eax, dword ptr [ebp - 048h]
    sub eax, dword ptr [ebp - 030h]
    lea ebx, [esi + 8]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 02ch], ecx
    cmp ecx, eax
    jle short L03DC
    lea eax, [ebp - 02ch]
    jmp short L03E2
L03DC:
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L03E2:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 030h], eax
    cmp eax, ecx
    jle short L040D
    sub eax, dword ptr [esi + 018h]
    cmp ecx, eax
    jle short L03F7
    lea eax, [ebp - 02ch]
    jmp short L03FD
L03F7:
    mov dword ptr [ebp - 020h], eax
    lea eax, [ebp - 020h]
L03FD:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call bool_get_value
    mov eax, dword ptr [ebp - 030h]
L040D:
    mov cl, byte ptr [esi + 044h]
    test cl, cl
    je short L0418
    mov edx, ebx
    jmp short L0441
L0418:
    mov edx, dword ptr [ebp - 024h]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [ebx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 020h], edx
    lea edx, [ebp - 020h]
L0441:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 014h], edx
    test cl, cl
    je short L047B
    mov edx, dword ptr [ebp - 028h]
    movd xmm0, dword ptr [edx]
    movd xmm1, dword ptr [ebx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 020h], edx
    lea ebx, [ebp - 020h]
L047B:
    mov edx, dword ptr [ebx]
    mov dword ptr [ebp - 0ch], eax
    mov eax, dword ptr [ebp - 048h]
    mov dword ptr [ebp - 010h], edx
    mov dword ptr [ebp - 8], eax
    test cl, cl
    je short L0495
    mov cl, byte ptr [ebp - 01ah]
    mov byte ptr [ebp - 024h], cl
    jmp short L049B
L0495:
    mov dl, byte ptr [ebp - 019h]
    mov byte ptr [ebp - 024h], dl
L049B:
    cmp byte ptr [ebp + 020h], 0
    movzx eax, byte ptr [ebp - 01ah]
    mov byte ptr [ebp - 023h], al
    mov al, byte ptr [ebp - 01ch]
    mov byte ptr [ebp - 022h], al
    mov byte ptr [ebp - 021h], al
    jne short L04D2
    lea ecx, [ebp - 05ch]
    push ecx
    lea edx, [ebp - 044h]
    push edx
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp - 024h]
    push eax
    lea ecx, [ebp - 014h]
    push ecx
    push edx
    call bool_bezier_sample
    add esp, 014h
    jmp near ptr L0632
L04D2:
    mov esi, dword ptr [ebp - 038h]
    mov eax, dword ptr [ebp - 040h]
    lea edi, [esi + 4]
    cmp edi, eax
    jle short L04EF
    mov ecx, esi
    sub ecx, eax
    add ecx, 4
    push ecx
    lea ecx, [ebp - 044h]
    call time_vector_grow
L04EF:
    mov eax, dword ptr [ebp - 038h]
    mov ebx, dword ptr [ebp - 044h]
    add eax, 4
    mov dword ptr [ebp - 038h], eax
    sub eax, esi
    sub eax, 4
    mov dword ptr [ebp - 034h], ebx
    test eax, eax
    jle short L051F
    lea edx, [eax*4]
    push edx
    lea eax, [ebx + esi*4]
    push eax
    lea ecx, [ebx + edi*4]
    push ecx
    call vector_memmove
    add esp, 0ch
L051F:
    lea eax, [ebx + esi*4]
    test eax, eax
    je short L052B
    mov edx, dword ptr [ebp - 014h]
    mov dword ptr [eax], edx
L052B:
    add eax, 4
    je short L0535
    mov ecx, dword ptr [ebp - 010h]
    mov dword ptr [eax], ecx
L0535:
    lea eax, [ebx + esi*4 + 8]
    test eax, eax
    je short L0542
    mov edx, dword ptr [ebp - 030h]
    mov dword ptr [eax], edx
L0542:
    lea esi, [ebx + esi*4 + 0ch]
    test esi, esi
    je short L054F
    mov eax, dword ptr [ebp - 048h]
    mov dword ptr [esi], eax
L054F:
    mov eax, dword ptr [ebp - 050h]
    mov ecx, dword ptr [ebp - 058h]
    lea edx, [eax + 4]
    mov edi, eax
    cmp edx, ecx
    jle short L056F
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 05ch]
    call bool_vector_grow
    mov eax, dword ptr [ebp - 050h]
L056F:
    mov esi, dword ptr [ebp - 05ch]
    add eax, 4
    mov dword ptr [ebp - 050h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 04ch], esi
    test eax, eax
    jle short L0595
    push eax
    lea ecx, [esi + edi]
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L0595:
    lea eax, [esi + edi]
    test eax, eax
    je short L05A1
    mov cl, byte ptr [ebp - 024h]
    mov byte ptr [eax], cl
L05A1:
    lea esi, [eax + 1]
    test esi, esi
    je short L05AD
    mov dl, byte ptr [ebp - 01ah]
    mov byte ptr [esi], dl
L05AD:
    lea esi, [eax + 2]
    test esi, esi
    je short L05B9
    mov cl, byte ptr [ebp - 01ch]
    mov byte ptr [esi], cl
L05B9:
    add eax, 3
    je short L0635
    mov dl, byte ptr [ebp - 01ch]
    mov byte ptr [eax], dl
    jmp short L0635
L05C5:
    mov eax, dword ptr [ebp - 038h]
    lea edx, [eax + 1]
    mov edi, eax
    cmp edx, dword ptr [ebp - 040h]
    jle short L05E5
    sub eax, dword ptr [ebp - 040h]
    lea ecx, [ebp - 044h]
    inc eax
    push eax
    call time_vector_grow
    mov ecx, dword ptr [ebp - 044h]
    mov eax, dword ptr [ebp - 038h]
L05E5:
    inc eax
    mov dword ptr [ebp - 038h], eax
    sub eax, edi
    dec eax
    mov dword ptr [ebp - 034h], ecx
    test eax, eax
    jle short L0611
    mov ecx, dword ptr [ebp - 044h]
    lea edx, [eax*4]
    lea ecx, [ecx + edi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 044h]
    add esp, 0ch
L0611:
    lea ecx, [ecx + edi*4]
    test ecx, ecx
    je short L061D
    mov eax, dword ptr [ebp - 048h]
    mov dword ptr [ecx], eax
L061D:
    cmp byte ptr [esi + 045h], 0
    lea eax, [ebp - 019h]
    jne short L0629
    lea eax, [ebp - 01ch]
L0629:
    push eax
    lea ecx, [ebp - 05ch]
    call bool_vector_append
L0632:
    mov ebx, dword ptr [ebp - 044h]
L0635:
    mov eax, dword ptr [ebp - 064h]
    test eax, eax
    je near ptr L0728
    cmp byte ptr [ebp + 020h], 0
    jne near ptr L0728
    mov ecx, dword ptr [eax + 074h]
    mov dword ptr [ebp - 030h], ecx
    mov ecx, dword ptr [ebp - 060h]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 038h]
    xor esi, esi
    call eax
    cmp dword ptr [ebp - 038h], esi
    jle near ptr L0738
    mov ecx, dword ptr [ebp - 030h]
    xor edi, edi
    push ecx
    lea ecx, [ebp - 018h]
    mov dword ptr [ebp - 018h], edi
    mov dword ptr [ebp - 014h], edi
    mov dword ptr [ebp - 010h], edi
    mov dword ptr [ebp - 0ch], edi
    mov dword ptr [ebp - 8], edi
    call bool_vector_set_count
    cmp dword ptr [ebp - 030h], esi
    jle near ptr L070C
    mov edx, dword ptr [ebp - 038h]
    nop 
L0690:
    mov eax, dword ptr [ebp - 064h]
    mov ecx, dword ptr [eax + 068h]
    mov eax, dword ptr [ecx + edi*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L06AD
    cmp esi, edx
    jge short L06AD
L06A3:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L06AD
    inc esi
    cmp esi, edx
    jl short L06A3
L06AD:
    test esi, esi
    jle short L06DC
    cmp esi, edx
    jge short L06DA
    mov edx, dword ptr [ebx + esi*4]
    mov ecx, dword ptr [ebx + esi*4 - 4]
    push 1
    push edx
    push ecx
    push eax
    call time_fraction
    fstp st(0)
    mov edx, dword ptr [ebp - 05ch]
    mov al, byte ptr [esi + edx - 1]
    mov ecx, dword ptr [ebp - 018h]
    add esp, 010h
    mov byte ptr [edi + ecx], al
    jmp short L0703
L06DA:
    test esi, esi
L06DC:
    jne short L06EF
    cmp eax, ecx
    jne short L06EF
    mov eax, dword ptr [ebp - 05ch]
    mov cl, byte ptr [eax]
    mov eax, dword ptr [ebp - 018h]
    mov byte ptr [edi + eax], cl
    jmp short L0706
L06EF:
    mov ecx, dword ptr [ebp - 064h]
    mov ebx, dword ptr [ebp - 018h]
    push edi
    call bool_get_key_value
    mov dl, byte ptr [eax]
    mov byte ptr [edi + ebx], dl
    mov ebx, dword ptr [ebp - 044h]
L0703:
    mov edx, dword ptr [ebp - 038h]
L0706:
    inc edi
    cmp edi, dword ptr [ebp - 030h]
    jl short L0690
L070C:
    mov ecx, dword ptr [ebp - 060h]
    lea eax, [ebp - 018h]
    push eax
    add ecx, 098h
    call bool_swap_array
    lea ecx, [ebp - 018h]
    call time_vector_destroy
    jmp short L0738
L0728:
    lea ecx, [ebp - 05ch]
    push ecx
    mov ecx, dword ptr [ebp - 060h]
    lea edx, [ebp - 044h]
    push edx
    call bool_set_all_keys
L0738:
    lea ecx, [ebp - 05ch]
    call time_vector_destroy
    lea ecx, [ebp - 044h]
    call time_vector_destroy
    pop ebx
L0749:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
bool_smooth_delete ENDP
END
