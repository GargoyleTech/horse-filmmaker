.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN GetControlPointTransform:NEAR
EXTERN TransformBy:NEAR
EXTERN CheckCookie:NEAR
.code
PUBLIC ParticleRigidAttach
ParticleRigidAttach PROC
loc_10670c20:
    push ebx
loc_10670c21:
    mov ebx, esp
loc_10670c23:
    sub esp, 8
loc_10670c26:
    and esp, 0fffffff0h
loc_10670c29:
    add esp, 4
loc_10670c2c:
    push ebp
loc_10670c2d:
    mov ebp, dword ptr [ebx + 4]
loc_10670c30:
    mov dword ptr [esp + 4], ebp
loc_10670c34:
    mov ebp, esp
loc_10670c36:
    sub esp, 088h
loc_10670c3c:
    mov eax, dword ptr [SecurityCookie]
loc_10670c41:
    xor eax, ebp
loc_10670c43:
    mov dword ptr [ebp - 4], eax
loc_10670c46:
    push esi
loc_10670c47:
    push edi
loc_10670c48:
    mov dword ptr [ebp - 038h], ecx
loc_10670c4b:
    mov ecx, dword ptr [ebx + 8]
loc_10670c4e:
    mov eax, 0aaaaaaabh
loc_10670c53:
    mul dword ptr [ecx + 0158h]
loc_10670c59:
    shr edx, 3
loc_10670c5c:
    mov dword ptr [ebp - 040h], edx
loc_10670c5f:
    mov eax, 0aaaaaaabh
loc_10670c64:
    mul dword ptr [ecx + 0160h]
loc_10670c6a:
    mov eax, dword ptr [ecx + 030h]
loc_10670c6d:
    shr edx, 3
loc_10670c70:
    mov dword ptr [ebp - 048h], edx
loc_10670c73:
    mov edx, dword ptr [ebp - 038h]
loc_10670c76:
    mov dword ptr [ebp - 03ch], eax
loc_10670c79:
    mov eax, dword ptr [edx + 06ch]
loc_10670c7c:
    mov edx, dword ptr [ecx + 07ch]
loc_10670c7f:
    mov esi, dword ptr [ecx + 0f8h]
loc_10670c85:
    dec edx
loc_10670c86:
    mov edi, dword ptr [ecx + 0100h]
loc_10670c8c:
    cmp eax, edx
loc_10670c8e:
    jge loc_10670c92
loc_10670c90:
    mov edx, eax
loc_10670c92:
    lea edx, [edx + edx*4]
loc_10670c95:
    shl edx, 5
loc_10670c98:
    add edx, dword ptr [ecx + 080h]
loc_10670c9e:
    movss xmm0, dword ptr [edx]
loc_10670ca2:
    shufps xmm0, xmm0, 0
loc_10670ca6:
    movaps xmm3, xmm0
loc_10670ca9:
    movss xmm0, dword ptr [edx + 4]
loc_10670cae:
    shufps xmm0, xmm0, 0
loc_10670cb2:
    movaps xmm4, xmm0
loc_10670cb5:
    movss xmm0, dword ptr [edx + 8]
loc_10670cba:
    mov edx, dword ptr [ebp - 038h]
loc_10670cbd:
    cmp byte ptr [edx + 070h], 0
loc_10670cc1:
    shufps xmm0, xmm0, 0
loc_10670cc5:
    movaps xmm5, xmm0
loc_10670cc8:
    je loc_10670d37
loc_10670cca:
    lea edx, [ebp - 034h]
loc_10670ccd:
    push edx
loc_10670cce:
    push eax
loc_10670ccf:
    call GetControlPointTransform
loc_10670cd4:
    mov eax, dword ptr [ebp - 040h]
loc_10670cd7:
    lea eax, [eax + eax*2]
loc_10670cda:
    shl eax, 4
loc_10670cdd:
    mov dword ptr [ebp - 038h], eax
loc_10670ce0:
    mov eax, dword ptr [ebp - 048h]
loc_10670ce3:
    lea eax, [eax + eax*2]
loc_10670ce6:
    shl eax, 4
loc_10670ce9:
    mov dword ptr [ebp - 040h], eax
loc_10670cec:
    db 08dh, 064h, 024h, 00h ; four-byte alignment nop
loc_10670cf0:
    movaps xmm0, xmmword ptr [edi]
loc_10670cf3:
    movaps xmmword ptr [ebp - 080h], xmm0
loc_10670cf7:
    movaps xmm0, xmmword ptr [edi + 010h]
loc_10670cfb:
    lea eax, [ebp - 034h]
loc_10670cfe:
    movaps xmmword ptr [ebp - 070h], xmm0
loc_10670d02:
    movaps xmm0, xmmword ptr [edi + 020h]
loc_10670d06:
    push eax
loc_10670d07:
    lea ecx, [ebp - 080h]
loc_10670d0a:
    movaps xmmword ptr [ebp - 060h], xmm0
loc_10670d0e:
    call TransformBy
loc_10670d13:
    movaps xmm0, xmmword ptr [ebp - 080h]
loc_10670d17:
    add edi, dword ptr [ebp - 040h]
loc_10670d1a:
    movaps xmmword ptr [esi], xmm0
loc_10670d1d:
    movaps xmm0, xmmword ptr [ebp - 070h]
loc_10670d21:
    movaps xmmword ptr [esi + 010h], xmm0
loc_10670d25:
    movaps xmm0, xmmword ptr [ebp - 060h]
loc_10670d29:
    movaps xmmword ptr [esi + 020h], xmm0
loc_10670d2d:
    add esi, dword ptr [ebp - 038h]
loc_10670d30:
    dec dword ptr [ebp - 03ch]
loc_10670d33:
    jne loc_10670cf0
loc_10670d35:
    jmp loc_10670d76
loc_10670d37:
    mov eax, dword ptr [ebp - 040h]
loc_10670d3a:
    mov ecx, dword ptr [ebp - 048h]
loc_10670d3d:
    mov edx, dword ptr [ebp - 03ch]
loc_10670d40:
    lea eax, [eax + eax*2]
loc_10670d43:
    lea ecx, [ecx + ecx*2]
loc_10670d46:
    shl eax, 4
loc_10670d49:
    shl ecx, 4
loc_10670d4c:
    db 08dh, 064h, 024h, 00h ; four-byte alignment nop
loc_10670d50:
    movaps xmm0, xmmword ptr [edi]
loc_10670d53:
    movaps xmm1, xmmword ptr [edi + 010h]
loc_10670d57:
    movaps xmm2, xmmword ptr [edi + 020h]
loc_10670d5b:
    addps xmm0, xmm3
loc_10670d5e:
    addps xmm1, xmm4
loc_10670d61:
    addps xmm2, xmm5
loc_10670d64:
    movaps xmmword ptr [esi], xmm0
loc_10670d67:
    movaps xmmword ptr [esi + 010h], xmm1
loc_10670d6b:
    movaps xmmword ptr [esi + 020h], xmm2
loc_10670d6f:
    add esi, eax
loc_10670d71:
    add edi, ecx
loc_10670d73:
    dec edx
loc_10670d74:
    jne loc_10670d50
loc_10670d76:
    mov ecx, dword ptr [ebp - 4]
loc_10670d79:
    pop edi
loc_10670d7a:
    xor ecx, ebp
loc_10670d7c:
    pop esi
loc_10670d7d:
    call CheckCookie
loc_10670d82:
    mov esp, ebp
loc_10670d84:
    pop ebp
loc_10670d85:
    mov esp, ebx
loc_10670d87:
    pop ebx
loc_10670d88:
    ret 0ch
ParticleRigidAttach ENDP
END

