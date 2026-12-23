; C_OP_ContinuousEmitter::Emit; stock RVA 0x5f8810.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN get_parent_kill_list:NEAR
EXTERN get_highest_control_point:NEAR
EXTERN get_control_point_at_time:NEAR
EXTERN floor_runtime:NEAR
EXTERN convert_double_to_int:NEAR
EXTERN float_zero:DWORD
.code
PUBLIC continuous_emitter_emit
continuous_emitter_emit PROC
L5f8810:
    push ebp
L5f8811:
    mov ebp, esp
L5f8813:
    sub esp, 024h
L5f8816:
    push ebx
L5f8817:
    mov ebx, dword ptr [ebp + 010h]
L5f881a:
    movss xmm0, dword ptr [ebx + 014h]
L5f881f:
    push esi
L5f8820:
    mov esi, dword ptr [ebp + 8]
L5f8823:
    push edi
L5f8824:
    mov edi, ecx
L5f8826:
    addss xmm0, dword ptr [edi + 070h]
L5f882b:
    comiss xmm0, dword ptr [esi + 034h]
L5f882f:
    movss dword ptr [ebp + 010h], xmm0
L5f8834:
    jbe short L5f8841
L5f8836:
    pop edi
L5f8837:
    pop esi
L5f8838:
    xor eax, eax
L5f883a:
    pop ebx
L5f883b:
    mov esp, ebp
L5f883d:
    pop ebp
L5f883e:
    ret 0ch
L5f8841:
    cmp byte ptr [edi + 089h], 0
L5f8848:
    je short L5f88ba
L5f884a:
    lea eax, [ebp + 8]
L5f884d:
    push eax
L5f884e:
    push esi
L5f884f:
    call get_parent_kill_list
L5f8854:
    movss xmm0, dword ptr [esi + 034h]
L5f8859:
    movd xmm3, dword ptr [ebp + 8]
L5f885e:
    xorps xmm1, xmm1
L5f8861:
    cvtps2pd xmm1, xmm0
L5f8864:
    movss xmm0, dword ptr [edi + 06ch]
L5f8869:
    ucomiss xmm0, dword ptr [float_zero]
L5f8870:
    lahf
L5f8871:
    cvtdq2pd xmm3, xmm3
L5f8875:
    movsd qword ptr [ebp - 8], xmm1
L5f887a:
    test ah, 044h
L5f887d:
    jnp short L5f88ad
L5f887f:
    movss xmm2, dword ptr [ebp + 010h]
L5f8884:
    addss xmm0, xmm2
L5f8888:
    cvtps2pd xmm4, xmm0
L5f888b:
    comisd xmm1, xmm4
L5f888f:
    jbe short L5f8899
L5f8891:
    xorps xmm1, xmm1
L5f8894:
    cvtps2pd xmm1, xmm0
L5f8897:
    jmp short L5f88a8
L5f8899:
    cvtps2pd xmm0, xmm2
L5f889c:
    comisd xmm0, xmm1
L5f88a0:
    jbe short L5f88ad
L5f88a2:
    xorps xmm1, xmm1
L5f88a5:
    cvtps2pd xmm1, xmm2
L5f88a8:
    movsd qword ptr [ebp - 8], xmm1
L5f88ad:
    xorps xmm0, xmm0
L5f88b0:
    movsd qword ptr [ebp - 018h], xmm1
L5f88b5:
    jmp near ptr L5f8a45
L5f88ba:
    mov ecx, esi
L5f88bc:
    call get_highest_control_point
L5f88c1:
    movss xmm0, dword ptr [edi + 07ch]
L5f88c6:
    movss xmm5, dword ptr [edi + 074h]
L5f88cb:
    mulss xmm5, dword ptr [ebp + 0ch]
L5f88d0:
    xorps xmm3, xmm3
L5f88d3:
    inc eax
L5f88d4:
    xorps xmm1, xmm1
L5f88d7:
    cvtsi2ss xmm1, eax
L5f88db:
    mov eax, dword ptr [edi + 080h]
L5f88e1:
    mulss xmm0, xmm1
L5f88e5:
    movss dword ptr [ebp - 4], xmm0
L5f88ea:
    movss dword ptr [ebp + 8], xmm5
L5f88ef:
    test eax, eax
L5f88f1:
    js short L5f892e
L5f88f3:
    movss xmm0, dword ptr [esi + 034h]
L5f88f8:
    lea ecx, [ebp - 024h]
L5f88fb:
    push ecx
L5f88fc:
    push ecx
L5f88fd:
    movss dword ptr [esp], xmm0
L5f8902:
    push eax
L5f8903:
    mov ecx, esi
L5f8905:
    call get_control_point_at_time
L5f890a:
    mov edx, dword ptr [edi + 084h]
L5f8910:
    movss xmm0, dword ptr [ebp + edx*4 - 024h]
L5f8916:
    xorps xmm3, xmm3
L5f8919:
    comiss xmm3, xmm0
L5f891c:
    jbe short L5f8921
L5f891e:
    movaps xmm0, xmm3
L5f8921:
    mulss xmm0, dword ptr [ebp + 8]
L5f8926:
    movaps xmm5, xmm0
L5f8929:
    movss xmm0, dword ptr [ebp - 4]
L5f892e:
    ucomiss xmm0, xmm3
L5f8931:
    lahf
L5f8932:
    test ah, 044h
L5f8935:
    jp short L5f8940
L5f8937:
    cmp byte ptr [edi + 088h], 0
L5f893e:
    je short L5f896b
L5f8940:
    cmp byte ptr [edi + 088h], 0
L5f8947:
    je short L5f8967
L5f8949:
    mov eax, dword ptr [esi + 0a0h]
L5f894f:
    test eax, eax
L5f8951:
    je short L5f8962
L5f8953:
    movd xmm0, dword ptr [eax + 044h]
L5f8958:
    cvtdq2ps xmm0, xmm0
L5f895b:
    mulss xmm0, dword ptr [edi + 07ch]
L5f8960:
    jmp short L5f8967
L5f8962:
    movss xmm0, dword ptr [edi + 07ch]
L5f8967:
    mulss xmm5, xmm0
L5f896b:
    ucomiss xmm5, xmm3
L5f896e:
    lahf
L5f896f:
    test ah, 044h
L5f8972:
    jnp near ptr L5f8836
L5f8978:
    cmp byte ptr [ebx + 018h], 0
L5f897c:
    je near ptr L5f8836
L5f8982:
    cmp byte ptr [edi + 089h], 0
L5f8989:
    jne near ptr L5f8836
L5f898f:
    comiss xmm3, dword ptr [edi + 074h]
L5f8993:
    jae near ptr L5f8836
L5f8999:
    movss xmm0, dword ptr [edi + 06ch]
L5f899e:
    ucomiss xmm0, xmm3
L5f89a1:
    lahf
L5f89a2:
    test ah, 044h
L5f89a5:
    jnp short L5f89c8
L5f89a7:
    movss xmm2, dword ptr [ebx + 014h]
L5f89ac:
    movss xmm1, dword ptr [esi + 034h]
L5f89b1:
    addss xmm2, dword ptr [edi + 070h]
L5f89b6:
    subss xmm1, dword ptr [esi + 048h]
L5f89bb:
    addss xmm2, xmm0
L5f89bf:
    comiss xmm1, xmm2
L5f89c2:
    ja near ptr L5f8836
L5f89c8:
    movss xmm1, dword ptr [esi + 034h]
L5f89cd:
    movss xmm2, dword ptr [esi + 048h]
L5f89d2:
    ucomiss xmm0, xmm3
L5f89d5:
    movaps xmm4, xmm1
L5f89d8:
    lahf
L5f89d9:
    subss xmm4, xmm2
L5f89dd:
    cvtss2sd xmm4, xmm4
L5f89e1:
    cvtps2pd xmm1, xmm1
L5f89e4:
    movsd qword ptr [ebp - 018h], xmm4
L5f89e9:
    movsd qword ptr [ebp - 8], xmm1
L5f89ee:
    test ah, 044h
L5f89f1:
    jnp short L5f8a24
L5f89f3:
    movss xmm3, dword ptr [ebp + 010h]
L5f89f8:
    cvtps2pd xmm6, xmm3
L5f89fb:
    comisd xmm4, xmm6
L5f89ff:
    ja short L5f8a0c
L5f8a01:
    xorps xmm4, xmm4
L5f8a04:
    cvtps2pd xmm4, xmm3
L5f8a07:
    movsd qword ptr [ebp - 018h], xmm4
L5f8a0c:
    addss xmm0, xmm3
L5f8a10:
    cvtps2pd xmm3, xmm0
L5f8a13:
    comisd xmm3, xmm1
L5f8a17:
    ja short L5f8a24
L5f8a19:
    xorps xmm1, xmm1
L5f8a1c:
    cvtps2pd xmm1, xmm0
L5f8a1f:
    movsd qword ptr [ebp - 8], xmm1
L5f8a24:
    movapd xmm0, xmm1
L5f8a28:
    subsd xmm0, xmm4
L5f8a2c:
    cvtps2pd xmm1, xmm2
L5f8a2f:
    comisd xmm1, xmm0
L5f8a33:
    ja short L5f8a3b
L5f8a35:
    xorps xmm0, xmm0
L5f8a38:
    cvtps2pd xmm0, xmm2
L5f8a3b:
    xorps xmm3, xmm3
L5f8a3e:
    cvtps2pd xmm3, xmm5
L5f8a41:
    mulsd xmm3, xmm0
L5f8a45:
    mov edi, dword ptr [ebx + 8]
L5f8a48:
    movsd qword ptr [ebp - 010h], xmm0
L5f8a4d:
    movsd xmm0, qword ptr [ebx]
L5f8a51:
    addsd xmm0, xmm3
L5f8a55:
    movsd qword ptr [ebp - 020h], xmm0
L5f8a5a:
    fld qword ptr [ebp - 020h]
L5f8a5d:
    sub esp, 8
L5f8a60:
    fstp qword ptr [esp]
L5f8a63:
    movsd qword ptr [ebx], xmm0
L5f8a67:
    call floor_runtime
L5f8a6c:
    mov eax, dword ptr [ebx + 0ch]
L5f8a6f:
    mov ecx, eax
L5f8a71:
    and eax, 07fffffffh
L5f8a76:
    mov dword ptr [ebp - 01ch], eax
L5f8a79:
    mov dword ptr [ebp - 020h], edi
L5f8a7c:
    fild qword ptr [ebp - 020h]
L5f8a7f:
    and ecx, 080000000h
L5f8a85:
    mov dword ptr [ebp - 01ch], ecx
L5f8a88:
    mov dword ptr [ebp - 020h], 0
L5f8a8f:
    fild qword ptr [ebp - 020h]
L5f8a92:
    add esp, 8
L5f8a95:
    fchs
L5f8a97:
    faddp st(1), st(0)
L5f8a99:
    fsubp st(1), st(0)
L5f8a9b:
    call convert_double_to_int
L5f8aa0:
    mov ecx, eax
L5f8aa2:
    cdq
L5f8aa3:
    add eax, edi
L5f8aa5:
    adc edx, dword ptr [ebx + 0ch]
L5f8aa8:
    mov dword ptr [ebx + 8], eax
L5f8aab:
    mov dword ptr [ebx + 0ch], edx
L5f8aae:
    test ecx, ecx
L5f8ab0:
    je near ptr L5f8836
L5f8ab6:
    mov edi, dword ptr [esi + 044h]
L5f8ab9:
    mov eax, dword ptr [esi + 068h]
L5f8abc:
    sub eax, edi
L5f8abe:
    cmp eax, ecx
L5f8ac0:
    cmovl ecx, eax
L5f8ac3:
    test ecx, ecx
L5f8ac5:
    je near ptr L5f8836
L5f8acb:
    movsd xmm0, qword ptr [ebp - 010h]
L5f8ad0:
    lea ebx, [edi + ecx*1]
L5f8ad3:
    lea eax, [ebx + 3]
L5f8ad6:
    cdq
L5f8ad7:
    xorps xmm1, xmm1
L5f8ada:
    cvtsi2sd xmm1, ecx
L5f8ade:
    divsd xmm0, xmm1
L5f8ae2:
    and edx, 3
L5f8ae5:
    add eax, edx
L5f8ae7:
    xorps xmm2, xmm2
L5f8aea:
    cvtpd2ps xmm2, xmm0
L5f8aee:
    sar eax, 2
L5f8af1:
    cvtps2pd xmm0, xmm2
L5f8af4:
    addsd xmm0, qword ptr [ebp - 018h]
L5f8af9:
    mov dword ptr [esi + 044h], ebx
L5f8afc:
    mov dword ptr [esi + 030h], eax
L5f8aff:
    cvtpd2ps xmm0, xmm0
L5f8b03:
    cmp edi, ebx
L5f8b05:
    jge near ptr L5f8c9a
L5f8b0b:
    movsd xmm1, qword ptr [ebp - 8]
L5f8b10:
    mov eax, ebx
L5f8b12:
    sub eax, edi
L5f8b14:
    cmp eax, 4
L5f8b17:
    jl near ptr L5f8c49
L5f8b1d:
    lea ecx, [edi + 1]
L5f8b20:
    mov eax, edi
L5f8b22:
    cdq
L5f8b23:
    and edx, 3
L5f8b26:
    add eax, edx
L5f8b28:
    sar eax, 2
L5f8b2b:
    imul eax, dword ptr [esi + 0178h]
L5f8b32:
    mov edx, edi
L5f8b34:
    and edx, 3
L5f8b37:
    add eax, edx
L5f8b39:
    mov edx, dword ptr [esi + 0118h]
L5f8b3f:
    xorps xmm3, xmm3
L5f8b42:
    cvtss2sd xmm3, xmm0
L5f8b46:
    comisd xmm1, xmm3
L5f8b4a:
    lea eax, [edx + eax*4]
L5f8b4d:
    jbe short L5f8b55
L5f8b4f:
    cvtss2sd xmm0, xmm0
L5f8b53:
    jmp short L5f8b59
L5f8b55:
    movapd xmm0, xmm1
L5f8b59:
    cvtsd2ss xmm0, xmm0
L5f8b5d:
    movss dword ptr [eax], xmm0
L5f8b61:
    mov eax, ecx
L5f8b63:
    cdq
L5f8b64:
    and edx, 3
L5f8b67:
    add eax, edx
L5f8b69:
    sar eax, 2
L5f8b6c:
    imul eax, dword ptr [esi + 0178h]
L5f8b73:
    mov edx, ecx
L5f8b75:
    and edx, 3
L5f8b78:
    add eax, edx
L5f8b7a:
    mov edx, dword ptr [esi + 0118h]
L5f8b80:
    addss xmm0, xmm2
L5f8b84:
    xorps xmm3, xmm3
L5f8b87:
    cvtss2sd xmm3, xmm0
L5f8b8b:
    comisd xmm1, xmm3
L5f8b8f:
    lea eax, [edx + eax*4]
L5f8b92:
    jbe short L5f8b9a
L5f8b94:
    cvtss2sd xmm0, xmm0
L5f8b98:
    jmp short L5f8b9e
L5f8b9a:
    movapd xmm0, xmm1
L5f8b9e:
    cvtsd2ss xmm0, xmm0
L5f8ba2:
    movss dword ptr [eax], xmm0
L5f8ba6:
    lea eax, [ecx + 1]
L5f8ba9:
    cdq
L5f8baa:
    and edx, 3
L5f8bad:
    add eax, edx
L5f8baf:
    sar eax, 2
L5f8bb2:
    imul eax, dword ptr [esi + 0178h]
L5f8bb9:
    lea edx, [ecx + 1]
L5f8bbc:
    and edx, 3
L5f8bbf:
    add eax, edx
L5f8bc1:
    mov edx, dword ptr [esi + 0118h]
L5f8bc7:
    addss xmm0, xmm2
L5f8bcb:
    xorps xmm3, xmm3
L5f8bce:
    cvtss2sd xmm3, xmm0
L5f8bd2:
    comisd xmm1, xmm3
L5f8bd6:
    lea eax, [edx + eax*4]
L5f8bd9:
    jbe short L5f8be1
L5f8bdb:
    cvtss2sd xmm0, xmm0
L5f8bdf:
    jmp short L5f8be5
L5f8be1:
    movapd xmm0, xmm1
L5f8be5:
    cvtsd2ss xmm0, xmm0
L5f8be9:
    movss dword ptr [eax], xmm0
L5f8bed:
    lea eax, [ecx + 2]
L5f8bf0:
    cdq
L5f8bf1:
    and edx, 3
L5f8bf4:
    add eax, edx
L5f8bf6:
    sar eax, 2
L5f8bf9:
    imul eax, dword ptr [esi + 0178h]
L5f8c00:
    lea edx, [ecx - 2]
L5f8c03:
    and edx, 3
L5f8c06:
    add eax, edx
L5f8c08:
    mov edx, dword ptr [esi + 0118h]
L5f8c0e:
    addss xmm0, xmm2
L5f8c12:
    xorps xmm3, xmm3
L5f8c15:
    cvtss2sd xmm3, xmm0
L5f8c19:
    comisd xmm1, xmm3
L5f8c1d:
    lea eax, [edx + eax*4]
L5f8c20:
    jbe short L5f8c28
L5f8c22:
    cvtss2sd xmm0, xmm0
L5f8c26:
    jmp short L5f8c2c
L5f8c28:
    movapd xmm0, xmm1
L5f8c2c:
    cvtsd2ss xmm0, xmm0
L5f8c30:
    movss dword ptr [eax], xmm0
L5f8c34:
    add edi, 4
L5f8c37:
    lea eax, [ebx - 3]
L5f8c3a:
    add ecx, 4
L5f8c3d:
    addss xmm0, xmm2
L5f8c41:
    cmp edi, eax
L5f8c43:
    jl near ptr L5f8b20
L5f8c49:
    cmp edi, ebx
L5f8c4b:
    jge short L5f8c9a
L5f8c4d:
    db 08dh, 049h, 000h ; alignment nop: lea ecx, [ecx+0]
L5f8c50:
    mov eax, edi
L5f8c52:
    cdq
L5f8c53:
    and edx, 3
L5f8c56:
    add eax, edx
L5f8c58:
    mov edx, dword ptr [esi + 0118h]
L5f8c5e:
    sar eax, 2
L5f8c61:
    imul eax, dword ptr [esi + 0178h]
L5f8c68:
    mov ecx, edi
L5f8c6a:
    and ecx, 3
L5f8c6d:
    add eax, ecx
L5f8c6f:
    xorps xmm3, xmm3
L5f8c72:
    cvtss2sd xmm3, xmm0
L5f8c76:
    comisd xmm1, xmm3
L5f8c7a:
    lea eax, [edx + eax*4]
L5f8c7d:
    jbe short L5f8c85
L5f8c7f:
    cvtss2sd xmm0, xmm0
L5f8c83:
    jmp short L5f8c89
L5f8c85:
    movapd xmm0, xmm1
L5f8c89:
    cvtsd2ss xmm0, xmm0
L5f8c8d:
    inc edi
L5f8c8e:
    movss dword ptr [eax], xmm0
L5f8c92:
    addss xmm0, xmm2
L5f8c96:
    cmp edi, ebx
L5f8c98:
    jl short L5f8c50
L5f8c9a:
    pop edi
L5f8c9b:
    pop esi
L5f8c9c:
    mov eax, 0100h
L5f8ca1:
    pop ebx
L5f8ca2:
    mov esp, ebp
L5f8ca4:
    pop ebp
L5f8ca5:
    ret 0ch
continuous_emitter_emit ENDP
END



