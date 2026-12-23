.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ext_4 :DWORD
EXTERN ext_5 :DWORD
EXTERN ext_0 :NEAR
EXTERN ext_6 :DWORD
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
.code
PUBLIC color_insert_steady
color_insert_steady PROC
L1051EB10:
    push ebp
L1051EB11:
    mov ebp, esp
L1051EB13:
    sub esp, 03ch
L1051EB16:
    push ebx
L1051EB17:
    mov ebx, ecx
L1051EB19:
    mov ecx, dword ptr [ebp + 010h]
L1051EB1C:
    mov eax, dword ptr [ebx]
L1051EB1E:
    mov eax, dword ptr [eax + 054h]
L1051EB21:
    push edi
L1051EB22:
    push ecx
L1051EB23:
    lea edx, [ebp + 010h]
L1051EB26:
    push edx
L1051EB27:
    lea ecx, [ebp - 018h]
L1051EB2A:
    push ecx
L1051EB2B:
    lea edx, [ebp - 01ch]
L1051EB2E:
    push edx
L1051EB2F:
    mov edx, dword ptr [ebp + 8]
L1051EB32:
    lea ecx, [ebp + 8]
L1051EB35:
    push ecx
L1051EB36:
    push edx
L1051EB37:
    mov ecx, ebx
L1051EB39:
    mov dword ptr [ebp - 4], ebx
L1051EB3C:
    call eax
L1051EB3E:
    mov eax, dword ptr [ebp + 010h]
L1051EB41:
    mov edi, dword ptr [ebp + 8]
L1051EB44:
    mov ecx, eax
L1051EB46:
    sub ecx, edi
L1051EB48:
    cmp ecx, 2
L1051EB4B:
    jl near ptr L1051EDBA
L1051EB51:
    xorps xmm0, xmm0
L1051EB54:
    movsd qword ptr [ebp - 02ch], xmm0
L1051EB59:
    cmp edi, eax
L1051EB5B:
    jge near ptr L1051EDBA
L1051EB61:
    push esi
L1051EB62:
    jmp short L1051EB67
L1051EB64:
    mov ebx, dword ptr [ebp - 4]
L1051EB67:
    mov edx, dword ptr [ebx]
L1051EB69:
    mov eax, dword ptr [edx + 0d0h]
L1051EB6F:
    mov ecx, ebx
L1051EB71:
    call eax
L1051EB73:
    test al, al
L1051EB75:
    jne short L1051EB82
L1051EB77:
    mov ecx, dword ptr [ebx + 098h]
L1051EB7D:
    lea esi, [ecx + edi*4]
L1051EB80:
    jmp short L1051EBA1
L1051EB82:
    test byte ptr [ext_4], 1
L1051EB89:
    jne short L1051EB9C
L1051EB8B:
    or dword ptr [ext_4], 1
L1051EB92:
    mov dword ptr [ext_5], 0
L1051EB9C:
    mov esi, OFFSET ext_5
L1051EBA1:
    mov edx, dword ptr [ebx]
L1051EBA3:
    mov eax, dword ptr [edx + 0d0h]
L1051EBA9:
    mov ecx, ebx
L1051EBAB:
    call eax
L1051EBAD:
    test al, al
L1051EBAF:
    jne short L1051EBBD
L1051EBB1:
    mov ecx, dword ptr [ebx + 098h]
L1051EBB7:
    lea eax, [ecx + edi*4 + 4]
L1051EBBB:
    jmp short L1051EBDC
L1051EBBD:
    test byte ptr [ext_4], 1
L1051EBC4:
    jne short L1051EBD7
L1051EBC6:
    or dword ptr [ext_4], 1
L1051EBCD:
    mov dword ptr [ext_5], 0
L1051EBD7:
    mov eax, OFFSET ext_5
L1051EBDC:
    push eax
L1051EBDD:
    lea edx, [ebp - 014h]
L1051EBE0:
    push esi
L1051EBE1:
    push edx
L1051EBE2:
    call ext_0
L1051EBE7:
    movzx ecx, byte ptr [eax + 3]
L1051EBEB:
    movzx edx, byte ptr [eax + 2]
L1051EBEF:
    imul ecx, ecx
L1051EBF2:
    movzx esi, byte ptr [eax + 1]
L1051EBF6:
    imul edx, edx
L1051EBF9:
    movzx eax, byte ptr [eax]
L1051EBFC:
    imul esi, esi
L1051EBFF:
    imul eax, eax
L1051EC02:
    add eax, esi
L1051EC04:
    add eax, edx
L1051EC06:
    add eax, ecx
L1051EC08:
    mov ecx, dword ptr [ebp + 010h]
L1051EC0B:
    xorps xmm0, xmm0
L1051EC0E:
    cvtsi2ss xmm0, eax
L1051EC12:
    xorps xmm1, xmm1
L1051EC15:
    sqrtss xmm0, xmm0
L1051EC19:
    inc edi
L1051EC1A:
    add esp, 0ch
L1051EC1D:
    cvtps2pd xmm1, xmm0
L1051EC20:
    addsd xmm1, qword ptr [ebp - 02ch]
L1051EC25:
    movsd qword ptr [ebp - 02ch], xmm1
L1051EC2A:
    cmp edi, ecx
L1051EC2C:
    jl near ptr L1051EB64
L1051EC32:
    xorps xmm0, xmm0
L1051EC35:
    ucomisd xmm1, xmm0
L1051EC39:
    lahf
L1051EC3A:
    test ah, 044h
L1051EC3D:
    jnp near ptr L1051EDB9
L1051EC43:
    mov ebx, dword ptr [ebp - 4]
L1051EC46:
    mov eax, dword ptr [ebx + 068h]
L1051EC49:
    mov edx, dword ptr [ebp + 8]
L1051EC4C:
    mov esi, dword ptr [eax + edx*4]
L1051EC4F:
    mov eax, dword ptr [eax + ecx*4]
L1051EC52:
    sub eax, esi
L1051EC54:
    mov dword ptr [ebp - 010h], esi
L1051EC57:
    lea esi, [edx + 1]
L1051EC5A:
    mov dword ptr [ebp - 0ch], eax
L1051EC5D:
    movsd qword ptr [ebp - 034h], xmm0
L1051EC62:
    cmp esi, ecx
L1051EC64:
    jge near ptr L1051EDB0
L1051EC6A:
    movsd xmm0, qword ptr [ext_6]
L1051EC72:
    divsd xmm0, xmm1
L1051EC76:
    movsd qword ptr [ebp - 03ch], xmm0
L1051EC7B:
    jmp short L1051EC80
L1051EC7D:
    db 08dh, 049h, 000h ; lea ecx, [ecx] padding
L1051EC80:
    mov eax, dword ptr [ebx]
L1051EC82:
    mov edx, dword ptr [eax + 0d0h]
L1051EC88:
    mov ecx, ebx
L1051EC8A:
    call edx
L1051EC8C:
    test al, al
L1051EC8E:
    jne short L1051EC9C
L1051EC90:
    mov eax, dword ptr [ebx + 098h]
L1051EC96:
    lea edi, [eax + esi*4 - 4]
L1051EC9A:
    jmp short L1051ECBB
L1051EC9C:
    test byte ptr [ext_4], 1
L1051ECA3:
    jne short L1051ECB6
L1051ECA5:
    or dword ptr [ext_4], 1
L1051ECAC:
    mov dword ptr [ext_5], 0
L1051ECB6:
    mov edi, OFFSET ext_5
L1051ECBB:
    mov edx, dword ptr [ebx]
L1051ECBD:
    mov eax, dword ptr [edx + 0d0h]
L1051ECC3:
    mov ecx, ebx
L1051ECC5:
    call eax
L1051ECC7:
    test al, al
L1051ECC9:
    jne short L1051ECD6
L1051ECCB:
    mov ecx, dword ptr [ebx + 098h]
L1051ECD1:
    lea eax, [ecx + esi*4]
L1051ECD4:
    jmp short L1051ECF5
L1051ECD6:
    test byte ptr [ext_4], 1
L1051ECDD:
    jne short L1051ECF0
L1051ECDF:
    or dword ptr [ext_4], 1
L1051ECE6:
    mov dword ptr [ext_5], 0
L1051ECF0:
    mov eax, OFFSET ext_5
L1051ECF5:
    push eax
L1051ECF6:
    lea edx, [ebp - 020h]
L1051ECF9:
    push edi
L1051ECFA:
    push edx
L1051ECFB:
    call ext_0
L1051ED00:
    movzx ecx, byte ptr [eax + 3]
L1051ED04:
    movzx edx, byte ptr [eax + 2]
L1051ED08:
    imul ecx, ecx
L1051ED0B:
    movzx edi, byte ptr [eax + 1]
L1051ED0F:
    imul edx, edx
L1051ED12:
    movzx eax, byte ptr [eax]
L1051ED15:
    imul edi, edi
L1051ED18:
    movsd xmm1, qword ptr [ebp - 03ch]
L1051ED1D:
    imul eax, eax
L1051ED20:
    add eax, edi
L1051ED22:
    add eax, edx
L1051ED24:
    add eax, ecx
L1051ED26:
    xorps xmm0, xmm0
L1051ED29:
    cvtsi2ss xmm0, eax
L1051ED2D:
    mov eax, dword ptr [ebp - 0ch]
L1051ED30:
    sqrtss xmm0, xmm0
L1051ED34:
    cvtps2pd xmm0, xmm0
L1051ED37:
    addsd xmm0, qword ptr [ebp - 034h]
L1051ED3C:
    add esp, 8
L1051ED3F:
    movsd qword ptr [ebp - 034h], xmm0
L1051ED44:
    mulsd xmm1, xmm0
L1051ED48:
    lea ecx, [ebp - 024h]
L1051ED4B:
    mov dword ptr [ebp - 8], eax
L1051ED4E:
    cvtpd2ps xmm0, xmm1
L1051ED52:
    movss dword ptr [esp], xmm0
L1051ED57:
    push ecx
L1051ED58:
    lea ecx, [ebp - 8]
L1051ED5B:
    call ext_1
L1051ED60:
    mov ebx, dword ptr [ebp - 4]
L1051ED63:
    mov edx, dword ptr [ebx + 068h]
L1051ED66:
    mov ecx, dword ptr [ebp - 8]
L1051ED69:
    sub ecx, dword ptr [edx + esi*4]
L1051ED6C:
    movss xmm0, dword ptr [ebp + 0ch]
L1051ED71:
    add ecx, dword ptr [ebp - 010h]
L1051ED74:
    lea edi, [edx + esi*4]
L1051ED77:
    push ecx
L1051ED78:
    lea edx, [ebp - 028h]
L1051ED7B:
    mov dword ptr [ebp - 8], ecx
L1051ED7E:
    movss dword ptr [esp], xmm0
L1051ED83:
    push edx
L1051ED84:
    lea ecx, [ebp - 8]
L1051ED87:
    call ext_1
L1051ED8C:
    mov edi, dword ptr [edi]
L1051ED8E:
    add edi, dword ptr [ebp - 8]
L1051ED91:
    lea ecx, [ebp - 014h]
L1051ED94:
    push ecx
L1051ED95:
    push esi
L1051ED96:
    lea ecx, [ebx + 068h]
L1051ED99:
    mov dword ptr [ebp - 014h], edi
L1051ED9C:
    call ext_2
L1051EDA1:
    mov ecx, dword ptr [ebp + 010h]
L1051EDA4:
    inc esi
L1051EDA5:
    cmp esi, ecx
L1051EDA7:
    jl near ptr L1051EC80
L1051EDAD:
    mov edx, dword ptr [ebp + 8]
L1051EDB0:
    push ecx
L1051EDB1:
    push edx
L1051EDB2:
    mov ecx, ebx
L1051EDB4:
    call ext_3
L1051EDB9:
    pop esi
L1051EDBA:
    pop edi
L1051EDBB:
    pop ebx
L1051EDBC:
    mov esp, ebp
L1051EDBE:
    pop ebp
L1051EDBF:
    ret 0ch
color_insert_steady ENDP
END
