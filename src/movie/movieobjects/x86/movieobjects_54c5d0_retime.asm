.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ScaleTime:NEAR
EXTERN SetTime:NEAR
EXTERN SortKeys:NEAR
.code
PUBLIC _MovieObjects_54c5d0
_MovieObjects_54c5d0 PROC
    push ebp
    mov ebp, esp
    sub esp, 028h
    mov edx, dword ptr [ebp + 0ch]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    mov eax, dword ptr [esi + 4]
    mov dword ptr [ebp - 4], ecx
    mov ecx, dword ptr [esi + 8]
    push edi
    lea edi, [edx + eax]
    add edx, ecx
    cmp dword ptr [esi], 080000001h
    jne SHORT L_1054c5fa
    mov edi, 080000001h
L_1054c5fa:
    cmp dword ptr [esi + 0ch], 07fffffffh
    jne SHORT L_1054c608
    mov edx, 07fffffffh
L_1054c608:
    mov ebx, dword ptr [esi]
    xorps xmm0, xmm0
    sub eax, ebx
    xorps xmm1, xmm1
    cvtsi2sd xmm1, eax
    mov eax, dword ptr [esi + 0ch]
    sub ecx, eax
    sub edi, ebx
    mov ebx, dword ptr [ebp - 4]
    cvtsi2sd xmm0, edi
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    cvtss2sd xmm0, xmm0
    movsd qword ptr [ebp - 020h], xmm0
    sub edx, eax
    mov eax, dword ptr [ebx]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, edx
    xorps xmm1, xmm1
    cvtsi2sd xmm1, ecx
    mov ecx, dword ptr [ebp + 010h]
    push ecx
    lea edx, [ebp - 0ch]
    push edx
    lea ecx, [ebp + 010h]
    push ecx
    lea edx, [ebp + 8]
    push edx
    mov edx, dword ptr [eax + 054h]
    lea ecx, [ebp - 010h]
    divsd xmm0, xmm1
    push ecx
    cvtpd2ps xmm0, xmm0
    cvtss2sd xmm0, xmm0
    push esi
    mov ecx, ebx
    movsd qword ptr [ebp - 028h], xmm0
    call edx
    mov edi, dword ptr [ebp - 010h]
    mov eax, dword ptr [ebp + 8]
    inc edi
    cmp edi, eax
    jge SHORT L_1054c6d1
    movsd xmm0, qword ptr [ebp - 020h]
    cvtpd2ps xmm0, xmm0
    movss dword ptr [ebp - 014h], xmm0
    db 08dh, 049h, 000h
L_1054c690:
    mov ecx, dword ptr [esi]
    mov eax, dword ptr [ebx + 068h]
    mov eax, dword ptr [eax + edi*4]
    movss xmm0, dword ptr [ebp - 014h]
    push ecx
    sub eax, ecx
    lea ecx, [ebp - 01ch]
    movss dword ptr [esp], xmm0
    push ecx
    lea ecx, [ebp - 8]
    mov dword ptr [ebp - 8], eax
    call ScaleTime
    mov edx, dword ptr [ebp - 8]
    add edx, dword ptr [esi]
    lea eax, [ebp - 018h]
    push eax
    push edi
    lea ecx, [ebx + 068h]
    mov dword ptr [ebp - 018h], edx
    call SetTime
    mov eax, dword ptr [ebp + 8]
    inc edi
    cmp edi, eax
    jl SHORT L_1054c690
L_1054c6d1:
    mov edx, dword ptr [ebp + 010h]
    mov edi, eax
    cmp eax, edx
    jg SHORT L_1054c707
    db 08dh, 09bh, 000h, 000h, 000h, 000h
L_1054c6e0:
    mov ecx, dword ptr [ebx + 068h]
    mov eax, dword ptr [ecx + edi*4]
    add eax, dword ptr [ebp + 0ch]
    lea ecx, [ebx + 068h]
    mov dword ptr [ebp - 018h], eax
    lea eax, [ebp - 018h]
    push eax
    push edi
    call SetTime
    mov edx, dword ptr [ebp + 010h]
    inc edi
    cmp edi, edx
    jle SHORT L_1054c6e0
    mov eax, dword ptr [ebp + 8]
    mov ebx, dword ptr [ebp - 4]
L_1054c707:
    mov ecx, dword ptr [ebp - 0ch]
    lea edi, [edx + 1]
    cmp edi, ecx
    jge SHORT L_1054c76c
    movsd xmm0, qword ptr [ebp - 028h]
    cvtpd2ps xmm0, xmm0
    movss dword ptr [ebp - 018h], xmm0
    nop 
L_1054c720:
    mov ecx, dword ptr [esi + 0ch]
    mov edx, dword ptr [ebx + 068h]
    mov eax, dword ptr [edx + edi*4]
    movss xmm0, dword ptr [ebp - 018h]
    sub eax, ecx
    push ecx
    mov dword ptr [ebp - 8], eax
    lea eax, [ebp - 01ch]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 8]
    call ScaleTime
    mov ecx, dword ptr [ebp - 8]
    add ecx, dword ptr [esi + 0ch]
    lea edx, [ebp - 014h]
    push edx
    mov dword ptr [ebp - 014h], ecx
    push edi
    lea ecx, [ebx + 068h]
    call SetTime
    mov ecx, dword ptr [ebp - 0ch]
    inc edi
    cmp edi, ecx
    jl SHORT L_1054c720
    mov edx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebp + 8]
    mov ebx, dword ptr [ebp - 4]
L_1054c76c:
    cmp dword ptr [ebp + 0ch], 0
    jle SHORT L_1054c784
    push ecx
    push edx
    mov ecx, ebx
    call SortKeys
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 0ch
L_1054c784:
    push eax
    mov eax, dword ptr [ebp - 010h]
    push eax
    mov ecx, ebx
    call SortKeys
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 0ch
_MovieObjects_54c5d0 ENDP
END

