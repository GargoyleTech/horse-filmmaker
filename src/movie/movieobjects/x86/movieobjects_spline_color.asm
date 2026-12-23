.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHABVColor@@@Z:NEAR
EXTERN ?GetValue@?$CDmeTypedLogLayer@VColor@@@@QBEABVColor@@VDmeTime_t@@@Z:NEAR
EXTERN ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __imp__Warning:DWORD
EXTERN __real@3f800000:DWORD
EXTERN ??_C@_05PEENBMOG@color?$AA@:DWORD
EXTERN ??_C@_0EG@KCMOAKAK@CDmeLog?3?5interpolable?5type?5?$CFs?5do@:DWORD
EXTERN ?first@?4???$Curve_Interpolate@VColor@@@@YA?AVColor@@MQAVDmeTime_t@@QBV1@QAHMM@Z@4_NA:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?BlendTowardsSpline@?$CDmeTypedLogLayer@VColor@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z
?BlendTowardsSpline@?$CDmeTypedLogLayer@VColor@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L557aa0:
    push ebp
L557aa1:
    mov ebp, esp
L557aa3:
    sub esp, 03ch
L557aa6:
    mov eax, dword ptr [___security_cookie]
L557aab:
    xor eax, ebp
L557aad:
    mov dword ptr [ebp - 4], eax
L557ab0:
    push ebx
L557ab1:
    mov ebx, dword ptr [ebp + 010h]
L557ab4:
    mov eax, dword ptr [ebx + 0ch]
L557ab7:
    push edi
L557ab8:
    mov edi, dword ptr [ebp + 014h]
L557abb:
    mov dword ptr [ebp - 018h], ecx
L557abe:
    mov dword ptr [ebp - 038h], ebx
L557ac1:
    mov dword ptr [ebp - 034h], edi
L557ac4:
    mov dword ptr [ebp - 02ch], eax
L557ac7:
    test eax, eax
L557ac9:
    je near ptr L557d11
L557acf:
    mov eax, dword ptr [ebp + 8]
L557ad2:
    mov ecx, eax
L557ad4:
    mov dword ptr [ebp - 020h], eax
L557ad7:
    cmp eax, dword ptr [ebp + 0ch]
L557ada:
    jge near ptr L557d11
L557ae0:
    push esi
L557ae1:
    lea eax, [ecx*4]
L557ae8:
    mov ecx, dword ptr [ebp - 018h]
L557aeb:
    mov edx, dword ptr [ecx + 068h]
L557aee:
    db 08bh, 034h, 010h
L557af1:
    mov dword ptr [ebp - 028h], esi
L557af4:
    cmp esi, dword ptr [edi]
L557af6:
    jle near ptr L557d00
L557afc:
    cmp esi, dword ptr [edi + 0ch]
L557aff:
    jge near ptr L557d00
L557b05:
    movss xmm0, dword ptr [ebp + 018h]
L557b0a:
    movss dword ptr [ebp - 024h], xmm0
L557b0f:
    cmp esi, dword ptr [edi + 4]
L557b12:
    jge short L557b1f
L557b14:
    mov eax, dword ptr [edi + 4]
L557b17:
    mov ecx, dword ptr [edi]
L557b19:
    push 0
L557b1b:
    push eax
L557b1c:
    push ecx
L557b1d:
    jmp short L557b2e
L557b1f:
    cmp esi, dword ptr [edi + 8]
L557b22:
    jle short L557b3d
L557b24:
    mov edx, dword ptr [edi + 8]
L557b27:
    mov eax, dword ptr [edi + 0ch]
L557b2a:
    push 0
L557b2c:
    push edx
L557b2d:
    push eax
L557b2e:
    push esi
L557b2f:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L557b34:
    fmul dword ptr [ebp + 018h]
L557b37:
    add esp, 010h
L557b3a:
    fstp dword ptr [ebp - 024h]
L557b3d:
    mov ecx, dword ptr [ebx + 0ch]
L557b40:
    xor eax, eax
L557b42:
    test ecx, ecx
L557b44:
    jle short L557b54
L557b46:
    mov edx, dword ptr [ebx]
L557b48:
    cmp dword ptr [edx], esi
L557b4a:
    jge short L557b89
L557b4c:
    inc eax
L557b4d:
    add edx, 4
L557b50:
    cmp eax, ecx
L557b52:
    jl short L557b48
L557b54:
    lea eax, [ecx - 1]
L557b57:
    test eax, eax
L557b59:
    js near ptr L557d00
L557b5f:
    mov ecx, dword ptr [ebp - 02ch]
L557b62:
    add ecx, -2
L557b65:
    cmp eax, ecx
L557b67:
    jg near ptr L557d00
L557b6d:
    mov ecx, dword ptr [ebx]
L557b6f:
    mov esi, dword ptr [ecx + eax*4]
L557b72:
    mov edi, dword ptr [ecx + eax*4 + 4]
L557b76:
    cmp eax, 1
L557b79:
    jge short L557b8c
L557b7b:
    lea edx, [esi + 07fffffffh]
L557b81:
    mov dword ptr [ebp - 030h], edx
L557b84:
    lea edx, [ebp - 030h]
L557b87:
    jmp short L557b90
L557b89:
    dec eax
L557b8a:
    jmp short L557b57
L557b8c:
    lea edx, [ecx + eax*4 - 4]
L557b90:
    mov ebx, dword ptr [ebp - 02ch]
L557b93:
    mov edx, dword ptr [edx]
L557b95:
    add ebx, -3
L557b98:
    cmp eax, ebx
L557b9a:
    jle short L557baa
L557b9c:
    lea eax, [edi - 07fffffffh]
L557ba2:
    mov dword ptr [ebp - 03ch], eax
L557ba5:
    lea eax, [ebp - 03ch]
L557ba8:
    jmp short L557bae
L557baa:
    lea eax, [ecx + eax*4 + 8]
L557bae:
    mov ecx, dword ptr [eax]
L557bb0:
    mov ebx, dword ptr [ebp - 018h]
L557bb3:
    mov dword ptr [ebp - 8], ecx
L557bb6:
    push edx
L557bb7:
    mov ecx, ebx
L557bb9:
    call ?GetValue@?$CDmeTypedLogLayer@VColor@@@@QBEABVColor@@VDmeTime_t@@@Z
L557bbe:
    push esi
L557bbf:
    mov ecx, ebx
L557bc1:
    call ?GetValue@?$CDmeTypedLogLayer@VColor@@@@QBEABVColor@@VDmeTime_t@@@Z
L557bc6:
    mov ecx, dword ptr [ebp - 018h]
L557bc9:
    mov ebx, dword ptr [eax]
L557bcb:
    push edi
L557bcc:
    call ?GetValue@?$CDmeTypedLogLayer@VColor@@@@QBEABVColor@@VDmeTime_t@@@Z
L557bd1:
    mov edx, dword ptr [ebp - 8]
L557bd4:
    mov ecx, dword ptr [ebp - 018h]
L557bd7:
    push edx
L557bd8:
    call ?GetValue@?$CDmeTypedLogLayer@VColor@@@@QBEABVColor@@VDmeTime_t@@@Z
L557bdd:
    mov eax, dword ptr [ebp - 028h]
L557be0:
    push 0
L557be2:
    push edi
L557be3:
    push esi
L557be4:
    push eax
L557be5:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L557bea:
    fstp st(0)
L557bec:
    add esp, 010h
L557bef:
    cmp byte ptr [?first@?4???$Curve_Interpolate@VColor@@@@YA?AVColor@@MQAVDmeTime_t@@QBV1@QAHMM@Z@4_NA], 0
L557bf6:
    je short L557c12
L557bf8:
    push OFFSET ??_C@_05PEENBMOG@color?$AA@
L557bfd:
    push OFFSET ??_C@_0EG@KCMOAKAK@CDmeLog?3?5interpolable?5type?5?$CFs?5do@
L557c02:
    mov byte ptr [?first@?4???$Curve_Interpolate@VColor@@@@YA?AVColor@@MQAVDmeTime_t@@QBV1@QAHMM@Z@4_NA], 0
L557c09:
    call dword ptr [__imp__Warning]
L557c0f:
    add esp, 8
L557c12:
    mov ecx, dword ptr [ebp - 020h]
L557c15:
    mov esi, dword ptr [ebp - 018h]
L557c18:
    mov eax, dword ptr [esi + 098h]
L557c1e:
    movss xmm1, dword ptr [ebp - 024h]
L557c23:
    movss xmm0, dword ptr [__real@3f800000]
L557c2b:
    add ecx, ecx
L557c2d:
    add ecx, ecx
L557c2f:
    db 00fh, 0b6h, 054h, 008h, 003h
L557c34:
    add eax, ecx
L557c36:
    xorps xmm2, xmm2
L557c39:
    xorps xmm3, xmm3
L557c3c:
    cvtsi2ss xmm3, edx
L557c40:
    subss xmm0, xmm1
L557c44:
    mulss xmm3, xmm0
L557c48:
    mov ecx, ebx
L557c4a:
    shr ecx, 018h
L557c4d:
    cvtsi2ss xmm2, ecx
L557c51:
    mulss xmm2, xmm1
L557c55:
    addss xmm2, xmm3
L557c59:
    cvttss2si ecx, xmm2
L557c5d:
    xorps xmm2, xmm2
L557c60:
    mov edx, ebx
L557c62:
    shr edx, 010h
L557c65:
    movzx edx, dl
L557c68:
    cvtsi2ss xmm2, edx
L557c6c:
    movzx edx, byte ptr [eax + 2]
L557c70:
    mulss xmm2, xmm1
L557c74:
    xorps xmm3, xmm3
L557c77:
    cvtsi2ss xmm3, edx
L557c7b:
    mulss xmm3, xmm0
L557c7f:
    addss xmm2, xmm3
L557c83:
    cvttss2si edx, xmm2
L557c87:
    mov dword ptr [ebp - 028h], edx
L557c8a:
    mov edx, ebx
L557c8c:
    shr edx, 8
L557c8f:
    movzx edx, dl
L557c92:
    xorps xmm2, xmm2
L557c95:
    cvtsi2ss xmm2, edx
L557c99:
    movzx edx, byte ptr [eax + 1]
L557c9d:
    movzx eax, byte ptr [eax]
L557ca0:
    mulss xmm2, xmm1
L557ca4:
    xorps xmm3, xmm3
L557ca7:
    cvtsi2ss xmm3, edx
L557cab:
    mulss xmm3, xmm0
L557caf:
    addss xmm2, xmm3
L557cb3:
    cvttss2si edx, xmm2
L557cb7:
    xorps xmm2, xmm2
L557cba:
    cvtsi2ss xmm2, eax
L557cbe:
    mulss xmm2, xmm0
L557cc2:
    movzx eax, bl
L557cc5:
    xorps xmm0, xmm0
L557cc8:
    cvtsi2ss xmm0, eax
L557ccc:
    mulss xmm0, xmm1
L557cd0:
    addss xmm2, xmm0
L557cd4:
    cvttss2si eax, xmm2
L557cd8:
    mov byte ptr [ebp - 01ch], al
L557cdb:
    mov byte ptr [ebp - 019h], cl
L557cde:
    mov ecx, dword ptr [ebp - 020h]
L557ce1:
    lea eax, [ebp - 01ch]
L557ce4:
    push eax
L557ce5:
    mov byte ptr [ebp - 01bh], dl
L557ce8:
    mov dl, byte ptr [ebp - 028h]
L557ceb:
    push ecx
L557cec:
    lea ecx, [esi + 098h]
L557cf2:
    mov byte ptr [ebp - 01ah], dl
L557cf5:
    call ?Set@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHABVColor@@@Z
L557cfa:
    mov ebx, dword ptr [ebp - 038h]
L557cfd:
    mov edi, dword ptr [ebp - 034h]
L557d00:
    mov ecx, dword ptr [ebp - 020h]
L557d03:
    inc ecx
L557d04:
    mov dword ptr [ebp - 020h], ecx
L557d07:
    cmp ecx, dword ptr [ebp + 0ch]
L557d0a:
    jl near ptr L557ae1
L557d10:
    pop esi
L557d11:
    mov ecx, dword ptr [ebp - 4]
L557d14:
    pop edi
L557d15:
    xor ecx, ebp
L557d17:
    pop ebx
L557d18:
    call @__security_check_cookie@4
L557d1d:
    mov esp, ebp
L557d1f:
    pop ebp
L557d20:
    ret 018h
?BlendTowardsSpline@?$CDmeTypedLogLayer@VColor@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
