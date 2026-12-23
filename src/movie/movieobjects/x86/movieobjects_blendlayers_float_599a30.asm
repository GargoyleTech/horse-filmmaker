.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ext_0 :NEAR
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :DWORD
EXTERN ext_4 :NEAR
EXTERN ext_5 :DWORD
EXTERN ext_6 :NEAR
EXTERN ext_7 :NEAR
EXTERN ext_8 :NEAR
EXTERN ext_9 :NEAR
EXTERN ext_10 :DWORD
EXTERN ext_11 :NEAR
EXTERN ext_12 :DWORD
EXTERN ext_13 :NEAR
EXTERN ext_14 :DWORD
.code
PUBLIC float_blend_alternate
float_blend_alternate PROC
L10599A30:
    push ebp
L10599A31:
    mov ebp, esp
L10599A33:
    sub esp, 018h
L10599A36:
    push ebx
L10599A37:
    mov dword ptr [ebp - 0ch], ecx
L10599A3A:
    mov ecx, dword ptr [ebp + 8]
L10599A3D:
    push esi
L10599A3E:
    push edi
L10599A3F:
    test ecx, ecx
L10599A41:
    je near ptr L10599E14
L10599A47:
    cmp dword ptr [ebp + 0ch], 0
L10599A4B:
    je near ptr L10599E14
L10599A51:
    cmp dword ptr [ebp + 010h], 0
L10599A55:
    je near ptr L10599E14
L10599A5B:
    mov ebx, dword ptr [ebp + 014h]
L10599A5E:
    test ebx, ebx
L10599A60:
    je near ptr L10599E14
L10599A66:
    cmp byte ptr [ebp + 01ch], 0
L10599A6A:
    mov esi, dword ptr [ebp + 018h]
L10599A6D:
    mov eax, dword ptr [esi + 040h]
L10599A70:
    mov edx, dword ptr [ecx + 074h]
L10599A73:
    mov dword ptr [ebp - 8], eax
L10599A76:
    mov dword ptr [ebp + 014h], edx
L10599A79:
    je near ptr L10599B49
L10599A7F:
    xor eax, eax
L10599A81:
    mov dword ptr [ebp + 01ch], eax
L10599A84:
    test edx, edx
L10599A86:
    jle near ptr L10599B49
L10599A8C:
    db 08dh, 064h, 024h, 000h ; lea esp, [esp] padding
L10599A90:
    mov edi, dword ptr [ecx + 068h]
L10599A93:
    mov edi, dword ptr [edi + eax*4]
L10599A96:
    cmp edi, dword ptr [esi]
L10599A98:
    jl near ptr L10599B3D
L10599A9E:
    cmp edi, dword ptr [esi + 0ch]
L10599AA1:
    jg near ptr L10599B49
L10599AA7:
    lea ecx, [esi + 010h]
L10599AAA:
    push ecx
L10599AAB:
    push esi
L10599AAC:
    push edi
L10599AAD:
    call ext_0
L10599AB2:
    fstp dword ptr [ebp - 4]
L10599AB5:
    mov edx, dword ptr [ebp + 01ch]
L10599AB8:
    mov ecx, dword ptr [ebp + 8]
L10599ABB:
    add esp, 0ch
L10599ABE:
    push edx
L10599ABF:
    call ext_1
L10599AC4:
    movss xmm0, dword ptr [eax]
L10599AC8:
    mov ecx, dword ptr [ebp + 0ch]
L10599ACB:
    push edi
L10599ACC:
    movss dword ptr [ebp - 010h], xmm0
L10599AD1:
    call ext_2
L10599AD6:
    movss xmm0, dword ptr [eax]
L10599ADA:
    mov ecx, dword ptr [ebp + 010h]
L10599ADD:
    push edi
L10599ADE:
    movss dword ptr [ebp + 018h], xmm0
L10599AE3:
    call ext_2
L10599AE8:
    movss xmm2, dword ptr [ext_3]
L10599AF0:
    movss xmm0, dword ptr [esi + 01ch]
L10599AF5:
    add edi, dword ptr [ebp + 020h]
L10599AF8:
    push 0
L10599AFA:
    movaps xmm3, xmm2
L10599AFD:
    subss xmm2, dword ptr [ebp - 4]
L10599B02:
    mulss xmm2, dword ptr [ebp - 010h]
L10599B07:
    subss xmm3, xmm0
L10599B0B:
    mulss xmm3, dword ptr [ebp + 018h]
L10599B10:
    mulss xmm0, dword ptr [eax]
L10599B14:
    push 0
L10599B16:
    lea ecx, [ebp - 014h]
L10599B19:
    addss xmm3, xmm0
L10599B1D:
    mulss xmm3, dword ptr [ebp - 4]
L10599B22:
    push ecx
L10599B23:
    addss xmm3, xmm2
L10599B27:
    push edi
L10599B28:
    mov ecx, ebx
L10599B2A:
    movss dword ptr [ebp - 014h], xmm3
L10599B2F:
    call ext_4
L10599B34:
    mov ecx, dword ptr [ebp + 8]
L10599B37:
    mov edx, dword ptr [ebp + 014h]
L10599B3A:
    mov eax, dword ptr [ebp + 01ch]
L10599B3D:
    inc eax
L10599B3E:
    mov dword ptr [ebp + 01ch], eax
L10599B41:
    cmp eax, edx
L10599B43:
    jl near ptr L10599A90
L10599B49:
    mov edx, dword ptr [ebp + 0ch]
L10599B4C:
    mov ecx, dword ptr [edx + 074h]
L10599B4F:
    xor eax, eax
L10599B51:
    mov dword ptr [ebp + 014h], ecx
L10599B54:
    mov dword ptr [ebp + 01ch], eax
L10599B57:
    test ecx, ecx
L10599B59:
    jle near ptr L10599C40
L10599B5F:
    nop
L10599B60:
    mov edx, dword ptr [ebp + 0ch]
L10599B63:
    mov edx, dword ptr [edx + 068h]
L10599B66:
    mov edi, dword ptr [edx + eax*4]
L10599B69:
    mov dword ptr [ebp + 018h], edi
L10599B6C:
    add edi, dword ptr [ebp + 020h]
L10599B6F:
    cmp edi, dword ptr [esi]
L10599B71:
    jl near ptr L10599C34
L10599B77:
    cmp edi, dword ptr [esi + 0ch]
L10599B7A:
    jg near ptr L10599C40
L10599B80:
    lea eax, [esi + 010h]
L10599B83:
    push eax
L10599B84:
    push esi
L10599B85:
    push edi
L10599B86:
    call ext_0
L10599B8B:
    fstp dword ptr [ebp - 010h]
L10599B8E:
    mov ecx, dword ptr [ebp + 018h]
L10599B91:
    add esp, 0ch
L10599B94:
    push ecx
L10599B95:
    mov ecx, dword ptr [ebp + 8]
L10599B98:
    call ext_2
L10599B9D:
    mov ecx, dword ptr [ebp + 0ch]
L10599BA0:
    movss xmm0, dword ptr [eax]
L10599BA4:
    mov edx, dword ptr [ecx]
L10599BA6:
    mov eax, dword ptr [edx + 0d0h]
L10599BAC:
    movss dword ptr [ebp - 4], xmm0
L10599BB1:
    call eax
L10599BB3:
    test al, al
L10599BB5:
    jne short L10599BCB
L10599BB7:
    mov ecx, dword ptr [ebp + 0ch]
L10599BBA:
    mov eax, dword ptr [ecx + 098h]
L10599BC0:
    mov ecx, dword ptr [ebp + 01ch]
L10599BC3:
    add ecx, ecx
L10599BC5:
    add ecx, ecx
L10599BC7:
    add eax, ecx
L10599BC9:
    jmp short L10599BD0
L10599BCB:
    mov eax, OFFSET ext_5
L10599BD0:
    mov edx, dword ptr [ebp + 018h]
L10599BD3:
    movss xmm0, dword ptr [eax]
L10599BD7:
    mov ecx, dword ptr [ebp + 010h]
L10599BDA:
    push edx
L10599BDB:
    movss dword ptr [ebp - 014h], xmm0
L10599BE0:
    call ext_2
L10599BE5:
    movss xmm2, dword ptr [ext_3]
L10599BED:
    movss xmm0, dword ptr [esi + 01ch]
L10599BF2:
    movaps xmm3, xmm2
L10599BF5:
    subss xmm2, dword ptr [ebp - 010h]
L10599BFA:
    mulss xmm2, dword ptr [ebp - 4]
L10599BFF:
    subss xmm3, xmm0
L10599C03:
    mulss xmm0, dword ptr [eax]
L10599C07:
    mulss xmm3, dword ptr [ebp - 014h]
L10599C0C:
    push 0
L10599C0E:
    push 0
L10599C10:
    lea eax, [ebp - 018h]
L10599C13:
    addss xmm3, xmm0
L10599C17:
    mulss xmm3, dword ptr [ebp - 010h]
L10599C1C:
    push eax
L10599C1D:
    addss xmm3, xmm2
L10599C21:
    push edi
L10599C22:
    mov ecx, ebx
L10599C24:
    movss dword ptr [ebp - 018h], xmm3
L10599C29:
    call ext_6
L10599C2E:
    mov eax, dword ptr [ebp + 01ch]
L10599C31:
    mov ecx, dword ptr [ebp + 014h]
L10599C34:
    inc eax
L10599C35:
    mov dword ptr [ebp + 01ch], eax
L10599C38:
    cmp eax, ecx
L10599C3A:
    jl near ptr L10599B60
L10599C40:
    mov ecx, dword ptr [ebp + 010h]
L10599C43:
    mov ecx, dword ptr [ecx + 074h]
L10599C46:
    xor eax, eax
L10599C48:
    mov dword ptr [ebp + 014h], ecx
L10599C4B:
    mov dword ptr [ebp + 01ch], eax
L10599C4E:
    test ecx, ecx
L10599C50:
    jle near ptr L10599DA1
L10599C56:
    mov edx, dword ptr [ebp + 010h]
L10599C59:
    mov ecx, dword ptr [edx + 068h]
L10599C5C:
    add eax, eax
L10599C5E:
    add eax, eax
L10599C60:
    mov edi, dword ptr [ecx + eax]
L10599C63:
    mov dword ptr [ebp + 018h], edi
L10599C66:
    add edi, dword ptr [ebp + 020h]
L10599C69:
    cmp edi, dword ptr [esi]
L10599C6B:
    jl near ptr L10599D91
L10599C71:
    cmp edi, dword ptr [esi + 0ch]
L10599C74:
    jg near ptr L10599DA1
L10599C7A:
    lea eax, [esi + 010h]
L10599C7D:
    push eax
L10599C7E:
    push esi
L10599C7F:
    push edi
L10599C80:
    call ext_0
L10599C85:
    fstp dword ptr [ebp - 014h]
L10599C88:
    mov ecx, dword ptr [ebp + 018h]
L10599C8B:
    add esp, 0ch
L10599C8E:
    push ecx
L10599C8F:
    mov ecx, dword ptr [ebp + 8]
L10599C92:
    call ext_2
L10599C97:
    mov edx, dword ptr [ebp + 018h]
L10599C9A:
    movss xmm0, dword ptr [eax]
L10599C9E:
    mov ecx, dword ptr [ebp + 0ch]
L10599CA1:
    push edx
L10599CA2:
    movss dword ptr [ebp - 010h], xmm0
L10599CA7:
    call ext_2
L10599CAC:
    movss xmm0, dword ptr [eax]
L10599CB0:
    mov ecx, dword ptr [ebp + 010h]
L10599CB3:
    mov eax, dword ptr [ecx]
L10599CB5:
    mov edx, dword ptr [eax + 0d0h]
L10599CBB:
    movss dword ptr [ebp - 018h], xmm0
L10599CC0:
    call edx
L10599CC2:
    test al, al
L10599CC4:
    jne short L10599CDA
L10599CC6:
    mov ecx, dword ptr [ebp + 01ch]
L10599CC9:
    mov eax, dword ptr [ebp + 010h]
L10599CCC:
    mov eax, dword ptr [eax + 098h]
L10599CD2:
    add ecx, ecx
L10599CD4:
    add ecx, ecx
L10599CD6:
    add eax, ecx
L10599CD8:
    jmp short L10599CDF
L10599CDA:
    mov eax, OFFSET ext_5
L10599CDF:
    movss xmm1, dword ptr [ext_3]
L10599CE7:
    movss xmm0, dword ptr [esi + 01ch]
L10599CEC:
    mov edx, dword ptr [ebx]
L10599CEE:
    movaps xmm2, xmm1
L10599CF1:
    subss xmm1, dword ptr [ebp - 014h]
L10599CF6:
    mulss xmm1, dword ptr [ebp - 010h]
L10599CFB:
    subss xmm2, xmm0
L10599CFF:
    mulss xmm2, dword ptr [ebp - 018h]
L10599D04:
    mulss xmm0, dword ptr [eax]
L10599D08:
    mov eax, dword ptr [edx + 0cch]
L10599D0E:
    addss xmm2, xmm0
L10599D12:
    mulss xmm2, dword ptr [ebp - 014h]
L10599D17:
    addss xmm2, xmm1
L10599D1B:
    mov ecx, ebx
L10599D1D:
    movss dword ptr [ebp - 4], xmm2
L10599D22:
    mov dword ptr [ebp - 014h], 0
L10599D29:
    mov dword ptr [ebp + 018h], edi
L10599D2C:
    call eax
L10599D2E:
    mov edx, dword ptr [ebp + 018h]
L10599D31:
    xor eax, eax
L10599D33:
    push eax
L10599D34:
    lea ecx, [ebp - 4]
L10599D37:
    push ecx
L10599D38:
    push eax
L10599D39:
    push edx
L10599D3A:
    mov ecx, ebx
L10599D3C:
    call ext_7
L10599D41:
    mov edi, eax
L10599D43:
    lea eax, [ebp + 018h]
L10599D46:
    push eax
L10599D47:
    push edi
L10599D48:
    lea ecx, [ebx + 068h]
L10599D4B:
    call ext_8
L10599D50:
    lea ecx, [ebp - 4]
L10599D53:
    push ecx
L10599D54:
    push edi
L10599D55:
    lea ecx, [ebx + 098h]
L10599D5B:
    call ext_9
L10599D60:
    mov eax, dword ptr [ebx + 05ch]
L10599D63:
    test eax, eax
L10599D65:
    je short L10599D91
L10599D67:
    mov ecx, dword ptr [ext_10]
L10599D6D:
    mov edx, dword ptr [ecx]
L10599D6F:
    mov eax, dword ptr [eax + 078h]
L10599D72:
    mov edx, dword ptr [edx + 048h]
L10599D75:
    push eax
L10599D76:
    call edx
L10599D78:
    test eax, eax
L10599D7A:
    setne al
L10599D7D:
    test al, al
L10599D7F:
    je short L10599D91
L10599D81:
    lea eax, [ebp - 014h]
L10599D84:
    push eax
L10599D85:
    push edi
L10599D86:
    lea ecx, [ebx + 080h]
L10599D8C:
    call ext_11
L10599D91:
    mov eax, dword ptr [ebp + 01ch]
L10599D94:
    inc eax
L10599D95:
    mov dword ptr [ebp + 01ch], eax
L10599D98:
    cmp eax, dword ptr [ebp + 014h]
L10599D9B:
    jl near ptr L10599C56
L10599DA1:
    cmp dword ptr [ebp - 8], 7
L10599DA5:
    je short L10599DEB
L10599DA7:
    mov ecx, dword ptr [ebp - 0ch]
L10599DAA:
    mov edx, dword ptr [ecx + 05ch]
L10599DAD:
    mov eax, dword ptr [edx]
L10599DAF:
    mov ecx, dword ptr [ext_10]
L10599DB5:
    mov edx, dword ptr [ecx]
L10599DB7:
    push eax
L10599DB8:
    mov eax, dword ptr [edx + 048h]
L10599DBB:
    call eax
L10599DBD:
    mov edi, eax
L10599DBF:
    test edi, edi
L10599DC1:
    je short L10599DDB
L10599DC3:
    push ecx
L10599DC4:
    mov ecx, dword ptr [ext_12]
L10599DCA:
    mov eax, esp
L10599DCC:
    mov dword ptr [eax], ecx
L10599DCE:
    mov edx, dword ptr [edi]
L10599DD0:
    mov eax, dword ptr [edx + 010h]
L10599DD3:
    mov ecx, edi
L10599DD5:
    call eax
L10599DD7:
    test al, al
L10599DD9:
    jne short L10599DDD
L10599DDB:
    xor edi, edi
L10599DDD:
    mov ecx, dword ptr [ebp - 8]
L10599DE0:
    push ecx
L10599DE1:
    mov ecx, dword ptr [ebp - 0ch]
L10599DE4:
    push edi
L10599DE5:
    push ebx
L10599DE6:
    call ext_13
L10599DEB:
    mov ecx, dword ptr [ext_14]
L10599DF1:
    mov edx, dword ptr [ecx]
L10599DF3:
    mov eax, dword ptr [edx + 020h]
L10599DF6:
    call eax
L10599DF8:
    test eax, eax
L10599DFA:
    jne short L10599E14
L10599DFC:
    mov edx, dword ptr [ebx]
L10599DFE:
    movss xmm0, dword ptr [esi + 020h]
L10599E03:
    push eax
L10599E04:
    mov eax, dword ptr [edx + 098h]
L10599E0A:
    push ecx
L10599E0B:
    mov ecx, ebx
L10599E0D:
    movss dword ptr [esp], xmm0
L10599E12:
    call eax
L10599E14:
    pop edi
L10599E15:
    pop esi
L10599E16:
    pop ebx
L10599E17:
    mov esp, ebp
L10599E19:
    pop ebp
L10599E1A:
    ret 01ch
float_blend_alternate ENDP
END
