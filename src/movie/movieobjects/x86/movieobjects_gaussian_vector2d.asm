.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@VVector2D@@H@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VVector2D@@V?$CDmaDataInternal@V?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@@@@@QAEXHABVVector2D@@@Z:NEAR
EXTERN movieobjects_weighted_vector2d_sum:NEAR
EXTERN movieobjects_generate_binomial_kernel:NEAR
EXTERN ?_V_memset@@YAXPAXHH@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __alloca_probe_16:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN __real@3f800000:DWORD
EXTERN movieobjects_binomial_kernel_table:DWORD
EXTERN movieobjects_binomial_kernel_table_end:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@VVector2D@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@VVector2D@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L560c60:
    push ebp
L560c61:
    mov ebp, esp
L560c63:
    sub esp, 050h
L560c66:
    mov eax, dword ptr [___security_cookie]
L560c6b:
    xor eax, ebp
L560c6d:
    mov dword ptr [ebp - 4], eax
L560c70:
    mov eax, dword ptr [ecx]
L560c72:
    mov edx, dword ptr [eax + 0cch]
L560c78:
    push ebx
L560c79:
    push esi
L560c7a:
    push edi
L560c7b:
    mov dword ptr [ebp - 020h], ecx
L560c7e:
    call edx
L560c80:
    mov ebx, dword ptr [ebp + 010h]
L560c83:
    mov eax, ebx
L560c85:
    imul eax, ebx
L560c88:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L560c8f:
    mov dword ptr [ebp - 014h], eax
L560c92:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L560c97:
    jb short L560cbb
L560c99:
    lea esi, [ebx + ebx + 1]
L560c9d:
    lea eax, [esi*4 + 0fh]
L560ca4:
    and eax, 0fffffff0h
L560ca7:
    call __alloca_probe_16
L560cac:
    mov eax, esp
L560cae:
    push esi
L560caf:
    push eax
L560cb0:
    mov dword ptr [ebp - 014h], eax
L560cb3:
    call movieobjects_generate_binomial_kernel
L560cb8:
    add esp, 8
L560cbb:
    mov eax, dword ptr [ebp + 0ch]
L560cbe:
    mov edi, dword ptr [ebp + 8]
L560cc1:
    sub eax, edi
L560cc3:
    xor esi, esi
L560cc5:
    inc eax
L560cc6:
    mov dword ptr [ebp - 034h], esi
L560cc9:
    mov dword ptr [ebp - 018h], eax
L560ccc:
    mov dword ptr [ebp - 030h], eax
L560ccf:
    mov dword ptr [ebp - 02ch], esi
L560cd2:
    cmp eax, esi
L560cd4:
    je short L560cef
L560cd6:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L560cdc:
    mov ecx, dword ptr [ecx]
L560cde:
    mov edx, dword ptr [ecx]
L560ce0:
    mov edx, dword ptr [edx + 4]
L560ce3:
    add eax, eax
L560ce5:
    add eax, eax
L560ce7:
    add eax, eax
L560ce9:
    push eax
L560cea:
    call edx
L560cec:
    mov dword ptr [ebp - 034h], eax
L560cef:
    mov eax, dword ptr [ebp - 034h]
L560cf2:
    mov dword ptr [ebp - 024h], eax
L560cf5:
    lea eax, [ebx + ebx + 1]
L560cf9:
    mov dword ptr [ebp - 044h], eax
L560cfc:
    lea eax, [eax*4 + 0fh]
L560d03:
    and eax, 0fffffff0h
L560d06:
    mov dword ptr [ebp - 028h], esi
L560d09:
    call __alloca_probe_16
L560d0e:
    mov esi, esp
L560d10:
    cmp edi, dword ptr [ebp + 0ch]
L560d13:
    jg near ptr L56102e
L560d19:
    mov edx, dword ptr [ebp - 018h]
L560d1c:
    add ebx, edi
L560d1e:
    mov eax, edi
L560d20:
    sub eax, dword ptr [ebp + 010h]
L560d23:
    mov dword ptr [ebp - 01ch], ebx
L560d26:
    lea ecx, [eax*8]
L560d2d:
    mov dword ptr [ebp - 0ch], eax
L560d30:
    mov dword ptr [ebp - 8], ecx
L560d33:
    mov dword ptr [ebp - 018h], edx
L560d36:
    jmp short L560d43
L560d38:
    jmp short L560d40
L560d3a:
    db 08dh, 09bh, 000h, 000h, 000h, 000h
L560d40:
    mov eax, dword ptr [ebp - 0ch]
L560d43:
    mov ecx, dword ptr [ebp - 014h]
L560d46:
    mov edx, dword ptr [ebp - 020h]
L560d49:
    mov dword ptr [ebp - 038h], ecx
L560d4c:
    mov ecx, dword ptr [edx + 098h]
L560d52:
    mov edx, dword ptr [ebp - 8]
L560d55:
    add edx, ecx
L560d57:
    mov dword ptr [ebp - 040h], edx
L560d5a:
    mov edx, dword ptr [ebp - 044h]
L560d5d:
    mov dword ptr [ebp - 03ch], edx
L560d60:
    mov edx, dword ptr [ebp + 0ch]
L560d63:
    cmp eax, edi
L560d65:
    jl short L560d6f
L560d67:
    cmp ebx, edx
L560d69:
    jle near ptr L560eb8
L560d6f:
    mov dword ptr [ebp - 038h], esi
L560d72:
    cmp eax, edx
L560d74:
    jle short L560d7a
L560d76:
    mov edi, edx
L560d78:
    jmp short L560d80
L560d7a:
    cmp eax, edi
L560d7c:
    jl short L560d80
L560d7e:
    mov edi, eax
L560d80:
    mov eax, dword ptr [ebp + 0ch]
L560d83:
    cmp ebx, eax
L560d85:
    jg short L560d90
L560d87:
    mov eax, dword ptr [ebp + 8]
L560d8a:
    cmp ebx, eax
L560d8c:
    jl short L560d90
L560d8e:
    mov eax, ebx
L560d90:
    sub eax, edi
L560d92:
    inc eax
L560d93:
    lea edx, [eax*4]
L560d9a:
    push edx
L560d9b:
    lea ecx, [ecx + edi*8]
L560d9e:
    push 0
L560da0:
    push esi
L560da1:
    mov dword ptr [ebp - 03ch], eax
L560da4:
    mov dword ptr [ebp - 040h], ecx
L560da7:
    call ?_V_memset@@YAXPAXHH@Z
L560dac:
    mov edx, dword ptr [ebp - 0ch]
L560daf:
    add esp, 0ch
L560db2:
    cmp edx, ebx
L560db4:
    jg near ptr L560eb8
L560dba:
    mov ecx, ebx
L560dbc:
    mov eax, edx
L560dbe:
    sub ecx, eax
L560dc0:
    inc ecx
L560dc1:
    cmp ecx, 4
L560dc4:
    jl near ptr L560e7c
L560dca:
    mov ecx, dword ptr [ebp - 014h]
L560dcd:
    add eax, 2
L560dd0:
    mov dword ptr [ebp - 010h], eax
L560dd3:
    add ecx, 8
L560dd6:
    mov ebx, dword ptr [ebp + 0ch]
L560dd9:
    cmp edx, ebx
L560ddb:
    jle short L560de1
L560ddd:
    mov eax, ebx
L560ddf:
    jmp short L560dea
L560de1:
    mov eax, dword ptr [ebp + 8]
L560de4:
    cmp edx, eax
L560de6:
    jl short L560dea
L560de8:
    mov eax, edx
L560dea:
    movss xmm0, dword ptr [ecx - 8]
L560def:
    sub eax, edi
L560df1:
    addss xmm0, dword ptr [esi + eax*4]
L560df6:
    movss dword ptr [esi + eax*4], xmm0
L560dfb:
    mov eax, dword ptr [ebp - 010h]
L560dfe:
    dec eax
L560dff:
    cmp eax, ebx
L560e01:
    jg short L560e0a
L560e03:
    mov ebx, dword ptr [ebp + 8]
L560e06:
    cmp eax, ebx
L560e08:
    jge short L560e0c
L560e0a:
    mov eax, ebx
L560e0c:
    movss xmm0, dword ptr [ecx - 4]
L560e11:
    mov ebx, dword ptr [ebp - 010h]
L560e14:
    sub eax, edi
L560e16:
    addss xmm0, dword ptr [esi + eax*4]
L560e1b:
    movss dword ptr [esi + eax*4], xmm0
L560e20:
    mov eax, dword ptr [ebp + 0ch]
L560e23:
    cmp ebx, eax
L560e25:
    jg short L560e30
L560e27:
    mov eax, dword ptr [ebp + 8]
L560e2a:
    cmp ebx, eax
L560e2c:
    jl short L560e30
L560e2e:
    mov eax, ebx
L560e30:
    movss xmm0, dword ptr [ecx]
L560e34:
    sub eax, edi
L560e36:
    addss xmm0, dword ptr [esi + eax*4]
L560e3b:
    movss dword ptr [esi + eax*4], xmm0
L560e40:
    lea eax, [ebx + 1]
L560e43:
    mov ebx, dword ptr [ebp + 0ch]
L560e46:
    cmp eax, ebx
L560e48:
    jg short L560e51
L560e4a:
    mov ebx, dword ptr [ebp + 8]
L560e4d:
    cmp eax, ebx
L560e4f:
    jge short L560e53
L560e51:
    mov eax, ebx
L560e53:
    movss xmm0, dword ptr [ecx + 4]
L560e58:
    mov ebx, dword ptr [ebp - 01ch]
L560e5b:
    add dword ptr [ebp - 010h], 4
L560e5f:
    sub eax, edi
L560e61:
    addss xmm0, dword ptr [esi + eax*4]
L560e66:
    movss dword ptr [esi + eax*4], xmm0
L560e6b:
    add edx, 4
L560e6e:
    lea eax, [ebx - 3]
L560e71:
    add ecx, 010h
L560e74:
    cmp edx, eax
L560e76:
    jle near ptr L560dd6
L560e7c:
    cmp edx, ebx
L560e7e:
    jg short L560eb8
L560e80:
    mov ecx, dword ptr [ebp - 014h]
L560e83:
    mov eax, edx
L560e85:
    sub eax, dword ptr [ebp - 0ch]
L560e88:
    lea ecx, [ecx + eax*4]
L560e8b:
    jmp short L560e90
L560e8d:
    db 08dh, 049h, 000h
L560e90:
    mov eax, dword ptr [ebp + 0ch]
L560e93:
    cmp edx, eax
L560e95:
    jg short L560ea0
L560e97:
    mov eax, dword ptr [ebp + 8]
L560e9a:
    cmp edx, eax
L560e9c:
    jl short L560ea0
L560e9e:
    mov eax, edx
L560ea0:
    movss xmm0, dword ptr [ecx]
L560ea4:
    sub eax, edi
L560ea6:
    addss xmm0, dword ptr [esi + eax*4]
L560eab:
    inc edx
L560eac:
    add ecx, 4
L560eaf:
    movss dword ptr [esi + eax*4], xmm0
L560eb4:
    cmp edx, ebx
L560eb6:
    jle short L560e90
L560eb8:
    mov edx, dword ptr [ebp - 03ch]
L560ebb:
    mov eax, dword ptr [ebp - 038h]
L560ebe:
    mov ecx, dword ptr [ebp - 040h]
L560ec1:
    push edx
L560ec2:
    push eax
L560ec3:
    push ecx
L560ec4:
    lea edx, [ebp - 050h]
L560ec7:
    push edx
L560ec8:
    call movieobjects_weighted_vector2d_sum
L560ecd:
    mov edi, dword ptr [ebp - 028h]
L560ed0:
    mov ecx, dword ptr [ebp - 030h]
L560ed3:
    mov dword ptr [ebp - 01ch], eax
L560ed6:
    mov eax, edi
L560ed8:
    lea edx, [eax + 1]
L560edb:
    add esp, 010h
L560ede:
    cmp edx, ecx
L560ee0:
    jle short L560ef1
L560ee2:
    sub eax, ecx
L560ee4:
    inc eax
L560ee5:
    push eax
L560ee6:
    lea ecx, [ebp - 034h]
L560ee9:
    call ?Grow@?$CUtlMemory@VVector2D@@H@@QAEXH@Z
L560eee:
    mov eax, dword ptr [ebp - 028h]
L560ef1:
    mov ecx, dword ptr [ebp - 034h]
L560ef4:
    inc eax
L560ef5:
    mov dword ptr [ebp - 028h], eax
L560ef8:
    sub eax, edi
L560efa:
    dec eax
L560efb:
    mov dword ptr [ebp - 024h], ecx
L560efe:
    test eax, eax
L560f00:
    jle short L560f1c
L560f02:
    add eax, eax
L560f04:
    add eax, eax
L560f06:
    add eax, eax
L560f08:
    lea ecx, [ecx + edi*8]
L560f0b:
    push eax
L560f0c:
    push ecx
L560f0d:
    add ecx, 8
L560f10:
    push ecx
L560f11:
    call ?_V_memmove@@YAXPAXPBXH@Z
L560f16:
    mov ecx, dword ptr [ebp - 034h]
L560f19:
    add esp, 0ch
L560f1c:
    lea edi, [ecx + edi*8]
L560f1f:
    test edi, edi
L560f21:
    je short L560f30
L560f23:
    mov eax, dword ptr [ebp - 01ch]
L560f26:
    fld dword ptr [eax]
L560f28:
    fstp dword ptr [edi]
L560f2a:
    fld dword ptr [eax + 4]
L560f2d:
    fstp dword ptr [edi + 4]
L560f30:
    add dword ptr [ebp - 8], 8
L560f34:
    mov edi, dword ptr [ebp + 8]
L560f37:
    mov eax, 1
L560f3c:
    add dword ptr [ebp - 0ch], eax
L560f3f:
    add ebx, eax
L560f41:
    sub dword ptr [ebp - 018h], eax
L560f44:
    mov dword ptr [ebp - 01ch], ebx
L560f47:
    jne near ptr L560d40
L560f4d:
    cmp edi, dword ptr [ebp + 0ch]
L560f50:
    jg near ptr L56102e
L560f56:
    mov ecx, dword ptr [ebp - 034h]
L560f59:
    movss xmm0, dword ptr [ebp + 018h]
L560f5e:
    mov ebx, dword ptr [ebp + 014h]
L560f61:
    mov dword ptr [ebp - 8], ecx
L560f64:
    mov edx, dword ptr [ebp - 020h]
L560f67:
    mov eax, dword ptr [edx + 068h]
L560f6a:
    mov eax, dword ptr [eax + edi*4]
L560f6d:
    mov edx, dword ptr [ebx]
L560f6f:
    cmp eax, edx
L560f71:
    jl near ptr L561020
L560f77:
    mov esi, dword ptr [ebx + 0ch]
L560f7a:
    cmp eax, esi
L560f7c:
    jg near ptr L561020
L560f82:
    mov ecx, dword ptr [ebx + 4]
L560f85:
    movaps xmm2, xmm0
L560f88:
    cmp eax, ecx
L560f8a:
    jge short L560f92
L560f8c:
    sub eax, edx
L560f8e:
    sub ecx, edx
L560f90:
    jmp short L560f9d
L560f92:
    mov ecx, dword ptr [ebx + 8]
L560f95:
    cmp eax, ecx
L560f97:
    jle short L560fba
L560f99:
    sub eax, esi
L560f9b:
    sub ecx, esi
L560f9d:
    xorps xmm2, xmm2
L560fa0:
    cvtsi2sd xmm2, ecx
L560fa4:
    xorps xmm1, xmm1
L560fa7:
    cvtsi2sd xmm1, eax
L560fab:
    divsd xmm1, xmm2
L560faf:
    xorps xmm2, xmm2
L560fb2:
    cvtpd2ps xmm2, xmm1
L560fb6:
    mulss xmm2, xmm0
L560fba:
    mov ecx, dword ptr [ebp - 020h]
L560fbd:
    mov edx, dword ptr [ecx + 098h]
L560fc3:
    movss xmm3, dword ptr [edx + edi*8]
L560fc8:
    movss xmm4, dword ptr [edx + edi*8 + 4]
L560fce:
    movss xmm0, dword ptr [__real@3f800000]
L560fd6:
    add ecx, 098h
L560fdc:
    lea eax, [edx + edi*8]
L560fdf:
    mov eax, dword ptr [ebp - 8]
L560fe2:
    movss xmm1, dword ptr [eax + 4]
L560fe7:
    subss xmm0, xmm2
L560feb:
    mulss xmm4, xmm0
L560fef:
    mulss xmm3, xmm0
L560ff3:
    movss xmm0, dword ptr [eax]
L560ff7:
    lea eax, [ebp - 048h]
L560ffa:
    push eax
L560ffb:
    mulss xmm0, xmm2
L560fff:
    mulss xmm1, xmm2
L561003:
    addss xmm0, xmm3
L561007:
    addss xmm1, xmm4
L56100b:
    push edi
L56100c:
    movss dword ptr [ebp - 048h], xmm0
L561011:
    movss dword ptr [ebp - 044h], xmm1
L561016:
    call ?Set@?$CDmaArrayBase@VVector2D@@V?$CDmaDataInternal@V?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@@@@@QAEXHABVVector2D@@@Z
L56101b:
    movss xmm0, dword ptr [ebp + 018h]
L561020:
    add dword ptr [ebp - 8], 8
L561024:
    inc edi
L561025:
    cmp edi, dword ptr [ebp + 0ch]
L561028:
    jle near ptr L560f64
L56102e:
    cmp dword ptr [ebp - 02ch], 0
L561032:
    jl short L56104d
L561034:
    cmp dword ptr [ebp - 034h], 0
L561038:
    je short L56104d
L56103a:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L561040:
    mov ecx, dword ptr [ecx]
L561042:
    mov edx, dword ptr [ecx]
L561044:
    mov eax, dword ptr [ebp - 034h]
L561047:
    mov edx, dword ptr [edx + 014h]
L56104a:
    push eax
L56104b:
    call edx
L56104d:
    lea esp, [ebp - 05ch]
L561050:
    pop edi
L561051:
    pop esi
L561052:
    pop ebx
L561053:
    mov ecx, dword ptr [ebp - 4]
L561056:
    xor ecx, ebp
L561058:
    call @__security_check_cookie@4
L56105d:
    mov esp, ebp
L56105f:
    pop ebp
L561060:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@VVector2D@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
