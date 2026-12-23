; Quaternion round filter: sampled boundary values, filtered key insertion,
; time-dependent blending, component masking, and quaternion normalization.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
EXTERN time_vector_grow:NEAR
EXTERN quat_vector_insert:NEAR
EXTERN quat_array_set:NEAR
EXTERN quat_normalize:NEAR
EXTERN angles_to_quat:NEAR
EXTERN quat_slerp:NEAR
EXTERN quat_angle_diff:NEAR
EXTERN quat_to_angles:NEAR
EXTERN quat_boundary_step:NEAR
EXTERN quat_get_value:NEAR
EXTERN quat_bezier_sample:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_scale:NEAR
EXTERN time_fraction:NEAR
EXTERN check_cookie:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_half:DWORD
EXTERN double_half:DWORD
EXTERN float_three:DWORD
EXTERN double_third_a:DWORD
EXTERN double_twothirds_b:DWORD
EXTERN double_third_b:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN security_cookie:DWORD
.code
PUBLIC round_filter_quaternion
round_filter_quaternion PROC
    push ebp
    mov ebp, esp
    sub esp, 0154h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    sub eax, dword ptr [ebp + 8]
    movss xmm0, dword ptr [ebp + 018h]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 014h]
    inc eax
    push edi
    mov edi, ecx
    movss dword ptr [ebp - 0154h], xmm0
    mov dword ptr [ebp - 0118h], eax
    cmp eax, 2
    jle near ptr L0D36
    cmp dword ptr [esi], 080000001h
    lea ecx, [esi + 0ch]
    sete al
    cmp dword ptr [ecx], 07fffffffh
    mov dword ptr [ebp - 0cch], ecx
    sete cl
    mov byte ptr [ebp - 0b5h], al
    mov byte ptr [ebp - 0adh], cl
    test al, al
    je short L0071
    test cl, cl
    jne near ptr L0D36
L0071:
    mov eax, dword ptr [esi]
    push eax
    mov ecx, edi
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [esi + 4]
    movq qword ptr [ebp - 068h], xmm0
    movq xmm0, qword ptr [eax + 8]
    lea eax, [esi + 4]
    push ecx
    mov ecx, edi
    movq qword ptr [ebp - 060h], xmm0
    mov dword ptr [ebp - 0bch], eax
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [esi + 8]
    movq qword ptr [ebp - 058h], xmm0
    movq xmm0, qword ptr [eax + 8]
    lea eax, [esi + 8]
    push edx
    mov ecx, edi
    movq qword ptr [ebp - 050h], xmm0
    mov dword ptr [ebp - 0c8h], eax
    call quat_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 048h], xmm0
    movq xmm0, qword ptr [eax + 8]
    mov eax, dword ptr [ebp - 0cch]
    mov ecx, dword ptr [eax]
    push ecx
    mov ecx, edi
    movq qword ptr [ebp - 040h], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [__imp__g_pMemAlloc]
    movq qword ptr [ebp - 038h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 030h], xmm0
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    mov dword ptr [ebp - 0dch], 8
    mov dword ptr [ebp - 0d8h], 0
    call edx
    mov ebx, eax
    xor eax, eax
    mov dword ptr [ebp - 0d4h], eax
    mov dword ptr [ebp - 0128h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 080h
    mov dword ptr [ebp - 0e0h], ebx
    mov dword ptr [ebp - 0d0h], ebx
    mov dword ptr [ebp - 012ch], 8
    call eax
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 0ach]
    mov dword ptr [ebp - 0104h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 0104h]
    mov dword ptr [ebp - 0130h], eax
    mov dword ptr [ebp - 0124h], 0
    mov dword ptr [ebp - 0120h], eax
    call time_scale
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 0bch]
    cmp dword ptr [ecx], eax
    jle near ptr L05D7
    mov edx, dword ptr [ebp + 010h]
    lea ecx, [eax + 1]
    lea eax, [edx + eax - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 011ch], ecx
    mov dword ptr [ebp - 0c0h], eax
    cmp eax, edx
    jg short L01CF
    mov dword ptr [ebp - 0c0h], edx
L01CF:
    lea eax, [ebp - 0c0h]
    mov ebx, dword ptr [eax]
    push ecx
    mov ecx, edi
    mov dword ptr [ebp - 0c0h], ebx
    call quat_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0100h], xmm0
    movq xmm0, qword ptr [eax + 8]
    push ebx
    mov ecx, edi
    movq qword ptr [ebp - 0f8h], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [ebp - 0bch]
    mov ecx, dword ptr [esi]
    movq qword ptr [ebp - 0150h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0148h], xmm0
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtsi2sd xmm1, ecx
    mulsd xmm1, qword ptr [double_twothirds_a]
    add ecx, dword ptr [ebp - 0104h]
    addsd xmm0, xmm1
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 0c4h], edx
    cmp edx, ecx
    jge short L0266
    lea ecx, [ebp - 0c4h]
    jmp short L0272
L0266:
    mov dword ptr [ebp - 0b4h], ecx
    lea ecx, [ebp - 0b4h]
L0272:
    mov ebx, dword ptr [ecx]
    mov ecx, dword ptr [ebp - 0c0h]
    mov edx, dword ptr [ebp - 011ch]
    movq xmm0, qword ptr [eax]
    push ebx
    push ecx
    mov ecx, dword ptr [esi]
    push edx
    push ecx
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [ebp - 0100h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0f8h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 068h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 060h]
    lea edx, [ebp - 014h]
    push edx
    mov dword ptr [ebp - 0b4h], ebx
    movq qword ptr [eax + 8], xmm0
    call quat_boundary_step
    add esp, 044h
    cmp ebx, dword ptr [ebp - 0c4h]
    jge near ptr L0480
    jmp short L0306
    jmp short L0300
    db 08dh, 0a4h, 024h, 00h, 00h, 00h, 00h ; unreachable alignment
PadA:
    lea esp, [esp + (PadB - $ - 4)]
PadB:
L0300:
    mov ebx, dword ptr [ebp - 0b4h]
L0306:
    add ebx, dword ptr [ebp + 010h]
    cmp dword ptr [ebp - 0c4h], ebx
    jge short L0319
    lea eax, [ebp - 0c4h]
    jmp short L0325
L0319:
    mov dword ptr [ebp - 0ach], ebx
    lea eax, [ebp - 0ach]
L0325:
    mov ebx, dword ptr [eax]
    mov ecx, dword ptr [ebp - 0c0h]
    mov edx, dword ptr [ebp - 011ch]
    mov eax, dword ptr [esi]
    movq xmm0, qword ptr [ebp - 0150h]
    push ebx
    push ecx
    push edx
    push eax
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0148h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 0100h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0f8h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 068h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 060h]
    lea ecx, [ebp - 028h]
    push ecx
    movq qword ptr [eax + 8], xmm0
    call quat_boundary_step
    add esp, 044h
    push ebx
    mov ecx, edi
    call quat_get_value
    movq xmm0, qword ptr [ebp - 068h]
    movq qword ptr [ebp - 0f0h], xmm0
    movq xmm0, qword ptr [ebp - 060h]
    movq qword ptr [ebp - 0e8h], xmm0
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0140h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0138h], xmm0
    movq xmm0, qword ptr [ebp - 028h]
    lea edx, [ebp - 0114h]
    movq qword ptr [ebp - 0114h], xmm0
    movq xmm0, qword ptr [ebp - 020h]
    push edx
    movq qword ptr [ebp - 010ch], xmm0
    call quat_normalize
    fstp st(0)
    lea eax, [ebp - 0140h]
    push eax
    call quat_normalize
    fstp st(0)
    lea ecx, [ebp - 0140h]
    push ecx
    lea edx, [ebp - 0114h]
    push edx
    call quat_angle_diff
    fld1 
    add esp, 010h
    fcomip st, st(1)
    fstp st(0)
    ja short L0454
    lea eax, [ebp - 0f0h]
    push eax
    call quat_normalize
    fstp st(0)
    lea ecx, [ebp - 0f0h]
    push ecx
    lea edx, [ebp - 0114h]
    push edx
    call quat_angle_diff
    fld1 
    add esp, 0ch
    fcomip st, st(1)
    fstp st(0)
    jbe short L047A
L0454:
    movq xmm0, qword ptr [ebp - 028h]
    movq qword ptr [ebp - 014h], xmm0
    movq xmm0, qword ptr [ebp - 020h]
    mov dword ptr [ebp - 0b4h], ebx
    movq qword ptr [ebp - 0ch], xmm0
    cmp ebx, dword ptr [ebp - 0c4h]
    jl near ptr L0300
L047A:
    mov ebx, dword ptr [ebp - 0b4h]
L0480:
    mov dl, byte ptr [ebp - 0adh]
    mov esi, dword ptr [esi]
    mov eax, dword ptr [ebp - 0bch]
    mov dword ptr [ebp - 028h], esi
    mov dword ptr [ebp - 024h], ebx
    test dl, dl
    je short L04CD
    movd xmm0, dword ptr [eax]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_twothirds_b]
    cvtsi2sd xmm1, esi
    mulsd xmm1, qword ptr [double_third_b]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 0ach], ecx
    lea ecx, [ebp - 0ach]
    jmp short L04CF
L04CD:
    mov ecx, eax
L04CF:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 020h], ecx
    test dl, dl
    jne short L050A
    movd xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 0c8h]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 0ach], ecx
    lea eax, [ebp - 0ach]
L050A:
    movq xmm0, qword ptr [ebp - 068h]
    mov eax, dword ptr [eax]
    movq qword ptr [ebp - 0a8h], xmm0
    movq xmm0, qword ptr [ebp - 060h]
    movq qword ptr [ebp - 0a0h], xmm0
    movq xmm0, qword ptr [ebp - 014h]
    movq qword ptr [ebp - 098h], xmm0
    movq xmm0, qword ptr [ebp - 0ch]
    movq qword ptr [ebp - 090h], xmm0
    movq xmm0, qword ptr [ebp - 058h]
    movq qword ptr [ebp - 088h], xmm0
    movq xmm0, qword ptr [ebp - 050h]
    mov dword ptr [ebp - 01ch], eax
    movq qword ptr [ebp - 080h], xmm0
    lea eax, [ebp - 058h]
    test dl, dl
    jne short L0597
    movss xmm0, dword ptr [float_half]
    lea ecx, [ebp - 0f0h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [ebp - 048h]
    push edx
    push eax
    call quat_slerp
    lea ecx, [ebp - 0f0h]
    push ecx
    call quat_normalize
    fstp st(0)
    add esp, 014h
    lea eax, [ebp - 0f0h]
L0597:
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 078h], xmm0
    movq xmm0, qword ptr [eax + 8]
    lea edx, [ebp - 0130h]
    push edx
    lea eax, [ebp - 0e0h]
    push eax
    mov eax, dword ptr [ebp + 010h]
    lea ecx, [ebp - 0a8h]
    push ecx
    lea edx, [ebp - 028h]
    push edx
    push eax
    movq qword ptr [ebp - 070h], xmm0
    call quat_bezier_sample
    mov ebx, dword ptr [ebp - 0e0h]
    add esp, 014h
    jmp short L060A
L05D7:
    mov dword ptr [ebp - 0d4h], 1
    mov dword ptr [ebp - 0d0h], ebx
    test ebx, ebx
    je short L05ED
    mov dword ptr [ebx], eax
L05ED:
    cmp byte ptr [ebp - 0b5h], 0
    lea eax, [ebp - 048h]
    jne short L05FC
    lea eax, [ebp - 068h]
L05FC:
    push eax
    push 0
    lea ecx, [ebp - 0130h]
    call quat_vector_insert
L060A:
    mov ecx, dword ptr [ebp - 0cch]
    mov ecx, dword ptr [ecx]
    mov esi, dword ptr [ebp - 0c8h]
    mov eax, dword ptr [ebp - 0d4h]
    cmp ecx, dword ptr [esi]
    jle near ptr L0A61
    lea edx, [ecx - 1]
    sub ecx, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 0c0h], edx
    lea eax, [ecx + 1]
    lea ecx, [edx - 1]
    mov dword ptr [ebp - 0ach], eax
    cmp eax, ecx
    jl short L0648
    mov dword ptr [ebp - 0ach], ecx
L0648:
    mov edx, dword ptr [ebp - 0c0h]
    lea eax, [ebp - 0ach]
    mov ebx, dword ptr [eax]
    push edx
    mov ecx, edi
    call quat_get_value
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0100h], xmm0
    movq xmm0, qword ptr [eax + 8]
    push ebx
    mov ecx, edi
    movq qword ptr [ebp - 0f8h], xmm0
    call quat_get_value
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [ebp - 0cch]
    mov ecx, dword ptr [ecx]
    movq qword ptr [ebp - 0f0h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0e8h], xmm0
    movd xmm0, dword ptr [esi]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtsi2sd xmm1, ecx
    mulsd xmm1, qword ptr [double_twothirds_a]
    sub ecx, dword ptr [ebp - 0104h]
    addsd xmm0, xmm1
    cvttsd2si esi, xmm0
    mov dword ptr [ebp - 0b4h], esi
    cmp esi, ecx
    jle short L06DF
    lea ecx, [ebp - 0b4h]
    jmp short L06EB
L06DF:
    mov dword ptr [ebp - 0ach], ecx
    lea ecx, [ebp - 0ach]
L06EB:
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ebp - 0c0h]
    movq xmm0, qword ptr [eax]
    push ecx
    push ebx
    push edx
    mov dword ptr [ebp - 0c4h], ecx
    mov ecx, dword ptr [ebp - 0cch]
    mov edx, dword ptr [ecx]
    push edx
    sub esp, 010h
    mov ecx, esp
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ecx + 8], xmm0
    movq xmm0, qword ptr [ebp - 0100h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0f8h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 038h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 030h]
    movq qword ptr [eax + 8], xmm0
    lea eax, [ebp - 0114h]
    push eax
    call quat_boundary_step
    add esp, 044h
    cmp dword ptr [ebp - 0c4h], esi
    jle near ptr L08E3
    jmp short L0776
    nop 
L0770:
    mov esi, dword ptr [ebp - 0b4h]
L0776:
    mov eax, dword ptr [ebp - 0c4h]
    sub eax, dword ptr [ebp + 010h]
    cmp esi, eax
    jle short L078B
    lea eax, [ebp - 0b4h]
    jmp short L0797
L078B:
    mov dword ptr [ebp - 0ach], eax
    lea eax, [ebp - 0ach]
L0797:
    mov esi, dword ptr [eax]
    mov ecx, dword ptr [ebp - 0c0h]
    mov edx, dword ptr [ebp - 0cch]
    mov eax, dword ptr [edx]
    movq xmm0, qword ptr [ebp - 0f0h]
    push esi
    push ebx
    push ecx
    push eax
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0e8h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 0100h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0f8h]
    movq qword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 038h]
    sub esp, 010h
    mov eax, esp
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 030h]
    lea ecx, [ebp - 028h]
    push ecx
    movq qword ptr [eax + 8], xmm0
    call quat_boundary_step
    add esp, 044h
    push esi
    mov ecx, edi
    call quat_get_value
    movq xmm0, qword ptr [ebp - 038h]
    movq qword ptr [ebp - 0150h], xmm0
    movq xmm0, qword ptr [ebp - 030h]
    movq qword ptr [ebp - 0148h], xmm0
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0140h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0138h], xmm0
    movq xmm0, qword ptr [ebp - 028h]
    lea edx, [ebp - 014h]
    movq qword ptr [ebp - 014h], xmm0
    movq xmm0, qword ptr [ebp - 020h]
    push edx
    movq qword ptr [ebp - 0ch], xmm0
    call quat_normalize
    fstp st(0)
    lea eax, [ebp - 0140h]
    push eax
    call quat_normalize
    fstp st(0)
    lea ecx, [ebp - 0140h]
    push ecx
    lea edx, [ebp - 014h]
    push edx
    call quat_angle_diff
    fld1 
    add esp, 010h
    fcomip st, st(1)
    fstp st(0)
    ja short L08B7
    lea eax, [ebp - 0150h]
    push eax
    call quat_normalize
    fstp st(0)
    lea ecx, [ebp - 0150h]
    push ecx
    lea edx, [ebp - 014h]
    push edx
    call quat_angle_diff
    fld1 
    add esp, 0ch
    fcomip st, st(1)
    fstp st(0)
    jbe short L08E3
L08B7:
    movq xmm0, qword ptr [ebp - 028h]
    movq qword ptr [ebp - 0114h], xmm0
    movq xmm0, qword ptr [ebp - 020h]
    mov dword ptr [ebp - 0c4h], esi
    movq qword ptr [ebp - 010ch], xmm0
    cmp esi, dword ptr [ebp - 0b4h]
    jg near ptr L0770
L08E3:
    mov dl, byte ptr [ebp - 0b5h]
    test dl, dl
    je short L08F7
    mov eax, dword ptr [ebp - 0c8h]
    mov ecx, eax
    jmp short L092F
L08F7:
    mov eax, dword ptr [ebp - 0bch]
    movd xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 0c8h]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [double_half]
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 0ach], ecx
    lea ecx, [ebp - 0ach]
L092F:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 014h], ecx
    test dl, dl
    je short L0972
    mov ecx, dword ptr [ebp - 0cch]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [ecx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [double_third_a]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_twothirds_a]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 0ach], eax
    lea eax, [ebp - 0ach]
L0972:
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 0c4h]
    mov dword ptr [ebp - 010h], ecx
    mov ecx, dword ptr [ebp - 0cch]
    mov dword ptr [ebp - 0ch], eax
    mov eax, dword ptr [ecx]
    mov dword ptr [ebp - 8], eax
    test dl, dl
    je short L0994
    lea eax, [ebp - 048h]
    jmp short L09CD
L0994:
    movss xmm0, dword ptr [float_half]
    lea ecx, [ebp - 0f0h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [ebp - 048h]
    push edx
    lea eax, [ebp - 058h]
    push eax
    call quat_slerp
    lea ecx, [ebp - 0f0h]
    push ecx
    call quat_normalize
    fstp st(0)
    add esp, 014h
    lea eax, [ebp - 0f0h]
L09CD:
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 0a8h], xmm0
    movq xmm0, qword ptr [eax + 8]
    movq qword ptr [ebp - 0a0h], xmm0
    movq xmm0, qword ptr [ebp - 048h]
    movq qword ptr [ebp - 098h], xmm0
    movq xmm0, qword ptr [ebp - 040h]
    movq qword ptr [ebp - 090h], xmm0
    movq xmm0, qword ptr [ebp - 0114h]
    lea edx, [ebp - 0130h]
    push edx
    lea eax, [ebp - 0e0h]
    push eax
    mov eax, dword ptr [ebp + 010h]
    movq qword ptr [ebp - 088h], xmm0
    movq xmm0, qword ptr [ebp - 010ch]
    lea ecx, [ebp - 0a8h]
    push ecx
    movq qword ptr [ebp - 080h], xmm0
    movq xmm0, qword ptr [ebp - 038h]
    lea edx, [ebp - 014h]
    push edx
    movq qword ptr [ebp - 078h], xmm0
    movq xmm0, qword ptr [ebp - 030h]
    push eax
    movq qword ptr [ebp - 070h], xmm0
    call quat_bezier_sample
    mov ebx, dword ptr [ebp - 0e0h]
    add esp, 014h
    jmp near ptr L0AE6
L0A61:
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 0dch]
    jle short L0A8D
    sub eax, dword ptr [ebp - 0dch]
    lea ecx, [ebp - 0e0h]
    inc eax
    push eax
    call time_vector_grow
    mov eax, dword ptr [ebp - 0d4h]
    mov ebx, dword ptr [ebp - 0e0h]
L0A8D:
    inc eax
    mov dword ptr [ebp - 0d4h], eax
    sub eax, esi
    dec eax
    test eax, eax
    jle short L0AB3
    lea edx, [eax*4]
    push edx
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L0AB3:
    lea esi, [ebx + esi*4]
    test esi, esi
    je short L0AC4
    mov eax, dword ptr [ebp - 0cch]
    mov ecx, dword ptr [eax]
    mov dword ptr [esi], ecx
L0AC4:
    cmp byte ptr [ebp - 0adh], 0
    lea eax, [ebp - 058h]
    jne short L0AD3
    lea eax, [ebp - 038h]
L0AD3:
    mov edx, dword ptr [ebp - 0124h]
    push eax
    push edx
    lea ecx, [ebp - 0130h]
    call quat_vector_insert
L0AE6:
    xor esi, esi
    mov dword ptr [ebp - 018h], esi
    cmp dword ptr [ebp - 0118h], esi
    je short L0B0E
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 0118h]
    mov edx, dword ptr [ecx]
    shl eax, 4
    push eax
    mov eax, dword ptr [edx + 4]
    call eax
    mov dword ptr [ebp - 018h], eax
L0B0E:
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [ebp - 0bch], eax
    cmp eax, dword ptr [ebp + 0ch]
    jg near ptr L0CDB
    mov edx, dword ptr [ebp - 0d4h]
    shl eax, 4
    mov dword ptr [ebp - 0c8h], eax
    nop 
L0B30:
    mov ecx, dword ptr [edi + 068h]
    mov eax, dword ptr [ebp - 0bch]
    mov eax, dword ptr [ecx + eax*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L0B50
    cmp esi, edx
    jge short L0B50
L0B46:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L0B50
    inc esi
    cmp esi, edx
    jl short L0B46
L0B50:
    test esi, esi
    jle near ptr L0C0B
    cmp esi, edx
    jge near ptr L0C09
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call time_fraction
    fstp dword ptr [ebp - 0ach]
    mov ecx, dword ptr [ebp - 0130h]
    movss xmm0, dword ptr [ebp - 0ach]
    add esp, 010h
    lea edx, [ebp - 0f0h]
    push edx
    mov eax, esi
    shl eax, 4
    push ecx
    add eax, ecx
    movss dword ptr [esp], xmm0
    push eax
    add eax, -010h
    push eax
    call quat_slerp
    lea eax, [ebp - 0f0h]
    push eax
    call quat_normalize
    fstp st(0)
    mov eax, dword ptr [edi + 098h]
    movss xmm0, dword ptr [ebp - 0154h]
    add eax, dword ptr [ebp - 0c8h]
    add esp, 014h
    lea ecx, [ebp - 0140h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [ebp - 0f0h]
    push edx
    push eax
    call quat_slerp
    lea ecx, [ebp - 0140h]
    push ecx
    call quat_normalize
    fstp st(0)
    mov eax, dword ptr [ebp - 0bch]
    add esp, 014h
    lea edx, [ebp - 0140h]
    push edx
    push eax
    jmp near ptr L0CAD
L0C09:
    test esi, esi
L0C0B:
    jne near ptr L0CBE
    cmp eax, ecx
    jne near ptr L0CBE
    mov edx, dword ptr [edi + 098h]
    add edx, dword ptr [ebp - 0c8h]
    lea ecx, [ebp - 0fch]
    push ecx
    push edx
    call quat_to_angles
    mov ecx, dword ptr [ebp - 0130h]
    lea eax, [ebp - 0110h]
    push eax
    push ecx
    call quat_to_angles
    add esp, 010h
    test byte ptr [ebp + 01ch], 1
    jne short L0C5E
    movss xmm0, dword ptr [ebp - 0fch]
    movss dword ptr [ebp - 0110h], xmm0
L0C5E:
    mov al, byte ptr [ebp + 01ch]
    test al, 2
    jne short L0C75
    movss xmm0, dword ptr [ebp - 0f8h]
    movss dword ptr [ebp - 010ch], xmm0
L0C75:
    test al, 4
    jne short L0C89
    movss xmm0, dword ptr [ebp - 0f4h]
    movss dword ptr [ebp - 0108h], xmm0
L0C89:
    lea edx, [ebp - 0150h]
    push edx
    lea eax, [ebp - 0110h]
    push eax
    call angles_to_quat
    mov edx, dword ptr [ebp - 0bch]
    add esp, 8
    lea ecx, [ebp - 0150h]
    push ecx
    push edx
L0CAD:
    lea ecx, [edi + 098h]
    call quat_array_set
    mov edx, dword ptr [ebp - 0d4h]
L0CBE:
    mov eax, dword ptr [ebp - 0bch]
    add dword ptr [ebp - 0c8h], 010h
    inc eax
    mov dword ptr [ebp - 0bch], eax
    cmp eax, dword ptr [ebp + 0ch]
    jle near ptr L0B30
L0CDB:
    cmp dword ptr [ebp - 018h], 0
    je short L0CF3
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 018h]
    mov edx, dword ptr [edx + 014h]
    push eax
    call edx
L0CF3:
    cmp dword ptr [ebp - 0128h], 0
    jl short L0D1A
    cmp dword ptr [ebp - 0130h], 0
    je short L0D1A
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 0130h]
    mov edx, dword ptr [edx + 014h]
    push eax
    call edx
L0D1A:
    cmp dword ptr [ebp - 0d8h], 0
    jl short L0D36
    test ebx, ebx
    je short L0D36
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 014h]
    push ebx
    call eax
L0D36:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
round_filter_quaternion ENDP
END
