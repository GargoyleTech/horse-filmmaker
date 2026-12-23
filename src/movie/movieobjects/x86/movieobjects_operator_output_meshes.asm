; Find meshes reachable through the output attributes of an IDmeOperator.
; The local procedure name describes the observed behavior.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN operator_tree_left_child:NEAR
EXTERN operator_tree_find_insertion_position:NEAR
EXTERN operator_tree_find:NEAR
EXTERN operator_tree_remove_all:NEAR
EXTERN operator_tree_insert_rebalance:NEAR
EXTERN operator_pointer_less:NEAR
EXTERN operator_vector_grow:NEAR
EXTERN mesh_vector_grow:NEAR
EXTERN operator_tree_new_node:NEAR
EXTERN v_memmove:NEAR
EXTERN __imp__g_pMemAlloc:BYTE
EXTERN mesh_class_type:BYTE
EXTERN operator_class_type:BYTE
.code
PUBLIC collect_operator_output_meshes
collect_operator_output_meshes PROC
    push ebp
    mov ebp, esp
    sub esp, 054h
    push ebx
    mov ebx, dword ptr [ebp + 8]
    xor eax, eax
    push esi
    push edi
    cmp dword ptr [ebp + 0ch], eax
    jne short loc_4f7b0a
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
loc_4f7b0a:
    push 1
    lea ecx, [ebp - 024h]
    mov dword ptr [ebp - 024h], eax
    mov dword ptr [ebp - 020h], eax
    mov dword ptr [ebp - 01ch], eax
    mov dword ptr [ebp - 018h], eax
    mov dword ptr [ebp - 014h], eax
    call operator_vector_grow
    mov esi, dword ptr [ebp - 018h]
    mov edi, dword ptr [ebp - 024h]
    inc esi
    lea eax, [esi - 1]
    mov dword ptr [ebp - 014h], edi
    test eax, eax
    jle short loc_4f7b46
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [edi + 4]
    push edi
    push ecx
    call v_memmove
    add esp, 0ch
loc_4f7b46:
    xor ecx, ecx
    cmp edi, ecx
    je short loc_4f7b51
    mov edx, dword ptr [ebp + 0ch]
    mov dword ptr [edi], edx
loc_4f7b51:
    mov dword ptr [ebp - 054h], OFFSET operator_pointer_less
    mov dword ptr [ebp - 050h], ecx
    mov dword ptr [ebp - 04ch], ecx
    mov dword ptr [ebp - 048h], ecx
    mov dword ptr [ebp - 044h], 0ffffh
    mov dword ptr [ebp - 040h], 0ffffffffh
    mov dword ptr [ebp - 03ch], ecx
    cmp esi, ecx
    je near ptr loc_4f7e05
    ALIGN 16
loc_4f7b80:
    mov eax, dword ptr [edi + esi*4 - 4]
    dec esi
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 018h], esi
    cmp eax, ecx
    je near ptr loc_4f7dfb
    add eax, 4
    mov dword ptr [ebp - 8], eax
    lea eax, [ebp + 0fh]
    push eax
    lea ecx, [ebp - 4]
    push ecx
    lea edx, [ebp - 8]
    push edx
    lea ecx, [ebp - 054h]
    call operator_tree_find_insertion_position
    lea ecx, [ebp - 054h]
    call operator_tree_new_node
    mov dx, word ptr [ebp - 4]
    movzx ecx, ax
    mov eax, dword ptr [ebp - 050h]
    mov esi, ecx
    lea esi, [esi + esi*2]
    add esi, esi
    add esi, esi
    mov edi, 0ffffh
    mov word ptr [esi + eax*1 + 2], di
    mov word ptr [esi + eax*1], di
    xor edi, edi
    mov word ptr [esi + eax*1 + 6], di
    mov edi, 0ffffh
    mov word ptr [esi + eax*1 + 4], dx
    cmp dx, di
    je short loc_4f7c05
    cmp byte ptr [ebp + 0fh], 0
    movzx edx, dx
    lea edx, [edx + edx*2]
    je short loc_4f7bfe
    mov word ptr [eax + edx*4], cx
    jmp short loc_4f7c09
loc_4f7bfe:
    mov word ptr [eax + edx*4 + 2], cx
    jmp short loc_4f7c09
loc_4f7c05:
    mov word ptr [ebp - 044h], cx
loc_4f7c09:
    push ecx
    lea ecx, [ebp - 054h]
    call operator_tree_insert_rebalance
    mov eax, dword ptr [ebp - 050h]
    inc word ptr [ebp - 042h]
    lea esi, [esi + eax*1 + 8]
    xor edi, edi
    cmp esi, edi
    je short loc_4f7c28
    mov ecx, dword ptr [ebp - 8]
    mov dword ptr [esi], ecx
loc_4f7c28:
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 038h], edi
    mov dword ptr [ebp - 034h], edi
    mov dword ptr [ebp - 030h], edi
    mov dword ptr [ebp - 02ch], edi
    mov dword ptr [ebp - 028h], edi
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 014h]
    lea eax, [ebp - 038h]
    push eax
    call edx
    xor eax, eax
    mov dword ptr [ebp - 8], eax
    cmp dword ptr [ebp - 02ch], edi
    jle near ptr loc_4f7db2
loc_4f7c53:
    mov ecx, dword ptr [ebp - 038h]
    mov edx, dword ptr [ecx + eax*4]
    mov edi, dword ptr [edx + 8]
    test edi, edi
    je near ptr loc_4f7da0
    push ecx
    mov ecx, dword ptr [mesh_class_type]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, edi
    call eax
    test al, al
    je short loc_4f7cef
    mov esi, dword ptr [ebx + 0ch]
    xor eax, eax
    test esi, esi
    jle short loc_4f7c9d
    mov ecx, dword ptr [ebx]
loc_4f7c87:
    cmp dword ptr [ecx], edi
    je short loc_4f7c95
    inc eax
    add ecx, 4
    cmp eax, esi
    jl short loc_4f7c87
    jmp short loc_4f7c9d
loc_4f7c95:
    test eax, eax
    jns near ptr loc_4f7da0
loc_4f7c9d:
    mov eax, dword ptr [ebx + 4]
    lea ecx, [esi + 1]
    cmp ecx, eax
    jle short loc_4f7cb4
    mov edx, esi
    sub edx, eax
    inc edx
    push edx
    mov ecx, ebx
    call mesh_vector_grow
loc_4f7cb4:
    inc dword ptr [ebx + 0ch]
    mov eax, dword ptr [ebx + 0ch]
    mov ecx, dword ptr [ebx]
    sub eax, esi
    dec eax
    mov dword ptr [ebx + 010h], ecx
    test eax, eax
    jle short loc_4f7cdb
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call v_memmove
    add esp, 0ch
loc_4f7cdb:
    mov ecx, dword ptr [ebx]
    lea eax, [ecx + esi*4]
    test eax, eax
    je near ptr loc_4f7da0
    mov dword ptr [eax], edi
    jmp near ptr loc_4f7da0
loc_4f7cef:
    mov edx, dword ptr [operator_class_type]
    push ecx
    mov eax, esp
    mov dword ptr [eax], edx
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 010h]
    mov ecx, edi
    call edx
    test al, al
    je near ptr loc_4f7da0
    add edi, -4
    mov dword ptr [ebp - 010h], edi
    je near ptr loc_4f7da0
    lea eax, [ebp - 0ch]
    add edi, 4
    push eax
    lea ecx, [ebp - 054h]
    mov dword ptr [ebp - 0ch], edi
    call operator_tree_find
    movzx esi, ax
    mov eax, esi
    test eax, eax
    js short loc_4f7d50
    cmp eax, dword ptr [ebp - 04ch]
    jge short loc_4f7d50
    cmp si, word ptr [ebp - 03eh]
    ja short loc_4f7d50
    push esi
    lea ecx, [ebp - 054h]
    call operator_tree_left_child
    cmp ax, si
    setne al
    test al, al
    jne short loc_4f7da0
loc_4f7d50:
    mov eax, dword ptr [ebp - 018h]
    mov ecx, dword ptr [ebp - 020h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short loc_4f7d6e
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 024h]
    call operator_vector_grow
    mov eax, dword ptr [ebp - 018h]
loc_4f7d6e:
    mov edi, dword ptr [ebp - 024h]
    inc eax
    mov dword ptr [ebp - 018h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 014h], edi
    test eax, eax
    jle short loc_4f7d94
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [edi + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call v_memmove
    add esp, 0ch
loc_4f7d94:
    lea eax, [edi + esi*4]
    test eax, eax
    je short loc_4f7da0
    mov ecx, dword ptr [ebp - 010h]
    mov dword ptr [eax], ecx
loc_4f7da0:
    mov eax, dword ptr [ebp - 8]
    inc eax
    mov dword ptr [ebp - 8], eax
    cmp eax, dword ptr [ebp - 02ch]
    jl near ptr loc_4f7c53
    xor edi, edi
loc_4f7db2:
    mov eax, dword ptr [ebp - 038h]
    mov dword ptr [ebp - 02ch], edi
    cmp dword ptr [ebp - 030h], edi
    jl short loc_4f7dd9
    cmp eax, edi
    je short loc_4f7dd6
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    mov dword ptr [ebp - 038h], eax
loc_4f7dd6:
    mov dword ptr [ebp - 034h], edi
loc_4f7dd9:
    mov dword ptr [ebp - 028h], eax
    cmp dword ptr [ebp - 030h], edi
    jl short loc_4f7df5
    test eax, eax
    je short loc_4f7df5
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_4f7df5:
    mov esi, dword ptr [ebp - 018h]
    mov edi, dword ptr [ebp - 024h]
loc_4f7dfb:
    xor ecx, ecx
    cmp esi, ecx
    jne near ptr loc_4f7b80
loc_4f7e05:
    mov ebx, dword ptr [ebx + 0ch]
    lea ecx, [ebp - 054h]
    call operator_tree_remove_all
    cmp dword ptr [ebp - 048h], 0
    jl short loc_4f7e43
    mov eax, dword ptr [ebp - 050h]
    test eax, eax
    je short loc_4f7e43
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    test eax, eax
    je short loc_4f7e43
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_4f7e43:
    cmp dword ptr [ebp - 01ch], 0
    jl short loc_4f7e5d
    test edi, edi
    je short loc_4f7e5d
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 014h]
    push edi
    call eax
loc_4f7e5d:
    pop edi
    pop esi
    mov eax, ebx
    pop ebx
    mov esp, ebp
    pop ebp
    ret
collect_operator_output_meshes ENDP
END
