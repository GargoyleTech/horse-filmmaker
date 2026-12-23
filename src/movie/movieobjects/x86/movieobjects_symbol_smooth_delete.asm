.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN symbol_get_value:NEAR
EXTERN symbol_insert_multiple:NEAR
EXTERN symbol_get_key:NEAR
EXTERN symbol_swap_array:NEAR
EXTERN time_vector_grow:NEAR
EXTERN time_vector_destroy:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_scale:NEAR
EXTERN time_fraction:NEAR
EXTERN check_cookie:NEAR
EXTERN symbol_bezier_sample:NEAR
EXTERN symbol_set_all_keys:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_three:DWORD
EXTERN double_3fe5555550000000:DWORD
EXTERN double_3fd5555560000000:DWORD
EXTERN double_3fd5555540000000:DWORD
EXTERN double_3fe5555560000000:DWORD
EXTERN double_half:DWORD
.code
PUBLIC symbol_smooth_delete
symbol_smooth_delete PROC
    push ebp
    mov ebp, esp
    sub esp, 080h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 080h], ecx
    mov dword ptr [ebp - 07ch], eax
    test edi, edi
    je near ptr L07D1
    test ecx, ecx
    je near ptr L07D1
    cmp dword ptr [edi + 074h], 2
    jl near ptr L07D1
    cmp byte ptr [esi + 044h], 0
    je short L006F
    cmp byte ptr [esi + 045h], 0
    je short L006F
    test eax, eax
    je short L0054
    mov edi, eax
L0054:
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 038h]
    push edi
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
L006F:
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [ebp + 01ch]
    mov ebx, dword ptr [esi]
    mov dword ptr [ebp - 034h], eax
    lea eax, [ecx + ebx]
    push eax
    mov ecx, edi
    call symbol_get_value
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + 01ch]
    add eax, dword ptr [ebp - 034h]
    mov ecx, edi
    push eax
    mov dword ptr [ebp - 03ch], edx
    call symbol_get_value
    mov edx, dword ptr [eax]
    lea eax, [esi + 4]
    mov dword ptr [ebp - 070h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    mov dword ptr [ebp - 078h], edx
    call symbol_get_value
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 068h], eax
    mov eax, dword ptr [esi + 8]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call symbol_get_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 074h], ecx
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 04ch], 8
    mov dword ptr [ebp - 048h], 0
    call edx
    xor ecx, ecx
    mov dword ptr [ebp - 050h], eax
    mov dword ptr [ebp - 040h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov dword ptr [ebp - 044h], ecx
    mov dword ptr [ebp - 05ch], ecx
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 060h], 8
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 02ch]
    mov dword ptr [ebp - 038h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 038h]
    mov dword ptr [ebp - 064h], eax
    mov dword ptr [ebp - 058h], 0
    mov dword ptr [ebp - 054h], eax
    call time_scale
    mov eax, dword ptr [ebp - 070h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [esi]
    jle near ptr L032D
    cmp byte ptr [esi + 044h], 0
    jne near ptr L032D
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [edx + ebx - 1]
    lea ecx, [ebx + 2]
    cmp eax, ecx
    jle short L0169
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
    mov dword ptr [ebp - 06ch], eax
    jmp short L0172
L0169:
    mov dword ptr [ebp - 030h], ecx
    lea ecx, [ebp - 030h]
    mov dword ptr [ebp - 06ch], ecx
L0172:
    mov edx, dword ptr [ebp + 01ch]
    lea eax, [edx + ebx + 1]
    push eax
    mov ecx, edi
    call symbol_get_value
    mov eax, dword ptr [ebp - 06ch]
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call symbol_get_value
    mov ecx, dword ptr [ebp - 070h]
    movd xmm1, dword ptr [ecx]
    movd xmm0, dword ptr [esi]
    mov ecx, dword ptr [ebp - 038h]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fe5555550000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fd5555560000000]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    add ecx, ebx
    mov dword ptr [ebp - 06ch], eax
    cmp eax, ecx
    jge short L01CD
    lea ecx, [ebp - 06ch]
    jmp short L01D3
L01CD:
    mov dword ptr [ebp - 030h], ecx
    lea ecx, [ebp - 030h]
L01D3:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 030h], ecx
    cmp ecx, eax
    jge short L01FE
    add ecx, dword ptr [esi + 018h]
    cmp eax, ecx
    jge short L01E8
    lea eax, [ebp - 06ch]
    jmp short L01EE
L01E8:
    mov dword ptr [ebp - 02ch], ecx
    lea eax, [ebp - 02ch]
L01EE:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call symbol_get_value
    mov ecx, dword ptr [ebp - 030h]
L01FE:
    mov al, byte ptr [esi + 045h]
    mov dword ptr [ebp - 024h], ecx
    mov ecx, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 028h], ebx
    test al, al
    je short L023E
    movd xmm0, dword ptr [esi]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fd5555540000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fe5555560000000]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 02ch], edx
    lea edx, [ebp - 02ch]
    jmp short L0240
L023E:
    mov edx, ecx
L0240:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 020h], edx
    test al, al
    jne short L0270
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [esi + 8]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 02ch]
L0270:
    mov edx, dword ptr [ecx]
    mov ecx, dword ptr [ebp - 068h]
    mov dword ptr [ebp - 01ch], edx
    mov edx, dword ptr [ebp - 03ch]
    mov dword ptr [ebp - 014h], edx
    mov dword ptr [ebp - 010h], edx
    mov dword ptr [ebp - 0ch], ecx
    test al, al
    je short L028F
    mov eax, ecx
    mov dword ptr [ebp - 02ch], eax
    jmp short L0295
L028F:
    mov ecx, dword ptr [ebp - 068h]
    mov dword ptr [ebp - 02ch], ecx
L0295:
    cmp byte ptr [ebp + 020h], 0
    lea eax, [ebp - 02ch]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 8], eax
    jne short L02C4
    lea ecx, [ebp - 064h]
    push ecx
    lea edx, [ebp - 050h]
    push edx
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp - 014h]
    push eax
    lea ecx, [ebp - 028h]
    push ecx
    push edx
    call symbol_bezier_sample
    add esp, 014h
    jmp near ptr L035E
L02C4:
    mov eax, dword ptr [ebp - 050h]
    mov dword ptr [ebp - 044h], 4
    mov dword ptr [ebp - 040h], eax
    test eax, eax
    je short L02D7
    mov dword ptr [eax], ebx
L02D7:
    lea ebx, [eax + 4]
    test ebx, ebx
    je short L02E3
    mov ecx, dword ptr [ebp - 030h]
    mov dword ptr [ebx], ecx
L02E3:
    lea ebx, [eax + 8]
    test ebx, ebx
    je short L02EF
    mov ecx, dword ptr [ebp - 020h]
    mov dword ptr [ebx], ecx
L02EF:
    add eax, 0ch
    je short L02F9
    mov ecx, dword ptr [ebp - 01ch]
    mov dword ptr [eax], ecx
L02F9:
    mov eax, dword ptr [ebp - 064h]
    mov dword ptr [ebp - 058h], 4
    mov dword ptr [ebp - 054h], eax
    test eax, eax
    je short L030C
    mov dword ptr [eax], edx
L030C:
    lea ecx, [eax + 4]
    test ecx, ecx
    je short L0315
    mov dword ptr [ecx], edx
L0315:
    lea ecx, [eax + 8]
    test ecx, ecx
    je short L0321
    mov edx, dword ptr [ebp - 068h]
    mov dword ptr [ecx], edx
L0321:
    add eax, 0ch
    je short L035E
    mov ecx, dword ptr [ebp - 8]
    mov dword ptr [eax], ecx
    jmp short L035E
L032D:
    mov eax, dword ptr [ebp - 050h]
    mov edx, 1
    mov dword ptr [ebp - 044h], edx
    mov dword ptr [ebp - 040h], eax
    test eax, eax
    je short L0341
    mov dword ptr [eax], ebx
L0341:
    cmp byte ptr [esi + 044h], 0
    lea ecx, [ebp - 074h]
    jne short L034D
    lea ecx, [ebp - 03ch]
L034D:
    mov eax, dword ptr [ebp - 064h]
    mov dword ptr [ebp - 058h], edx
    mov dword ptr [ebp - 054h], eax
    test eax, eax
    je short L035E
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
L035E:
    mov eax, dword ptr [esi + 0ch]
    cmp eax, dword ptr [esi + 8]
    jle near ptr L05F6
    cmp byte ptr [esi + 045h], 0
    jne near ptr L05F6
    mov ecx, dword ptr [ebp - 034h]
    mov eax, ecx
    sub eax, dword ptr [ebp + 0ch]
    add ecx, -2
    inc eax
    lea ebx, [ebp - 02ch]
    mov dword ptr [ebp - 02ch], eax
    cmp eax, ecx
    jl short L038D
    mov dword ptr [ebp - 02ch], ecx
L038D:
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [ebp - 034h]
    lea eax, [eax + ecx - 1]
    push eax
    mov ecx, edi
    call symbol_get_value
    mov eax, dword ptr [ebx]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call symbol_get_value
    movd xmm0, dword ptr [esi + 0ch]
    movd xmm1, dword ptr [esi + 8]
    lea eax, [esi + 0ch]
    mov dword ptr [ebp - 030h], eax
    mov eax, dword ptr [ebp - 034h]
    sub eax, dword ptr [ebp - 038h]
    lea ebx, [esi + 8]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fe5555550000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fd5555560000000]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 03ch], ecx
    cmp ecx, eax
    jle short L03F1
    lea eax, [ebp - 03ch]
    jmp short L03F7
L03F1:
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebp - 02ch]
L03F7:
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 038h], edx
    cmp edx, ecx
    jle short L0424
    mov eax, edx
    sub eax, dword ptr [esi + 018h]
    cmp ecx, eax
    jle short L040E
    lea eax, [ebp - 03ch]
    jmp short L0414
L040E:
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebp - 02ch]
L0414:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + 01ch]
    mov ecx, edi
    push eax
    call symbol_get_value
    mov edx, dword ptr [ebp - 038h]
L0424:
    mov al, byte ptr [esi + 044h]
    test al, al
    je short L042F
    mov ecx, ebx
    jmp short L0458
L042F:
    mov ecx, dword ptr [ebp - 070h]
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [ebx]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 02ch]
L0458:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 028h], ecx
    test al, al
    je short L0492
    mov ecx, dword ptr [ebp - 030h]
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [ebx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_3fd5555560000000]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_3fe5555550000000]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 02ch], ecx
    lea ebx, [ebp - 02ch]
L0492:
    mov ecx, dword ptr [ebx]
    mov dword ptr [ebp - 024h], ecx
    mov ecx, dword ptr [ebp - 034h]
    mov dword ptr [ebp - 020h], edx
    mov dword ptr [ebp - 01ch], ecx
    test al, al
    je short L04AC
    mov eax, dword ptr [ebp - 074h]
    mov dword ptr [ebp - 02ch], eax
    jmp short L04B2
L04AC:
    mov ecx, dword ptr [ebp - 068h]
    mov dword ptr [ebp - 02ch], ecx
L04B2:
    cmp byte ptr [ebp + 020h], 0
    mov ecx, dword ptr [ebp - 074h]
    lea eax, [ebp - 02ch]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 014h], eax
    mov eax, dword ptr [ebp - 078h]
    mov dword ptr [ebp - 010h], ecx
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 8], eax
    jne short L04F0
    lea edx, [ebp - 064h]
    push edx
    lea eax, [ebp - 050h]
    push eax
    mov eax, dword ptr [ebp + 0ch]
    lea ecx, [ebp - 014h]
    push ecx
    lea edx, [ebp - 028h]
    push edx
    push eax
    call symbol_bezier_sample
    add esp, 014h
    jmp near ptr L06AE
L04F0:
    mov eax, dword ptr [ebp - 044h]
    mov ecx, dword ptr [ebp - 04ch]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short L0513
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 050h]
    call time_vector_grow
    mov eax, dword ptr [ebp - 044h]
    mov edx, dword ptr [ebp - 038h]
L0513:
    mov esi, dword ptr [ebp - 050h]
    add eax, 4
    mov dword ptr [ebp - 044h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 040h], esi
    test eax, eax
    jle short L0543
    lea ecx, [eax*4]
    push ecx
    lea edx, [esi + edi*4]
    push edx
    lea eax, [esi + ebx*4]
    push eax
    call vector_memmove
    mov edx, dword ptr [ebp - 038h]
    add esp, 0ch
L0543:
    lea eax, [esi + edi*4]
    test eax, eax
    je short L054F
    mov ecx, dword ptr [ebp - 028h]
    mov dword ptr [eax], ecx
L054F:
    add eax, 4
    je short L0559
    mov ecx, dword ptr [ebp - 024h]
    mov dword ptr [eax], ecx
L0559:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short L0563
    mov dword ptr [eax], edx
L0563:
    lea esi, [esi + edi*4 + 0ch]
    test esi, esi
    je short L0570
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [esi], edx
L0570:
    mov eax, dword ptr [ebp - 058h]
    mov ecx, dword ptr [ebp - 060h]
    lea ebx, [eax + 4]
    mov edi, eax
    cmp ebx, ecx
    jle short L0590
    sub eax, ecx
    add eax, 4
    push eax
    lea ecx, [ebp - 064h]
    call time_vector_grow
    mov eax, dword ptr [ebp - 058h]
L0590:
    mov esi, dword ptr [ebp - 064h]
    add eax, 4
    mov dword ptr [ebp - 058h], eax
    sub eax, edi
    sub eax, 4
    mov dword ptr [ebp - 054h], esi
    test eax, eax
    jle short L05BD
    lea ecx, [eax*4]
    push ecx
    lea edx, [esi + edi*4]
    push edx
    lea eax, [esi + ebx*4]
    push eax
    call vector_memmove
    add esp, 0ch
L05BD:
    lea eax, [esi + edi*4]
    test eax, eax
    je short L05C9
    mov ecx, dword ptr [ebp - 014h]
    mov dword ptr [eax], ecx
L05C9:
    add eax, 4
    je short L05D3
    mov edx, dword ptr [ebp - 074h]
    mov dword ptr [eax], edx
L05D3:
    lea eax, [esi + edi*4 + 8]
    test eax, eax
    je short L05E0
    mov ecx, dword ptr [ebp - 078h]
    mov dword ptr [eax], ecx
L05E0:
    lea eax, [esi + edi*4 + 0ch]
    test eax, eax
    je near ptr L06AE
    mov edx, dword ptr [ebp - 078h]
    mov dword ptr [eax], edx
    jmp near ptr L06AE
L05F6:
    mov eax, dword ptr [ebp - 044h]
    lea ecx, [eax + 1]
    mov edi, eax
    cmp ecx, dword ptr [ebp - 04ch]
    jle short L0615
    mov edx, eax
    sub edx, dword ptr [ebp - 04ch]
    lea ecx, [ebp - 050h]
    inc edx
    push edx
    call time_vector_grow
    mov eax, dword ptr [ebp - 044h]
L0615:
    mov ecx, dword ptr [ebp - 050h]
    inc eax
    mov dword ptr [ebp - 044h], eax
    sub eax, edi
    dec eax
    mov dword ptr [ebp - 040h], ecx
    test eax, eax
    jle short L063D
    add eax, eax
    mov edx, ecx
    add eax, eax
    lea ecx, [edx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L063D:
    mov ecx, dword ptr [ebp - 050h]
    lea eax, [ecx + edi*4]
    test eax, eax
    je short L064C
    mov edx, dword ptr [ebp - 034h]
    mov dword ptr [eax], edx
L064C:
    cmp byte ptr [esi + 045h], 0
    lea edi, [ebp - 068h]
    jne short L0658
    lea edi, [ebp - 078h]
L0658:
    mov eax, dword ptr [ebp - 058h]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 060h]
    jle short L0675
    sub eax, dword ptr [ebp - 060h]
    lea ecx, [ebp - 064h]
    inc eax
    push eax
    call time_vector_grow
    mov eax, dword ptr [ebp - 058h]
L0675:
    mov edx, dword ptr [ebp - 064h]
    inc eax
    mov dword ptr [ebp - 058h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 054h], edx
    test eax, eax
    jle short L06A0
    mov ecx, edx
    lea edx, [eax*4]
    lea ecx, [ecx + esi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L06A0:
    mov eax, dword ptr [ebp - 064h]
    lea eax, [eax + esi*4]
    test eax, eax
    je short L06AE
    mov ecx, dword ptr [edi]
    mov dword ptr [eax], ecx
L06AE:
    cmp dword ptr [ebp - 07ch], 0
    je near ptr L07B1
    cmp byte ptr [ebp + 020h], 0
    jne near ptr L07B1
    mov eax, dword ptr [ebp - 07ch]
    mov ecx, dword ptr [ebp - 080h]
    mov ebx, dword ptr [eax + 074h]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 038h]
    mov dword ptr [ebp - 03ch], ebx
    xor esi, esi
    call eax
    cmp dword ptr [ebp - 044h], esi
    jle near ptr L07C1
    push ebx
    push esi
    lea ecx, [ebp - 018h]
    mov dword ptr [ebp - 018h], esi
    mov dword ptr [ebp - 014h], esi
    mov dword ptr [ebp - 010h], esi
    mov dword ptr [ebp - 8], esi
    mov dword ptr [ebp - 0ch], esi
    call symbol_insert_multiple
    xor edi, edi
    cmp ebx, esi
    jle near ptr L0795
    mov ebx, dword ptr [ebp - 050h]
    mov edx, dword ptr [ebp - 044h]
    db 08dh, 09bh, 0, 0, 0, 0 ; six-byte alignment nop
L0710:
    mov ecx, dword ptr [ebp - 07ch]
    mov eax, dword ptr [ecx + 068h]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L072D
    cmp esi, edx
    jge short L072D
L0723:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L072D
    inc esi
    cmp esi, edx
    jl short L0723
L072D:
    test esi, esi
    jle short L075C
    cmp esi, edx
    jge short L075A
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fstp st(0)
    mov eax, dword ptr [ebp - 064h]
    mov ecx, dword ptr [eax + esi*4 - 4]
    mov edx, dword ptr [ebp - 018h]
    add esp, 010h
    mov dword ptr [edx + edi*4], ecx
    jmp short L0788
L075A:
    test esi, esi
L075C:
    jne short L076F
    cmp eax, ecx
    jne short L076F
    mov eax, dword ptr [ebp - 064h]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 018h]
    mov dword ptr [eax + edi*4], ecx
    jmp short L078B
L076F:
    mov ecx, dword ptr [ebp - 018h]
    lea edx, [ecx + edi*4]
    mov ecx, dword ptr [ebp - 07ch]
    push edi
    mov dword ptr [ebp - 02ch], edx
    call symbol_get_key
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 02ch]
    mov dword ptr [ecx], eax
L0788:
    mov edx, dword ptr [ebp - 044h]
L078B:
    inc edi
    cmp edi, dword ptr [ebp - 03ch]
    jl near ptr L0710
L0795:
    mov ecx, dword ptr [ebp - 080h]
    lea edx, [ebp - 018h]
    push edx
    add ecx, 098h
    call symbol_swap_array
    lea ecx, [ebp - 018h]
    call time_vector_destroy
    jmp short L07C1
L07B1:
    lea eax, [ebp - 064h]
    push eax
    lea ecx, [ebp - 050h]
    push ecx
    mov ecx, dword ptr [ebp - 080h]
    call symbol_set_all_keys
L07C1:
    lea ecx, [ebp - 064h]
    call time_vector_destroy
    lea ecx, [ebp - 050h]
    call time_vector_destroy
L07D1:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
symbol_smooth_delete ENDP
END
