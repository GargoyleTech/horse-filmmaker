.686p
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD
EXTERN ref_eb31d4:DWORD
.code
PUBLIC typed_log_50e060
typed_log_50e060 PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ecx + 068h]
    dec eax
    push esi
    js L1050e0b4
    mov ecx, dword ptr [ecx + 05ch]
    mov eax, dword ptr [ecx + eax*4]
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L1050e0a0
    push ecx
    mov ecx, dword ptr [ref_eb31d4]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L1050e0a0
    mov ecx, esi
    jmp L1050e0a2
L1050e0a0:
    xor ecx, ecx
L1050e0a2:
    mov eax, dword ptr [ebp + 0ch]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 0a0h]
    push eax
    mov eax, dword ptr [ebp + 8]
    push eax
    call edx
L1050e0b4:
    pop esi
    pop ebp
    ret 8
typed_log_50e060 ENDP
END
