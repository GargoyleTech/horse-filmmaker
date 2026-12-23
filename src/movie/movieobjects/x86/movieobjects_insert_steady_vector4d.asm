.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z:NEAR
EXTERN ??XDmeTime_t@@QAE?AV0@M@Z:NEAR
EXTERN __real@3ff0000000000000:DWORD
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@4V3@A:DWORD
EXTERN ??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54:DWORD
.code
PUBLIC ?InsertKeysAndSteady@?$CDmeTypedLogLayer@VVector4D@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VVector4D@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z PROC
L528930:
    push ebp
L528931:
    mov ebp, esp
L528933:
    sub esp, 03ch
L528936:
    push ebx
L528937:
    mov ebx, ecx
L528939:
    mov ecx, dword ptr [ebp + 010h]
L52893c:
    mov eax, dword ptr [ebx]
L52893e:
    mov eax, dword ptr [eax + 054h]
L528941:
    push ecx
L528942:
    lea edx, [ebp + 8]
L528945:
    push edx
L528946:
    lea ecx, [ebp - 01ch]
L528949:
    push ecx
L52894a:
    lea edx, [ebp - 020h]
L52894d:
    push edx
L52894e:
    mov edx, dword ptr [ebp + 8]
L528951:
    lea ecx, [ebp - 8]
L528954:
    push ecx
L528955:
    push edx
L528956:
    mov ecx, ebx
L528958:
    call eax
L52895a:
    mov ecx, dword ptr [ebp + 8]
L52895d:
    mov eax, dword ptr [ebp - 8]
L528960:
    mov edx, ecx
L528962:
    sub edx, eax
L528964:
    cmp edx, 2
L528967:
    jl near ptr L528be7
L52896d:
    xorps xmm0, xmm0
L528970:
    movsd qword ptr [ebp - 02ch], xmm0
L528975:
    mov dword ptr [ebp + 010h], eax
L528978:
    cmp eax, ecx
L52897a:
    jge near ptr L528be7
L528980:
    push edi
L528981:
    shl eax, 4
L528984:
    mov edi, eax
L528986:
    push esi
L528987:
    jmp short L528990
L528989:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L528990:
    mov eax, dword ptr [ebx]
L528992:
    mov edx, dword ptr [eax + 0d0h]
L528998:
    mov ecx, ebx
L52899a:
    call edx
L52899c:
    test al, al
L52899e:
    jne short L5289aa
L5289a0:
    mov esi, dword ptr [ebx + 098h]
L5289a6:
    add esi, edi
L5289a8:
    jmp short L5289bf
L5289aa:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L5289b1:
    jne short L5289ba
L5289b3:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L5289ba:
    mov esi, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@4V3@A
L5289bf:
    mov eax, dword ptr [ebx]
L5289c1:
    mov edx, dword ptr [eax + 0d0h]
L5289c7:
    mov ecx, ebx
L5289c9:
    call edx
L5289cb:
    test al, al
L5289cd:
    jne short L5289db
L5289cf:
    mov eax, dword ptr [ebx + 098h]
L5289d5:
    db 08dh, 044h, 038h, 010h
L5289d9:
    jmp short L5289f0
L5289db:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L5289e2:
    jne short L5289eb
L5289e4:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L5289eb:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@4V3@A
L5289f0:
    movss xmm0, dword ptr [esi]
L5289f4:
    subss xmm0, dword ptr [eax]
L5289f8:
    movss xmm1, dword ptr [esi + 4]
L5289fd:
    subss xmm1, dword ptr [eax + 4]
L528a02:
    movss xmm2, dword ptr [esi + 8]
L528a07:
    subss xmm2, dword ptr [eax + 8]
L528a0c:
    movss xmm3, dword ptr [esi + 0ch]
L528a11:
    subss xmm3, dword ptr [eax + 0ch]
L528a16:
    mov eax, dword ptr [ebp + 010h]
L528a19:
    mov ecx, dword ptr [ebp + 8]
L528a1c:
    mulss xmm0, xmm0
L528a20:
    mulss xmm1, xmm1
L528a24:
    addss xmm1, xmm0
L528a28:
    mulss xmm2, xmm2
L528a2c:
    addss xmm1, xmm2
L528a30:
    mulss xmm3, xmm3
L528a34:
    addss xmm1, xmm3
L528a38:
    inc eax
L528a39:
    sqrtss xmm0, xmm1
L528a3d:
    cvtps2pd xmm0, xmm0
L528a40:
    addsd xmm0, qword ptr [ebp - 02ch]
L528a45:
    add edi, 010h
L528a48:
    movsd qword ptr [ebp - 02ch], xmm0
L528a4d:
    mov dword ptr [ebp + 010h], eax
L528a50:
    cmp eax, ecx
L528a52:
    jl near ptr L528990
L528a58:
    xorps xmm1, xmm1
L528a5b:
    ucomisd xmm0, xmm1
L528a5f:
    lahf 
L528a60:
    test ah, 044h
L528a63:
    jnp near ptr L528be5
L528a69:
    mov eax, dword ptr [ebx + 068h]
L528a6c:
    mov edx, dword ptr [ebp - 8]
L528a6f:
    mov esi, dword ptr [eax + edx*4]
L528a72:
    mov eax, dword ptr [eax + ecx*4]
L528a75:
    sub eax, esi
L528a77:
    lea edi, [edx + 1]
L528a7a:
    mov dword ptr [ebp - 014h], esi
L528a7d:
    mov dword ptr [ebp - 010h], eax
L528a80:
    movsd qword ptr [ebp - 034h], xmm1
L528a85:
    cmp edi, ecx
L528a87:
    jge near ptr L528bdc
L528a8d:
    movsd xmm1, qword ptr [__real@3ff0000000000000]
L528a95:
    mov esi, edi
L528a97:
    shl esi, 4
L528a9a:
    divsd xmm1, xmm0
L528a9e:
    movsd qword ptr [ebp - 03ch], xmm1
L528aa3:
    mov dword ptr [ebp + 010h], esi
L528aa6:
    jmp short L528aab
L528aa8:
    mov esi, dword ptr [ebp + 010h]
L528aab:
    mov ecx, ebx
L528aad:
    mov edx, dword ptr [ecx]
L528aaf:
    mov eax, dword ptr [edx + 0d0h]
L528ab5:
    call eax
L528ab7:
    test al, al
L528ab9:
    jne short L528ac9
L528abb:
    mov ecx, ebx
L528abd:
    mov edx, dword ptr [ecx + 098h]
L528ac3:
    db 08dh, 074h, 032h, 0f0h
L528ac7:
    jmp short L528ade
L528ac9:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L528ad0:
    jne short L528ad9
L528ad2:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L528ad9:
    mov esi, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@4V3@A
L528ade:
    mov ecx, ebx
L528ae0:
    mov eax, dword ptr [ecx]
L528ae2:
    mov edx, dword ptr [eax + 0d0h]
L528ae8:
    call edx
L528aea:
    test al, al
L528aec:
    jne short L528afb
L528aee:
    mov eax, ebx
L528af0:
    mov eax, dword ptr [eax + 098h]
L528af6:
    add eax, dword ptr [ebp + 010h]
L528af9:
    jmp short L528b10
L528afb:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L528b02:
    jne short L528b0b
L528b04:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@54], 1
L528b0b:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z@4V3@A
L528b10:
    movss xmm0, dword ptr [esi]
L528b14:
    subss xmm0, dword ptr [eax]
L528b18:
    movss xmm1, dword ptr [esi + 4]
L528b1d:
    subss xmm1, dword ptr [eax + 4]
L528b22:
    movss xmm2, dword ptr [esi + 8]
L528b27:
    subss xmm2, dword ptr [eax + 8]
L528b2c:
    movss xmm3, dword ptr [esi + 0ch]
L528b31:
    subss xmm3, dword ptr [eax + 0ch]
L528b36:
    mov ecx, dword ptr [ebp - 010h]
L528b39:
    mulss xmm0, xmm0
L528b3d:
    mulss xmm1, xmm1
L528b41:
    addss xmm1, xmm0
L528b45:
    mulss xmm2, xmm2
L528b49:
    addss xmm1, xmm2
L528b4d:
    mulss xmm3, xmm3
L528b51:
    addss xmm1, xmm3
L528b55:
    sqrtss xmm0, xmm1
L528b59:
    movsd xmm1, qword ptr [ebp - 03ch]
L528b5e:
    cvtps2pd xmm0, xmm0
L528b61:
    addsd xmm0, qword ptr [ebp - 034h]
L528b66:
    movsd qword ptr [ebp - 034h], xmm0
L528b6b:
    mulsd xmm1, xmm0
L528b6f:
    push ecx
L528b70:
    xorps xmm0, xmm0
L528b73:
    cvtpd2ps xmm0, xmm1
L528b77:
    lea edx, [ebp - 024h]
L528b7a:
    mov dword ptr [ebp - 0ch], ecx
L528b7d:
    movss dword ptr [esp], xmm0
L528b82:
    push edx
L528b83:
    lea ecx, [ebp - 0ch]
L528b86:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L528b8b:
    mov eax, dword ptr [ebx + 068h]
L528b8e:
    mov ecx, dword ptr [ebp - 0ch]
L528b91:
    sub ecx, dword ptr [eax + edi*4]
L528b94:
    movss xmm0, dword ptr [ebp + 0ch]
L528b99:
    add ecx, dword ptr [ebp - 014h]
L528b9c:
    lea esi, [eax + edi*4]
L528b9f:
    push ecx
L528ba0:
    lea edx, [ebp - 028h]
L528ba3:
    mov dword ptr [ebp - 0ch], ecx
L528ba6:
    movss dword ptr [esp], xmm0
L528bab:
    push edx
L528bac:
    lea ecx, [ebp - 0ch]
L528baf:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L528bb4:
    mov eax, dword ptr [esi]
L528bb6:
    add eax, dword ptr [ebp - 0ch]
L528bb9:
    lea ecx, [ebp - 018h]
L528bbc:
    push ecx
L528bbd:
    push edi
L528bbe:
    lea ecx, [ebx + 068h]
L528bc1:
    mov dword ptr [ebp - 018h], eax
L528bc4:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L528bc9:
    mov ecx, dword ptr [ebp + 8]
L528bcc:
    add dword ptr [ebp + 010h], 010h
L528bd0:
    inc edi
L528bd1:
    cmp edi, ecx
L528bd3:
    jl near ptr L528aa8
L528bd9:
    mov edx, dword ptr [ebp - 8]
L528bdc:
    push ecx
L528bdd:
    push edx
L528bde:
    mov ecx, ebx
L528be0:
    call ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z
L528be5:
    pop esi
L528be6:
    pop edi
L528be7:
    pop ebx
L528be8:
    mov esp, ebp
L528bea:
    pop ebp
L528beb:
    ret 0ch
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VVector4D@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z ENDP
END
