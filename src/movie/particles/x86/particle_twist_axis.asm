; C_OP_TwistAroundAxis::AddForces, RVA 0x5f3da0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN get_control_point_at_time:NEAR
EXTERN four_halves:DWORD
EXTERN four_threes:DWORD
EXTERN four_epsilon:DWORD
.code
PUBLIC twist_around_axis
twist_around_axis PROC
L5f3da0:
    push ebx
L5f3da1:
    mov ebx, esp
L5f3da3:
    sub esp, 8
L5f3da6:
    and esp, 0fffffff0h
L5f3da9:
    add esp, 4
L5f3dac:
    push ebp
L5f3dad:
    mov ebp, dword ptr [ebx + 4]
L5f3db0:
    mov dword ptr [esp + 4], ebp
L5f3db4:
    mov ebp, esp
L5f3db6:
    sub esp, 0f8h
L5f3dbc:
    push esi
L5f3dbd:
    mov esi, ecx
L5f3dbf:
    cmp byte ptr [esi + 07ch], 0
L5f3dc3:
    push edi
L5f3dc4:
    mov edi, dword ptr [ebx + 0ch]
L5f3dc7:
    je near ptr L5f3e6d
L5f3dcd:
    mov eax, dword ptr [edi + 07ch]
L5f3dd0:
    movss xmm0, dword ptr [esi + 078h]
L5f3dd5:
    dec eax
L5f3dd6:
    movss xmm7, dword ptr [esi + 070h]
L5f3ddb:
    xor ecx, ecx
L5f3ddd:
    test eax, eax
L5f3ddf:
    setg cl
L5f3de2:
    dec ecx
L5f3de3:
    and eax, ecx
L5f3de5:
    lea eax, [eax + eax*4]
L5f3de8:
    shl eax, 5
L5f3deb:
    add eax, dword ptr [edi + 080h]
L5f3df1:
    movss xmm3, dword ptr [eax + 024h]
L5f3df6:
    movss xmm4, dword ptr [eax + 028h]
L5f3dfb:
    movss xmm5, dword ptr [eax + 02ch]
L5f3e00:
    movss xmm1, dword ptr [eax + 01ch]
L5f3e05:
    movss xmm6, dword ptr [eax + 018h]
L5f3e0a:
    mulss xmm4, xmm0
L5f3e0e:
    mulss xmm5, xmm0
L5f3e12:
    mulss xmm3, xmm0
L5f3e16:
    movss xmm0, dword ptr [esi + 074h]
L5f3e1b:
    mulss xmm1, xmm0
L5f3e1f:
    movss dword ptr [ebp - 8], xmm1
L5f3e24:
    movss xmm1, dword ptr [eax + 020h]
L5f3e29:
    mulss xmm1, xmm0
L5f3e2d:
    movss dword ptr [ebp - 4], xmm1
L5f3e32:
    movss xmm1, dword ptr [eax + 034h]
L5f3e37:
    movss xmm2, dword ptr [eax + 038h]
L5f3e3c:
    mulss xmm6, xmm0
L5f3e40:
    movss xmm0, dword ptr [eax + 030h]
L5f3e45:
    mulss xmm0, xmm7
L5f3e49:
    mulss xmm1, xmm7
L5f3e4d:
    addss xmm1, dword ptr [ebp - 8]
L5f3e52:
    mulss xmm2, xmm7
L5f3e56:
    addss xmm2, dword ptr [ebp - 4]
L5f3e5b:
    addss xmm0, xmm6
L5f3e5f:
    addss xmm0, xmm3
L5f3e63:
    addss xmm1, xmm4
L5f3e67:
    addss xmm2, xmm5
L5f3e6b:
    jmp short L5f3e8c
L5f3e6d:
    movq xmm0, qword ptr [esi + 070h]
L5f3e72:
    mov edx, dword ptr [esi + 078h]
L5f3e75:
    movq qword ptr [ebp - 0ch], xmm0
L5f3e7a:
    movss xmm1, dword ptr [ebp - 8]
L5f3e7f:
    movss xmm0, dword ptr [ebp - 0ch]
L5f3e84:
    mov dword ptr [ebp - 4], edx
L5f3e87:
    movss xmm2, dword ptr [ebp - 4]
L5f3e8c:
    xorps xmm3, xmm3
L5f3e8f:
    movss xmm3, xmm0
L5f3e93:
    movaps xmm0, xmm3
L5f3e96:
    shufps xmm0, xmm0, 0
L5f3e9a:
    movaps xmm3, xmm0
L5f3e9d:
    xorps xmm0, xmm0
L5f3ea0:
    movss xmm0, xmm1
L5f3ea4:
    movaps xmm1, xmm0
L5f3ea7:
    xorps xmm0, xmm0
L5f3eaa:
    movss xmm0, xmm2
L5f3eae:
    movaps xmm2, xmm0
L5f3eb1:
    shufps xmm1, xmm1, 0
L5f3eb5:
    movaps xmm0, xmm1
L5f3eb8:
    mulps xmm0, xmm1
L5f3ebb:
    shufps xmm2, xmm2, 0
L5f3ebf:
    movaps xmm4, xmm3
L5f3ec2:
    mulps xmm4, xmm3
L5f3ec5:
    addps xmm0, xmm4
L5f3ec8:
    movaps xmm4, xmm2
L5f3ecb:
    mulps xmm4, xmm2
L5f3ece:
    addps xmm0, xmm4
L5f3ed1:
    rsqrtps xmm4, xmm0
L5f3ed4:
    movaps xmm5, xmm4
L5f3ed7:
    mulps xmm5, xmm4
L5f3eda:
    mulps xmm5, xmm0
L5f3edd:
    movaps xmm0, xmmword ptr [four_threes]
L5f3ee4:
    subps xmm0, xmm5
L5f3ee7:
    mulps xmm0, xmm4
L5f3eea:
    mulps xmm0, xmmword ptr [four_halves]
L5f3ef1:
    lea eax, [ebp - 0ch]
L5f3ef4:
    push eax
L5f3ef5:
    push ecx
L5f3ef6:
    mov ecx, dword ptr [esi + 080h]
L5f3efc:
    movaps xmm4, xmm0
L5f3eff:
    mulps xmm1, xmm0
L5f3f02:
    mulps xmm2, xmm0
L5f3f05:
    movss xmm0, dword ptr [edi + 034h]
L5f3f0a:
    movss dword ptr [esp], xmm0
L5f3f0f:
    push ecx
L5f3f10:
    mulps xmm4, xmm3
L5f3f13:
    mov ecx, edi
L5f3f15:
    movaps xmmword ptr [ebp - 040h], xmm4
L5f3f19:
    movaps xmmword ptr [ebp - 030h], xmm1
L5f3f1d:
    movaps xmmword ptr [ebp - 020h], xmm2
L5f3f21:
    call get_control_point_at_time
L5f3f26:
    movss xmm0, dword ptr [ebp - 0ch]
L5f3f2b:
    mov ecx, dword ptr [edi + 0f8h]
L5f3f31:
    shufps xmm0, xmm0, 0
L5f3f35:
    movaps xmmword ptr [ebp - 070h], xmm0
L5f3f39:
    movss xmm0, dword ptr [ebp - 8]
L5f3f3e:
    shufps xmm0, xmm0, 0
L5f3f42:
    mov eax, 0aaaaaaabh
L5f3f47:
    mul dword ptr [edi + 0158h]
L5f3f4d:
    mov edi, dword ptr [ebx + 010h]
L5f3f50:
    movaps xmmword ptr [ebp - 060h], xmm0
L5f3f54:
    movss xmm0, dword ptr [ebp - 4]
L5f3f59:
    shufps xmm0, xmm0, 0
L5f3f5d:
    movaps xmmword ptr [ebp - 050h], xmm0
L5f3f61:
    movss xmm0, dword ptr [esi + 06ch]
L5f3f66:
    mulss xmm0, dword ptr [ebx + 014h]
L5f3f6b:
    xorps xmm1, xmm1
L5f3f6e:
    movss xmm1, xmm0
L5f3f72:
    movaps xmm0, xmm1
L5f3f75:
    shr edx, 3
L5f3f78:
    shufps xmm0, xmm0, 0
L5f3f7c:
    movaps xmmword ptr [ebp - 080h], xmm0
L5f3f80:
    test edi, edi
L5f3f82:
    jle near ptr L5f4135
L5f3f88:
    lea esi, [edx + edx*2]
L5f3f8b:
    mov edx, dword ptr [ebx + 8]
L5f3f8e:
    shl esi, 4
L5f3f91:
    movaps xmm7, xmmword ptr [ecx]
L5f3f94:
    subps xmm7, xmmword ptr [ebp - 070h]
L5f3f98:
    movaps xmm3, xmmword ptr [ecx + 010h]
L5f3f9c:
    subps xmm3, xmmword ptr [ebp - 060h]
L5f3fa0:
    movaps xmm4, xmmword ptr [ecx + 020h]
L5f3fa4:
    subps xmm4, xmmword ptr [ebp - 050h]
L5f3fa8:
    movaps xmm6, xmmword ptr [four_threes]
L5f3faf:
    movaps xmm2, xmm4
L5f3fb2:
    mulps xmm2, xmm4
L5f3fb5:
    movaps xmm0, xmm3
L5f3fb8:
    mulps xmm0, xmm3
L5f3fbb:
    movaps xmm5, xmm7
L5f3fbe:
    mulps xmm5, xmm7
L5f3fc1:
    addps xmm5, xmm0
L5f3fc4:
    movaps xmm0, xmm2
L5f3fc7:
    addps xmm0, xmm5
L5f3fca:
    rsqrtps xmm1, xmm0
L5f3fcd:
    movaps xmmword ptr [ebp - 0c0h], xmm1
L5f3fd4:
    mulps xmm1, xmm1
L5f3fd7:
    mulps xmm1, xmm0
L5f3fda:
    movaps xmm0, xmm6
L5f3fdd:
    subps xmm0, xmm1
L5f3fe0:
    mulps xmm0, xmmword ptr [ebp - 0c0h]
L5f3fe7:
    mulps xmm0, xmmword ptr [four_halves]
L5f3fee:
    mulps xmm4, xmm0
L5f3ff1:
    mulps xmm3, xmm0
L5f3ff4:
    movaps xmmword ptr [ebp - 0d0h], xmm4
L5f3ffb:
    movaps xmm1, xmm0
L5f3ffe:
    mulps xmm1, xmm7
L5f4001:
    movaps xmm7, xmmword ptr [ebp - 0d0h]
L5f4008:
    movaps xmm4, xmm3
L5f400b:
    mulps xmm4, xmmword ptr [ebp - 030h]
L5f400f:
    movaps xmm0, xmm1
L5f4012:
    mulps xmm0, xmmword ptr [ebp - 040h]
L5f4016:
    addps xmm0, xmm4
L5f4019:
    movaps xmm4, xmmword ptr [ebp - 0d0h]
L5f4020:
    mulps xmm4, xmmword ptr [ebp - 020h]
L5f4024:
    addps xmm0, xmm4
L5f4027:
    movaps xmm4, xmm1
L5f402a:
    mulps xmm4, xmm0
L5f402d:
    movaps xmmword ptr [ebp - 0b0h], xmm4
L5f4034:
    subps xmm1, xmmword ptr [ebp - 0b0h]
L5f403b:
    movaps xmm4, xmm3
L5f403e:
    mulps xmm4, xmm0
L5f4041:
    movaps xmmword ptr [ebp - 0a0h], xmm4
L5f4048:
    subps xmm3, xmmword ptr [ebp - 0a0h]
L5f404f:
    movaps xmm4, xmm7
L5f4052:
    mulps xmm4, xmm0
L5f4055:
    movaps xmm0, xmm1
L5f4058:
    movaps xmmword ptr [ebp - 0f0h], xmm0
L5f405f:
    mulps xmm0, xmmword ptr [ebp - 0f0h]
L5f4066:
    addps xmm2, xmm5
L5f4069:
    movaps xmm5, xmmword ptr [four_epsilon]
L5f4070:
    movaps xmmword ptr [ebp - 090h], xmm4
L5f4077:
    subps xmm7, xmmword ptr [ebp - 090h]
L5f407e:
    movaps xmm4, xmm3
L5f4081:
    mulps xmm3, xmm4
L5f4084:
    addps xmm0, xmm3
L5f4087:
    movaps xmm1, xmm7
L5f408a:
    movaps xmm3, xmm1
L5f408d:
    mulps xmm3, xmm1
L5f4090:
    addps xmm0, xmm3
L5f4093:
    movaps xmm3, xmm5
L5f4096:
    cmpltps xmm5, xmm0
L5f409a:
    cmpltps xmm3, xmm2
L5f409e:
    rsqrtps xmm2, xmm0
L5f40a1:
    andps xmm3, xmm5
L5f40a4:
    movaps xmm5, xmm2
L5f40a7:
    mulps xmm5, xmm2
L5f40aa:
    mulps xmm5, xmm0
L5f40ad:
    subps xmm6, xmm5
L5f40b0:
    movaps xmm5, xmmword ptr [ebp - 020h]
L5f40b4:
    mulps xmm6, xmm2
L5f40b7:
    mulps xmm6, xmmword ptr [four_halves]
L5f40be:
    mulps xmm4, xmm6
L5f40c1:
    movaps xmm2, xmm6
L5f40c4:
    mulps xmm2, xmmword ptr [ebp - 0f0h]
L5f40cb:
    mulps xmm1, xmm6
L5f40ce:
    movaps xmm0, xmm4
L5f40d1:
    mulps xmm0, xmm5
L5f40d4:
    movaps xmm6, xmm1
L5f40d7:
    mulps xmm1, xmmword ptr [ebp - 040h]
L5f40db:
    movaps xmm7, xmmword ptr [ebp - 030h]
L5f40df:
    mulps xmm4, xmmword ptr [ebp - 040h]
L5f40e3:
    mulps xmm5, xmm2
L5f40e6:
    subps xmm1, xmm5
L5f40e9:
    movaps xmm5, xmm1
L5f40ec:
    mov eax, edx
L5f40ee:
    movaps xmm1, xmm7
L5f40f1:
    mulps xmm1, xmm2
L5f40f4:
    movaps xmm2, xmmword ptr [ebp - 080h]
L5f40f8:
    subps xmm1, xmm4
L5f40fb:
    mulps xmm6, xmm7
L5f40fe:
    subps xmm0, xmm6
L5f4101:
    mulps xmm0, xmm2
L5f4104:
    mulps xmm5, xmm2
L5f4107:
    mulps xmm1, xmm2
L5f410a:
    andps xmm0, xmm3
L5f410d:
    addps xmm0, xmmword ptr [eax]
L5f4110:
    andps xmm5, xmm3
L5f4113:
    addps xmm5, xmmword ptr [eax + 010h]
L5f4117:
    andps xmm1, xmm3
L5f411a:
    addps xmm1, xmmword ptr [eax + 020h]
L5f411e:
    add edx, 030h
L5f4121:
    add ecx, esi
L5f4123:
    dec edi
L5f4124:
    movaps xmmword ptr [eax], xmm0
L5f4127:
    movaps xmmword ptr [eax + 010h], xmm5
L5f412b:
    movaps xmmword ptr [eax + 020h], xmm1
L5f412f:
    jne near ptr L5f3f91
L5f4135:
    pop edi
L5f4136:
    pop esi
L5f4137:
    mov esp, ebp
L5f4139:
    pop ebp
L5f413a:
    mov esp, ebx
L5f413c:
    pop ebx
L5f413d:
    ret 014h
twist_around_axis ENDP
END
