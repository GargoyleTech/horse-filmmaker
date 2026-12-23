.686p
.model flat
OPTION CASEMAP:NONE
EXTERN FindConstraint:NEAR, InstanceConstraint:NEAR, SetSlave:NEAR
EXTERN InsertWeights:NEAR, AddHandles:NEAR, DestroyVector:NEAR
.code
PUBLIC create_constraint
create_constraint PROC
    push ebp
    mov ebp, esp
    sub esp, 014h
    push ebx
    mov ebx, dword ptr [ebp + 010h]
    test ebx, ebx
    je L103fb0ee
    mov eax, dword ptr [ebp + 014h]
    cmp dword ptr [eax + 0ch], 0
    jle L103fb0ee
    push edi
    mov edi, dword ptr [ebp + 0ch]
    cmp edi, 4
    jne L103fb040
    pop edi
    xor eax, eax
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L103fb040:
    push esi
    push edi
    push ebx
    call FindConstraint
    mov esi, eax
    xor eax, eax
    add esp, 8
    cmp esi, eax
    jne L103fb08a
    mov eax, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebx + 038h]
    lea edx, [ebp + 010h]
    push edx
    push edi
    push eax
    mov dword ptr [ebp + 010h], ecx
    call InstanceConstraint
    mov esi, eax
    add esp, 0ch
    test esi, esi
    jne L103fb077
    pop esi
    pop edi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L103fb077:
    push ebx
    mov ecx, esi
    call SetSlave
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 03ch]
    mov ecx, esi
    call eax
    xor eax, eax
L103fb08a:
    mov ecx, dword ptr [ebp + 014h]
    mov ebx, dword ptr [ecx + 0ch]
    push ebx
    push eax
    lea ecx, [ebp - 014h]
    mov dword ptr [ebp - 014h], eax
    mov dword ptr [ebp - 010h], eax
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 4], eax
    mov dword ptr [ebp - 8], eax
    call InsertWeights
    mov edx, dword ptr [ebp - 014h]
    test ebx, ebx
    jle L103fb0b9
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, ebx
    mov edi, edx
    rep stosd
L103fb0b9:
    mov eax, dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebp + 014h]
    push 0
    push eax
    push edx
    mov edx, dword ptr [ecx]
    push edx
    push ebx
    mov ecx, esi
    call AddHandles
    cmp byte ptr [ebp + 020h], 0
    je L103fb0dd
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 8]
    mov ecx, esi
    call edx
L103fb0dd:
    lea ecx, [ebp - 014h]
    call DestroyVector
    mov eax, esi
    pop esi
    pop edi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L103fb0ee:
    xor eax, eax
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
create_constraint ENDP
END
