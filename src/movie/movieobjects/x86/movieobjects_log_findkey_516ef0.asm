.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD
EXTERN ref_eb31d4:DWORD
EXTERN ref_5166e0:NEAR
.code
PUBLIC LogFindKey
LogFindKey PROC
    push ebp
    mov ebp, esp
    mov edx, dword ptr [ecx + 068h]
    lea eax, [edx - 1]
    push esi
    test eax, eax
    jns SHORT L_516f06
    or eax, 0ffffffffh
    pop esi
    pop ebp
    ret 4
L_516f06:
    cmp eax, edx
    jge SHORT L_516f4e
    mov ecx, dword ptr [ecx + 05ch]
    mov eax, dword ptr [ecx + eax*4]
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je SHORT L_516f3c
    push ecx
    mov ecx, dword ptr [ref_eb31d4]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    jne SHORT L_516f3e
L_516f3c:
    xor esi, esi
L_516f3e:
    mov edx, dword ptr [ebp + 8]
    mov ecx, esi
    push edx
    call ref_5166e0
    pop esi
    pop ebp
    ret 4
L_516f4e:
    mov edx, dword ptr [ebp + 8]
    xor ecx, ecx
    push edx
    call ref_5166e0
    pop esi
    pop ebp
    ret 4
LogFindKey ENDP
END
