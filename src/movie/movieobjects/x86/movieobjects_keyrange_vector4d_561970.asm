.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_1fc10:NEAR
EXTERN fn_267dd0:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN bulk_vec4:NEAR
EXTERN find_key_range:NEAR
EXTERN fn_528ca0:NEAR
EXTERN fn_974fe0:NEAR
.code
PUBLIC keyrange_vector4d
keyrange_vector4d PROC
L561970:
    push ebp
L561971:
    mov ebp, esp
L561973:
    push ecx
L561974:
    push ebx
L561975:
    push esi
L561976:
    mov esi, dword ptr [ebp + 010h]
L561979:
    xor eax, eax
L56197b:
    push edi
L56197c:
    mov edi, dword ptr [ebp + 014h]
L56197f:
    mov dword ptr [esi + 0ch], eax
L561982:
    mov ebx, ecx
L561984:
    mov dword ptr [edi + 0ch], eax
L561987:
    cmp dword ptr [ebx + 074h], eax
L56198a:
    je near ptr L561b75
L561990:
    mov edx, dword ptr [ebp + 0ch]
L561993:
    lea eax, [ebp + 010h]
L561996:
    push eax
L561997:
    mov eax, dword ptr [ebp + 8]
L56199a:
    lea ecx, [ebp - 4]
L56199d:
    push ecx
L56199e:
    push edx
L56199f:
    push eax
L5619a0:
    mov ecx, ebx
L5619a2:
    call find_key_range
L5619a7:
    cmp byte ptr [ebp + 018h], 0
L5619ab:
    je near ptr L561a32
L5619b1:
    mov eax, dword ptr [ebp + 8]
L5619b4:
    cmp eax, 080000001h
L5619b9:
    je short L561a32
L5619bb:
    cmp dword ptr [ebp + 010h], 0
L5619bf:
    je short L5619cc
L5619c1:
    mov ecx, dword ptr [ebx + 068h]
L5619c4:
    mov edx, dword ptr [ebp - 4]
L5619c7:
    cmp eax, dword ptr [ecx + edx*4]
L5619ca:
    jge short L561a32
L5619cc:
    push eax
L5619cd:
    mov ecx, ebx
L5619cf:
    call fn_528ca0
L5619d4:
    push eax
L5619d5:
    mov eax, dword ptr [edi + 0ch]
L5619d8:
    push eax
L5619d9:
    mov ecx, edi
L5619db:
    call fn_1fc10
L5619e0:
    mov edi, dword ptr [esi + 0ch]
L5619e3:
    mov eax, dword ptr [esi + 4]
L5619e6:
    lea ecx, [edi + 1]
L5619e9:
    cmp ecx, eax
L5619eb:
    jle short L5619fa
L5619ed:
    mov edx, edi
L5619ef:
    sub edx, eax
L5619f1:
    inc edx
L5619f2:
    push edx
L5619f3:
    mov ecx, esi
L5619f5:
    call fn_2bdbd0
L5619fa:
    inc dword ptr [esi + 0ch]
L5619fd:
    mov eax, dword ptr [esi + 0ch]
L561a00:
    mov ecx, dword ptr [esi]
L561a02:
    sub eax, edi
L561a04:
    dec eax
L561a05:
    mov dword ptr [esi + 010h], ecx
L561a08:
    test eax, eax
L561a0a:
    jle short L561a21
L561a0c:
    add eax, eax
L561a0e:
    add eax, eax
L561a10:
    lea ecx, [ecx + edi*4]
L561a13:
    push eax
L561a14:
    push ecx
L561a15:
    add ecx, 4
L561a18:
    push ecx
L561a19:
    call fn_974fe0
L561a1e:
    add esp, 0ch
L561a21:
    mov ecx, dword ptr [esi]
L561a23:
    lea edi, [ecx + edi*4]
L561a26:
    test edi, edi
L561a28:
    je short L561a2f
L561a2a:
    mov edx, dword ptr [ebp + 8]
L561a2d:
    mov dword ptr [edi], edx
L561a2f:
    mov edi, dword ptr [ebp + 014h]
L561a32:
    mov eax, dword ptr [ebp - 4]
L561a35:
    mov ecx, dword ptr [ebp + 010h]
L561a38:
    mov edx, dword ptr [edi + 0ch]
L561a3b:
    shl eax, 4
L561a3e:
    add eax, dword ptr [ebx + 098h]
L561a44:
    push eax
L561a45:
    push ecx
L561a46:
    push edx
L561a47:
    mov ecx, edi
L561a49:
    call bulk_vec4
L561a4e:
    mov eax, dword ptr [ebx + 068h]
L561a51:
    mov ecx, dword ptr [ebp - 4]
L561a54:
    lea edx, [eax + ecx*4]
L561a57:
    mov eax, dword ptr [ebp + 010h]
L561a5a:
    mov ecx, dword ptr [esi + 0ch]
L561a5d:
    push edx
L561a5e:
    push eax
L561a5f:
    push ecx
L561a60:
    mov ecx, esi
L561a62:
    call fn_267dd0
L561a67:
    cmp byte ptr [ebp + 018h], 0
L561a6b:
    je near ptr L561b75
L561a71:
    mov eax, dword ptr [ebp + 0ch]
L561a74:
    cmp eax, 07fffffffh
L561a79:
    je short L561af9
L561a7b:
    mov ecx, dword ptr [ebp + 010h]
L561a7e:
    test ecx, ecx
L561a80:
    je short L561a90
L561a82:
    mov edx, dword ptr [ebp - 4]
L561a85:
    add edx, ecx
L561a87:
    mov ecx, dword ptr [ebx + 068h]
L561a8a:
    cmp eax, dword ptr [ecx + edx*4 - 4]
L561a8e:
    jle short L561af9
L561a90:
    push eax
L561a91:
    mov ecx, ebx
L561a93:
    call fn_528ca0
L561a98:
    mov edx, dword ptr [edi + 0ch]
L561a9b:
    push eax
L561a9c:
    push edx
L561a9d:
    mov ecx, edi
L561a9f:
    call fn_1fc10
L561aa4:
    mov edi, dword ptr [esi + 0ch]
L561aa7:
    mov eax, dword ptr [esi + 4]
L561aaa:
    lea ecx, [edi + 1]
L561aad:
    cmp ecx, eax
L561aaf:
    jle short L561abe
L561ab1:
    mov edx, edi
L561ab3:
    sub edx, eax
L561ab5:
    inc edx
L561ab6:
    push edx
L561ab7:
    mov ecx, esi
L561ab9:
    call fn_2bdbd0
L561abe:
    inc dword ptr [esi + 0ch]
L561ac1:
    mov eax, dword ptr [esi + 0ch]
L561ac4:
    mov ecx, dword ptr [esi]
L561ac6:
    sub eax, edi
L561ac8:
    dec eax
L561ac9:
    mov dword ptr [esi + 010h], ecx
L561acc:
    test eax, eax
L561ace:
    jle short L561ae5
L561ad0:
    add eax, eax
L561ad2:
    add eax, eax
L561ad4:
    lea ecx, [ecx + edi*4]
L561ad7:
    push eax
L561ad8:
    push ecx
L561ad9:
    add ecx, 4
L561adc:
    push ecx
L561add:
    call fn_974fe0
L561ae2:
    add esp, 0ch
L561ae5:
    mov ecx, dword ptr [esi]
L561ae7:
    lea edi, [ecx + edi*4]
L561aea:
    test edi, edi
L561aec:
    je short L561af3
L561aee:
    mov edx, dword ptr [ebp + 0ch]
L561af1:
    mov dword ptr [edi], edx
L561af3:
    mov edi, dword ptr [ebp + 014h]
L561af6:
    mov eax, dword ptr [ebp + 0ch]
L561af9:
    cmp dword ptr [ebp + 010h], 0
L561afd:
    jne short L561b75
L561aff:
    cmp dword ptr [ebp + 8], 080000001h
L561b06:
    jne short L561b75
L561b08:
    cmp eax, 07fffffffh
L561b0d:
    jne short L561b75
L561b0f:
    xor eax, eax
L561b11:
    push eax
L561b12:
    mov ecx, ebx
L561b14:
    call fn_528ca0
L561b19:
    push eax
L561b1a:
    mov eax, dword ptr [edi + 0ch]
L561b1d:
    push eax
L561b1e:
    mov ecx, edi
L561b20:
    call fn_1fc10
L561b25:
    mov edi, dword ptr [esi + 0ch]
L561b28:
    mov eax, dword ptr [esi + 4]
L561b2b:
    lea ecx, [edi + 1]
L561b2e:
    cmp ecx, eax
L561b30:
    jle short L561b3f
L561b32:
    mov edx, edi
L561b34:
    sub edx, eax
L561b36:
    inc edx
L561b37:
    push edx
L561b38:
    mov ecx, esi
L561b3a:
    call fn_2bdbd0
L561b3f:
    inc dword ptr [esi + 0ch]
L561b42:
    mov eax, dword ptr [esi + 0ch]
L561b45:
    mov ecx, dword ptr [esi]
L561b47:
    sub eax, edi
L561b49:
    dec eax
L561b4a:
    mov dword ptr [esi + 010h], ecx
L561b4d:
    test eax, eax
L561b4f:
    jle short L561b66
L561b51:
    add eax, eax
L561b53:
    add eax, eax
L561b55:
    lea ecx, [ecx + edi*4]
L561b58:
    push eax
L561b59:
    push ecx
L561b5a:
    add ecx, 4
L561b5d:
    push ecx
L561b5e:
    call fn_974fe0
L561b63:
    add esp, 0ch
L561b66:
    mov ecx, dword ptr [esi]
L561b68:
    lea edi, [ecx + edi*4]
L561b6b:
    test edi, edi
L561b6d:
    je short L561b75
L561b6f:
    mov dword ptr [edi], 0
L561b75:
    pop edi
L561b76:
    pop esi
L561b77:
    pop ebx
L561b78:
    mov esp, ebp
L561b7a:
    pop ebp
L561b7b:
    ret 014h
keyrange_vector4d ENDP
END
