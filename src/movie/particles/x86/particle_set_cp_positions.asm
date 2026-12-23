; C_OP_SetControlPointPositions::Operate, RVA 0x64ec90.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN set_control_point:NEAR
EXTERN set_control_point_parent:NEAR
EXTERN vector_transform:NEAR
EXTERN set_control_point_orientation:NEAR
EXTERN get_cp_transform_current:NEAR
EXTERN check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN vector_origin:DWORD
EXTERN vector_origin_z:DWORD
.code
PUBLIC set_cp_positions
set_cp_positions PROC
L64ec90:
    push ebp
L64ec91:
    mov ebp, esp
L64ec93:
    sub esp, 064h
L64ec96:
    mov eax, dword ptr [security_cookie]
L64ec9b:
    xor eax, ebp
L64ec9d:
    mov dword ptr [ebp - 4], eax
L64eca0:
    mov eax, dword ptr [ebp + 010h]
L64eca3:
    push esi
L64eca4:
    mov esi, ecx
L64eca6:
    cmp byte ptr [esi + 06eh], 0
L64ecaa:
    push edi
L64ecab:
    mov edi, dword ptr [ebp + 8]
L64ecae:
    je short L64ecbc
L64ecb0:
    cmp byte ptr [eax], 0
L64ecb3:
    jne near ptr L64ef8b
L64ecb9:
    mov byte ptr [eax], 1
L64ecbc:
    cmp byte ptr [esi + 06ch], 0
L64ecc0:
    jne near ptr L64eef5
L64ecc6:
    mov ecx, dword ptr [esi + 0c0h]
L64eccc:
    lea eax, [ebp - 034h]
L64eccf:
    push eax
L64ecd0:
    push ecx
L64ecd1:
    mov ecx, edi
L64ecd3:
    call get_cp_transform_current
L64ecd8:
    mov edx, dword ptr [vector_origin_z]
L64ecde:
    movq xmm0, qword ptr [vector_origin]
L64ece6:
    lea eax, [ebp - 040h]
L64ece9:
    push eax
L64ecea:
    lea ecx, [ebp - 034h]
L64eced:
    mov dword ptr [ebp - 038h], edx
L64ecf0:
    push ecx
L64ecf1:
    lea edx, [esi + 090h]
L64ecf7:
    push edx
L64ecf8:
    movq qword ptr [ebp - 040h], xmm0
L64ecfd:
    call vector_transform
L64ed02:
    mov ecx, dword ptr [esi + 070h]
L64ed05:
    add esp, 0ch
L64ed08:
    lea eax, [ebp - 040h]
L64ed0b:
    push eax
L64ed0c:
    push ecx
L64ed0d:
    mov ecx, edi
L64ed0f:
    call set_control_point
L64ed14:
    mov edx, dword ptr [esi + 074h]
L64ed17:
    mov eax, dword ptr [esi + 070h]
L64ed1a:
    push edx
L64ed1b:
    push eax
L64ed1c:
    mov ecx, edi
L64ed1e:
    call set_control_point_parent
L64ed23:
    lea ecx, [ebp - 040h]
L64ed26:
    push ecx
L64ed27:
    lea edx, [ebp - 034h]
L64ed2a:
    push edx
L64ed2b:
    lea eax, [esi + 09ch]
L64ed31:
    push eax
L64ed32:
    call vector_transform
L64ed37:
    mov edx, dword ptr [esi + 078h]
L64ed3a:
    add esp, 0ch
L64ed3d:
    lea ecx, [ebp - 040h]
L64ed40:
    push ecx
L64ed41:
    push edx
L64ed42:
    mov ecx, edi
L64ed44:
    call set_control_point
L64ed49:
    mov eax, dword ptr [esi + 07ch]
L64ed4c:
    mov ecx, dword ptr [esi + 078h]
L64ed4f:
    push eax
L64ed50:
    push ecx
L64ed51:
    mov ecx, edi
L64ed53:
    call set_control_point_parent
L64ed58:
    lea edx, [ebp - 040h]
L64ed5b:
    push edx
L64ed5c:
    lea eax, [ebp - 034h]
L64ed5f:
    push eax
L64ed60:
    lea ecx, [esi + 0a8h]
L64ed66:
    push ecx
L64ed67:
    call vector_transform
L64ed6c:
    mov eax, dword ptr [esi + 080h]
L64ed72:
    add esp, 0ch
L64ed75:
    lea edx, [ebp - 040h]
L64ed78:
    push edx
L64ed79:
    push eax
L64ed7a:
    mov ecx, edi
L64ed7c:
    call set_control_point
L64ed81:
    mov ecx, dword ptr [esi + 084h]
L64ed87:
    mov edx, dword ptr [esi + 080h]
L64ed8d:
    push ecx
L64ed8e:
    push edx
L64ed8f:
    mov ecx, edi
L64ed91:
    call set_control_point_parent
L64ed96:
    lea eax, [ebp - 040h]
L64ed99:
    push eax
L64ed9a:
    lea ecx, [ebp - 034h]
L64ed9d:
    push ecx
L64ed9e:
    lea edx, [esi + 0b4h]
L64eda4:
    push edx
L64eda5:
    call vector_transform
L64edaa:
    mov ecx, dword ptr [esi + 088h]
L64edb0:
    add esp, 0ch
L64edb3:
    lea eax, [ebp - 040h]
L64edb6:
    push eax
L64edb7:
    push ecx
L64edb8:
    mov ecx, edi
L64edba:
    call set_control_point
L64edbf:
    mov edx, dword ptr [esi + 08ch]
L64edc5:
    mov eax, dword ptr [esi + 088h]
L64edcb:
    push edx
L64edcc:
    push eax
L64edcd:
    mov ecx, edi
L64edcf:
    call set_control_point_parent
L64edd4:
    cmp byte ptr [esi + 06dh], 0
L64edd8:
    je near ptr L64ef8b
L64edde:
    mov ecx, dword ptr [edi + 07ch]
L64ede1:
    mov eax, dword ptr [esi + 0c0h]
L64ede7:
    dec ecx
L64ede8:
    mov edx, eax
L64edea:
    cmp eax, ecx
L64edec:
    jl short L64edf0
L64edee:
    mov edx, ecx
L64edf0:
    lea edx, [edx + edx*4]
L64edf3:
    shl edx, 5
L64edf6:
    push ebx
L64edf7:
    mov ebx, dword ptr [edi + 080h]
L64edfd:
    movss xmm0, dword ptr [edx + ebx*1 + 018h]
L64ee03:
    lea edx, [edx + ebx*1 + 018h]
L64ee07:
    movss dword ptr [ebp - 058h], xmm0
L64ee0c:
    movss xmm0, dword ptr [edx + 4]
L64ee11:
    movss dword ptr [ebp - 054h], xmm0
L64ee16:
    movss xmm0, dword ptr [edx + 8]
L64ee1b:
    movss dword ptr [ebp - 050h], xmm0
L64ee20:
    mov edx, eax
L64ee22:
    cmp eax, ecx
L64ee24:
    jl short L64ee28
L64ee26:
    mov edx, ecx
L64ee28:
    lea edx, [edx + edx*4]
L64ee2b:
    shl edx, 5
L64ee2e:
    movss xmm0, dword ptr [edx + ebx*1 + 030h]
L64ee34:
    lea edx, [edx + ebx*1 + 030h]
L64ee38:
    movss dword ptr [ebp - 04ch], xmm0
L64ee3d:
    movss xmm0, dword ptr [edx + 4]
L64ee42:
    movss dword ptr [ebp - 048h], xmm0
L64ee47:
    movss xmm0, dword ptr [edx + 8]
L64ee4c:
    movss dword ptr [ebp - 044h], xmm0
L64ee51:
    cmp eax, ecx
L64ee53:
    jl short L64ee57
L64ee55:
    mov eax, ecx
L64ee57:
    lea eax, [eax + eax*4]
L64ee5a:
    shl eax, 5
L64ee5d:
    movss xmm0, dword ptr [eax + ebx*1 + 024h]
L64ee63:
    lea eax, [eax + ebx*1 + 024h]
L64ee67:
    movss dword ptr [ebp - 064h], xmm0
L64ee6c:
    movss xmm0, dword ptr [eax + 4]
L64ee71:
    lea ecx, [ebp - 064h]
L64ee74:
    push ecx
L64ee75:
    mov ecx, dword ptr [esi + 070h]
L64ee78:
    movss dword ptr [ebp - 060h], xmm0
L64ee7d:
    movss xmm0, dword ptr [eax + 8]
L64ee82:
    lea edx, [ebp - 04ch]
L64ee85:
    push edx
L64ee86:
    lea eax, [ebp - 058h]
L64ee89:
    push eax
L64ee8a:
    push ecx
L64ee8b:
    mov ecx, edi
L64ee8d:
    movss dword ptr [ebp - 05ch], xmm0
L64ee92:
    call set_control_point_orientation
L64ee97:
    lea edx, [ebp - 064h]
L64ee9a:
    push edx
L64ee9b:
    mov edx, dword ptr [esi + 078h]
L64ee9e:
    lea eax, [ebp - 04ch]
L64eea1:
    push eax
L64eea2:
    lea ecx, [ebp - 058h]
L64eea5:
    push ecx
L64eea6:
    push edx
L64eea7:
    mov ecx, edi
L64eea9:
    call set_control_point_orientation
L64eeae:
    lea eax, [ebp - 064h]
L64eeb1:
    push eax
L64eeb2:
    mov eax, dword ptr [esi + 080h]
L64eeb8:
    lea ecx, [ebp - 04ch]
L64eebb:
    push ecx
L64eebc:
    lea edx, [ebp - 058h]
L64eebf:
    push edx
L64eec0:
    push eax
L64eec1:
    mov ecx, edi
L64eec3:
    call set_control_point_orientation
L64eec8:
    lea ecx, [ebp - 064h]
L64eecb:
    push ecx
L64eecc:
    mov ecx, dword ptr [esi + 088h]
L64eed2:
    lea edx, [ebp - 04ch]
L64eed5:
    push edx
L64eed6:
    lea eax, [ebp - 058h]
L64eed9:
    push eax
L64eeda:
    push ecx
L64eedb:
    mov ecx, edi
L64eedd:
    call set_control_point_orientation
L64eee2:
    pop ebx
L64eee3:
    pop edi
L64eee4:
    pop esi
L64eee5:
    mov ecx, dword ptr [ebp - 4]
L64eee8:
    xor ecx, ebp
L64eeea:
    call check_cookie
L64eeef:
    mov esp, ebp
L64eef1:
    pop ebp
L64eef2:
    ret 0ch
L64eef5:
    mov eax, dword ptr [esi + 070h]
L64eef8:
    lea edx, [esi + 090h]
L64eefe:
    push edx
L64eeff:
    push eax
L64ef00:
    mov ecx, edi
L64ef02:
    call set_control_point
L64ef07:
    mov ecx, dword ptr [esi + 074h]
L64ef0a:
    mov edx, dword ptr [esi + 070h]
L64ef0d:
    push ecx
L64ef0e:
    push edx
L64ef0f:
    mov ecx, edi
L64ef11:
    call set_control_point_parent
L64ef16:
    mov ecx, dword ptr [esi + 078h]
L64ef19:
    lea eax, [esi + 09ch]
L64ef1f:
    push eax
L64ef20:
    push ecx
L64ef21:
    mov ecx, edi
L64ef23:
    call set_control_point
L64ef28:
    mov edx, dword ptr [esi + 07ch]
L64ef2b:
    mov eax, dword ptr [esi + 078h]
L64ef2e:
    push edx
L64ef2f:
    push eax
L64ef30:
    mov ecx, edi
L64ef32:
    call set_control_point_parent
L64ef37:
    mov edx, dword ptr [esi + 080h]
L64ef3d:
    lea ecx, [esi + 0a8h]
L64ef43:
    push ecx
L64ef44:
    push edx
L64ef45:
    mov ecx, edi
L64ef47:
    call set_control_point
L64ef4c:
    mov eax, dword ptr [esi + 084h]
L64ef52:
    mov ecx, dword ptr [esi + 080h]
L64ef58:
    push eax
L64ef59:
    push ecx
L64ef5a:
    mov ecx, edi
L64ef5c:
    call set_control_point_parent
L64ef61:
    mov eax, dword ptr [esi + 088h]
L64ef67:
    lea edx, [esi + 0b4h]
L64ef6d:
    push edx
L64ef6e:
    push eax
L64ef6f:
    mov ecx, edi
L64ef71:
    call set_control_point
L64ef76:
    mov ecx, dword ptr [esi + 08ch]
L64ef7c:
    mov edx, dword ptr [esi + 088h]
L64ef82:
    push ecx
L64ef83:
    push edx
L64ef84:
    mov ecx, edi
L64ef86:
    call set_control_point_parent
L64ef8b:
    mov ecx, dword ptr [ebp - 4]
L64ef8e:
    pop edi
L64ef8f:
    xor ecx, ebp
L64ef91:
    pop esi
L64ef92:
    call check_cookie
L64ef97:
    mov esp, ebp
L64ef99:
    pop ebp
L64ef9a:
    ret 0ch
set_cp_positions ENDP
END

