.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_213e30:NEAR
EXTERN fn_267dd0:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN bulk_qangle:NEAR
EXTERN find_key_range:NEAR
EXTERN fn_52a190:NEAR
EXTERN fn_974fe0:NEAR
.code
PUBLIC keyrange_qangle
keyrange_qangle PROC
L563db0:
    push ebp
L563db1:
    mov ebp, esp
L563db3:
    push ecx
L563db4:
    push ebx
L563db5:
    push esi
L563db6:
    mov esi, dword ptr [ebp + 010h]
L563db9:
    xor eax, eax
L563dbb:
    push edi
L563dbc:
    mov edi, dword ptr [ebp + 014h]
L563dbf:
    mov dword ptr [esi + 0ch], eax
L563dc2:
    mov ebx, ecx
L563dc4:
    mov dword ptr [edi + 0ch], eax
L563dc7:
    cmp dword ptr [ebx + 074h], eax
L563dca:
    je near ptr L563fb8
L563dd0:
    mov edx, dword ptr [ebp + 0ch]
L563dd3:
    lea eax, [ebp + 010h]
L563dd6:
    push eax
L563dd7:
    mov eax, dword ptr [ebp + 8]
L563dda:
    lea ecx, [ebp - 4]
L563ddd:
    push ecx
L563dde:
    push edx
L563ddf:
    push eax
L563de0:
    mov ecx, ebx
L563de2:
    call find_key_range
L563de7:
    cmp byte ptr [ebp + 018h], 0
L563deb:
    je near ptr L563e72
L563df1:
    mov eax, dword ptr [ebp + 8]
L563df4:
    cmp eax, 080000001h
L563df9:
    je short L563e72
L563dfb:
    cmp dword ptr [ebp + 010h], 0
L563dff:
    je short L563e0c
L563e01:
    mov ecx, dword ptr [ebx + 068h]
L563e04:
    mov edx, dword ptr [ebp - 4]
L563e07:
    cmp eax, dword ptr [ecx + edx*4]
L563e0a:
    jge short L563e72
L563e0c:
    push eax
L563e0d:
    mov ecx, ebx
L563e0f:
    call fn_52a190
L563e14:
    push eax
L563e15:
    mov eax, dword ptr [edi + 0ch]
L563e18:
    push eax
L563e19:
    mov ecx, edi
L563e1b:
    call fn_213e30
L563e20:
    mov edi, dword ptr [esi + 0ch]
L563e23:
    mov eax, dword ptr [esi + 4]
L563e26:
    lea ecx, [edi + 1]
L563e29:
    cmp ecx, eax
L563e2b:
    jle short L563e3a
L563e2d:
    mov edx, edi
L563e2f:
    sub edx, eax
L563e31:
    inc edx
L563e32:
    push edx
L563e33:
    mov ecx, esi
L563e35:
    call fn_2bdbd0
L563e3a:
    inc dword ptr [esi + 0ch]
L563e3d:
    mov eax, dword ptr [esi + 0ch]
L563e40:
    mov ecx, dword ptr [esi]
L563e42:
    sub eax, edi
L563e44:
    dec eax
L563e45:
    mov dword ptr [esi + 010h], ecx
L563e48:
    test eax, eax
L563e4a:
    jle short L563e61
L563e4c:
    add eax, eax
L563e4e:
    add eax, eax
L563e50:
    lea ecx, [ecx + edi*4]
L563e53:
    push eax
L563e54:
    push ecx
L563e55:
    add ecx, 4
L563e58:
    push ecx
L563e59:
    call fn_974fe0
L563e5e:
    add esp, 0ch
L563e61:
    mov ecx, dword ptr [esi]
L563e63:
    lea edi, [ecx + edi*4]
L563e66:
    test edi, edi
L563e68:
    je short L563e6f
L563e6a:
    mov edx, dword ptr [ebp + 8]
L563e6d:
    mov dword ptr [edi], edx
L563e6f:
    mov edi, dword ptr [ebp + 014h]
L563e72:
    mov eax, dword ptr [ebp - 4]
L563e75:
    mov ecx, dword ptr [ebx + 098h]
L563e7b:
    lea eax, [eax + eax*2]
L563e7e:
    lea edx, [ecx + eax*4]
L563e81:
    mov eax, dword ptr [ebp + 010h]
L563e84:
    mov ecx, dword ptr [edi + 0ch]
L563e87:
    push edx
L563e88:
    push eax
L563e89:
    push ecx
L563e8a:
    mov ecx, edi
L563e8c:
    call bulk_qangle
L563e91:
    mov edx, dword ptr [ebx + 068h]
L563e94:
    mov eax, dword ptr [ebp - 4]
L563e97:
    lea ecx, [edx + eax*4]
L563e9a:
    mov edx, dword ptr [ebp + 010h]
L563e9d:
    mov eax, dword ptr [esi + 0ch]
L563ea0:
    push ecx
L563ea1:
    push edx
L563ea2:
    push eax
L563ea3:
    mov ecx, esi
L563ea5:
    call fn_267dd0
L563eaa:
    cmp byte ptr [ebp + 018h], 0
L563eae:
    je near ptr L563fb8
L563eb4:
    mov eax, dword ptr [ebp + 0ch]
L563eb7:
    cmp eax, 07fffffffh
L563ebc:
    je short L563f3c
L563ebe:
    mov ecx, dword ptr [ebp + 010h]
L563ec1:
    test ecx, ecx
L563ec3:
    je short L563ed3
L563ec5:
    mov edx, dword ptr [ebp - 4]
L563ec8:
    add edx, ecx
L563eca:
    mov ecx, dword ptr [ebx + 068h]
L563ecd:
    cmp eax, dword ptr [ecx + edx*4 - 4]
L563ed1:
    jle short L563f3c
L563ed3:
    push eax
L563ed4:
    mov ecx, ebx
L563ed6:
    call fn_52a190
L563edb:
    mov edx, dword ptr [edi + 0ch]
L563ede:
    push eax
L563edf:
    push edx
L563ee0:
    mov ecx, edi
L563ee2:
    call fn_213e30
L563ee7:
    mov edi, dword ptr [esi + 0ch]
L563eea:
    mov eax, dword ptr [esi + 4]
L563eed:
    lea ecx, [edi + 1]
L563ef0:
    cmp ecx, eax
L563ef2:
    jle short L563f01
L563ef4:
    mov edx, edi
L563ef6:
    sub edx, eax
L563ef8:
    inc edx
L563ef9:
    push edx
L563efa:
    mov ecx, esi
L563efc:
    call fn_2bdbd0
L563f01:
    inc dword ptr [esi + 0ch]
L563f04:
    mov eax, dword ptr [esi + 0ch]
L563f07:
    mov ecx, dword ptr [esi]
L563f09:
    sub eax, edi
L563f0b:
    dec eax
L563f0c:
    mov dword ptr [esi + 010h], ecx
L563f0f:
    test eax, eax
L563f11:
    jle short L563f28
L563f13:
    add eax, eax
L563f15:
    add eax, eax
L563f17:
    lea ecx, [ecx + edi*4]
L563f1a:
    push eax
L563f1b:
    push ecx
L563f1c:
    add ecx, 4
L563f1f:
    push ecx
L563f20:
    call fn_974fe0
L563f25:
    add esp, 0ch
L563f28:
    mov ecx, dword ptr [esi]
L563f2a:
    lea edi, [ecx + edi*4]
L563f2d:
    test edi, edi
L563f2f:
    je short L563f36
L563f31:
    mov edx, dword ptr [ebp + 0ch]
L563f34:
    mov dword ptr [edi], edx
L563f36:
    mov edi, dword ptr [ebp + 014h]
L563f39:
    mov eax, dword ptr [ebp + 0ch]
L563f3c:
    cmp dword ptr [ebp + 010h], 0
L563f40:
    jne short L563fb8
L563f42:
    cmp dword ptr [ebp + 8], 080000001h
L563f49:
    jne short L563fb8
L563f4b:
    cmp eax, 07fffffffh
L563f50:
    jne short L563fb8
L563f52:
    xor eax, eax
L563f54:
    push eax
L563f55:
    mov ecx, ebx
L563f57:
    call fn_52a190
L563f5c:
    push eax
L563f5d:
    mov eax, dword ptr [edi + 0ch]
L563f60:
    push eax
L563f61:
    mov ecx, edi
L563f63:
    call fn_213e30
L563f68:
    mov edi, dword ptr [esi + 0ch]
L563f6b:
    mov eax, dword ptr [esi + 4]
L563f6e:
    lea ecx, [edi + 1]
L563f71:
    cmp ecx, eax
L563f73:
    jle short L563f82
L563f75:
    mov edx, edi
L563f77:
    sub edx, eax
L563f79:
    inc edx
L563f7a:
    push edx
L563f7b:
    mov ecx, esi
L563f7d:
    call fn_2bdbd0
L563f82:
    inc dword ptr [esi + 0ch]
L563f85:
    mov eax, dword ptr [esi + 0ch]
L563f88:
    mov ecx, dword ptr [esi]
L563f8a:
    sub eax, edi
L563f8c:
    dec eax
L563f8d:
    mov dword ptr [esi + 010h], ecx
L563f90:
    test eax, eax
L563f92:
    jle short L563fa9
L563f94:
    add eax, eax
L563f96:
    add eax, eax
L563f98:
    lea ecx, [ecx + edi*4]
L563f9b:
    push eax
L563f9c:
    push ecx
L563f9d:
    add ecx, 4
L563fa0:
    push ecx
L563fa1:
    call fn_974fe0
L563fa6:
    add esp, 0ch
L563fa9:
    mov ecx, dword ptr [esi]
L563fab:
    lea edi, [ecx + edi*4]
L563fae:
    test edi, edi
L563fb0:
    je short L563fb8
L563fb2:
    mov dword ptr [edi], 0
L563fb8:
    pop edi
L563fb9:
    pop esi
L563fba:
    pop ebx
L563fbb:
    mov esp, ebp
L563fbd:
    pop ebp
L563fbe:
    ret 014h
keyrange_qangle ENDP
END
