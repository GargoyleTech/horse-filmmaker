.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD, ElementType:DWORD, TransformType:DWORD
EXTERN GetDag:NEAR
.code
PUBLIC find_transform_control
find_transform_control PROC
    push ebp
    mov ebp, esp
    push ecx
    push ebx
    push esi
    mov ebx, ecx
    mov eax, dword ptr [ebx + 068h]
    push edi
    xor edi, edi
    mov dword ptr [ebp - 4], eax
    test eax, eax
    jle L104d63ac
    jmp L104d6350
    db 08dh,0a4h,024h,0,0,0,0
    mov edi, edi
L104d6350:
    mov eax, dword ptr [ebx + 05ch]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L104d63a6
    push ecx
    mov ecx, dword ptr [ElementType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L104d63a6
    push ecx
    mov ecx, dword ptr [TransformType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L104d63a6
    mov ecx, esi
    call GetDag
    cmp eax, dword ptr [ebp + 8]
    je L104d63b7
L104d63a6:
    inc edi
    cmp edi, dword ptr [ebp - 4]
    jl L104d6350
L104d63ac:
    xor eax, eax
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
L104d63b7:
    pop edi
    mov eax, esi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
find_transform_control ENDP
END
