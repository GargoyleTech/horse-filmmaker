.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN AimType:DWORD
EXTERN CreateConstraint:NEAR, GetParent:NEAR, SetUpVector:NEAR
.code
PUBLIC create_aim_constraint
create_aim_constraint PROC
    push ebp
    mov ebp, esp
    movss xmm0, dword ptr [ebp + 018h]
    mov eax, dword ptr [ebp + 014h]
    mov edx, dword ptr [ebp + 0ch]
    push ebx
    push esi
    push edi
    xor esi, esi
    push esi
    push ecx
    mov ecx, dword ptr [ebp + 010h]
    movss dword ptr [esp], xmm0
    push eax
    mov eax, dword ptr [ebp + 8]
    push ecx
    push edx
    push 3
    push eax
    call CreateConstraint
    add esp, 01ch
    test eax, eax
    je L103fb2c2
    lea esi, [eax + 4]
    test esi, esi
    je L103fb29f
    push ecx
    mov ecx, dword ptr [AimType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L103fb29f
    add esi, -4
    test esi, esi
    je L103fb2c2
    mov ebx, dword ptr [ebp + 020h]
    cmp ebx, 3
    je L103fb2a6
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 044h]
    mov ecx, esi
    xor edi, edi
    call eax
    test eax, eax
    je L103fb2a9
    cmp ebx, 2
    jne L103fb2a9
    mov ecx, eax
    call GetParent
    mov edi, eax
    jmp L103fb2a9
L103fb29f:
    xor eax, eax
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret 
L103fb2a6:
    mov edi, dword ptr [ebp + 024h]
L103fb2a9:
    mov ecx, dword ptr [ebp + 014h]
    mov edx, dword ptr [ebp + 01ch]
    push edi
    push ecx
    push edx
    mov ecx, esi
    call SetUpVector
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 8]
    mov ecx, esi
    call edx
L103fb2c2:
    pop edi
    mov eax, esi
    pop esi
    pop ebx
    pop ebp
    ret 
create_aim_constraint ENDP
END
