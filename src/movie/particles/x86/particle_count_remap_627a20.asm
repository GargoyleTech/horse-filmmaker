.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN FloatOne:DWORD
.code
PUBLIC ParticleCountRemap
ParticleCountRemap PROC
loc_10627a20:
    push ebp
loc_10627a21:
    mov ebp, esp
loc_10627a23:
    push ecx
loc_10627a24:
    push esi
loc_10627a25:
    mov esi, ecx
loc_10627a27:
    cmp byte ptr [esi + 08ah], 0
loc_10627a2e:
    push edi
loc_10627a2f:
    je loc_10627a46
loc_10627a31:
    mov eax, dword ptr [ebp + 8]
loc_10627a34:
    mov eax, dword ptr [eax + 044h]
loc_10627a37:
    mov edi, eax
loc_10627a39:
    sub edi, dword ptr [esi + 07ch]
loc_10627a3c:
    sub eax, dword ptr [esi + 078h]
loc_10627a3f:
    dec edi
loc_10627a40:
    dec eax
loc_10627a41:
    mov dword ptr [ebp - 4], eax
loc_10627a44:
    jmp loc_10627a4f
loc_10627a46:
    mov ecx, dword ptr [esi + 07ch]
loc_10627a49:
    mov edi, dword ptr [esi + 078h]
loc_10627a4c:
    mov dword ptr [ebp - 4], ecx
loc_10627a4f:
    cmp byte ptr [esi + 089h], 0
loc_10627a56:
    mov ecx, dword ptr [ebp + 018h]
loc_10627a59:
    je loc_10627a66
loc_10627a5b:
    mov edx, dword ptr [ecx]
loc_10627a5d:
    cmp edx, dword ptr [ebp - 4]
loc_10627a60:
    jg loc_10627b82
loc_10627a66:
    cmp dword ptr [ebp + 010h], 0
loc_10627a6a:
    je loc_10627b82
loc_10627a70:
    xorps xmm5, xmm5
loc_10627a73:
    movss xmm6, dword ptr [FloatOne]
loc_10627a7b:
    push ebx
loc_10627a7c:
    mov ebx, dword ptr [ebp + 0ch]
loc_10627a7f:
    nop 
loc_10627a80:
    dec dword ptr [ebp + 010h]
loc_10627a83:
    cmp byte ptr [esi + 089h], 0
loc_10627a8a:
    je loc_10627a9f
loc_10627a8c:
    mov eax, dword ptr [ecx]
loc_10627a8e:
    cmp eax, edi
loc_10627a90:
    jl loc_10627a97
loc_10627a92:
    cmp eax, dword ptr [ebp - 4]
loc_10627a95:
    jle loc_10627a9f
loc_10627a97:
    inc eax
loc_10627a98:
    mov dword ptr [ecx], eax
loc_10627a9a:
    jmp loc_10627b76
loc_10627a9f:
    mov ecx, dword ptr [esi + 074h]
loc_10627aa2:
    movd xmm1, dword ptr [ebp - 4]
loc_10627aa7:
    mov eax, ebx
loc_10627aa9:
    cdq 
loc_10627aaa:
    and edx, 3
loc_10627aad:
    add eax, edx
loc_10627aaf:
    mov edx, dword ptr [ebp + 8]
loc_10627ab2:
    movss xmm4, dword ptr [esi + 080h]
loc_10627aba:
    movss xmm3, dword ptr [esi + 084h]
loc_10627ac2:
    sar eax, 2
loc_10627ac5:
    imul eax, dword ptr [edx + ecx*4 + 0158h]
loc_10627acd:
    mov edx, ebx
loc_10627acf:
    and edx, 3
loc_10627ad2:
    add eax, edx
loc_10627ad4:
    mov edx, dword ptr [ebp + 8]
loc_10627ad7:
    mov edx, dword ptr [edx + ecx*4 + 0f8h]
loc_10627ade:
    lea eax, [edx + eax*4]
loc_10627ae1:
    mov edx, dword ptr [ebp + 018h]
loc_10627ae4:
    movd xmm0, dword ptr [edx]
loc_10627ae8:
    xorps xmm2, xmm2
loc_10627aeb:
    cvtsi2ss xmm2, edi
loc_10627aef:
    cvtdq2ps xmm1, xmm1
loc_10627af2:
    ucomiss xmm2, xmm1
loc_10627af5:
    mov dword ptr [ebp + 0ch], eax
loc_10627af8:
    lahf 
loc_10627af9:
    cvtdq2ps xmm0, xmm0
loc_10627afc:
    test ah, 044h
loc_10627aff:
    jp loc_10627b0f
loc_10627b01:
    subss xmm0, xmm1
loc_10627b05:
    comiss xmm0, xmm5
loc_10627b08:
    jae loc_10627b39
loc_10627b0a:
    movaps xmm3, xmm4
loc_10627b0d:
    jmp loc_10627b39
loc_10627b0f:
    subss xmm0, xmm2
loc_10627b13:
    subss xmm1, xmm2
loc_10627b17:
    divss xmm0, xmm1
loc_10627b1b:
    comiss xmm5, xmm0
loc_10627b1e:
    jbe loc_10627b25
loc_10627b20:
    movaps xmm0, xmm5
loc_10627b23:
    jmp loc_10627b2d
loc_10627b25:
    comiss xmm0, xmm6
loc_10627b28:
    jbe loc_10627b2d
loc_10627b2a:
    movaps xmm0, xmm6
loc_10627b2d:
    subss xmm3, xmm4
loc_10627b31:
    mulss xmm3, xmm0
loc_10627b35:
    addss xmm3, xmm4
loc_10627b39:
    cmp byte ptr [esi + 088h], 0
loc_10627b40:
    je loc_10627b49
loc_10627b42:
    mov eax, dword ptr [ebp + 0ch]
loc_10627b45:
    mulss xmm3, dword ptr [eax]
loc_10627b49:
    mov eax, 1
loc_10627b4e:
    shl eax, cl
loc_10627b50:
    test eax, 04800h
loc_10627b55:
    je loc_10627b6b
loc_10627b57:
    mov eax, dword ptr [ebp + 0ch]
loc_10627b5a:
    cvttss2si ecx, xmm3
loc_10627b5e:
    xorps xmm0, xmm0
loc_10627b61:
    cvtsi2ss xmm0, ecx
loc_10627b65:
    movss dword ptr [eax], xmm0
loc_10627b69:
    jmp loc_10627b72
loc_10627b6b:
    mov ecx, dword ptr [ebp + 0ch]
loc_10627b6e:
    movss dword ptr [ecx], xmm3
loc_10627b72:
    inc dword ptr [edx]
loc_10627b74:
    mov ecx, edx
loc_10627b76:
    inc ebx
loc_10627b77:
    cmp dword ptr [ebp + 010h], 0
loc_10627b7b:
    jne loc_10627a80
loc_10627b81:
    pop ebx
loc_10627b82:
    pop edi
loc_10627b83:
    pop esi
loc_10627b84:
    mov esp, ebp
loc_10627b86:
    pop ebp
loc_10627b87:
    ret 014h
ParticleCountRemap ENDP
END
