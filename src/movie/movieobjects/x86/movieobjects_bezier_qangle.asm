; QAngle log operation; see the paired verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN insert_time:NEAR
EXTERN angles_vector_insert:NEAR
EXTERN time_vector_grow:NEAR
EXTERN angles_to_quat:NEAR
EXTERN quat_slerp:NEAR
EXTERN quat_to_angles:NEAR
EXTERN vector_memmove:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_one:DWORD
EXTERN float_four:DWORD
.code
PUBLIC qangle_bezier_sample
qangle_bezier_sample PROC
    push ebp
    mov ebp, esp
    sub esp, 0178h
    movd xmm1, dword ptr [ebp + 8]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 014h]
    mov ecx, dword ptr [esi + 0ch]
    push edi
    mov edi, dword ptr [ebp + 0ch]
    lea eax, [edi + 0ch]
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [eax]
    sub eax, dword ptr [edi]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [float_four]
    cvttss2si eax, xmm0
    mov dword ptr [ebp - 8], eax
    lea eax, [eax + ecx + 2]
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
    je short L0075
    mov ebx, dword ptr [ecx]
    push edx
    mov edx, dword ptr [ebx + 0ch]
    call edx
    jmp short L007C
L0075:
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    call eax
L007C:
    mov dword ptr [esi], eax
L007E:
    mov ecx, dword ptr [esi]
    mov ebx, dword ptr [ebp + 018h]
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [esi + 010h], ecx
    mov edx, dword ptr [ebx + 0ch]
    lea eax, [edx + eax + 2]
    cmp dword ptr [ebx + 4], eax
    jge short L00C6
    cmp dword ptr [ebx + 8], 0
    jl short L00C6
    mov dword ptr [ebx + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    lea eax, [eax + eax*2]
    add eax, eax
    add eax, eax
    cmp dword ptr [ebx], 0
    push eax
    je short L00BF
    mov eax, dword ptr [ebx]
    mov edx, dword ptr [edx + 0ch]
    push eax
    call edx
    jmp short L00C4
L00BF:
    mov eax, dword ptr [edx + 4]
    call eax
L00C4:
    mov dword ptr [ebx], eax
L00C6:
    mov ecx, dword ptr [ebx]
    mov dword ptr [ebx + 010h], ecx
    mov eax, dword ptr [esi + 0ch]
    test eax, eax
    jle short L00DA
    mov edx, dword ptr [esi]
    lea ecx, [edx + eax*4 - 4]
    jmp short L00E4
L00DA:
    mov dword ptr [ebp + 014h], 080000001h
    lea ecx, [ebp + 014h]
L00E4:
    mov edx, dword ptr [ebp - 8]
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp + 014h], ecx
    cmp edx, 2
    jge short L0140
    cmp dword ptr [edi], ecx
    jle short L0110
    push edi
    push eax
    mov ecx, esi
    call insert_time
    mov eax, dword ptr [ebp - 4]
    mov ecx, dword ptr [esi + 0ch]
    push eax
    push ecx
    mov ecx, esi
    call insert_time
    mov ecx, dword ptr [ebp + 014h]
L0110:
    mov edx, dword ptr [ebp - 4]
    cmp dword ptr [edx], ecx
    jle near ptr L054F
    mov esi, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebx + 0ch]
    push esi
    push eax
    mov ecx, ebx
    call angles_vector_insert
    mov ecx, dword ptr [ebx + 0ch]
    add esi, 024h
    push esi
    push ecx
    mov ecx, ebx
    call angles_vector_insert
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L0140:
    movss xmm5, dword ptr [float_one]
    dec edx
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    mov edx, 1
    divss xmm5, xmm0
    movss dword ptr [ebp - 010h], xmm5
    mov dword ptr [ebp - 0ch], edx
    cmp dword ptr [ebp - 8], edx
    jle near ptr L04E5
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; alignment no-op
L0170:
    movss xmm1, dword ptr [float_one]
    movd xmm2, dword ptr [edi + 4]
    movd xmm3, dword ptr [edi + 8]
    xorps xmm0, xmm0
    cvtdq2pd xmm3, xmm3
    cvtsi2ss xmm0, edx
    mulss xmm0, xmm5
    subss xmm1, xmm0
    cvtps2pd xmm6, xmm1
    cvtps2pd xmm4, xmm0
    mulsd xmm4, xmm3
    cvtps2pd xmm7, xmm0
    cvtdq2pd xmm2, xmm2
    mulsd xmm6, xmm2
    addsd xmm4, xmm6
    cvttsd2si eax, xmm4
    xorps xmm4, xmm4
    cvtsi2sd xmm4, eax
    mov eax, dword ptr [ebp - 4]
    movd xmm6, dword ptr [eax]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm1
    mulsd xmm7, xmm3
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    movss dword ptr [ebp + 014h], xmm0
    cvtps2pd xmm7, xmm1
    cvtps2pd xmm6, xmm0
    mulsd xmm3, xmm6
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm4
    addsd xmm3, xmm6
    cvttsd2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    cvtps2pd xmm6, xmm0
    mulsd xmm3, xmm6
    movd xmm6, dword ptr [edi]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm0
    mulsd xmm7, xmm2
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm2, xmm2
    cvtps2pd xmm0, xmm0
    cvtsi2sd xmm2, eax
    mulsd xmm0, xmm4
    cvtps2pd xmm6, xmm1
    mulsd xmm2, xmm6
    addsd xmm2, xmm0
    xorps xmm0, xmm0
    cvttsd2si eax, xmm2
    cvtsi2sd xmm0, eax
    cvtps2pd xmm1, xmm1
    mulsd xmm0, xmm1
    addsd xmm3, xmm0
    cvttsd2si ebx, xmm3
    cmp ebx, ecx
    jle near ptr L04D3
    mov edi, dword ptr [ebp + 010h]
    lea ecx, [ebp - 088h]
    push ecx
    push edi
    call angles_to_quat
    lea edx, [ebp - 0a8h]
    push edx
    add edi, 0ch
    push edi
    call angles_to_quat
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 010h
    lea eax, [ebp - 0108h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [ebp - 0a8h]
    push ecx
    lea edx, [ebp - 088h]
    push edx
    call quat_slerp
    lea eax, [ebp - 034h]
    push eax
    lea ecx, [ebp - 0108h]
    push ecx
    call quat_to_angles
    lea edx, [ebp - 0148h]
    push edx
    push edi
    call angles_to_quat
    mov edi, dword ptr [ebp + 010h]
    lea eax, [ebp - 068h]
    push eax
    add edi, 018h
    push edi
    call angles_to_quat
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 028h
    lea ecx, [ebp - 0c8h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [ebp - 068h]
    push edx
    lea eax, [ebp - 0148h]
    push eax
    call quat_slerp
    lea ecx, [ebp - 01ch]
    push ecx
    lea edx, [ebp - 0c8h]
    push edx
    call quat_to_angles
    lea eax, [ebp - 0e8h]
    push eax
    push edi
    call angles_to_quat
    mov edx, dword ptr [ebp + 010h]
    lea ecx, [ebp - 0128h]
    push ecx
    add edx, 024h
    push edx
    call angles_to_quat
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 028h
    lea eax, [ebp - 0168h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [ebp - 0128h]
    push ecx
    lea edx, [ebp - 0e8h]
    push edx
    call quat_slerp
    lea eax, [ebp - 04ch]
    push eax
    lea ecx, [ebp - 0168h]
    push ecx
    call quat_to_angles
    lea edx, [ebp - 098h]
    push edx
    lea eax, [ebp - 034h]
    push eax
    call angles_to_quat
    lea ecx, [ebp - 078h]
    push ecx
    lea edx, [ebp - 01ch]
    push edx
    call angles_to_quat
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 028h
    lea eax, [ebp - 0b8h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [ebp - 078h]
    push ecx
    lea edx, [ebp - 098h]
    push edx
    call quat_slerp
    lea eax, [ebp - 028h]
    push eax
    lea ecx, [ebp - 0b8h]
    push ecx
    call quat_to_angles
    lea edx, [ebp - 0f8h]
    push edx
    lea eax, [ebp - 01ch]
    push eax
    call angles_to_quat
    lea ecx, [ebp - 0d8h]
    push ecx
    lea edx, [ebp - 04ch]
    push edx
    call angles_to_quat
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 028h
    lea eax, [ebp - 0118h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [ebp - 0d8h]
    push ecx
    lea edx, [ebp - 0f8h]
    push edx
    call quat_slerp
    lea eax, [ebp - 040h]
    push eax
    lea ecx, [ebp - 0118h]
    push ecx
    call quat_to_angles
    lea edx, [ebp - 0158h]
    push edx
    lea eax, [ebp - 028h]
    push eax
    call angles_to_quat
    lea ecx, [ebp - 0138h]
    push ecx
    lea edx, [ebp - 040h]
    push edx
    call angles_to_quat
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 028h
    lea eax, [ebp - 0178h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [ebp - 0138h]
    push ecx
    lea edx, [ebp - 0158h]
    push edx
    call quat_slerp
    lea eax, [ebp - 058h]
    push eax
    lea ecx, [ebp - 0178h]
    push ecx
    call quat_to_angles
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea edx, [edi + 1]
    add esp, 018h
    cmp edx, eax
    jle short L0481
    mov ecx, edi
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, esi
    call time_vector_grow
L0481:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L04AB
    lea edx, [eax*4]
    lea ecx, [ecx + edi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L04AB:
    mov eax, dword ptr [esi]
    lea eax, [eax + edi*4]
    test eax, eax
    je short L04B6
    mov dword ptr [eax], ebx
L04B6:
    lea ecx, [ebp - 058h]
    push ecx
    mov ecx, dword ptr [ebp + 018h]
    mov edx, dword ptr [ecx + 0ch]
    push edx
    call angles_vector_insert
    movss xmm5, dword ptr [ebp - 010h]
    mov edi, dword ptr [ebp + 0ch]
    mov edx, dword ptr [ebp - 0ch]
    mov ecx, ebx
L04D3:
    add edx, 2
    mov dword ptr [ebp - 0ch], edx
    cmp edx, dword ptr [ebp - 8]
    jl near ptr L0170
    mov ebx, dword ptr [ebp + 018h]
L04E5:
    mov eax, dword ptr [ebp - 4]
    cmp dword ptr [eax], ecx
    jle short L054F
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [edi + 1]
    cmp ecx, eax
    jle short L0506
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call time_vector_grow
L0506:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L052D
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L052D:
    mov ecx, dword ptr [esi]
    lea edi, [ecx + edi*4]
    test edi, edi
    je short L053D
    mov edx, dword ptr [ebp - 4]
    mov eax, dword ptr [edx]
    mov dword ptr [edi], eax
L053D:
    mov ecx, dword ptr [ebp + 010h]
    mov edx, dword ptr [ebx + 0ch]
    add ecx, 024h
    push ecx
    push edx
    mov ecx, ebx
    call angles_vector_insert
L054F:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
qangle_bezier_sample ENDP
END
