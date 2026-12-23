.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@HH@@QAEXH@Z:NEAR
EXTERN movieobjects_paste_assign_times:NEAR
EXTERN movieobjects_paste_assign_color:NEAR
EXTERN movieobjects_paste_sample_color:NEAR
EXTERN ?FindKey@CDmeLogLayer@@IBEHVDmeTime_t@@@Z:NEAR
EXTERN ?GetValue@?$CDmeTypedLogLayer@VColor@@@@QBEABVColor@@VDmeTime_t@@@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z:NEAR
EXTERN ??1?$CUtlVector@HV?$CUtlMemory@HH@@@@QAE@XZ:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN __real@3f800000:DWORD
.code
PUBLIC ?BlendTowardsPastedSamples@?$CDmeTypedLogLayer@VColor@@@@UAEXABUTimeSelection_t@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@MW4LogComponents_t@@@Z
?BlendTowardsPastedSamples@?$CDmeTypedLogLayer@VColor@@@@UAEXABUTimeSelection_t@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@MW4LogComponents_t@@@Z PROC
L557d30:
    push ebp
L557d31:
    mov ebp, esp
L557d33:
    sub esp, 060h
L557d36:
    push edi
L557d37:
    mov edi, ecx
L557d39:
    mov eax, dword ptr [edi + 074h]
L557d3c:
    mov dword ptr [ebp - 0ch], edi
L557d3f:
    mov dword ptr [ebp - 02ch], eax
L557d42:
    test eax, eax
L557d44:
    je near ptr L5580ac
L557d4a:
    mov eax, dword ptr [ebp + 0ch]
L557d4d:
    push ebx
L557d4e:
    mov ebx, dword ptr [eax + 0ch]
L557d51:
    mov dword ptr [ebp - 024h], ebx
L557d54:
    test ebx, ebx
L557d56:
    je near ptr L5580ab
L557d5c:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L557d62:
    mov ecx, dword ptr [ecx]
L557d64:
    mov edx, dword ptr [ecx]
L557d66:
    mov eax, dword ptr [edx + 4]
L557d69:
    push esi
L557d6a:
    lea esi, [ebx*4]
L557d71:
    push esi
L557d72:
    mov dword ptr [ebp - 05ch], ebx
L557d75:
    mov dword ptr [ebp - 058h], 0
L557d7c:
    call eax
L557d7e:
    xor ecx, ecx
L557d80:
    mov dword ptr [ebp - 054h], ecx
L557d83:
    mov dword ptr [ebp - 044h], ecx
L557d86:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L557d8c:
    mov ecx, dword ptr [ecx]
L557d8e:
    mov edx, dword ptr [ecx]
L557d90:
    mov dword ptr [ebp - 060h], eax
L557d93:
    mov dword ptr [ebp - 050h], eax
L557d96:
    mov eax, dword ptr [edx + 4]
L557d99:
    push esi
L557d9a:
    mov dword ptr [ebp - 048h], ebx
L557d9d:
    call eax
L557d9f:
    mov esi, dword ptr [ebp + 8]
L557da2:
    mov ecx, dword ptr [esi]
L557da4:
    push ecx
L557da5:
    mov ecx, edi
L557da7:
    mov dword ptr [ebp - 04ch], eax
L557daa:
    mov dword ptr [ebp - 040h], 0
L557db1:
    mov dword ptr [ebp - 03ch], eax
L557db4:
    call ?FindKey@CDmeLogLayer@@IBEHVDmeTime_t@@@Z
L557db9:
    mov ebx, eax
L557dbb:
    mov dword ptr [ebp - 020h], eax
L557dbe:
    test ebx, ebx
L557dc0:
    js short L557dcc
L557dc2:
    mov edx, dword ptr [edi + 068h]
L557dc5:
    mov eax, dword ptr [edx + ebx*4]
L557dc8:
    cmp eax, dword ptr [esi]
L557dca:
    jge short L557dd0
L557dcc:
    inc ebx
L557dcd:
    mov dword ptr [ebp - 020h], ebx
L557dd0:
    mov edx, ebx
L557dd2:
    mov dword ptr [ebp - 01ch], edx
L557dd5:
    xor ecx, ecx
L557dd7:
    mov dword ptr [ebp - 8], ecx
L557dda:
    db 08dh, 09bh, 000h, 000h, 000h, 000h
L557de0:
    cmp edx, dword ptr [ebp - 02ch]
L557de3:
    jl short L557e0c
L557de5:
    cmp ecx, dword ptr [ebp - 024h]
L557de8:
    jge near ptr L55805c
L557dee:
    mov dword ptr [ebp - 030h], 07fffffffh
L557df5:
    lea eax, [ebp - 030h]
L557df8:
    mov edi, dword ptr [eax]
L557dfa:
    mov dword ptr [ebp - 014h], edi
L557dfd:
    cmp ecx, dword ptr [ebp - 024h]
L557e00:
    jge short L557e14
L557e02:
    mov eax, dword ptr [ebp + 0ch]
L557e05:
    mov eax, dword ptr [eax]
L557e07:
    lea eax, [eax + ecx*4]
L557e0a:
    jmp short L557e1e
L557e0c:
    mov eax, dword ptr [edi + 068h]
L557e0f:
    lea eax, [eax + edx*4]
L557e12:
    jmp short L557df8
L557e14:
    mov dword ptr [ebp - 034h], 07fffffffh
L557e1b:
    lea eax, [ebp - 034h]
L557e1e:
    mov eax, dword ptr [eax]
L557e20:
    mov dword ptr [ebp - 018h], eax
L557e23:
    cmp edi, eax
L557e25:
    lea eax, [ebp - 014h]
L557e28:
    jl short L557e2d
L557e2a:
    lea eax, [ebp - 018h]
L557e2d:
    mov edi, dword ptr [eax]
L557e2f:
    cmp edi, dword ptr [esi]
L557e31:
    jl near ptr L558037
L557e37:
    cmp edi, dword ptr [esi + 0ch]
L557e3a:
    jg near ptr L558059
L557e40:
    movss xmm1, dword ptr [ebp + 014h]
L557e45:
    movss dword ptr [ebp - 4], xmm1
L557e4a:
    cmp edi, dword ptr [esi + 4]
L557e4d:
    jge short L557e5a
L557e4f:
    mov ecx, dword ptr [esi + 4]
L557e52:
    mov edx, dword ptr [esi]
L557e54:
    push 0
L557e56:
    push ecx
L557e57:
    push edx
L557e58:
    jmp short L557e69
L557e5a:
    cmp edi, dword ptr [esi + 8]
L557e5d:
    jle short L557e80
L557e5f:
    mov eax, dword ptr [esi + 8]
L557e62:
    mov ecx, dword ptr [esi + 0ch]
L557e65:
    push 0
L557e67:
    push eax
L557e68:
    push ecx
L557e69:
    push edi
L557e6a:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L557e6f:
    fmul dword ptr [ebp + 014h]
L557e72:
    mov ecx, dword ptr [ebp - 8]
L557e75:
    add esp, 010h
L557e78:
    fstp dword ptr [ebp - 4]
L557e7b:
    movss xmm1, dword ptr [ebp - 4]
L557e80:
    mov edx, dword ptr [ebp - 018h]
L557e83:
    cmp dword ptr [ebp - 014h], edx
L557e86:
    jg short L557e99
L557e88:
    mov eax, dword ptr [ebp - 0ch]
L557e8b:
    mov edx, dword ptr [eax + 098h]
L557e91:
    mov eax, dword ptr [ebp - 01ch]
L557e94:
    lea eax, [edx + eax*4]
L557e97:
    jmp short L557eaa
L557e99:
    mov ecx, dword ptr [ebp - 0ch]
L557e9c:
    push edi
L557e9d:
    call ?GetValue@?$CDmeTypedLogLayer@VColor@@@@QBEABVColor@@VDmeTime_t@@@Z
L557ea2:
    movss xmm1, dword ptr [ebp - 4]
L557ea7:
    mov ecx, dword ptr [ebp - 8]
L557eaa:
    mov ebx, dword ptr [eax]
L557eac:
    mov edx, dword ptr [ebp - 014h]
L557eaf:
    mov eax, dword ptr [ebp + 010h]
L557eb2:
    mov dword ptr [ebp - 028h], ebx
L557eb5:
    cmp dword ptr [ebp - 018h], edx
L557eb8:
    jg short L557ec1
L557eba:
    mov edx, dword ptr [eax]
L557ebc:
    lea eax, [edx + ecx*4]
L557ebf:
    jmp short L557edb
L557ec1:
    mov edx, dword ptr [ebp + 0ch]
L557ec4:
    push eax
L557ec5:
    push edx
L557ec6:
    push ecx
L557ec7:
    dec ecx
L557ec8:
    push ecx
L557ec9:
    lea eax, [ebp - 038h]
L557ecc:
    push edi
L557ecd:
    push eax
L557ece:
    call movieobjects_paste_sample_color
L557ed3:
    movss xmm1, dword ptr [ebp - 4]
L557ed8:
    add esp, 018h
L557edb:
    mov eax, dword ptr [eax]
L557edd:
    movss xmm0, dword ptr [__real@3f800000]
L557ee5:
    xorps xmm2, xmm2
L557ee8:
    movzx edx, al
L557eeb:
    xorps xmm3, xmm3
L557eee:
    cvtsi2ss xmm3, edx
L557ef2:
    mulss xmm3, xmm1
L557ef6:
    subss xmm0, xmm1
L557efa:
    movzx ecx, bl
L557efd:
    cvtsi2ss xmm2, ecx
L557f01:
    mulss xmm2, xmm0
L557f05:
    addss xmm2, xmm3
L557f09:
    cvttss2si ecx, xmm2
L557f0d:
    mov edx, eax
L557f0f:
    shr edx, 8
L557f12:
    xorps xmm2, xmm2
L557f15:
    mov byte ptr [ebp - 010h], cl
L557f18:
    movzx ecx, dl
L557f1b:
    cvtsi2ss xmm2, ecx
L557f1f:
    mulss xmm2, xmm1
L557f23:
    movzx edx, bh
L557f26:
    xorps xmm3, xmm3
L557f29:
    cvtsi2ss xmm3, edx
L557f2d:
    mulss xmm3, xmm0
L557f31:
    addss xmm2, xmm3
L557f35:
    cvttss2si ecx, xmm2
L557f39:
    mov edx, eax
L557f3b:
    shr edx, 010h
L557f3e:
    mov byte ptr [ebp - 0fh], cl
L557f41:
    movzx ecx, dl
L557f44:
    movzx edx, byte ptr [ebp - 026h]
L557f48:
    xorps xmm2, xmm2
L557f4b:
    cvtsi2ss xmm2, ecx
L557f4f:
    mulss xmm2, xmm1
L557f53:
    xorps xmm3, xmm3
L557f56:
    cvtsi2ss xmm3, edx
L557f5a:
    movzx edx, byte ptr [ebp - 025h]
L557f5e:
    shr eax, 018h
L557f61:
    mulss xmm3, xmm0
L557f65:
    addss xmm2, xmm3
L557f69:
    cvttss2si ecx, xmm2
L557f6d:
    xorps xmm2, xmm2
L557f70:
    cvtsi2ss xmm2, eax
L557f74:
    mulss xmm2, xmm1
L557f78:
    xorps xmm1, xmm1
L557f7b:
    cvtsi2ss xmm1, edx
L557f7f:
    mulss xmm1, xmm0
L557f83:
    addss xmm2, xmm1
L557f87:
    cvttss2si eax, xmm2
L557f8b:
    mov byte ptr [ebp - 0dh], al
L557f8e:
    mov eax, dword ptr [ebp - 054h]
L557f91:
    mov byte ptr [ebp - 0eh], cl
L557f94:
    mov ecx, dword ptr [ebp - 05ch]
L557f97:
    lea edx, [eax + 1]
L557f9a:
    mov esi, eax
L557f9c:
    cmp edx, ecx
L557f9e:
    jle short L557faf
L557fa0:
    sub eax, ecx
L557fa2:
    inc eax
L557fa3:
    push eax
L557fa4:
    lea ecx, [ebp - 060h]
L557fa7:
    call ?Grow@?$CUtlMemory@HH@@QAEXH@Z
L557fac:
    mov eax, dword ptr [ebp - 054h]
L557faf:
    mov ebx, dword ptr [ebp - 060h]
L557fb2:
    inc eax
L557fb3:
    mov dword ptr [ebp - 054h], eax
L557fb6:
    sub eax, esi
L557fb8:
    dec eax
L557fb9:
    mov dword ptr [ebp - 050h], ebx
L557fbc:
    test eax, eax
L557fbe:
    jle short L557fd5
L557fc0:
    add eax, eax
L557fc2:
    add eax, eax
L557fc4:
    push eax
L557fc5:
    lea ecx, [ebx + esi*4]
L557fc8:
    push ecx
L557fc9:
    add ecx, 4
L557fcc:
    push ecx
L557fcd:
    call ?_V_memmove@@YAXPAXPBXH@Z
L557fd2:
    add esp, 0ch
L557fd5:
    lea eax, [ebx + esi*4]
L557fd8:
    test eax, eax
L557fda:
    je short L557fde
L557fdc:
    mov dword ptr [eax], edi
L557fde:
    mov eax, dword ptr [ebp - 040h]
L557fe1:
    mov ecx, dword ptr [ebp - 048h]
L557fe4:
    lea edx, [eax + 1]
L557fe7:
    mov esi, eax
L557fe9:
    cmp edx, ecx
L557feb:
    jle short L557ffc
L557fed:
    sub eax, ecx
L557fef:
    inc eax
L557ff0:
    push eax
L557ff1:
    lea ecx, [ebp - 04ch]
L557ff4:
    call ?Grow@?$CUtlMemory@HH@@QAEXH@Z
L557ff9:
    mov eax, dword ptr [ebp - 040h]
L557ffc:
    mov edi, dword ptr [ebp - 04ch]
L557fff:
    inc eax
L558000:
    mov dword ptr [ebp - 040h], eax
L558003:
    sub eax, esi
L558005:
    dec eax
L558006:
    mov dword ptr [ebp - 03ch], edi
L558009:
    test eax, eax
L55800b:
    jle short L558022
L55800d:
    add eax, eax
L55800f:
    add eax, eax
L558011:
    push eax
L558012:
    lea ecx, [edi + esi*4]
L558015:
    push ecx
L558016:
    add ecx, 4
L558019:
    push ecx
L55801a:
    call ?_V_memmove@@YAXPAXPBXH@Z
L55801f:
    add esp, 0ch
L558022:
    mov ebx, dword ptr [ebp - 020h]
L558025:
    lea esi, [edi + esi*4]
L558028:
    test esi, esi
L55802a:
    je short L558031
L55802c:
    mov ecx, dword ptr [ebp - 010h]
L55802f:
    mov dword ptr [esi], ecx
L558031:
    mov ecx, dword ptr [ebp - 8]
L558034:
    mov esi, dword ptr [ebp + 8]
L558037:
    mov edi, dword ptr [ebp - 014h]
L55803a:
    mov eax, dword ptr [ebp - 018h]
L55803d:
    mov edx, dword ptr [ebp - 01ch]
L558040:
    cmp eax, edi
L558042:
    jl short L55804a
L558044:
    inc edx
L558045:
    mov dword ptr [ebp - 01ch], edx
L558048:
    cmp eax, edi
L55804a:
    mov edi, dword ptr [ebp - 0ch]
L55804d:
    jg near ptr L557de0
L558053:
    inc ecx
L558054:
    jmp near ptr L557dd7
L558059:
    mov edi, dword ptr [ebp - 0ch]
L55805c:
    mov ecx, dword ptr [ebp - 060h]
L55805f:
    lea eax, [edx - 1]
L558062:
    xor edx, edx
L558064:
    test eax, eax
L558066:
    setle dl
L558069:
    lea esi, [edx - 1]
L55806c:
    and esi, eax
L55806e:
    mov eax, dword ptr [ebp - 054h]
L558071:
    push eax
L558072:
    push ecx
L558073:
    sub esi, ebx
L558075:
    inc esi
L558076:
    push esi
L558077:
    lea edx, [edi + 068h]
L55807a:
    push ebx
L55807b:
    push edx
L55807c:
    call movieobjects_paste_assign_times
L558081:
    mov eax, dword ptr [ebp - 040h]
L558084:
    mov ecx, dword ptr [ebp - 04ch]
L558087:
    push eax
L558088:
    push ecx
L558089:
    push esi
L55808a:
    push ebx
L55808b:
    add edi, 098h
L558091:
    push edi
L558092:
    call movieobjects_paste_assign_color
L558097:
    add esp, 028h
L55809a:
    lea ecx, [ebp - 04ch]
L55809d:
    call ??1?$CUtlVector@HV?$CUtlMemory@HH@@@@QAE@XZ
L5580a2:
    lea ecx, [ebp - 060h]
L5580a5:
    call ??1?$CUtlVector@HV?$CUtlMemory@HH@@@@QAE@XZ
L5580aa:
    pop esi
L5580ab:
    pop ebx
L5580ac:
    pop edi
L5580ad:
    mov esp, ebp
L5580af:
    pop ebp
L5580b0:
    ret 014h
?BlendTowardsPastedSamples@?$CDmeTypedLogLayer@VColor@@@@UAEXABUTimeSelection_t@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@MW4LogComponents_t@@@Z ENDP
END
