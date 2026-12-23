.686p
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC typed_log_50b7b0
typed_log_50b7b0 PROC
    push ebp
    mov ebp, esp
    cmp dword ptr [ecx + 074h], 0
    jne L1050b815
    mov eax, dword ptr [ebp + 8]
    cmp dword ptr [eax], 080000001h
    je L1050b7db
    mov edx, dword ptr [ecx]
    push esi
    mov esi, dword ptr [ebp + 0ch]
    add eax, 4
    mov eax, dword ptr [eax]
    push esi
    push eax
    mov eax, dword ptr [edx + 050h]
    call eax
    pop esi
    pop ebp
    ret 8
L1050b7db:
    cmp dword ptr [eax + 0ch], 07fffffffh
    je L1050b7fb
    mov edx, dword ptr [ecx]
    push esi
    mov esi, dword ptr [ebp + 0ch]
    add eax, 8
    mov eax, dword ptr [eax]
    push esi
    push eax
    mov eax, dword ptr [edx + 050h]
    call eax
    pop esi
    pop ebp
    ret 8
L1050b7fb:
    mov edx, dword ptr [ecx]
    push esi
    mov esi, dword ptr [ebp + 0ch]
    lea eax, [ebp + 8]
    mov dword ptr [ebp + 8], 0
    mov eax, dword ptr [eax]
    push esi
    push eax
    mov eax, dword ptr [edx + 050h]
    call eax
    pop esi
L1050b815:
    pop ebp
    ret 8
typed_log_50b7b0 ENDP
END
