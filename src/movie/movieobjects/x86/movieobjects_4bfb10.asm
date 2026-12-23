.686p
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD, ref_eb1ac4:DWORD, ref_a8a4f0:DWORD, ref_9751a0:NEAR
.code
PUBLIC find_animation_set_index
find_animation_set_index PROC
    push ebp
    mov ebp, esp
    push ecx
    push ebx
    push esi
    mov ebx, ecx
    mov eax, dword ptr [ebx + 0164h]
    push edi
    xor edi, edi
    mov dword ptr [ebp - 4], eax
    test eax, eax
    jle L104bfb89
    jmp L104bfb30
    db 08dh,09bh,0,0,0,0
L104bfb30:
    mov eax, dword ptr [ebx + 0158h]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L104bfb83
    push ecx
    mov ecx, dword ptr [ref_eb1ac4]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L104bfb83
    mov esi, dword ptr [esi + 014h]
    cmp esi, -1
    jne L104bfb72
    mov esi, OFFSET ref_a8a4f0
L104bfb72:
    mov ecx, dword ptr [ebp + 8]
    push ecx
    push esi
    call ref_9751a0
    add esp, 8
    test eax, eax
    je L104bfb95
L104bfb83:
    inc edi
    cmp edi, dword ptr [ebp - 4]
    jl L104bfb30
L104bfb89:
    or eax, 0ffffffffh
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
L104bfb95:
    mov eax, edi
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
find_animation_set_index ENDP
END
