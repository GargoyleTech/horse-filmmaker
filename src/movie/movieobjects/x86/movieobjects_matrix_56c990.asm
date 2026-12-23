; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
InsertMatrix TEXTEQU <?InsertBefore@?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@QAEHHABVVMatrix@@@Z>
EXTERN InsertMatrix:NEAR
InsertTime TEXTEQU <?InsertBefore@?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAEHHABVDmeTime_t@@@Z>
EXTERN InsertTime:NEAR
GrowMatrix TEXTEQU <?Grow@?$CUtlMemory@VVMatrix@@H@@QAEXH@Z>
EXTERN GrowMatrix:NEAR
GrowTime TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTime:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
literal_a8a56c SEGMENT DWORD READONLY 'DATA'
__real@3f800000 DD 03F800000h
literal_a8a56c ENDS
literal_a8c9e8 SEGMENT DWORD READONLY 'DATA'
__real@40800000 DD 040800000h
literal_a8c9e8 ENDS
.code
PUBLIC _MovieObjectsMatrixBezier
_MovieObjectsMatrixBezier PROC
L1056C990:
    push ebp
L1056C991:
    mov ebp, esp
L1056C993:
    sub esp, 050h
L1056C996:
    movd xmm1, dword ptr [ebp + 8]
L1056C99B:
    push ebx
L1056C99C:
    mov ebx, dword ptr [ebp + 014h]
L1056C99F:
    push esi
L1056C9A0:
    mov esi, dword ptr [ebp + 0ch]
L1056C9A3:
    lea eax, [esi + 0ch]
L1056C9A6:
    mov dword ptr [ebp - 4], eax
L1056C9A9:
    mov eax, dword ptr [eax]
L1056C9AB:
    sub eax, dword ptr [esi]
L1056C9AD:
    xorps xmm0, xmm0
L1056C9B0:
    cvtsi2sd xmm0, eax
L1056C9B4:
    mov eax, dword ptr [ebx + 0ch]
L1056C9B7:
    cvtdq2pd xmm1, xmm1
L1056C9BB:
    divsd xmm0, xmm1
L1056C9BF:
    cvtpd2ps xmm0, xmm0
L1056C9C3:
    mulss xmm0, dword ptr [__real@40800000]
L1056C9CB:
    push edi
L1056C9CC:
    cvttss2si edi, xmm0
L1056C9D0:
    lea eax, [edi + eax + 2]
L1056C9D4:
    mov dword ptr [ebp - 010h], edi
L1056C9D7:
    cmp dword ptr [ebx + 4], eax
L1056C9DA:
    jge short L1056CA0A
L1056C9DC:
    cmp dword ptr [ebx + 8], 0
L1056C9E0:
    jl short L1056CA0A
L1056C9E2:
    mov dword ptr [ebx + 4], eax
L1056C9E5:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1056C9EB:
    mov ecx, dword ptr [ecx]
L1056C9ED:
    mov edx, dword ptr [ecx]
L1056C9EF:
    add eax, eax
L1056C9F1:
    add eax, eax
L1056C9F3:
    cmp dword ptr [ebx], 0
L1056C9F6:
    push eax
L1056C9F7:
    je short L1056CA03
L1056C9F9:
    mov eax, dword ptr [ebx]
L1056C9FB:
    mov edx, dword ptr [edx + 0ch]
L1056C9FE:
    push eax
L1056C9FF:
    call edx
L1056CA01:
    jmp short L1056CA08
L1056CA03:
    mov eax, dword ptr [edx + 4]
L1056CA06:
    call eax
L1056CA08:
    mov dword ptr [ebx], eax
L1056CA0A:
    mov ecx, dword ptr [ebx]
L1056CA0C:
    mov edx, dword ptr [ebp + 018h]
L1056CA0F:
    mov dword ptr [ebx + 010h], ecx
L1056CA12:
    mov eax, dword ptr [edx + 0ch]
L1056CA15:
    lea eax, [eax + edi + 2]
L1056CA19:
    cmp dword ptr [edx + 4], eax
L1056CA1C:
    jge short L1056CA5F
L1056CA1E:
    cmp dword ptr [edx + 8], 0
L1056CA22:
    jl short L1056CA5F
L1056CA24:
    mov ecx, dword ptr [edx]
L1056CA26:
    mov dword ptr [edx + 4], eax
L1056CA29:
    shl eax, 6
L1056CA2C:
    mov dword ptr [ebp + 014h], ecx
L1056CA2F:
    push eax
L1056CA30:
    test ecx, ecx
L1056CA32:
    je short L1056CA49
L1056CA34:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1056CA3A:
    mov ecx, dword ptr [ecx]
L1056CA3C:
    mov edx, dword ptr [ecx]
L1056CA3E:
    mov eax, dword ptr [ebp + 014h]
L1056CA41:
    mov edx, dword ptr [edx + 0ch]
L1056CA44:
    push eax
L1056CA45:
    call edx
L1056CA47:
    jmp short L1056CA58
L1056CA49:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L1056CA4F:
    mov ecx, dword ptr [edx]
L1056CA51:
    mov edx, dword ptr [ecx]
L1056CA53:
    mov eax, dword ptr [edx + 4]
L1056CA56:
    call eax
L1056CA58:
    mov ecx, dword ptr [ebp + 018h]
L1056CA5B:
    mov edx, ecx
L1056CA5D:
    mov dword ptr [ecx], eax
L1056CA5F:
    mov eax, dword ptr [edx]
L1056CA61:
    mov dword ptr [edx + 010h], eax
L1056CA64:
    mov eax, dword ptr [ebx + 0ch]
L1056CA67:
    test eax, eax
L1056CA69:
    jle short L1056CA73
L1056CA6B:
    mov ecx, dword ptr [ebx]
L1056CA6D:
    lea ecx, [ecx + eax*4 - 4]
L1056CA71:
    jmp short L1056CA7D
L1056CA73:
    mov dword ptr [ebp + 014h], 080000001h
L1056CA7A:
    lea ecx, [ebp + 014h]
L1056CA7D:
    mov ecx, dword ptr [ecx]
L1056CA7F:
    mov dword ptr [ebp + 014h], ecx
L1056CA82:
    cmp edi, 2
L1056CA85:
    jge short L1056CADD
L1056CA87:
    cmp dword ptr [esi], ecx
L1056CA89:
    jle short L1056CAA9
L1056CA8B:
    push esi
L1056CA8C:
    push eax
L1056CA8D:
    mov ecx, ebx
L1056CA8F:
    call InsertTime
L1056CA94:
    mov edx, dword ptr [ebp - 4]
L1056CA97:
    mov eax, dword ptr [ebx + 0ch]
L1056CA9A:
    push edx
L1056CA9B:
    push eax
L1056CA9C:
    mov ecx, ebx
L1056CA9E:
    call InsertTime
L1056CAA3:
    mov edx, dword ptr [ebp + 018h]
L1056CAA6:
    mov ecx, dword ptr [ebp + 014h]
L1056CAA9:
    mov eax, dword ptr [ebp - 4]
L1056CAAC:
    cmp dword ptr [eax], ecx
L1056CAAE:
    jle near ptr L1056CD5C
L1056CAB4:
    mov esi, dword ptr [ebp + 010h]
L1056CAB7:
    mov ecx, dword ptr [edx + 0ch]
L1056CABA:
    push esi
L1056CABB:
    push ecx
L1056CABC:
    mov ecx, edx
L1056CABE:
    call InsertMatrix
L1056CAC3:
    mov ecx, dword ptr [ebp + 018h]
L1056CAC6:
    mov edx, dword ptr [ecx + 0ch]
L1056CAC9:
    add esi, 0c0h
L1056CACF:
    push esi
L1056CAD0:
    push edx
L1056CAD1:
    call InsertMatrix
L1056CAD6:
    pop edi
L1056CAD7:
    pop esi
L1056CAD8:
    pop ebx
L1056CAD9:
    mov esp, ebp
L1056CADB:
    pop ebp
L1056CADC:
    ret 
L1056CADD:
    movss xmm5, dword ptr [__real@3f800000]
L1056CAE5:
    lea eax, [edi - 1]
L1056CAE8:
    xorps xmm0, xmm0
L1056CAEB:
    cvtsi2ss xmm0, eax
L1056CAEF:
    divss xmm5, xmm0
L1056CAF3:
    movss dword ptr [ebp - 0ch], xmm5
L1056CAF8:
    mov dword ptr [ebp + 014h], 1
L1056CAFF:
    cmp edi, 1
L1056CB02:
    jle near ptr L1056CCEA
L1056CB08:
    jmp short L1056CB10
L1056CB0A:
    lea ebx, [ebx + (L1056CD61 - $ - 0257h)]
L1056CB10:
    movd xmm0, dword ptr [ebp + 014h]
L1056CB15:
    movss xmm1, dword ptr [__real@3f800000]
L1056CB1D:
    movd xmm2, dword ptr [esi + 4]
L1056CB22:
    movd xmm3, dword ptr [esi + 8]
L1056CB27:
    cvtdq2pd xmm3, xmm3
L1056CB2B:
    cvtdq2ps xmm0, xmm0
L1056CB2E:
    mulss xmm0, xmm5
L1056CB32:
    subss xmm1, xmm0
L1056CB36:
    cvtps2pd xmm6, xmm1
L1056CB39:
    cvtdq2pd xmm2, xmm2
L1056CB3D:
    mulsd xmm6, xmm2
L1056CB41:
    xorps xmm4, xmm4
L1056CB44:
    cvtss2sd xmm4, xmm0
L1056CB48:
    mulsd xmm4, xmm3
L1056CB4C:
    addsd xmm4, xmm6
L1056CB50:
    xorps xmm7, xmm7
L1056CB53:
    cvtss2sd xmm7, xmm0
L1056CB57:
    cvttsd2si eax, xmm4
L1056CB5B:
    xorps xmm4, xmm4
L1056CB5E:
    cvtsi2sd xmm4, eax
L1056CB62:
    mov eax, dword ptr [ebp - 4]
L1056CB65:
    movd xmm6, dword ptr [eax]
L1056CB69:
    cvtdq2pd xmm6, xmm6
L1056CB6D:
    mulsd xmm6, xmm7
L1056CB71:
    cvtps2pd xmm7, xmm1
L1056CB74:
    mulsd xmm7, xmm3
L1056CB78:
    addsd xmm6, xmm7
L1056CB7C:
    cvttsd2si eax, xmm6
L1056CB80:
    xorps xmm6, xmm6
L1056CB83:
    cvtss2sd xmm6, xmm0
L1056CB87:
    xorps xmm3, xmm3
L1056CB8A:
    cvtsi2sd xmm3, eax
L1056CB8E:
    mulsd xmm3, xmm6
L1056CB92:
    cvtps2pd xmm7, xmm1
L1056CB95:
    cvtps2pd xmm6, xmm1
L1056CB98:
    mulsd xmm6, xmm4
L1056CB9C:
    addsd xmm3, xmm6
L1056CBA0:
    cvttsd2si eax, xmm3
L1056CBA4:
    xorps xmm6, xmm6
L1056CBA7:
    cvtss2sd xmm6, xmm0
L1056CBAB:
    xorps xmm3, xmm3
L1056CBAE:
    cvtsi2sd xmm3, eax
L1056CBB2:
    mulsd xmm3, xmm6
L1056CBB6:
    movd xmm6, dword ptr [esi]
L1056CBBA:
    cvtdq2pd xmm6, xmm6
L1056CBBE:
    mulsd xmm6, xmm7
L1056CBC2:
    xorps xmm7, xmm7
L1056CBC5:
    cvtss2sd xmm7, xmm0
L1056CBC9:
    mulsd xmm7, xmm2
L1056CBCD:
    addsd xmm6, xmm7
L1056CBD1:
    cvttsd2si eax, xmm6
L1056CBD5:
    xorps xmm2, xmm2
L1056CBD8:
    cvtsi2sd xmm2, eax
L1056CBDC:
    cvtss2sd xmm0, xmm0
L1056CBE0:
    mulsd xmm0, xmm4
L1056CBE4:
    cvtps2pd xmm6, xmm1
L1056CBE7:
    mulsd xmm2, xmm6
L1056CBEB:
    addsd xmm2, xmm0
L1056CBEF:
    cvttsd2si eax, xmm2
L1056CBF3:
    xorps xmm0, xmm0
L1056CBF6:
    cvtsi2sd xmm0, eax
L1056CBFA:
    cvtps2pd xmm1, xmm1
L1056CBFD:
    mulsd xmm0, xmm1
L1056CC01:
    addsd xmm3, xmm0
L1056CC05:
    cvttsd2si eax, xmm3
L1056CC09:
    mov dword ptr [ebp - 8], eax
L1056CC0C:
    cmp eax, ecx
L1056CC0E:
    jle near ptr L1056CCD9
L1056CC14:
    mov esi, dword ptr [ebp + 010h]
L1056CC17:
    mov eax, dword ptr [ebx + 4]
L1056CC1A:
    mov ecx, 010h
L1056CC1F:
    lea edi, [ebp - 050h]
L1056CC22:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1056CC24:
    mov esi, dword ptr [ebx + 0ch]
L1056CC27:
    lea ecx, [esi + 1]
L1056CC2A:
    cmp ecx, eax
L1056CC2C:
    jle short L1056CC3B
L1056CC2E:
    mov edx, esi
L1056CC30:
    sub edx, eax
L1056CC32:
    inc edx
L1056CC33:
    push edx
L1056CC34:
    mov ecx, ebx
L1056CC36:
    call GrowTime
L1056CC3B:
    inc dword ptr [ebx + 0ch]
L1056CC3E:
    mov eax, dword ptr [ebx + 0ch]
L1056CC41:
    mov ecx, dword ptr [ebx]
L1056CC43:
    sub eax, esi
L1056CC45:
    dec eax
L1056CC46:
    mov dword ptr [ebx + 010h], ecx
L1056CC49:
    test eax, eax
L1056CC4B:
    jle short L1056CC62
L1056CC4D:
    add eax, eax
L1056CC4F:
    add eax, eax
L1056CC51:
    lea ecx, [ecx + esi*4]
L1056CC54:
    push eax
L1056CC55:
    push ecx
L1056CC56:
    add ecx, 4
L1056CC59:
    push ecx
L1056CC5A:
    call MoveBytes
L1056CC5F:
    add esp, 0ch
L1056CC62:
    mov ecx, dword ptr [ebx]
L1056CC64:
    lea eax, [ecx + esi*4]
L1056CC67:
    test eax, eax
L1056CC69:
    je short L1056CC70
L1056CC6B:
    mov edx, dword ptr [ebp - 8]
L1056CC6E:
    mov dword ptr [eax], edx
L1056CC70:
    mov esi, dword ptr [ebp + 018h]
L1056CC73:
    mov edi, dword ptr [esi + 0ch]
L1056CC76:
    mov eax, dword ptr [esi + 4]
L1056CC79:
    lea ecx, [edi + 1]
L1056CC7C:
    cmp ecx, eax
L1056CC7E:
    jle short L1056CC8D
L1056CC80:
    mov edx, edi
L1056CC82:
    sub edx, eax
L1056CC84:
    inc edx
L1056CC85:
    push edx
L1056CC86:
    mov ecx, esi
L1056CC88:
    call GrowMatrix
L1056CC8D:
    inc dword ptr [esi + 0ch]
L1056CC90:
    mov eax, dword ptr [esi + 0ch]
L1056CC93:
    mov ecx, dword ptr [esi]
L1056CC95:
    sub eax, edi
L1056CC97:
    dec eax
L1056CC98:
    mov dword ptr [esi + 010h], ecx
L1056CC9B:
    test eax, eax
L1056CC9D:
    jle short L1056CCB7
L1056CC9F:
    mov edx, edi
L1056CCA1:
    shl edx, 6
L1056CCA4:
    shl eax, 6
L1056CCA7:
    add ecx, edx
L1056CCA9:
    push eax
L1056CCAA:
    push ecx
L1056CCAB:
    add ecx, 040h
L1056CCAE:
    push ecx
L1056CCAF:
    call MoveBytes
L1056CCB4:
    add esp, 0ch
L1056CCB7:
    shl edi, 6
L1056CCBA:
    add edi, dword ptr [esi]
L1056CCBC:
    je short L1056CCC8
L1056CCBE:
    mov ecx, 010h
L1056CCC3:
    lea esi, [ebp - 050h]
L1056CCC6:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1056CCC8:
    mov ecx, dword ptr [ebp - 8]
L1056CCCB:
    movss xmm5, dword ptr [ebp - 0ch]
L1056CCD0:
    mov edi, dword ptr [ebp - 010h]
L1056CCD3:
    mov esi, dword ptr [ebp + 0ch]
L1056CCD6:
    mov edx, dword ptr [ebp + 018h]
L1056CCD9:
    mov eax, dword ptr [ebp + 014h]
L1056CCDC:
    add eax, 2
L1056CCDF:
    mov dword ptr [ebp + 014h], eax
L1056CCE2:
    cmp eax, edi
L1056CCE4:
    jl near ptr L1056CB10
L1056CCEA:
    mov eax, dword ptr [ebp - 4]
L1056CCED:
    cmp dword ptr [eax], ecx
L1056CCEF:
    jle short L1056CD5C
L1056CCF1:
    mov esi, dword ptr [ebx + 0ch]
L1056CCF4:
    mov eax, dword ptr [ebx + 4]
L1056CCF7:
    lea ecx, [esi + 1]
L1056CCFA:
    cmp ecx, eax
L1056CCFC:
    jle short L1056CD0E
L1056CCFE:
    mov edx, esi
L1056CD00:
    sub edx, eax
L1056CD02:
    inc edx
L1056CD03:
    push edx
L1056CD04:
    mov ecx, ebx
L1056CD06:
    call GrowTime
L1056CD0B:
    mov edx, dword ptr [ebp + 018h]
L1056CD0E:
    inc dword ptr [ebx + 0ch]
L1056CD11:
    mov eax, dword ptr [ebx + 0ch]
L1056CD14:
    mov ecx, dword ptr [ebx]
L1056CD16:
    sub eax, esi
L1056CD18:
    dec eax
L1056CD19:
    mov dword ptr [ebx + 010h], ecx
L1056CD1C:
    test eax, eax
L1056CD1E:
    jle short L1056CD38
L1056CD20:
    add eax, eax
L1056CD22:
    add eax, eax
L1056CD24:
    lea ecx, [ecx + esi*4]
L1056CD27:
    push eax
L1056CD28:
    push ecx
L1056CD29:
    add ecx, 4
L1056CD2C:
    push ecx
L1056CD2D:
    call MoveBytes
L1056CD32:
    mov edx, dword ptr [ebp + 018h]
L1056CD35:
    add esp, 0ch
L1056CD38:
    mov ecx, dword ptr [ebx]
L1056CD3A:
    lea esi, [ecx + esi*4]
L1056CD3D:
    test esi, esi
L1056CD3F:
    je short L1056CD48
L1056CD41:
    mov eax, dword ptr [ebp - 4]
L1056CD44:
    mov ecx, dword ptr [eax]
L1056CD46:
    mov dword ptr [esi], ecx
L1056CD48:
    mov eax, dword ptr [ebp + 010h]
L1056CD4B:
    mov ecx, dword ptr [edx + 0ch]
L1056CD4E:
    add eax, 0c0h
L1056CD53:
    push eax
L1056CD54:
    push ecx
L1056CD55:
    mov ecx, edx
L1056CD57:
    call InsertMatrix
L1056CD5C:
    pop edi
L1056CD5D:
    pop esi
L1056CD5E:
    pop ebx
L1056CD5F:
    mov esp, ebp
L1056CD61:
    pop ebp
L1056CD62:
    ret 
_MovieObjectsMatrixBezier ENDP
END

