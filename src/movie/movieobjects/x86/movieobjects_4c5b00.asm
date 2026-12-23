.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_1a7470:NEAR
EXTERN fn_1e3170:NEAR
EXTERN fn_223170:NEAR
EXTERN fn_335830:NEAR
EXTERN fn_35d9c0:NEAR
EXTERN fn_35d9d0:NEAR
EXTERN fn_5d1990:NEAR
EXTERN data_f5eac4:DWORD
EXTERN data_eb131c:DWORD
EXTERN data_eb63a4:DWORD
EXTERN data_eb6384:DWORD
EXTERN data_b8e468:DWORD
EXTERN data_f5eac8:DWORD
EXTERN data_a8a7d4:DWORD
EXTERN data_e9a51c:DWORD
.code
PUBLIC dag_graph_helper
dag_graph_helper PROC
L4c5b00:
    push ebp
L4c5b01:
    mov ebp, esp
L4c5b03:
    sub esp, 014h
L4c5b06:
    push ebx
L4c5b07:
    push esi
L4c5b08:
    mov esi, ecx
L4c5b0a:
    cmp byte ptr [esi + 064h], 0
L4c5b0e:
    push edi
L4c5b0f:
    mov dword ptr [ebp - 8], esi
L4c5b12:
    jne near ptr L4c5be7
L4c5b18:
    push OFFSET data_b8e468
L4c5b1d:
    call fn_1e3170
L4c5b22:
    mov ebx, eax
L4c5b24:
    test ebx, ebx
L4c5b26:
    je near ptr L4c5be7
L4c5b2c:
    mov ecx, ebx
L4c5b2e:
    mov dword ptr [ebp - 4], 0ffffffffh
L4c5b35:
    call fn_335830
L4c5b3a:
    mov edi, dword ptr [ebp - 4]
L4c5b3d:
    mov esi, eax
L4c5b3f:
    cmp esi, edi
L4c5b41:
    je short L4c5b98
L4c5b43:
    push 0
L4c5b45:
    push edi
L4c5b46:
    lea ecx, [ebp - 4]
L4c5b49:
    call fn_35d9d0
L4c5b4e:
    mov dword ptr [ebp - 4], esi
L4c5b51:
    cmp esi, -1
L4c5b54:
    je short L4c5b87
L4c5b56:
    mov ecx, dword ptr [data_e9a51c]
L4c5b5c:
    mov eax, dword ptr [ecx]
L4c5b5e:
    mov edx, dword ptr [eax + 048h]
L4c5b61:
    push esi
L4c5b62:
    call edx
L4c5b64:
    test eax, eax
L4c5b66:
    je short L4c5b87
L4c5b68:
    mov edx, dword ptr [data_eb131c]
L4c5b6e:
    push ecx
L4c5b6f:
    mov ecx, esp
L4c5b71:
    mov dword ptr [ecx], edx
L4c5b73:
    mov edx, dword ptr [eax]
L4c5b75:
    mov ecx, eax
L4c5b77:
    mov eax, dword ptr [edx + 010h]
L4c5b7a:
    call eax
L4c5b7c:
    test al, al
L4c5b7e:
    jne short L4c5b87
L4c5b80:
    mov dword ptr [ebp - 4], 0ffffffffh
L4c5b87:
    mov ecx, dword ptr [ebp - 4]
L4c5b8a:
    push 0
L4c5b8c:
    push ecx
L4c5b8d:
    lea ecx, [ebp - 4]
L4c5b90:
    call fn_35d9c0
L4c5b95:
    mov edi, dword ptr [ebp - 4]
L4c5b98:
    mov esi, dword ptr [ebp + 8]
L4c5b9b:
    mov ecx, dword ptr [esi + 0ch]
L4c5b9e:
    xor eax, eax
L4c5ba0:
    test ecx, ecx
L4c5ba2:
    jle short L4c5bb9
L4c5ba4:
    mov edx, dword ptr [esi]
L4c5ba6:
    cmp dword ptr [edx], edi
L4c5ba8:
    je short L4c5bb4
L4c5baa:
    inc eax
L4c5bab:
    add edx, 4
L4c5bae:
    cmp eax, ecx
L4c5bb0:
    jl short L4c5ba6
L4c5bb2:
    jmp short L4c5bb9
L4c5bb4:
    cmp eax, -1
L4c5bb7:
    jne short L4c5bd0
L4c5bb9:
    lea edx, [ebp - 4]
L4c5bbc:
    push edx
L4c5bbd:
    push ecx
L4c5bbe:
    mov ecx, esi
L4c5bc0:
    call fn_1a7470
L4c5bc5:
    push esi
L4c5bc6:
    mov ecx, ebx
L4c5bc8:
    call dag_graph_helper
L4c5bcd:
    mov edi, dword ptr [ebp - 4]
L4c5bd0:
    cmp dword ptr [data_e9a51c], 0
L4c5bd7:
    je short L4c5be4
L4c5bd9:
    push 0
L4c5bdb:
    push edi
L4c5bdc:
    lea ecx, [ebp - 4]
L4c5bdf:
    call fn_35d9d0
L4c5be4:
    mov esi, dword ptr [ebp - 8]
L4c5be7:
    test byte ptr [data_f5eac8], 1
L4c5bee:
    jne short L4c5c11
L4c5bf0:
    mov ecx, dword ptr [data_e9a51c]
L4c5bf6:
    mov eax, dword ptr [ecx]
L4c5bf8:
    mov edx, dword ptr [eax + 0c8h]
L4c5bfe:
    or dword ptr [data_f5eac8], 1
L4c5c05:
    push OFFSET data_a8a7d4
L4c5c0a:
    push OFFSET data_f5eac4
L4c5c0f:
    call edx
L4c5c11:
    push 0
L4c5c13:
    push 0
L4c5c15:
    push ecx
L4c5c16:
    mov ecx, dword ptr [data_f5eac4]
L4c5c1c:
    mov eax, esp
L4c5c1e:
    push esi
L4c5c1f:
    mov dword ptr [eax], ecx
L4c5c21:
    call fn_223170
L4c5c26:
    mov ebx, eax
L4c5c28:
    add esp, 010h
L4c5c2b:
    test ebx, ebx
L4c5c2d:
    je near ptr L4c5cee
L4c5c33:
    mov ecx, ebx
L4c5c35:
    mov dword ptr [ebp - 4], 0ffffffffh
L4c5c3c:
    call fn_335830
L4c5c41:
    mov edi, dword ptr [ebp - 4]
L4c5c44:
    mov esi, eax
L4c5c46:
    cmp esi, edi
L4c5c48:
    je short L4c5c9f
L4c5c4a:
    push 0
L4c5c4c:
    push edi
L4c5c4d:
    lea ecx, [ebp - 4]
L4c5c50:
    call fn_35d9d0
L4c5c55:
    mov dword ptr [ebp - 4], esi
L4c5c58:
    cmp esi, -1
L4c5c5b:
    je short L4c5c8e
L4c5c5d:
    mov ecx, dword ptr [data_e9a51c]
L4c5c63:
    mov edx, dword ptr [ecx]
L4c5c65:
    mov eax, dword ptr [edx + 048h]
L4c5c68:
    push esi
L4c5c69:
    call eax
L4c5c6b:
    test eax, eax
L4c5c6d:
    je short L4c5c8e
L4c5c6f:
    mov edx, dword ptr [data_eb131c]
L4c5c75:
    push ecx
L4c5c76:
    mov ecx, esp
L4c5c78:
    mov dword ptr [ecx], edx
L4c5c7a:
    mov edx, dword ptr [eax]
L4c5c7c:
    mov ecx, eax
L4c5c7e:
    mov eax, dword ptr [edx + 010h]
L4c5c81:
    call eax
L4c5c83:
    test al, al
L4c5c85:
    jne short L4c5c8e
L4c5c87:
    mov dword ptr [ebp - 4], 0ffffffffh
L4c5c8e:
    mov ecx, dword ptr [ebp - 4]
L4c5c91:
    push 0
L4c5c93:
    push ecx
L4c5c94:
    lea ecx, [ebp - 4]
L4c5c97:
    call fn_35d9c0
L4c5c9c:
    mov edi, dword ptr [ebp - 4]
L4c5c9f:
    mov esi, dword ptr [ebp + 8]
L4c5ca2:
    mov ecx, dword ptr [esi + 0ch]
L4c5ca5:
    xor eax, eax
L4c5ca7:
    test ecx, ecx
L4c5ca9:
    jle short L4c5cc3
L4c5cab:
    mov edx, dword ptr [esi]
L4c5cad:
    db 08dh, 049h, 000h ; alignment NOP
L4c5cb0:
    cmp dword ptr [edx], edi
L4c5cb2:
    je short L4c5cbe
L4c5cb4:
    inc eax
L4c5cb5:
    add edx, 4
L4c5cb8:
    cmp eax, ecx
L4c5cba:
    jl short L4c5cb0
L4c5cbc:
    jmp short L4c5cc3
L4c5cbe:
    cmp eax, -1
L4c5cc1:
    jne short L4c5cda
L4c5cc3:
    lea edx, [ebp - 4]
L4c5cc6:
    push edx
L4c5cc7:
    push ecx
L4c5cc8:
    mov ecx, esi
L4c5cca:
    call fn_1a7470
L4c5ccf:
    push esi
L4c5cd0:
    mov ecx, ebx
L4c5cd2:
    call dag_graph_helper
L4c5cd7:
    mov edi, dword ptr [ebp - 4]
L4c5cda:
    cmp dword ptr [data_e9a51c], 0
L4c5ce1:
    je short L4c5cee
L4c5ce3:
    push 0
L4c5ce5:
    push edi
L4c5ce6:
    lea ecx, [ebp - 4]
L4c5ce9:
    call fn_35d9d0
L4c5cee:
    mov eax, dword ptr [data_e9a51c]
L4c5cf3:
    mov ecx, dword ptr [ebp - 8]
L4c5cf6:
    mov esi, dword ptr [eax]
L4c5cf8:
    call fn_335830
L4c5cfd:
    mov ecx, dword ptr [data_e9a51c]
L4c5d03:
    mov edx, dword ptr [esi + 01cch]
L4c5d09:
    push eax
L4c5d0a:
    call edx
L4c5d0c:
    mov dword ptr [ebp - 8], eax
L4c5d0f:
    test eax, eax
L4c5d11:
    je near ptr L4c5ee3
L4c5d17:
    mov ecx, dword ptr [data_e9a51c]
L4c5d1d:
    mov eax, dword ptr [ecx]
L4c5d1f:
    mov edx, dword ptr [ebp - 8]
L4c5d22:
    mov eax, dword ptr [eax + 0164h]
L4c5d28:
    push edx
L4c5d29:
    call eax
L4c5d2b:
    test eax, eax
L4c5d2d:
    je near ptr L4c5ec4
L4c5d33:
    mov esi, dword ptr [eax + 8]
L4c5d36:
    test esi, esi
L4c5d38:
    je near ptr L4c5ec4
L4c5d3e:
    mov ecx, dword ptr [data_e9a51c]
L4c5d44:
    mov edi, dword ptr [ecx]
L4c5d46:
    mov ecx, esi
L4c5d48:
    call fn_335830
L4c5d4d:
    mov ecx, dword ptr [data_e9a51c]
L4c5d53:
    mov edx, dword ptr [edi + 048h]
L4c5d56:
    push eax
L4c5d57:
    call edx
L4c5d59:
    test eax, eax
L4c5d5b:
    je near ptr L4c5ec4
L4c5d61:
    push ecx
L4c5d62:
    mov ecx, dword ptr [data_eb63a4]
L4c5d68:
    mov eax, esp
L4c5d6a:
    mov dword ptr [eax], ecx
L4c5d6c:
    mov edx, dword ptr [esi]
L4c5d6e:
    mov eax, dword ptr [edx + 010h]
L4c5d71:
    mov ecx, esi
L4c5d73:
    call eax
L4c5d75:
    test al, al
L4c5d77:
    je near ptr L4c5ec4
L4c5d7d:
    mov ecx, esi
L4c5d7f:
    call fn_5d1990
L4c5d84:
    mov dword ptr [ebp - 010h], eax
L4c5d87:
    test eax, eax
L4c5d89:
    je near ptr L4c5ec4
L4c5d8f:
    mov edx, dword ptr [eax + 070h]
L4c5d92:
    xor ecx, ecx
L4c5d94:
    mov dword ptr [ebp - 014h], edx
L4c5d97:
    mov dword ptr [ebp - 0ch], ecx
L4c5d9a:
    test edx, edx
L4c5d9c:
    jle near ptr L4c5ec4
L4c5da2:
    jmp short L4c5da7
L4c5da4:
    mov eax, dword ptr [ebp - 010h]
L4c5da7:
    mov edx, dword ptr [eax + 064h]
L4c5daa:
    mov eax, dword ptr [edx + ecx*4]
L4c5dad:
    mov ecx, dword ptr [data_e9a51c]
L4c5db3:
    mov edx, dword ptr [ecx]
L4c5db5:
    push eax
L4c5db6:
    mov eax, dword ptr [edx + 048h]
L4c5db9:
    call eax
L4c5dbb:
    mov esi, eax
L4c5dbd:
    test esi, esi
L4c5dbf:
    je near ptr L4c5eb4
L4c5dc5:
    push ecx
L4c5dc6:
    mov ecx, dword ptr [data_eb6384]
L4c5dcc:
    mov eax, esp
L4c5dce:
    mov dword ptr [eax], ecx
L4c5dd0:
    mov edx, dword ptr [esi]
L4c5dd2:
    mov eax, dword ptr [edx + 010h]
L4c5dd5:
    mov ecx, esi
L4c5dd7:
    call eax
L4c5dd9:
    test al, al
L4c5ddb:
    je near ptr L4c5eb4
L4c5de1:
    mov ecx, dword ptr [data_e9a51c]
L4c5de7:
    mov edx, dword ptr [ecx]
L4c5de9:
    mov eax, dword ptr [esi + 05ch]
L4c5dec:
    mov edx, dword ptr [edx + 048h]
L4c5def:
    push eax
L4c5df0:
    call edx
L4c5df2:
    mov ebx, eax
L4c5df4:
    test ebx, ebx
L4c5df6:
    je near ptr L4c5eb4
L4c5dfc:
    mov ecx, ebx
L4c5dfe:
    mov dword ptr [ebp - 4], 0ffffffffh
L4c5e05:
    call fn_335830
L4c5e0a:
    mov edi, dword ptr [ebp - 4]
L4c5e0d:
    mov esi, eax
L4c5e0f:
    cmp esi, edi
L4c5e11:
    je short L4c5e68
L4c5e13:
    push 0
L4c5e15:
    push edi
L4c5e16:
    lea ecx, [ebp - 4]
L4c5e19:
    call fn_35d9d0
L4c5e1e:
    mov dword ptr [ebp - 4], esi
L4c5e21:
    cmp esi, -1
L4c5e24:
    je short L4c5e57
L4c5e26:
    mov ecx, dword ptr [data_e9a51c]
L4c5e2c:
    mov eax, dword ptr [ecx]
L4c5e2e:
    mov edx, dword ptr [eax + 048h]
L4c5e31:
    push esi
L4c5e32:
    call edx
L4c5e34:
    test eax, eax
L4c5e36:
    je short L4c5e57
L4c5e38:
    mov edx, dword ptr [data_eb131c]
L4c5e3e:
    push ecx
L4c5e3f:
    mov ecx, esp
L4c5e41:
    mov dword ptr [ecx], edx
L4c5e43:
    mov edx, dword ptr [eax]
L4c5e45:
    mov ecx, eax
L4c5e47:
    mov eax, dword ptr [edx + 010h]
L4c5e4a:
    call eax
L4c5e4c:
    test al, al
L4c5e4e:
    jne short L4c5e57
L4c5e50:
    mov dword ptr [ebp - 4], 0ffffffffh
L4c5e57:
    mov ecx, dword ptr [ebp - 4]
L4c5e5a:
    push 0
L4c5e5c:
    push ecx
L4c5e5d:
    lea ecx, [ebp - 4]
L4c5e60:
    call fn_35d9c0
L4c5e65:
    mov edi, dword ptr [ebp - 4]
L4c5e68:
    mov esi, dword ptr [ebp + 8]
L4c5e6b:
    mov ecx, dword ptr [esi + 0ch]
L4c5e6e:
    xor eax, eax
L4c5e70:
    test ecx, ecx
L4c5e72:
    jle short L4c5e89
L4c5e74:
    mov edx, dword ptr [esi]
L4c5e76:
    cmp dword ptr [edx], edi
L4c5e78:
    je short L4c5e84
L4c5e7a:
    inc eax
L4c5e7b:
    add edx, 4
L4c5e7e:
    cmp eax, ecx
L4c5e80:
    jl short L4c5e76
L4c5e82:
    jmp short L4c5e89
L4c5e84:
    cmp eax, -1
L4c5e87:
    jne short L4c5ea0
L4c5e89:
    lea edx, [ebp - 4]
L4c5e8c:
    push edx
L4c5e8d:
    push ecx
L4c5e8e:
    mov ecx, esi
L4c5e90:
    call fn_1a7470
L4c5e95:
    push esi
L4c5e96:
    mov ecx, ebx
L4c5e98:
    call dag_graph_helper
L4c5e9d:
    mov edi, dword ptr [ebp - 4]
L4c5ea0:
    cmp dword ptr [data_e9a51c], 0
L4c5ea7:
    je short L4c5eb4
L4c5ea9:
    push 0
L4c5eab:
    push edi
L4c5eac:
    lea ecx, [ebp - 4]
L4c5eaf:
    call fn_35d9d0
L4c5eb4:
    mov ecx, dword ptr [ebp - 0ch]
L4c5eb7:
    inc ecx
L4c5eb8:
    mov dword ptr [ebp - 0ch], ecx
L4c5ebb:
    cmp ecx, dword ptr [ebp - 014h]
L4c5ebe:
    jl near ptr L4c5da4
L4c5ec4:
    mov ecx, dword ptr [data_e9a51c]
L4c5eca:
    mov eax, dword ptr [ecx]
L4c5ecc:
    mov edx, dword ptr [ebp - 8]
L4c5ecf:
    mov eax, dword ptr [eax + 01d0h]
L4c5ed5:
    push edx
L4c5ed6:
    call eax
L4c5ed8:
    mov dword ptr [ebp - 8], eax
L4c5edb:
    test eax, eax
L4c5edd:
    jne near ptr L4c5d17
L4c5ee3:
    pop edi
L4c5ee4:
    pop esi
L4c5ee5:
    pop ebx
L4c5ee6:
    mov esp, ebp
L4c5ee8:
    pop ebp
L4c5ee9:
    ret 4
dag_graph_helper ENDP
END
