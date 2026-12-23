; Color typed helper; see paired verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN float_four:DWORD
EXTERN float_one:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN insert_time:NEAR
EXTERN color_insert:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
.code
PUBLIC color_bezier_sample
color_bezier_sample PROC
    push ebp
    mov ebp, esp
    sub esp, 02ch
    mov eax, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [eax]
    movd xmm1, dword ptr [ebp + 8]
    add eax, 0ch
    mov dword ptr [ebp - 0ch], eax
    mov eax, dword ptr [eax]
    push ebx
    sub eax, ecx
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    push esi
    push edi
    mov edi, dword ptr [ebp + 014h]
    mov eax, dword ptr [edi + 0ch]
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [float_four]
    cvttss2si esi, xmm0
    lea eax, [eax + esi*1 + 2]
    mov dword ptr [ebp - 02ch], esi
    cmp dword ptr [edi + 4], eax
    jge short L007D
    cmp dword ptr [edi + 8], 0
    jl short L007D
    mov edx, dword ptr [edi]
    mov dword ptr [edi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    push eax
    test edx, edx
    je short L0074
    mov ebx, dword ptr [ecx]
    push edx
    mov edx, dword ptr [ebx + 0ch]
    call edx
    jmp short L007B
L0074:
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    call eax
L007B:
    mov dword ptr [edi], eax
L007D:
    mov ecx, dword ptr [edi]
    mov ebx, dword ptr [ebp + 018h]
    mov dword ptr [edi + 010h], ecx
    mov edx, dword ptr [ebx + 0ch]
    lea eax, [esi + edx*1 + 2]
    cmp dword ptr [ebx + 4], eax
    jge short L00BF
    cmp dword ptr [ebx + 8], 0
    jl short L00BF
    mov dword ptr [ebx + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    cmp dword ptr [ebx], 0
    push eax
    je short L00B8
    mov eax, dword ptr [ebx]
    mov edx, dword ptr [edx + 0ch]
    push eax
    call edx
    jmp short L00BD
L00B8:
    mov eax, dword ptr [edx + 4]
    call eax
L00BD:
    mov dword ptr [ebx], eax
L00BF:
    mov ecx, dword ptr [ebx]
    mov dword ptr [ebx + 010h], ecx
    mov ecx, dword ptr [edi + 0ch]
    test ecx, ecx
    jle short L00D3
    mov edx, dword ptr [edi]
    lea eax, [edx + ecx*4 - 4]
    jmp short L00DD
L00D3:
    mov dword ptr [ebp + 014h], 080000001h
    lea eax, [ebp + 014h]
L00DD:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp + 014h], eax
    cmp esi, 2
    jge short L0139
    mov edx, dword ptr [ebp + 0ch]
    cmp dword ptr [edx], eax
    jle short L0109
    push edx
    push ecx
    mov ecx, edi
    call insert_time
    mov eax, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [edi + 0ch]
    push eax
    push ecx
    mov ecx, edi
    call insert_time
    mov eax, dword ptr [ebp + 014h]
L0109:
    mov edx, dword ptr [ebp - 0ch]
    cmp dword ptr [edx], eax
    jle near ptr L0737
    mov esi, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebx + 0ch]
    push esi
    push eax
    mov ecx, ebx
    call color_insert
    mov ecx, dword ptr [ebx + 0ch]
    lea eax, [esi + 0ch]
    push eax
    push ecx
    mov ecx, ebx
    call color_insert
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L0139:
    movss xmm5, dword ptr [float_one]
    lea edx, [esi - 1]
    mov ecx, 1
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    divss xmm5, xmm0
    cmp esi, ecx
    mov esi, dword ptr [ebp + 010h]
    movss dword ptr [ebp - 028h], xmm5
    mov dword ptr [ebp - 014h], eax
    mov dword ptr [ebp - 01ch], ecx
    jle near ptr L0682
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; alignment lea ebx, [ebx]
L0170:
    mov edx, dword ptr [ebp + 0ch]
    movd xmm2, dword ptr [edx + 4]
    movd xmm3, dword ptr [edx + 8]
    movss xmm1, dword ptr [float_one]
    cvtdq2pd xmm2, xmm2
    cvtdq2pd xmm3, xmm3
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm5
    cvtps2pd xmm6, xmm0
    mulsd xmm6, xmm3
    subss xmm1, xmm0
    cvtps2pd xmm7, xmm1
    cvtps2pd xmm4, xmm1
    mulsd xmm4, xmm2
    addsd xmm4, xmm6
    movd xmm6, dword ptr [edx]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm0
    mulsd xmm7, xmm2
    addsd xmm6, xmm7
    cvttsd2si eax, xmm4
    xorps xmm4, xmm4
    cvtsi2sd xmm4, eax
    cvttsd2si eax, xmm6
    xorps xmm2, xmm2
    cvtps2pd xmm6, xmm1
    cvtsi2sd xmm2, eax
    mov eax, dword ptr [ebp - 0ch]
    mulsd xmm2, xmm6
    cvtps2pd xmm7, xmm0
    cvtps2pd xmm6, xmm0
    mulsd xmm6, xmm4
    addsd xmm2, xmm6
    cvttsd2si edx, xmm2
    xorps xmm2, xmm2
    cvtsi2sd xmm2, edx
    cvtps2pd xmm6, xmm1
    mulsd xmm2, xmm6
    movd xmm6, dword ptr [eax]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm1
    mulsd xmm7, xmm3
    addsd xmm6, xmm7
    cvttsd2si edx, xmm6
    xorps xmm3, xmm3
    cvtsi2sd xmm3, edx
    cvtps2pd xmm6, xmm0
    mulsd xmm3, xmm6
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm4
    addsd xmm3, xmm6
    cvttsd2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    cvtps2pd xmm4, xmm0
    mulsd xmm3, xmm4
    addsd xmm2, xmm3
    cvttsd2si eax, xmm2
    mov dword ptr [ebp - 018h], eax
    cmp eax, dword ptr [ebp - 014h]
    jle near ptr L0673
    movzx ecx, byte ptr [esi + 4]
    movzx edx, byte ptr [esi]
    movzx ebx, byte ptr [esi + 7]
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    movzx edx, byte ptr [esi + 1]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ecx
    movzx ecx, byte ptr [esi + 5]
    mulss xmm3, xmm1
    movaps xmm4, xmm2
    mulss xmm4, xmm0
    addss xmm3, xmm4
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    movzx edx, byte ptr [esi + 6]
    cvttss2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    mulss xmm4, xmm1
    movaps xmm5, xmm3
    mulss xmm5, xmm0
    addss xmm4, xmm5
    cvttss2si ecx, xmm4
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    movzx edx, byte ptr [esi + 2]
    xorps xmm5, xmm5
    cvtsi2ss xmm5, edx
    movaps xmm6, xmm4
    mulss xmm6, xmm0
    mulss xmm5, xmm1
    addss xmm5, xmm6
    cvttss2si edx, xmm5
    xorps xmm5, xmm5
    cvtsi2ss xmm5, ebx
    movzx ebx, byte ptr [esi + 3]
    xorps xmm6, xmm6
    cvtsi2ss xmm6, ebx
    mulss xmm6, xmm1
    movaps xmm7, xmm5
    mulss xmm7, xmm0
    addss xmm6, xmm7
    cvttss2si ebx, xmm6
    mov byte ptr [ebp - 01dh], bl
    movzx ebx, byte ptr [esi + 8]
    xorps xmm6, xmm6
    cvtsi2ss xmm6, ebx
    mulss xmm2, xmm1
    movaps xmm7, xmm6
    mulss xmm7, xmm0
    addss xmm7, xmm2
    cvttss2si ebx, xmm7
    mov byte ptr [ebp + 014h], bl
    movzx ebx, byte ptr [esi + 9]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ebx
    mulss xmm3, xmm1
    movaps xmm7, xmm2
    mulss xmm7, xmm0
    addss xmm7, xmm3
    cvttss2si ebx, xmm7
    mov byte ptr [ebp + 015h], bl
    movzx ebx, byte ptr [esi + 0ah]
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ebx
    mulss xmm4, xmm1
    movaps xmm7, xmm3
    mulss xmm7, xmm0
    addss xmm7, xmm4
    cvttss2si ebx, xmm7
    mov byte ptr [ebp + 016h], bl
    movzx ebx, byte ptr [esi + 0bh]
    xorps xmm4, xmm4
    cvtsi2ss xmm4, ebx
    movaps xmm7, xmm4
    mulss xmm7, xmm0
    mulss xmm5, xmm1
    addss xmm7, xmm5
    cvttss2si ebx, xmm7
    mov byte ptr [ebp + 017h], bl
    movzx ebx, byte ptr [esi + 0ch]
    xorps xmm5, xmm5
    cvtsi2ss xmm5, ebx
    mulss xmm5, xmm0
    mulss xmm6, xmm1
    addss xmm5, xmm6
    cvttss2si ebx, xmm5
    mov byte ptr [ebp - 4], bl
    movzx ebx, byte ptr [esi + 0dh]
    xorps xmm5, xmm5
    cvtsi2ss xmm5, ebx
    mulss xmm2, xmm1
    mulss xmm5, xmm0
    addss xmm5, xmm2
    cvttss2si ebx, xmm5
    mov byte ptr [ebp - 3], bl
    movzx ebx, byte ptr [esi + 0eh]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ebx
    mulss xmm2, xmm0
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si ebx, xmm2
    mov byte ptr [ebp - 2], bl
    movzx ebx, byte ptr [esi + 0fh]
    mulss xmm4, xmm1
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ebx
    mulss xmm2, xmm0
    addss xmm2, xmm4
    cvttss2si ebx, xmm2
    mov byte ptr [ebp - 1], bl
    movzx ebx, byte ptr [ebp + 014h]
    movzx eax, al
    xorps xmm3, xmm3
    cvtsi2ss xmm3, eax
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ebx
    movzx ebx, byte ptr [ebp + 015h]
    mulss xmm3, xmm1
    movaps xmm4, xmm2
    mulss xmm4, xmm0
    addss xmm3, xmm4
    movzx ecx, cl
    xorps xmm4, xmm4
    cvttss2si eax, xmm3
    cvtsi2ss xmm4, ecx
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ebx
    movzx ebx, byte ptr [ebp + 016h]
    mulss xmm4, xmm1
    movaps xmm5, xmm3
    mulss xmm5, xmm0
    addss xmm4, xmm5
    movzx edx, dl
    xorps xmm5, xmm5
    cvttss2si ecx, xmm4
    cvtsi2ss xmm5, edx
    xorps xmm4, xmm4
    cvtsi2ss xmm4, ebx
    movzx ebx, byte ptr [ebp + 017h]
    mulss xmm5, xmm1
    movaps xmm6, xmm4
    mulss xmm6, xmm0
    addss xmm5, xmm6
    cvttss2si edx, xmm5
    xorps xmm5, xmm5
    cvtsi2ss xmm5, ebx
    movzx ebx, byte ptr [ebp - 01dh]
    xorps xmm6, xmm6
    cvtsi2ss xmm6, ebx
    mulss xmm6, xmm1
    movaps xmm7, xmm5
    mulss xmm7, xmm0
    addss xmm6, xmm7
    cvttss2si ebx, xmm6
    mov byte ptr [ebp - 021h], bl
    movzx ebx, byte ptr [ebp - 4]
    xorps xmm6, xmm6
    cvtsi2ss xmm6, ebx
    mulss xmm6, xmm0
    mulss xmm2, xmm1
    addss xmm6, xmm2
    xorps xmm2, xmm2
    mulss xmm3, xmm1
    cvttss2si ebx, xmm6
    mov byte ptr [ebp - 8], bl
    movzx ebx, byte ptr [ebp - 3]
    cvtsi2ss xmm2, ebx
    mulss xmm2, xmm0
    addss xmm2, xmm3
    cvttss2si ebx, xmm2
    xorps xmm2, xmm2
    mov byte ptr [ebp - 7], bl
    movzx ebx, byte ptr [ebp - 2]
    cvtsi2ss xmm2, ebx
    mulss xmm2, xmm0
    mulss xmm4, xmm1
    addss xmm2, xmm4
    cvttss2si ebx, xmm2
    xorps xmm2, xmm2
    mov byte ptr [ebp - 6], bl
    movzx ebx, byte ptr [ebp - 1]
    cvtsi2ss xmm2, ebx
    mulss xmm2, xmm0
    movzx eax, al
    mulss xmm5, xmm1
    addss xmm2, xmm5
    cvttss2si ebx, xmm2
    xorps xmm2, xmm2
    cvtsi2ss xmm2, eax
    movzx eax, byte ptr [ebp - 8]
    mulss xmm2, xmm1
    xorps xmm3, xmm3
    cvtsi2ss xmm3, eax
    mulss xmm3, xmm0
    addss xmm2, xmm3
    cvttss2si eax, xmm2
    xorps xmm2, xmm2
    mov byte ptr [ebp - 010h], al
    movzx eax, byte ptr [ebp - 7]
    cvtsi2ss xmm2, eax
    mulss xmm2, xmm0
    movzx ecx, cl
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    movzx ecx, byte ptr [ebp - 6]
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si eax, xmm2
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ecx
    mulss xmm2, xmm0
    movzx edx, dl
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    movzx edx, byte ptr [ebp - 021h]
    movzx ecx, bl
    mov ebx, dword ptr [edi + 0ch]
    mov byte ptr [ebp - 0fh], al
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si eax, xmm2
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ecx
    mulss xmm2, xmm0
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    mov byte ptr [ebp - 0eh], al
    mulss xmm0, xmm1
    addss xmm2, xmm0
    cvttss2si eax, xmm2
    mov byte ptr [ebp - 0dh], al
    mov eax, dword ptr [edi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short L05D7
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, edi
    call time_vector_grow
L05D7:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [edi]
    sub eax, ebx
    dec eax
    mov dword ptr [edi + 010h], ecx
    test eax, eax
    jle short L05FE
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L05FE:
    mov ecx, dword ptr [edi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short L060C
    mov edx, dword ptr [ebp - 018h]
    mov dword ptr [ebx], edx
L060C:
    mov ebx, dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebx + 0ch]
    mov eax, dword ptr [ebx + 4]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 014h], ecx
    cmp edx, eax
    jle short L062D
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, ebx
    call time_vector_grow
    mov ecx, dword ptr [ebp - 014h]
L062D:
    inc dword ptr [ebx + 0ch]
    mov eax, dword ptr [ebx + 0ch]
    mov edx, dword ptr [ebx]
    sub eax, ecx
    dec eax
    mov dword ptr [ebx + 010h], edx
    test eax, eax
    jle short L0657
    add eax, eax
    add eax, eax
    lea ecx, [edx + ecx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 014h]
    add esp, 0ch
L0657:
    mov edx, dword ptr [ebx]
    lea ecx, [edx + ecx*4]
    test ecx, ecx
    je short L0665
    mov eax, dword ptr [ebp - 010h]
    mov dword ptr [ecx], eax
L0665:
    mov ecx, dword ptr [ebp - 018h]
    movss xmm5, dword ptr [ebp - 028h]
    mov dword ptr [ebp - 014h], ecx
    mov ecx, dword ptr [ebp - 01ch]
L0673:
    add ecx, 2
    mov dword ptr [ebp - 01ch], ecx
    cmp ecx, dword ptr [ebp - 02ch]
    jl near ptr L0170
L0682:
    mov edx, dword ptr [ebp - 0ch]
    mov eax, dword ptr [ebp - 014h]
    cmp dword ptr [edx], eax
    jle near ptr L0737
    mov ecx, dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 4]
    lea edx, [ecx + 1]
    mov dword ptr [ebp + 0ch], ecx
    cmp edx, eax
    jle short L06AE
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, edi
    call time_vector_grow
    mov ecx, dword ptr [ebp + 0ch]
L06AE:
    inc dword ptr [edi + 0ch]
    mov eax, dword ptr [edi + 0ch]
    mov edx, dword ptr [edi]
    sub eax, ecx
    dec eax
    mov dword ptr [edi + 010h], edx
    test eax, eax
    jle short L06D8
    add eax, eax
    add eax, eax
    lea ecx, [edx + ecx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp + 0ch]
    add esp, 0ch
L06D8:
    mov edx, dword ptr [edi]
    lea ecx, [edx + ecx*4]
    test ecx, ecx
    je short L06E8
    mov eax, dword ptr [ebp - 0ch]
    mov edx, dword ptr [eax]
    mov dword ptr [ecx], edx
L06E8:
    mov edi, dword ptr [ebx + 0ch]
    mov eax, dword ptr [ebx + 4]
    lea ecx, [edi + 1]
    cmp ecx, eax
    jle short L0702
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, ebx
    call time_vector_grow
L0702:
    inc dword ptr [ebx + 0ch]
    mov eax, dword ptr [ebx + 0ch]
    mov ecx, dword ptr [ebx]
    sub eax, edi
    dec eax
    mov dword ptr [ebx + 010h], ecx
    test eax, eax
    jle short L0729
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L0729:
    mov ecx, dword ptr [ebx]
    lea edi, [ecx + edi*4]
    test edi, edi
    je short L0737
    mov edx, dword ptr [esi + 0ch]
    mov dword ptr [edi], edx
L0737:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
color_bezier_sample ENDP
END
