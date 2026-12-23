; Reconstructed scalar particle initializer at RVA 0x624c20.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN UpdateParticleHitBoxes:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN SecurityCookie:DWORD
EXTERN ParticleSystemManager:DWORD
.code
PUBLIC particle_624c20
particle_624c20 PROC
L624c20:
    push ebp
L624c21:
    mov ebp, esp
L624c23:
    sub esp, 0b20h
L624c29:
    mov eax, dword ptr [SecurityCookie]
L624c2e:
    xor eax, ebp
L624c30:
    mov dword ptr [ebp - 4], eax
L624c33:
    push ebx
L624c34:
    push esi
L624c35:
    mov esi, dword ptr [ebp + 8]
L624c38:
    mov ebx, ecx
L624c3a:
    push edi
L624c3b:
    mov edi, dword ptr [ebp + 0ch]
L624c3e:
    lea eax, [ebx + 084h]
L624c44:
    push eax
L624c45:
    mov eax, dword ptr [ebx + 074h]
L624c48:
    push eax
L624c49:
    mov ecx, esi
L624c4b:
    mov dword ptr [ebp - 0b00h], ebx
L624c51:
    call UpdateParticleHitBoxes
L624c56:
    movss xmm0, dword ptr [ebx + 07ch]
L624c5b:
    mov ebx, dword ptr [ebx + 078h]
L624c5e:
    movaps xmm3, xmm0
L624c61:
    movss dword ptr [ebp - 0b08h], xmm3
L624c69:
    test ebx, ebx
L624c6b:
    js short L624cab
L624c6d:
    mov eax, dword ptr [esi + 07ch]
L624c70:
    dec eax
L624c71:
    cmp ebx, eax
L624c73:
    jl short L624c77
L624c75:
    mov ebx, eax
L624c77:
    lea eax, [ebx + ebx*4]
L624c7a:
    shl eax, 5
L624c7d:
    add eax, dword ptr [esi + 080h]
L624c83:
    mov ecx, dword ptr [eax + 8]
L624c86:
    movq xmm1, qword ptr [eax]
L624c8a:
    mov dword ptr [ebp - 0b14h], ecx
L624c90:
    addss xmm0, dword ptr [ebp - 0b14h]
L624c98:
    movaps xmm3, xmm0
L624c9b:
    movq qword ptr [ebp - 0b1ch], xmm1
L624ca3:
    movss dword ptr [ebp - 0b08h], xmm3
L624cab:
    mov ebx, dword ptr [ebp + 010h]
L624cae:
    test ebx, ebx
L624cb0:
    je near ptr L624eb7
L624cb6:
    jmp short L624cbb
L624cb8:
    mov ebx, dword ptr [ebp + 010h]
L624cbb:
    cmp ebx, 064h
L624cbe:
    jbe short L624cc5
L624cc0:
    mov ebx, 064h
L624cc5:
    mov edx, dword ptr [ParticleSystemManager]
L624ccb:
    mov ecx, dword ptr [edx + 013ch]
L624cd1:
    mov eax, dword ptr [ebp - 0b00h]
L624cd7:
    mov edx, dword ptr [ecx]
L624cd9:
    mov edx, dword ptr [edx + 044h]
L624cdc:
    add eax, 084h
L624ce1:
    push eax
L624ce2:
    push ecx
L624ce3:
    movss dword ptr [esp], xmm3
L624ce8:
    lea eax, [ebp - 0194h]
L624cee:
    push eax
L624cef:
    lea eax, [ebp - 0644h]
L624cf5:
    push eax
L624cf6:
    lea eax, [ebp - 0af4h]
L624cfc:
    push eax
L624cfd:
    mov eax, dword ptr [ebp - 0b00h]
L624d03:
    movss xmm0, dword ptr [eax + 080h]
L624d0b:
    mov eax, dword ptr [eax + 074h]
L624d0e:
    push ecx
L624d0f:
    movss dword ptr [esp], xmm0
L624d14:
    push ebx
L624d15:
    push eax
L624d16:
    push esi
L624d17:
    mov dword ptr [ebp - 0b04h], ebx
L624d1d:
    call edx
L624d1f:
    movss xmm3, dword ptr [ebp - 0b08h]
L624d27:
    xor ecx, ecx
L624d29:
    mov byte ptr [ebp - 0af5h], al
L624d2f:
    mov dword ptr [ebp - 0afch], ecx
L624d35:
    cmp ebx, ecx
L624d37:
    jle near ptr L624eae
L624d3d:
    xorps xmm4, xmm4
L624d40:
    mov dword ptr [ebp - 0b10h], ecx
L624d46:
    mov eax, edi
L624d48:
    cdq 
L624d49:
    and edx, 3
L624d4c:
    add eax, edx
L624d4e:
    sar eax, 2
L624d51:
    cmp byte ptr [ebp - 0af5h], 0
L624d58:
    je near ptr L624eca
L624d5e:
    mov edx, dword ptr [esi + 0158h]
L624d64:
    mov ebx, dword ptr [esi + 0f8h]
L624d6a:
    imul edx, eax
L624d6d:
    mov ecx, edi
L624d6f:
    and ecx, 3
L624d72:
    add edx, ecx
L624d74:
    lea edx, [ebx + edx*4]
L624d77:
    mov ebx, dword ptr [esi + 0100h]
L624d7d:
    mov dword ptr [ebp - 0b20h], edx
L624d83:
    mov edx, dword ptr [esi + 0160h]
L624d89:
    imul edx, eax
L624d8c:
    add edx, ecx
L624d8e:
    lea edx, [ebx + edx*4]
L624d91:
    mov ebx, dword ptr [esi + 0134h]
L624d97:
    mov dword ptr [ebp - 0b0ch], edx
L624d9d:
    mov edx, dword ptr [esi + 0194h]
L624da3:
    imul edx, eax
L624da6:
    add edx, ecx
L624da8:
    lea edx, [ebx + edx*4]
L624dab:
    mov ebx, dword ptr [esi + 0190h]
L624db1:
    imul ebx, eax
L624db4:
    mov eax, dword ptr [esi + 0130h]
L624dba:
    add ebx, ecx
L624dbc:
    mov ecx, dword ptr [ebp - 0b10h]
L624dc2:
    movq xmm0, qword ptr [ebp + ecx*1 - 0af4h]
L624dcb:
    lea eax, [eax + ebx*4]
L624dce:
    mov ebx, dword ptr [ebp + ecx*1 - 0aech]
L624dd5:
    mov dword ptr [ebp - 0b14h], ebx
L624ddb:
    mov ebx, dword ptr [ebp - 0b00h]
L624de1:
    inc edi
L624de2:
    cmp byte ptr [ebx + 070h], 0
L624de6:
    movq qword ptr [ebp - 0b1ch], xmm0
L624dee:
    je short L624df5
L624df0:
    movaps xmm0, xmm3
L624df3:
    jmp short L624dfd
L624df5:
    movss xmm0, dword ptr [ebp - 0b14h]
L624dfd:
    cmp dword ptr [ebp - 0b0ch], 0
L624e04:
    mov ebx, dword ptr [ebp - 0b20h]
L624e0a:
    movss xmm1, dword ptr [ebp - 0b1ch]
L624e12:
    movss xmm2, dword ptr [ebp - 0b18h]
L624e1a:
    movss dword ptr [ebx], xmm1
L624e1e:
    movss dword ptr [ebx + 010h], xmm2
L624e23:
    movss dword ptr [ebx + 020h], xmm0
L624e28:
    je short L624e44
L624e2a:
    test byte ptr [ebp + 014h], 4
L624e2e:
    je short L624e44
L624e30:
    mov ebx, dword ptr [ebp - 0b0ch]
L624e36:
    movss dword ptr [ebx], xmm1
L624e3a:
    movss dword ptr [ebx + 010h], xmm2
L624e3f:
    movss dword ptr [ebx + 020h], xmm0
L624e44:
    test edx, edx
L624e46:
    je short L624e6e
L624e48:
    test dword ptr [ebp + 014h], 08000h
L624e4f:
    je short L624e6e
L624e51:
    fld dword ptr [ebp + ecx*1 - 0644h]
L624e58:
    fstp dword ptr [edx]
L624e5a:
    fld dword ptr [ebp + ecx*1 - 0640h]
L624e61:
    fstp dword ptr [edx + 010h]
L624e64:
    fld dword ptr [ebp + ecx*1 - 063ch]
L624e6b:
    fstp dword ptr [edx + 020h]
L624e6e:
    test eax, eax
L624e70:
    je short L624e8a
L624e72:
    test dword ptr [ebp + 014h], 04000h
L624e79:
    je short L624e8a
L624e7b:
    mov edx, dword ptr [ebp - 0afch]
L624e81:
    mov edx, dword ptr [ebp + edx*4 - 0194h]
L624e88:
    mov dword ptr [eax], edx
L624e8a:
    mov ebx, dword ptr [ebp - 0b04h]
L624e90:
    mov eax, dword ptr [ebp - 0afch]
L624e96:
    inc eax
L624e97:
    add ecx, 0ch
L624e9a:
    mov dword ptr [ebp - 0afch], eax
L624ea0:
    mov dword ptr [ebp - 0b10h], ecx
L624ea6:
    cmp eax, ebx
L624ea8:
    jl near ptr L624d46
L624eae:
    sub dword ptr [ebp + 010h], ebx
L624eb1:
    jne near ptr L624cb8
L624eb7:
    mov ecx, dword ptr [ebp - 4]
L624eba:
    pop edi
L624ebb:
    pop esi
L624ebc:
    xor ecx, ebp
L624ebe:
    pop ebx
L624ebf:
    call CheckSecurityCookie
L624ec4:
    mov esp, ebp
L624ec6:
    pop ebp
L624ec7:
    ret 014h
L624eca:
    imul eax, dword ptr [esi + 015ch]
L624ed1:
    mov edx, edi
L624ed3:
    and edx, 3
L624ed6:
    add eax, edx
L624ed8:
    mov edx, dword ptr [esi + 0fch]
L624ede:
    movss dword ptr [edx + eax*4], xmm4
L624ee3:
    inc edi
L624ee4:
    jmp short L624e90
particle_624c20 ENDP
END

