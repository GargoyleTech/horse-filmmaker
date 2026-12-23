.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@HH@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@MV?$CDmaDataInternal@V?$CUtlVector@MV?$CUtlMemory@MH@@@@@@@@QAEXHABM@Z:NEAR
EXTERN movieobjects_weighted_float_sum:NEAR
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
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@M@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@M@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L54e930:
    push ebp
L54e931:
    mov ebp, esp
L54e933:
    sub esp, 044h
L54e936:
    mov eax, dword ptr [___security_cookie]
L54e93b:
    xor eax, ebp
L54e93d:
    mov dword ptr [ebp - 4], eax
L54e940:
    mov eax, dword ptr [ecx]
L54e942:
    mov edx, dword ptr [eax + 0cch]
L54e948:
    push ebx
L54e949:
    push esi
L54e94a:
    push edi
L54e94b:
    mov dword ptr [ebp - 020h], ecx
L54e94e:
    call edx
L54e950:
    mov ebx, dword ptr [ebp + 010h]
L54e953:
    mov eax, ebx
L54e955:
    imul eax, ebx
L54e958:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L54e95f:
    mov dword ptr [ebp - 010h], eax
L54e962:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L54e967:
    jb short L54e98b
L54e969:
    lea esi, [ebx + ebx + 1]
L54e96d:
    lea eax, [esi*4 + 0fh]
L54e974:
    and eax, 0fffffff0h
L54e977:
    call __alloca_probe_16
L54e97c:
    mov eax, esp
L54e97e:
    push esi
L54e97f:
    push eax
L54e980:
    mov dword ptr [ebp - 010h], eax
L54e983:
    call movieobjects_generate_binomial_kernel
L54e988:
    add esp, 8
L54e98b:
    mov eax, dword ptr [ebp + 0ch]
L54e98e:
    mov edi, dword ptr [ebp + 8]
L54e991:
    sub eax, edi
L54e993:
    xor esi, esi
L54e995:
    inc eax
L54e996:
    mov dword ptr [ebp - 034h], esi
L54e999:
    mov dword ptr [ebp - 014h], eax
L54e99c:
    mov dword ptr [ebp - 030h], eax
L54e99f:
    mov dword ptr [ebp - 02ch], esi
L54e9a2:
    cmp eax, esi
L54e9a4:
    je short L54e9bd
L54e9a6:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L54e9ac:
    mov ecx, dword ptr [ecx]
L54e9ae:
    mov edx, dword ptr [ecx]
L54e9b0:
    mov edx, dword ptr [edx + 4]
L54e9b3:
    add eax, eax
L54e9b5:
    add eax, eax
L54e9b7:
    push eax
L54e9b8:
    call edx
L54e9ba:
    mov dword ptr [ebp - 034h], eax
L54e9bd:
    mov eax, dword ptr [ebp - 034h]
L54e9c0:
    mov dword ptr [ebp - 024h], eax
L54e9c3:
    lea eax, [ebx + ebx + 1]
L54e9c7:
    mov dword ptr [ebp - 038h], eax
L54e9ca:
    lea eax, [eax*4 + 0fh]
L54e9d1:
    and eax, 0fffffff0h
L54e9d4:
    mov dword ptr [ebp - 028h], esi
L54e9d7:
    call __alloca_probe_16
L54e9dc:
    mov esi, esp
L54e9de:
    cmp edi, dword ptr [ebp + 0ch]
L54e9e1:
    jg near ptr L54ecbc
L54e9e7:
    mov edx, dword ptr [ebp - 014h]
L54e9ea:
    add ebx, edi
L54e9ec:
    mov eax, edi
L54e9ee:
    sub eax, dword ptr [ebp + 010h]
L54e9f1:
    mov dword ptr [ebp - 01ch], ebx
L54e9f4:
    lea ecx, [eax*4]
L54e9fb:
    mov dword ptr [ebp - 0ch], eax
L54e9fe:
    mov dword ptr [ebp - 8], ecx
L54ea01:
    mov dword ptr [ebp - 014h], edx
L54ea04:
    jmp short L54ea09
L54ea06:
    mov eax, dword ptr [ebp - 0ch]
L54ea09:
    mov ecx, dword ptr [ebp - 010h]
L54ea0c:
    mov edx, dword ptr [ebp - 020h]
L54ea0f:
    mov dword ptr [ebp - 040h], ecx
L54ea12:
    mov ecx, dword ptr [edx + 098h]
L54ea18:
    mov edx, dword ptr [ebp - 8]
L54ea1b:
    add edx, ecx
L54ea1d:
    mov dword ptr [ebp - 044h], edx
L54ea20:
    mov edx, dword ptr [ebp - 038h]
L54ea23:
    mov dword ptr [ebp - 03ch], edx
L54ea26:
    mov edx, dword ptr [ebp + 0ch]
L54ea29:
    cmp eax, edi
L54ea2b:
    jl short L54ea35
L54ea2d:
    cmp ebx, edx
L54ea2f:
    jle near ptr L54eb79
L54ea35:
    mov dword ptr [ebp - 040h], esi
L54ea38:
    cmp eax, edx
L54ea3a:
    jle short L54ea40
L54ea3c:
    mov edi, edx
L54ea3e:
    jmp short L54ea46
L54ea40:
    cmp eax, edi
L54ea42:
    jl short L54ea46
L54ea44:
    mov edi, eax
L54ea46:
    mov eax, dword ptr [ebp + 0ch]
L54ea49:
    cmp ebx, eax
L54ea4b:
    jg short L54ea56
L54ea4d:
    mov eax, dword ptr [ebp + 8]
L54ea50:
    cmp ebx, eax
L54ea52:
    jl short L54ea56
L54ea54:
    mov eax, ebx
L54ea56:
    sub eax, edi
L54ea58:
    inc eax
L54ea59:
    lea edx, [eax*4]
L54ea60:
    push edx
L54ea61:
    lea ecx, [ecx + edi*4]
L54ea64:
    push 0
L54ea66:
    push esi
L54ea67:
    mov dword ptr [ebp - 03ch], eax
L54ea6a:
    mov dword ptr [ebp - 044h], ecx
L54ea6d:
    call ?_V_memset@@YAXPAXHH@Z
L54ea72:
    mov edx, dword ptr [ebp - 0ch]
L54ea75:
    add esp, 0ch
L54ea78:
    cmp edx, ebx
L54ea7a:
    jg near ptr L54eb79
L54ea80:
    mov ecx, ebx
L54ea82:
    mov eax, edx
L54ea84:
    sub ecx, eax
L54ea86:
    inc ecx
L54ea87:
    cmp ecx, 4
L54ea8a:
    jl near ptr L54eb42
L54ea90:
    mov ecx, dword ptr [ebp - 010h]
L54ea93:
    add eax, 2
L54ea96:
    mov dword ptr [ebp - 018h], eax
L54ea99:
    add ecx, 8
L54ea9c:
    mov ebx, dword ptr [ebp + 0ch]
L54ea9f:
    cmp edx, ebx
L54eaa1:
    jle short L54eaa7
L54eaa3:
    mov eax, ebx
L54eaa5:
    jmp short L54eab0
L54eaa7:
    mov eax, dword ptr [ebp + 8]
L54eaaa:
    cmp edx, eax
L54eaac:
    jl short L54eab0
L54eaae:
    mov eax, edx
L54eab0:
    movss xmm0, dword ptr [ecx - 8]
L54eab5:
    sub eax, edi
L54eab7:
    addss xmm0, dword ptr [esi + eax*4]
L54eabc:
    movss dword ptr [esi + eax*4], xmm0
L54eac1:
    mov eax, dword ptr [ebp - 018h]
L54eac4:
    dec eax
L54eac5:
    cmp eax, ebx
L54eac7:
    jg short L54ead0
L54eac9:
    mov ebx, dword ptr [ebp + 8]
L54eacc:
    cmp eax, ebx
L54eace:
    jge short L54ead2
L54ead0:
    mov eax, ebx
L54ead2:
    movss xmm0, dword ptr [ecx - 4]
L54ead7:
    mov ebx, dword ptr [ebp - 018h]
L54eada:
    sub eax, edi
L54eadc:
    addss xmm0, dword ptr [esi + eax*4]
L54eae1:
    movss dword ptr [esi + eax*4], xmm0
L54eae6:
    mov eax, dword ptr [ebp + 0ch]
L54eae9:
    cmp ebx, eax
L54eaeb:
    jg short L54eaf6
L54eaed:
    mov eax, dword ptr [ebp + 8]
L54eaf0:
    cmp ebx, eax
L54eaf2:
    jl short L54eaf6
L54eaf4:
    mov eax, ebx
L54eaf6:
    movss xmm0, dword ptr [ecx]
L54eafa:
    sub eax, edi
L54eafc:
    addss xmm0, dword ptr [esi + eax*4]
L54eb01:
    movss dword ptr [esi + eax*4], xmm0
L54eb06:
    lea eax, [ebx + 1]
L54eb09:
    mov ebx, dword ptr [ebp + 0ch]
L54eb0c:
    cmp eax, ebx
L54eb0e:
    jg short L54eb17
L54eb10:
    mov ebx, dword ptr [ebp + 8]
L54eb13:
    cmp eax, ebx
L54eb15:
    jge short L54eb19
L54eb17:
    mov eax, ebx
L54eb19:
    movss xmm0, dword ptr [ecx + 4]
L54eb1e:
    mov ebx, dword ptr [ebp - 01ch]
L54eb21:
    add dword ptr [ebp - 018h], 4
L54eb25:
    sub eax, edi
L54eb27:
    addss xmm0, dword ptr [esi + eax*4]
L54eb2c:
    movss dword ptr [esi + eax*4], xmm0
L54eb31:
    add edx, 4
L54eb34:
    lea eax, [ebx - 3]
L54eb37:
    add ecx, 010h
L54eb3a:
    cmp edx, eax
L54eb3c:
    jle near ptr L54ea9c
L54eb42:
    cmp edx, ebx
L54eb44:
    jg short L54eb79
L54eb46:
    mov ecx, dword ptr [ebp - 010h]
L54eb49:
    mov eax, edx
L54eb4b:
    sub eax, dword ptr [ebp - 0ch]
L54eb4e:
    lea ecx, [ecx + eax*4]
L54eb51:
    mov eax, dword ptr [ebp + 0ch]
L54eb54:
    cmp edx, eax
L54eb56:
    jg short L54eb61
L54eb58:
    mov eax, dword ptr [ebp + 8]
L54eb5b:
    cmp edx, eax
L54eb5d:
    jl short L54eb61
L54eb5f:
    mov eax, edx
L54eb61:
    movss xmm0, dword ptr [ecx]
L54eb65:
    sub eax, edi
L54eb67:
    addss xmm0, dword ptr [esi + eax*4]
L54eb6c:
    inc edx
L54eb6d:
    add ecx, 4
L54eb70:
    movss dword ptr [esi + eax*4], xmm0
L54eb75:
    cmp edx, ebx
L54eb77:
    jle short L54eb51
L54eb79:
    mov edx, dword ptr [ebp - 03ch]
L54eb7c:
    mov eax, dword ptr [ebp - 040h]
L54eb7f:
    mov ecx, dword ptr [ebp - 044h]
L54eb82:
    push edx
L54eb83:
    push eax
L54eb84:
    push ecx
L54eb85:
    call movieobjects_weighted_float_sum
L54eb8a:
    fstp dword ptr [ebp - 01ch]
L54eb8d:
    mov edi, dword ptr [ebp - 028h]
L54eb90:
    mov ecx, dword ptr [ebp - 030h]
L54eb93:
    mov eax, edi
L54eb95:
    lea edx, [eax + 1]
L54eb98:
    add esp, 0ch
L54eb9b:
    cmp edx, ecx
L54eb9d:
    jle short L54ebae
L54eb9f:
    sub eax, ecx
L54eba1:
    inc eax
L54eba2:
    push eax
L54eba3:
    lea ecx, [ebp - 034h]
L54eba6:
    call ?Grow@?$CUtlMemory@HH@@QAEXH@Z
L54ebab:
    mov eax, dword ptr [ebp - 028h]
L54ebae:
    mov ecx, dword ptr [ebp - 034h]
L54ebb1:
    inc eax
L54ebb2:
    mov dword ptr [ebp - 028h], eax
L54ebb5:
    sub eax, edi
L54ebb7:
    dec eax
L54ebb8:
    mov dword ptr [ebp - 024h], ecx
L54ebbb:
    test eax, eax
L54ebbd:
    jle short L54ebd7
L54ebbf:
    add eax, eax
L54ebc1:
    add eax, eax
L54ebc3:
    lea ecx, [ecx + edi*4]
L54ebc6:
    push eax
L54ebc7:
    push ecx
L54ebc8:
    add ecx, 4
L54ebcb:
    push ecx
L54ebcc:
    call ?_V_memmove@@YAXPAXPBXH@Z
L54ebd1:
    mov ecx, dword ptr [ebp - 034h]
L54ebd4:
    add esp, 0ch
L54ebd7:
    lea edi, [ecx + edi*4]
L54ebda:
    test edi, edi
L54ebdc:
    je short L54ebe7
L54ebde:
    movss xmm0, dword ptr [ebp - 01ch]
L54ebe3:
    movss dword ptr [edi], xmm0
L54ebe7:
    add dword ptr [ebp - 8], 4
L54ebeb:
    mov edi, dword ptr [ebp + 8]
L54ebee:
    mov eax, 1
L54ebf3:
    add dword ptr [ebp - 0ch], eax
L54ebf6:
    add ebx, eax
L54ebf8:
    sub dword ptr [ebp - 014h], eax
L54ebfb:
    mov dword ptr [ebp - 01ch], ebx
L54ebfe:
    jne near ptr L54ea06
L54ec04:
    cmp edi, dword ptr [ebp + 0ch]
L54ec07:
    jg near ptr L54ecbc
L54ec0d:
    mov ecx, dword ptr [ebp - 034h]
L54ec10:
    movss xmm1, dword ptr [ebp + 018h]
L54ec15:
    mov ebx, dword ptr [ebp + 014h]
L54ec18:
    mov dword ptr [ebp - 8], ecx
L54ec1b:
    jmp short L54ec20
L54ec1d:
    db 08dh, 049h, 000h
L54ec20:
    mov edx, dword ptr [ebp - 020h]
L54ec23:
    mov eax, dword ptr [edx + 068h]
L54ec26:
    mov eax, dword ptr [eax + edi*4]
L54ec29:
    mov edx, dword ptr [ebx]
L54ec2b:
    cmp eax, edx
L54ec2d:
    jl short L54ecae
L54ec2f:
    mov esi, dword ptr [ebx + 0ch]
L54ec32:
    cmp eax, esi
L54ec34:
    jg short L54ecae
L54ec36:
    mov ecx, dword ptr [ebx + 4]
L54ec39:
    movaps xmm0, xmm1
L54ec3c:
    cmp eax, ecx
L54ec3e:
    jge short L54ec46
L54ec40:
    sub eax, edx
L54ec42:
    sub ecx, edx
L54ec44:
    jmp short L54ec51
L54ec46:
    mov ecx, dword ptr [ebx + 8]
L54ec49:
    cmp eax, ecx
L54ec4b:
    jle short L54ec6b
L54ec4d:
    sub eax, esi
L54ec4f:
    sub ecx, esi
L54ec51:
    xorps xmm0, xmm0
L54ec54:
    cvtsi2sd xmm0, eax
L54ec58:
    xorps xmm2, xmm2
L54ec5b:
    cvtsi2sd xmm2, ecx
L54ec5f:
    divsd xmm0, xmm2
L54ec63:
    cvtpd2ps xmm0, xmm0
L54ec67:
    mulss xmm0, xmm1
L54ec6b:
    mov ecx, dword ptr [ebp - 020h]
L54ec6e:
    mov edx, dword ptr [ecx + 098h]
L54ec74:
    movss xmm1, dword ptr [__real@3f800000]
L54ec7c:
    mov eax, dword ptr [ebp - 8]
L54ec7f:
    movss xmm2, dword ptr [eax]
L54ec83:
    add ecx, 098h
L54ec89:
    subss xmm1, xmm0
L54ec8d:
    mulss xmm1, dword ptr [edx + edi*4]
L54ec92:
    lea edx, [ebp - 038h]
L54ec95:
    push edx
L54ec96:
    mulss xmm2, xmm0
L54ec9a:
    addss xmm1, xmm2
L54ec9e:
    push edi
L54ec9f:
    movss dword ptr [ebp - 038h], xmm1
L54eca4:
    call ?Set@?$CDmaArrayBase@MV?$CDmaDataInternal@V?$CUtlVector@MV?$CUtlMemory@MH@@@@@@@@QAEXHABM@Z
L54eca9:
    movss xmm1, dword ptr [ebp + 018h]
L54ecae:
    add dword ptr [ebp - 8], 4
L54ecb2:
    inc edi
L54ecb3:
    cmp edi, dword ptr [ebp + 0ch]
L54ecb6:
    jle near ptr L54ec20
L54ecbc:
    cmp dword ptr [ebp - 02ch], 0
L54ecc0:
    jl short L54ecda
L54ecc2:
    cmp dword ptr [ebp - 034h], 0
L54ecc6:
    je short L54ecda
L54ecc8:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L54eccd:
    mov ecx, dword ptr [eax]
L54eccf:
    mov edx, dword ptr [ecx]
L54ecd1:
    mov eax, dword ptr [ebp - 034h]
L54ecd4:
    mov edx, dword ptr [edx + 014h]
L54ecd7:
    push eax
L54ecd8:
    call edx
L54ecda:
    lea esp, [ebp - 050h]
L54ecdd:
    pop edi
L54ecde:
    pop esi
L54ecdf:
    pop ebx
L54ece0:
    mov ecx, dword ptr [ebp - 4]
L54ece3:
    xor ecx, ebp
L54ece5:
    call @__security_check_cookie@4
L54ecea:
    mov esp, ebp
L54ecec:
    pop ebp
L54eced:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@M@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
