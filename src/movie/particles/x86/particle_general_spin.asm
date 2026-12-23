; CGeneralSpin::Operate, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN const_two:DWORD
EXTERN const_pi:DWORD
EXTERN mask_abs_double:DWORD
EXTERN const_two_pi_double:DWORD
EXTERN mask_neg_float:DWORD
EXTERN const_two_pi_float:DWORD
EXTERN const_neg_two_pi_float:DWORD
EXTERN simd_zero:DWORD
EXTERN simd_one:DWORD
EXTERN fmod_helper:PROC
.code
PUBLIC particle_general_spin
particle_general_spin PROC
L1066e810:
    push ebx
L1066e811:
    mov ebx, esp
L1066e813:
    sub esp, 8
L1066e816:
    and esp, 0fffffff0h
L1066e819:
    add esp, 4
L1066e81c:
    push ebp
L1066e81d:
    mov ebp, dword ptr [ebx + 4]
L1066e820:
    mov dword ptr [esp + 4], ebp
L1066e824:
    mov ebp, esp
L1066e826:
    sub esp, 098h
L1066e82c:
    xorps xmm4, xmm4
L1066e82f:
    push esi
L1066e830:
    push edi
L1066e831:
    mov edi, ecx
L1066e833:
    movss xmm3, dword ptr [edi + 074h]
L1066e838:
    mulss xmm3, dword ptr [ebx + 0ch]
L1066e83d:
    ucomiss xmm3, xmm4
L1066e840:
    lahf
L1066e841:
    mov dword ptr [ebp - 018h], edi
L1066e844:
    movss dword ptr [ebp - 01ch], xmm3
L1066e849:
    test ah, 044h
L1066e84c:
    jnp near ptr L1066eaa9
L1066e852:
    mov esi, dword ptr [ebx + 8]
L1066e855:
    movss xmm0, dword ptr [esi + 040h]
L1066e85a:
    movss xmm1, dword ptr [esi + 034h]
L1066e85f:
    comiss xmm1, xmm0
L1066e862:
    jbe short L1066e87d
L1066e864:
    comiss xmm0, dword ptr [esi + 03ch]
L1066e868:
    jb short L1066e87d
L1066e86a:
    cmp dword ptr [esi + 0e8h], 0
L1066e871:
    je short L1066e87d
L1066e873:
    cmp byte ptr [esi + 070h], 0
L1066e877:
    mov byte ptr [ebp - 1], 1
L1066e87b:
    je short L1066e881
L1066e87d:
    mov byte ptr [ebp - 1], 0
L1066e881:
    movss xmm1, dword ptr [esi + 048h]
L1066e886:
    movaps xmm0, xmm3
L1066e889:
    mulss xmm0, dword ptr [const_two]
L1066e891:
    cvtps2pd xmm0, xmm0
L1066e894:
    mulsd xmm0, qword ptr [const_pi]
L1066e89c:
    andpd xmm0, xmmword ptr [mask_abs_double]
L1066e8a4:
    cvtps2pd xmm2, xmm1
L1066e8a7:
    mulsd xmm0, xmm2
L1066e8ab:
    movss xmm2, dword ptr [edi + 078h]
L1066e8b0:
    ucomiss xmm2, xmm4
L1066e8b3:
    lahf
L1066e8b4:
    cvtsd2ss xmm0, xmm0
L1066e8b8:
    movss dword ptr [ebp - 014h], xmm1
L1066e8bd:
    movss dword ptr [ebp - 8], xmm0
L1066e8c2:
    movss dword ptr [ebp - 010h], xmm2
L1066e8c7:
    test ah, 044h
L1066e8ca:
    jp short L1066e8f4
L1066e8cc:
    fld dword ptr [ebp - 8]
L1066e8cf:
    fld qword ptr [const_two_pi_double]
L1066e8d5:
    call fmod_helper
L1066e8da:
    fstp dword ptr [ebp - 8]
L1066e8dd:
    movss xmm0, dword ptr [ebp - 8]
L1066e8e2:
    xorps xmm4, xmm4
L1066e8e5:
    movss xmm3, dword ptr [ebp - 01ch]
L1066e8ea:
    movss xmm1, dword ptr [ebp - 014h]
L1066e8ef:
    movss xmm2, dword ptr [ebp - 010h]
L1066e8f4:
    comiss xmm4, xmm3
L1066e8f7:
    jbe short L1066e900
L1066e8f9:
    xorps xmm0, xmmword ptr [mask_neg_float]
L1066e900:
    mov eax, dword ptr [esi + 0118h]
L1066e906:
    mov ecx, dword ptr [esi + 0fch]
L1066e90c:
    xorps xmm3, xmm3
L1066e90f:
    movss xmm3, xmm0
L1066e913:
    movaps xmm0, xmm3
L1066e916:
    shufps xmm0, xmm0, 0
L1066e91a:
    movaps xmmword ptr [ebp - 070h], xmm0
L1066e91e:
    movss xmm0, dword ptr [const_two_pi_float]
L1066e926:
    shufps xmm0, xmm0, 0
L1066e92a:
    movaps xmmword ptr [ebp - 080h], xmm0
L1066e92e:
    movss xmm0, dword ptr [const_neg_two_pi_float]
L1066e936:
    shufps xmm0, xmm0, 0
L1066e93a:
    movaps xmmword ptr [ebp - 090h], xmm0
L1066e941:
    movss xmm0, dword ptr [edi + 07ch]
L1066e946:
    mulss xmm0, dword ptr [const_two]
L1066e94e:
    mov edi, dword ptr [esi + 0178h]
L1066e954:
    cvtps2pd xmm0, xmm0
L1066e957:
    mulsd xmm0, qword ptr [const_pi]
L1066e95f:
    cvtps2pd xmm1, xmm1
L1066e962:
    mulsd xmm0, xmm1
L1066e966:
    cvtpd2ps xmm0, xmm0
L1066e96a:
    xorps xmm1, xmm1
L1066e96d:
    movss xmm1, xmm0
L1066e971:
    mov dword ptr [ebp - 024h], eax
L1066e974:
    mov eax, dword ptr [esi + 015ch]
L1066e97a:
    movaps xmm0, xmm1
L1066e97d:
    shufps xmm0, xmm0, 0
L1066e981:
    movaps xmmword ptr [ebp - 060h], xmm0
L1066e985:
    movaps xmm0, xmmword ptr [esi + 020h]
L1066e989:
    movaps xmmword ptr [ebp - 050h], xmm0
L1066e98d:
    mov dword ptr [ebp - 0ch], ecx
L1066e990:
    mov ecx, dword ptr [ebp - 018h]
L1066e993:
    mov edx, dword ptr [ecx]
L1066e995:
    shr eax, 2
L1066e998:
    xorps xmm0, xmm0
L1066e99b:
    movss xmm0, xmm2
L1066e99f:
    mov dword ptr [ebp - 8], eax
L1066e9a2:
    mov eax, dword ptr [edx + 09ch]
L1066e9a8:
    shufps xmm0, xmm0, 0
L1066e9ac:
    movaps xmmword ptr [ebp - 040h], xmm0
L1066e9b0:
    shr edi, 2
L1066e9b3:
    call eax
L1066e9b5:
    mov ecx, dword ptr [esi + eax*4 + 0158h]
L1066e9bc:
    mov edx, dword ptr [esi + eax*4 + 0f8h]
L1066e9c3:
    mov esi, dword ptr [esi + 044h]
L1066e9c6:
    shr ecx, 2
L1066e9c9:
    test esi, esi
L1066e9cb:
    jle near ptr L1066eaa9
L1066e9d1:
    mov eax, dword ptr [ebp - 8]
L1066e9d4:
    movaps xmm5, xmmword ptr [ebp - 080h]
L1066e9d8:
    movaps xmm4, xmmword ptr [ebp - 060h]
L1066e9dc:
    xorps xmm6, xmm6
L1066e9df:
    dec esi
L1066e9e0:
    shl eax, 4
L1066e9e3:
    shr esi, 2
L1066e9e6:
    shl ecx, 4
L1066e9e9:
    shl edi, 4
L1066e9ec:
    mov dword ptr [ebp - 014h], eax
L1066e9ef:
    inc esi
L1066e9f0:
    mov eax, dword ptr [ebp - 018h]
L1066e9f3:
    movss xmm1, dword ptr [eax + 078h]
L1066e9f8:
    movaps xmm0, xmmword ptr [simd_zero]
L1066e9ff:
    ucomiss xmm1, xmm6
L1066ea02:
    movaps xmm1, xmmword ptr [simd_one]
L1066ea09:
    lahf
L1066ea0a:
    movaps xmm2, xmm0
L1066ea0d:
    test ah, 044h
L1066ea10:
    jnp short L1066ea22
L1066ea12:
    mov eax, dword ptr [ebp - 0ch]
L1066ea15:
    movaps xmm3, xmmword ptr [eax]
L1066ea18:
    mulps xmm3, xmmword ptr [ebp - 040h]
L1066ea1c:
    movaps xmm2, xmm1
L1066ea1f:
    divps xmm2, xmm3
L1066ea22:
    comiss xmm6, dword ptr [ebp - 01ch]
L1066ea26:
    mov eax, dword ptr [ebp - 024h]
L1066ea29:
    movaps xmm7, xmmword ptr [ebp - 050h]
L1066ea2d:
    subps xmm7, xmmword ptr [eax]
L1066ea30:
    mulps xmm7, xmm2
L1066ea33:
    subps xmm1, xmm7
L1066ea36:
    maxps xmm0, xmm1
L1066ea39:
    mulps xmm0, xmmword ptr [ebp - 070h]
L1066ea3d:
    movaps xmm2, xmm0
L1066ea40:
    cmpleps xmm0, xmm4
L1066ea44:
    jbe short L1066ea4d
L1066ea46:
    movaps xmm0, xmm4
L1066ea49:
    cmpleps xmm0, xmm2
L1066ea4d:
    cmp byte ptr [ebp - 1], 0
L1066ea51:
    movaps xmm1, xmm0
L1066ea54:
    andnps xmm1, xmm2
L1066ea57:
    andps xmm0, xmm4
L1066ea5a:
    orps xmm1, xmm0
L1066ea5d:
    addps xmm1, xmmword ptr [edx]
L1066ea60:
    jne short L1066ea92
L1066ea62:
    movaps xmm3, xmm1
L1066ea65:
    movaps xmm0, xmm5
L1066ea68:
    cmpleps xmm0, xmm1
L1066ea6c:
    movaps xmm2, xmm1
L1066ea6f:
    cmpleps xmm2, xmmword ptr [ebp - 090h]
L1066ea77:
    subps xmm3, xmm5
L1066ea7a:
    andps xmm3, xmm0
L1066ea7d:
    andnps xmm0, xmm1
L1066ea80:
    orps xmm3, xmm0
L1066ea83:
    movaps xmm1, xmm3
L1066ea86:
    addps xmm1, xmm5
L1066ea89:
    andps xmm1, xmm2
L1066ea8c:
    andnps xmm2, xmm3
L1066ea8f:
    orps xmm1, xmm2
L1066ea92:
    mov eax, edi
L1066ea94:
    add dword ptr [ebp - 024h], eax
L1066ea97:
    mov eax, dword ptr [ebp - 014h]
L1066ea9a:
    add dword ptr [ebp - 0ch], eax
L1066ea9d:
    movaps xmmword ptr [edx], xmm1
L1066eaa0:
    add edx, ecx
L1066eaa2:
    dec esi
L1066eaa3:
    jne near ptr L1066e9f0
L1066eaa9:
    pop edi
L1066eaaa:
    pop esi
L1066eaab:
    mov esp, ebp
L1066eaad:
    pop ebp
L1066eaae:
    mov esp, ebx
L1066eab0:
    pop ebx
L1066eab1:
    ret 0ch
particle_general_spin ENDP
END
