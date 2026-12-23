.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD
EXTERN ref_eb31d4:DWORD
.code
PUBLIC log_516e10
log_516e10 PROC
    push ebp
    mov ebp, esp
    push ecx
    mov eax, dword ptr [ebp + 8]
    push ebx
    push esi
    mov ebx, ecx
    mov ecx, dword ptr [ebx + 068h]
    push edi
    xor edi, edi
    mov dword ptr [eax], 07fffffffh
    mov dword ptr [ebp - 4], ecx
    test ecx, ecx
    jle SHORT L_516e93
    mov edi, edi
L_516e30:
    mov eax, dword ptr [ebx + 05ch]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je SHORT L_516e8a
    push ecx
    mov ecx, dword ptr [ref_eb31d4]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je SHORT L_516e8a
    mov eax, dword ptr [esi + 074h]
    test eax, eax
    je SHORT L_516e8a
    mov ecx, dword ptr [esi + 068h]
    mov eax, dword ptr [ecx + eax*4 - 4]
    cmp eax, 080000000h
    je SHORT L_516e8a
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [edx]
    cmp ecx, 07fffffffh
    je SHORT L_516e88
    cmp eax, ecx
    jle SHORT L_516e8a
L_516e88:
    mov dword ptr [edx], eax
L_516e8a:
    inc edi
    cmp edi, dword ptr [ebp - 4]
    jl SHORT L_516e30
    mov eax, dword ptr [ebp + 8]
L_516e93:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
log_516e10 ENDP
END
