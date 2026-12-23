.686p
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC insert_selection_edges
insert_selection_edges PROC
    push ebp
    mov ebp, esp
    push ebx
    push esi
    mov esi, ecx
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0cch]
    push edi
    call edx
    mov ecx, dword ptr [ebp + 01ch]
    mov eax, dword ptr [esi]
    mov edi, dword ptr [ebp + 8]
    mov edx, dword ptr [eax + 04ch]
    push ecx
    push edi
    mov ecx, esi
    call edx
    cmp dword ptr [edi + 0ch], 07fffffffh
    mov eax, dword ptr [edi]
    sete bl
    cmp eax, 080000001h
    jne L1050c22a
    mov eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [ebp + 0ch]
    mov dword ptr [eax], 0
    mov dword ptr [ecx], 0
    jmp L1050c261
L1050c22a:
    cmp eax, dword ptr [edi + 4]
    jne L1050c238
    dec eax
    mov dword ptr [ebp + 01ch], eax
    lea eax, [ebp + 01ch]
    jmp L1050c23a
L1050c238:
    mov eax, edi
L1050c23a:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [esi]
    push 0
    push eax
    mov eax, dword ptr [edx + 07ch]
    mov ecx, esi
    call eax
    mov ecx, dword ptr [ebp + 0ch]
    mov dword ptr [ecx], eax
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edi + 4]
    mov edx, dword ptr [edx + 07ch]
    push 0
    push eax
    mov ecx, esi
    call edx
    mov ecx, dword ptr [ebp + 010h]
    mov dword ptr [ecx], eax
L1050c261:
    test bl, bl
    je L1050c27a
    mov eax, dword ptr [esi + 074h]
    mov edx, dword ptr [ebp + 014h]
    mov ecx, dword ptr [ebp + 018h]
    pop edi
    dec eax
    pop esi
    mov dword ptr [edx], eax
    mov dword ptr [ecx], eax
    pop ebx
    pop ebp
    ret 018h
L1050c27a:
    mov ecx, dword ptr [edi + 8]
    lea eax, [edi + 8]
    cmp dword ptr [edi + 0ch], ecx
    jne L1050c28c
    dec ecx
    mov dword ptr [ebp + 0ch], ecx
    lea eax, [ebp + 0ch]
L1050c28c:
    mov eax, dword ptr [eax]
    mov edx, dword ptr [esi]
    push 0
    push eax
    mov eax, dword ptr [edx + 07ch]
    mov ecx, esi
    call eax
    mov ecx, dword ptr [ebp + 014h]
    mov dword ptr [ecx], eax
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edi + 0ch]
    mov edx, dword ptr [edx + 07ch]
    push 0
    push eax
    mov ecx, esi
    call edx
    mov ecx, dword ptr [ebp + 018h]
    pop edi
    pop esi
    mov dword ptr [ecx], eax
    pop ebx
    pop ebp
    ret 018h
insert_selection_edges ENDP
END
