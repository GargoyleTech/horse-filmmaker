.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD
EXTERN ref_eb31d4:DWORD
EXTERN ref_54c4c0:NEAR
EXTERN ref_97adb0:NEAR
EXTERN ref_3777a0:NEAR
.code
PUBLIC scale_54d710
scale_54d710 PROC
    push ebp
    mov ebp, esp
    sub esp, 010h
    push ebx
    push esi
    push edi
    mov edi, ecx
    mov eax, dword ptr [edi + 068h]
    xor ebx, ebx
    mov dword ptr [ebp - 8], eax
    test eax, eax
    jle SHORT L_54d77a
    jmp SHORT L_54d730
    db 8Dh,0A4h,24h,00h,00h,00h,00h
L_54d730:
    mov eax, dword ptr [edi + 05ch]
    mov eax, dword ptr [eax + ebx*4]
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je SHORT L_54d774
    push ecx
    mov ecx, dword ptr [ref_eb31d4]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je SHORT L_54d774
    movss xmm0, dword ptr [ebp + 8]
    push ecx
    mov ecx, esi
    movss dword ptr [esp], xmm0
    call ref_54c4c0
L_54d774:
    inc ebx
    cmp ebx, dword ptr [ebp - 8]
    jl SHORT L_54d730
L_54d77a:
    add edi, 084h
    mov dword ptr [ebp - 8], 4
L_54d787:
    mov ebx, dword ptr [edi + 0ch]
    xor esi, esi
    test ebx, ebx
    jle SHORT L_54d7c6
L_54d790:
    mov ecx, dword ptr [edi]
    mov edx, dword ptr [ecx + esi*4]
    movss xmm0, dword ptr [ebp + 8]
    push ecx
    lea eax, [ebp - 010h]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 4]
    mov dword ptr [ebp - 4], edx
    call ref_97adb0
    mov ecx, dword ptr [ebp - 4]
    lea edx, [ebp - 0ch]
    push edx
    mov dword ptr [ebp - 0ch], ecx
    push esi
    mov ecx, edi
    call ref_3777a0
    inc esi
    cmp esi, ebx
    jl SHORT L_54d790
L_54d7c6:
    add edi, 018h
    dec dword ptr [ebp - 8]
    jne SHORT L_54d787
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
scale_54d710 ENDP
END
