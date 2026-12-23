; Quaternion Bezier sampling using repeated spherical interpolation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN insert_time:NEAR
EXTERN insert_quat:NEAR
EXTERN quat_slerp:NEAR
EXTERN quat_normalize:NEAR
EXTERN grow_time:NEAR
EXTERN move_bytes:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN real_four:DWORD
EXTERN real_one:DWORD
.code
PUBLIC _MovieObjectsSampleQuaternionBezier
_MovieObjectsSampleQuaternionBezier PROC
    push ebp
    mov ebp, esp
    sub esp, 074h
    movd xmm1, dword ptr [ebp + 8]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 014h]
    push edi
    mov edi, dword ptr [ebp + 0ch]
    lea eax, [edi + 0ch]
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [eax]
    sub eax, dword ptr [edi]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    mov eax, dword ptr [esi + 0ch]
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [real_four]
    cvttss2si ebx, xmm0
    lea eax, [ebx + eax + 2]
    mov dword ptr [ebp - 014h], ebx
    cmp dword ptr [esi + 4], eax
    jge short L007A
    cmp dword ptr [esi + 8], 0
    jl short L007A
    mov dword ptr [esi + 4], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    cmp dword ptr [esi], 0
    push eax
    je short L0073
    mov eax, dword ptr [esi]
    mov edx, dword ptr [edx + 0ch]
    push eax
    call edx
    jmp short L0078
L0073:
    mov eax, dword ptr [edx + 4]
    call eax
L0078:
    mov dword ptr [esi], eax
L007A:
    mov ecx, dword ptr [esi]
    mov dword ptr [esi + 010h], ecx
    mov ecx, dword ptr [ebp + 018h]
    mov edx, dword ptr [ecx + 0ch]
    lea eax, [edx + ebx + 2]
    cmp dword ptr [ecx + 4], eax
    jge short L00CD
    cmp dword ptr [ecx + 8], 0
    jl short L00CD
    mov dword ptr [ecx + 4], eax
    mov ecx, dword ptr [ecx]
    shl eax, 4
    mov dword ptr [ebp + 014h], ecx
    push eax
    test ecx, ecx
    je short L00B9
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp + 014h]
    mov edx, dword ptr [edx + 0ch]
    push eax
    call edx
    jmp short L00C8
L00B9:
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    call eax
L00C8:
    mov ecx, dword ptr [ebp + 018h]
    mov dword ptr [ecx], eax
L00CD:
    mov edx, dword ptr [ecx]
    mov dword ptr [ecx + 010h], edx
    mov eax, dword ptr [esi + 0ch]
    test eax, eax
    jle short L00E1
    mov edx, dword ptr [esi]
    lea edx, [edx + eax*4 - 4]
    jmp short L00EB
L00E1:
    mov dword ptr [ebp + 014h], 080000001h
    lea edx, [ebp + 014h]
L00EB:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp + 014h], edx
    cmp ebx, 2
    jge short L0146
    cmp dword ptr [edi], edx
    jle short L0117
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
    mov ecx, dword ptr [ebp + 018h]
    mov edx, dword ptr [ebp + 014h]
L0117:
    mov eax, dword ptr [ebp - 4]
    cmp dword ptr [eax], edx
    jle near ptr L0441
    mov esi, dword ptr [ebp + 010h]
    mov edx, dword ptr [ecx + 0ch]
    push esi
    push edx
    call insert_quat
    mov ecx, dword ptr [ebp + 018h]
    mov eax, dword ptr [ecx + 0ch]
    add esi, 030h
    push esi
    push eax
    call insert_quat
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L0146:
    movss xmm5, dword ptr [real_one]
    lea ecx, [ebx - 1]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mov ecx, 1
    divss xmm5, xmm0
    movss dword ptr [ebp - 010h], xmm5
    mov dword ptr [ebp - 0ch], ecx
    cmp ebx, ecx
    jle near ptr L03D9
L0171:
    movss xmm1, dword ptr [real_one]
    movd xmm2, dword ptr [edi + 4]
    movd xmm3, dword ptr [edi + 8]
    cvtdq2pd xmm2, xmm2
    xorps xmm0, xmm0
    cvtdq2pd xmm3, xmm3
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm5
    subss xmm1, xmm0
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm2
    cvtps2pd xmm7, xmm1
    cvtps2pd xmm4, xmm0
    mulsd xmm4, xmm3
    addsd xmm4, xmm6
    movd xmm6, dword ptr [edi]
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
    mulsd xmm2, xmm6
    cvtps2pd xmm7, xmm0
    movss dword ptr [ebp + 014h], xmm0
    cvtps2pd xmm6, xmm0
    mulsd xmm6, xmm4
    addsd xmm2, xmm6
    cvttsd2si eax, xmm2
    xorps xmm2, xmm2
    cvtsi2sd xmm2, eax
    mov eax, dword ptr [ebp - 4]
    cvtps2pd xmm6, xmm1
    mulsd xmm2, xmm6
    movd xmm6, dword ptr [eax]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm1
    mulsd xmm7, xmm3
    addsd xmm6, xmm7
    xorps xmm3, xmm3
    cvttsd2si eax, xmm6
    cvtsi2sd xmm3, eax
    cvtps2pd xmm1, xmm1
    mulsd xmm1, xmm4
    cvtps2pd xmm6, xmm0
    mulsd xmm3, xmm6
    addsd xmm3, xmm1
    cvttsd2si eax, xmm3
    xorps xmm1, xmm1
    cvtsi2sd xmm1, eax
    cvtps2pd xmm3, xmm0
    mulsd xmm1, xmm3
    addsd xmm2, xmm1
    cvttsd2si eax, xmm2
    mov dword ptr [ebp - 8], eax
    cmp eax, edx
    jle near ptr L03CB
    mov ebx, dword ptr [ebp + 010h]
    lea ecx, [ebp - 034h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea edi, [ebx + 010h]
    push edi
    push ebx
    call quat_slerp
    lea edx, [ebp - 034h]
    push edx
    call quat_normalize
    fstp st(0)
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 014h
    lea eax, [ebp - 024h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    add ebx, 020h
    push ebx
    push edi
    call quat_slerp
    lea ecx, [ebp - 024h]
    push ecx
    call quat_normalize
    fstp st(0)
    mov eax, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 014h
    lea edx, [ebp - 044h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    add eax, 030h
    push eax
    push ebx
    call quat_slerp
    lea ecx, [ebp - 044h]
    push ecx
    call quat_normalize
    fstp st(0)
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 014h
    lea edx, [ebp - 064h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    lea eax, [ebp - 024h]
    push eax
    lea ecx, [ebp - 034h]
    push ecx
    call quat_slerp
    lea edx, [ebp - 064h]
    push edx
    call quat_normalize
    fstp st(0)
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 014h
    lea eax, [ebp - 054h]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [ebp - 044h]
    push ecx
    lea edx, [ebp - 024h]
    push edx
    call quat_slerp
    lea eax, [ebp - 054h]
    push eax
    call quat_normalize
    fstp st(0)
    movss xmm0, dword ptr [ebp + 014h]
    add esp, 014h
    lea ecx, [ebp - 074h]
    push ecx
    push ecx
    lea edx, [ebp - 054h]
    movss dword ptr [esp], xmm0
    push edx
    lea eax, [ebp - 064h]
    push eax
    call quat_slerp
    lea ecx, [ebp - 074h]
    push ecx
    call quat_normalize
    fstp st(0)
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea edx, [edi + 1]
    add esp, 014h
    cmp edx, eax
    jle short L0372
    mov ecx, edi
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, esi
    call grow_time
L0372:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L039C
    lea edx, [eax*4]
    lea ecx, [ecx + edi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call move_bytes
    add esp, 0ch
L039C:
    mov eax, dword ptr [esi]
    lea edi, [eax + edi*4]
    test edi, edi
    je short L03AA
    mov ecx, dword ptr [ebp - 8]
    mov dword ptr [edi], ecx
L03AA:
    mov ecx, dword ptr [ebp + 018h]
    mov eax, dword ptr [ecx + 0ch]
    lea edx, [ebp - 074h]
    push edx
    push eax
    call insert_quat
    mov edx, dword ptr [ebp - 8]
    movss xmm5, dword ptr [ebp - 010h]
    mov ecx, dword ptr [ebp - 0ch]
    mov ebx, dword ptr [ebp - 014h]
    mov edi, dword ptr [ebp + 0ch]
L03CB:
    add ecx, 2
    mov dword ptr [ebp - 0ch], ecx
    cmp ecx, ebx
    jl near ptr L0171
L03D9:
    mov ebx, dword ptr [ebp - 4]
    cmp dword ptr [ebx], edx
    jle short L0441
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [edi + 1]
    cmp ecx, eax
    jle short L03FA
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call grow_time
L03FA:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L0421
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call move_bytes
    add esp, 0ch
L0421:
    mov ecx, dword ptr [esi]
    lea edi, [ecx + edi*4]
    test edi, edi
    je short L042E
    mov edx, dword ptr [ebx]
    mov dword ptr [edi], edx
L042E:
    mov eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [ebp + 018h]
    mov edx, dword ptr [ecx + 0ch]
    add eax, 030h
    push eax
    push edx
    call insert_quat
L0441:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
_MovieObjectsSampleQuaternionBezier ENDP
END
