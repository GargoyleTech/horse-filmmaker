; Boolean log operation; see paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN insert_time:NEAR
EXTERN bool_vector_append:NEAR
EXTERN bool_vector_grow:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_one:DWORD
EXTERN float_four:DWORD
.code
PUBLIC bool_bezier_sample
bool_bezier_sample PROC
    push ebp
    mov ebp, esp
    sub esp, 010h
    movd xmm1, dword ptr [ebp + 8]
    push ebx
    mov ebx, dword ptr [ebp + 0ch]
    lea eax, [ebx + 0ch]
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [eax]
    sub eax, dword ptr [ebx]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    push esi
    mov esi, dword ptr [ebp + 014h]
    mov eax, dword ptr [esi + 0ch]
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [float_four]
    cvttss2si ecx, xmm0
    lea eax, [ecx + eax + 2]
    push edi
    mov dword ptr [ebp - 4], ecx
    cmp dword ptr [esi + 4], eax
    jge short L007E
    cmp dword ptr [esi + 8], 0
    jl short L007E
    mov edx, dword ptr [esi]
    mov dword ptr [esi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    push eax
    test edx, edx
    je short L0072
    mov edi, dword ptr [ecx]
    push edx
    mov edx, dword ptr [edi + 0ch]
    call edx
    jmp short L0079
L0072:
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    call eax
L0079:
    mov ecx, dword ptr [ebp - 4]
    mov dword ptr [esi], eax
L007E:
    mov edx, dword ptr [esi]
    mov edi, dword ptr [ebp + 018h]
    mov dword ptr [esi + 010h], edx
    mov eax, dword ptr [edi + 0ch]
    lea eax, [eax + ecx + 2]
    cmp dword ptr [edi + 4], eax
    jge short L00BF
    cmp dword ptr [edi + 8], 0
    jl short L00BF
    cmp dword ptr [edi], 0
    mov dword ptr [edi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    je short L00B5
    mov eax, dword ptr [edi]
    push eax
    mov eax, dword ptr [edx + 0ch]
    call eax
    jmp short L00BA
L00B5:
    mov eax, dword ptr [edx + 4]
    call eax
L00BA:
    mov ecx, dword ptr [ebp - 4]
    mov dword ptr [edi], eax
L00BF:
    mov edx, dword ptr [edi]
    mov dword ptr [edi + 010h], edx
    mov eax, dword ptr [esi + 0ch]
    test eax, eax
    jle short L00D3
    mov edx, dword ptr [esi]
    lea edx, [edx + eax*4 - 4]
    jmp short L00DD
L00D3:
    mov dword ptr [ebp + 014h], 080000001h
    lea edx, [ebp + 014h]
L00DD:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp + 014h], edx
    cmp ecx, 2
    jge short L012E
    cmp dword ptr [ebx], edx
    jle short L0106
    push ebx
    push eax
    mov ecx, esi
    call insert_time
    mov eax, dword ptr [ebp - 8]
    mov ecx, dword ptr [esi + 0ch]
    push eax
    push ecx
    mov ecx, esi
    call insert_time
    mov edx, dword ptr [ebp + 014h]
L0106:
    mov eax, dword ptr [ebp - 8]
    cmp dword ptr [eax], edx
    jle near ptr L03C3
    mov esi, dword ptr [ebp + 010h]
    push esi
    mov ecx, edi
    call bool_vector_append
    add esi, 3
    push esi
    mov ecx, edi
    call bool_vector_append
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L012E:
    movss xmm5, dword ptr [float_one]
    lea eax, [ecx - 1]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, eax
    divss xmm5, xmm0
    movss dword ptr [ebp - 010h], xmm5
    mov dword ptr [ebp + 018h], 1
    cmp ecx, 1
    jle near ptr L031F
    db 08dh, 0a4h, 024h, 00h, 00h, 00h, 00h ; alignment no-op
L0160:
    movd xmm0, dword ptr [ebp + 018h]
    movss xmm1, dword ptr [float_one]
    movd xmm2, dword ptr [ebx + 4]
    movd xmm3, dword ptr [ebx + 8]
    cvtdq2pd xmm3, xmm3
    cvtdq2ps xmm0, xmm0
    mulss xmm0, xmm5
    subss xmm1, xmm0
    cvtps2pd xmm6, xmm1
    cvtdq2pd xmm2, xmm2
    mulsd xmm6, xmm2
    xorps xmm4, xmm4
    cvtss2sd xmm4, xmm0
    mulsd xmm4, xmm3
    addsd xmm4, xmm6
    xorps xmm7, xmm7
    cvtss2sd xmm7, xmm0
    cvttsd2si eax, xmm4
    xorps xmm4, xmm4
    cvtsi2sd xmm4, eax
    mov eax, dword ptr [ebp - 8]
    movd xmm6, dword ptr [eax]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm1
    mulsd xmm7, xmm3
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    mulsd xmm3, xmm6
    cvtps2pd xmm7, xmm1
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm4
    addsd xmm3, xmm6
    cvttsd2si eax, xmm3
    xorps xmm6, xmm6
    cvtss2sd xmm6, xmm0
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    mulsd xmm3, xmm6
    movd xmm6, dword ptr [ebx]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    xorps xmm7, xmm7
    cvtss2sd xmm7, xmm0
    mulsd xmm7, xmm2
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm2, xmm2
    cvtsi2sd xmm2, eax
    cvtss2sd xmm0, xmm0
    mulsd xmm0, xmm4
    cvtps2pd xmm6, xmm1
    mulsd xmm2, xmm6
    addsd xmm2, xmm0
    cvttsd2si eax, xmm2
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    cvtps2pd xmm1, xmm1
    mulsd xmm0, xmm1
    addsd xmm3, xmm0
    cvttsd2si eax, xmm3
    mov dword ptr [ebp - 0ch], eax
    cmp eax, edx
    jle near ptr L030E
    mov ecx, dword ptr [ebp + 010h]
    mov dl, byte ptr [ecx]
    mov ebx, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [ebx + 1]
    mov byte ptr [ebp + 017h], dl
    cmp ecx, eax
    jle short L0286
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call time_vector_grow
L0286:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, ebx
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L02AD
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L02AD:
    mov ecx, dword ptr [esi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short L02BB
    mov edx, dword ptr [ebp - 0ch]
    mov dword ptr [ebx], edx
L02BB:
    mov ebx, dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short L02D5
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, edi
    call bool_vector_grow
L02D5:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [edi]
    sub eax, ebx
    dec eax
    mov dword ptr [edi + 010h], ecx
    test eax, eax
    jle short L02F5
    add ecx, ebx
    push eax
    push ecx
    inc ecx
    push ecx
    call vector_memmove
    add esp, 0ch
L02F5:
    mov eax, dword ptr [edi]
    add eax, ebx
    je short L0300
    mov cl, byte ptr [ebp + 017h]
    mov byte ptr [eax], cl
L0300:
    mov edx, dword ptr [ebp - 0ch]
    movss xmm5, dword ptr [ebp - 010h]
    mov ebx, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [ebp - 4]
L030E:
    mov eax, dword ptr [ebp + 018h]
    add eax, 2
    mov dword ptr [ebp + 018h], eax
    cmp eax, ecx
    jl near ptr L0160
L031F:
    mov eax, dword ptr [ebp - 8]
    cmp dword ptr [eax], edx
    jle near ptr L03C3
    mov ebx, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short L0344
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call time_vector_grow
L0344:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, ebx
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L036B
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L036B:
    mov ecx, dword ptr [esi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short L037B
    mov edx, dword ptr [ebp - 8]
    mov eax, dword ptr [edx]
    mov dword ptr [ebx], eax
L037B:
    mov esi, dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 4]
    lea ecx, [esi + 1]
    cmp ecx, eax
    jle short L0395
    mov edx, esi
    sub edx, eax
    inc edx
    push edx
    mov ecx, edi
    call bool_vector_grow
L0395:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [edi]
    sub eax, esi
    dec eax
    mov dword ptr [edi + 010h], ecx
    test eax, eax
    jle short L03B5
    add ecx, esi
    push eax
    push ecx
    inc ecx
    push ecx
    call vector_memmove
    add esp, 0ch
L03B5:
    mov edi, dword ptr [edi]
    add edi, esi
    je short L03C3
    mov eax, dword ptr [ebp + 010h]
    mov cl, byte ptr [eax + 3]
    mov byte ptr [edi], cl
L03C3:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
bool_bezier_sample ENDP
END
