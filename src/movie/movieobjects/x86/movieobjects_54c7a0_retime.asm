.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ScaleTime:NEAR
EXTERN SetTime:NEAR
EXTERN SortKeys:NEAR
.code
PUBLIC _MovieObjects_54c7a0
_MovieObjects_54c7a0 PROC
    push ebp
    mov ebp, esp
    sub esp, 030h
    push ebx
    push esi
    push edi
    mov edi, ecx
    mov dword ptr [ebp - 4], edi
    mov esi, dword ptr [ebp + 8]
    mov eax, dword ptr [esi + 4]
    sub eax, dword ptr [esi]
    mov ecx, dword ptr [ebp + 014h]
    push ecx
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [esi + 8]
    sub eax, dword ptr [esi + 0ch]
    lea edx, [ebp - 014h]
    push edx
    lea ecx, [ebp - 018h]
    push ecx
    lea edx, [ebp + 8]
    push edx
    lea ecx, [ebp - 01ch]
    mov dword ptr [ebp - 010h], eax
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 054h]
    push ecx
    push esi
    mov ecx, edi
    call edx
    mov ebx, dword ptr [ebp - 01ch]
    inc ebx
    cmp ebx, dword ptr [ebp + 8]
    jge NEAR PTR L_1054c893
    movd xmm0, dword ptr [ebp - 8]
    cvtdq2pd xmm0, xmm0
    movsd qword ptr [ebp - 030h], xmm0
    jmp SHORT L_1054c800
    db 08dh, 049h, 000h
L_1054c800:
    mov eax, dword ptr [edi + 068h]
    mov eax, dword ptr [eax + ebx*4]
    sub eax, dword ptr [esi]
    cmp byte ptr [ebp + 010h], 0
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    divsd xmm0, qword ptr [ebp - 030h]
    cvtpd2ps xmm0, xmm0
    je SHORT L_1054c824
    mulss xmm0, xmm0
    jmp SHORT L_1054c828
L_1054c824:
    sqrtss xmm0, xmm0
L_1054c828:
    mov ecx, dword ptr [ebp - 8]
    push ecx
    lea edx, [ebp - 024h]
    mov dword ptr [ebp + 014h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp + 014h]
    call ScaleTime
    mov edi, dword ptr [edi + 068h]
    mov eax, dword ptr [esi]
    movss xmm0, dword ptr [ebp + 0ch]
    lea ecx, [ebx*4]
    sub eax, dword ptr [ecx + edi]
    add edi, ecx
    add eax, dword ptr [ebp + 014h]
    push ecx
    mov dword ptr [ebp - 0ch], eax
    lea eax, [ebp - 028h]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 0ch]
    call ScaleTime
    mov edi, dword ptr [edi]
    add edi, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp - 4]
    lea edx, [ebp - 020h]
    push edx
    push ebx
    add ecx, 068h
    mov dword ptr [ebp - 020h], edi
    call SetTime
    mov edi, dword ptr [ebp - 4]
    inc ebx
    cmp ebx, dword ptr [ebp + 8]
    jl NEAR PTR L_1054c800
L_1054c893:
    mov ebx, dword ptr [ebp - 018h]
    mov eax, dword ptr [ebp - 014h]
    inc ebx
    cmp ebx, eax
    jge NEAR PTR L_1054c94d
    movd xmm0, dword ptr [ebp - 010h]
    add edi, 068h
    cvtdq2pd xmm0, xmm0
    movsd qword ptr [ebp - 030h], xmm0
    mov dword ptr [ebp - 8], edi
    jmp SHORT L_1054c8bb
L_1054c8b8:
    mov edi, dword ptr [ebp - 8]
L_1054c8bb:
    mov eax, dword ptr [edi]
    mov eax, dword ptr [eax + ebx*4]
    sub eax, dword ptr [esi + 0ch]
    cmp byte ptr [ebp + 010h], 0
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    divsd xmm0, qword ptr [ebp - 030h]
    cvtpd2ps xmm0, xmm0
    je SHORT L_1054c8df
    mulss xmm0, xmm0
    jmp SHORT L_1054c8e3
L_1054c8df:
    sqrtss xmm0, xmm0
L_1054c8e3:
    mov ecx, dword ptr [ebp - 010h]
    push ecx
    lea edx, [ebp - 028h]
    mov dword ptr [ebp + 014h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp + 014h]
    call ScaleTime
    mov edi, dword ptr [edi]
    mov eax, dword ptr [esi + 0ch]
    movss xmm0, dword ptr [ebp + 0ch]
    lea ecx, [ebx*4]
    sub eax, dword ptr [ecx + edi]
    add edi, ecx
    add eax, dword ptr [ebp + 014h]
    push ecx
    mov dword ptr [ebp - 0ch], eax
    lea eax, [ebp - 024h]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 0ch]
    call ScaleTime
    mov edi, dword ptr [edi]
    add edi, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp - 8]
    lea edx, [ebp - 020h]
    push edx
    push ebx
    mov dword ptr [ebp - 020h], edi
    call SetTime
    mov eax, dword ptr [ebp - 014h]
    inc ebx
    cmp ebx, eax
    jl NEAR PTR L_1054c8b8
    mov edi, dword ptr [ebp - 4]
L_1054c94d:
    push eax
    mov eax, dword ptr [ebp - 018h]
    push eax
    mov ecx, edi
    call SortKeys
    mov ecx, dword ptr [ebp + 8]
    mov edx, dword ptr [ebp - 01ch]
    push ecx
    push edx
    mov ecx, edi
    call SortKeys
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 010h
_MovieObjects_54c7a0 ENDP
END

