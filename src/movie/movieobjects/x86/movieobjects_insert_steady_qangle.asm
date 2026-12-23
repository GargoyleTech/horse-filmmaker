.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z:NEAR
EXTERN ??XDmeTime_t@@QAE?AV0@M@Z:NEAR
EXTERN __real@3ff0000000000000:DWORD
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@4V3@A:DWORD
EXTERN ??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54:DWORD
.code
PUBLIC ?InsertKeysAndSteady@?$CDmeTypedLogLayer@VQAngle@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VQAngle@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z PROC
L529df0:
    push ebx
L529df1:
    mov ebx, esp
L529df3:
    sub esp, 8
L529df6:
    and esp, 0fffffff0h
L529df9:
    add esp, 4
L529dfc:
    push ebp
L529dfd:
    mov ebp, dword ptr [ebx + 4]
L529e00:
    mov dword ptr [esp + 4], ebp
L529e04:
    mov ebp, esp
L529e06:
    sub esp, 068h
L529e09:
    push esi
L529e0a:
    push edi
L529e0b:
    mov edi, ecx
L529e0d:
    mov dword ptr [ebp - 4], edi
L529e10:
    mov ecx, dword ptr [ebx + 010h]
L529e13:
    mov eax, dword ptr [edi]
L529e15:
    mov eax, dword ptr [eax + 054h]
L529e18:
    push ecx
L529e19:
    lea edx, [ebp - 0ch]
L529e1c:
    push edx
L529e1d:
    lea ecx, [ebp - 024h]
L529e20:
    push ecx
L529e21:
    lea edx, [ebp - 028h]
L529e24:
    push edx
L529e25:
    mov edx, dword ptr [ebx + 8]
L529e28:
    lea ecx, [ebp - 010h]
L529e2b:
    push ecx
L529e2c:
    push edx
L529e2d:
    mov ecx, edi
L529e2f:
    call eax
L529e31:
    mov ecx, dword ptr [ebp - 0ch]
L529e34:
    mov eax, dword ptr [ebp - 010h]
L529e37:
    mov edx, ecx
L529e39:
    sub edx, eax
L529e3b:
    cmp edx, 2
L529e3e:
    jl near ptr L52a0c9
L529e44:
    xorps xmm0, xmm0
L529e47:
    movsd qword ptr [ebp - 038h], xmm0
L529e4c:
    mov dword ptr [ebp - 014h], eax
L529e4f:
    cmp eax, ecx
L529e51:
    jge near ptr L52a0c9
L529e57:
    lea eax, [eax + eax*2]
L529e5a:
    add eax, eax
L529e5c:
    add eax, eax
L529e5e:
    mov dword ptr [ebp - 8], eax
L529e61:
    mov eax, dword ptr [edi]
L529e63:
    mov edx, dword ptr [eax + 0d0h]
L529e69:
    mov ecx, edi
L529e6b:
    call edx
L529e6d:
    test al, al
L529e6f:
    jne short L529e7c
L529e71:
    mov esi, dword ptr [edi + 098h]
L529e77:
    add esi, dword ptr [ebp - 8]
L529e7a:
    jmp short L529e94
L529e7c:
    mov eax, 1
L529e81:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], al
L529e87:
    jne short L529e8f
L529e89:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], eax
L529e8f:
    mov esi, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@4V3@A
L529e94:
    mov eax, dword ptr [edi]
L529e96:
    mov edx, dword ptr [eax + 0d0h]
L529e9c:
    mov ecx, edi
L529e9e:
    call edx
L529ea0:
    test al, al
L529ea2:
    jne short L529eb3
L529ea4:
    mov eax, dword ptr [edi + 098h]
L529eaa:
    mov ecx, dword ptr [ebp - 8]
L529ead:
    db 08dh, 044h, 008h, 00ch
L529eb1:
    jmp short L529ecb
L529eb3:
    mov eax, 1
L529eb8:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], al
L529ebe:
    jne short L529ec6
L529ec0:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], eax
L529ec6:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@4V3@A
L529ecb:
    movss xmm0, dword ptr [esi]
L529ecf:
    subss xmm0, dword ptr [eax]
L529ed3:
    movss xmm1, dword ptr [esi + 4]
L529ed8:
    subss xmm1, dword ptr [eax + 4]
L529edd:
    movss xmm2, dword ptr [esi + 8]
L529ee2:
    subss xmm2, dword ptr [eax + 8]
L529ee7:
    mov eax, dword ptr [ebp - 014h]
L529eea:
    mov ecx, dword ptr [ebp - 0ch]
L529eed:
    add dword ptr [ebp - 8], 0ch
L529ef1:
    mulss xmm0, xmm0
L529ef5:
    mulss xmm1, xmm1
L529ef9:
    mulss xmm2, xmm2
L529efd:
    addss xmm1, xmm2
L529f01:
    addss xmm1, xmm0
L529f05:
    xorps xmm0, xmm0
L529f08:
    movss xmm0, xmm1
L529f0c:
    sqrtss xmm0, xmm0
L529f10:
    movaps xmmword ptr [ebp - 050h], xmm0
L529f14:
    movss xmm0, dword ptr [ebp - 050h]
L529f19:
    inc eax
L529f1a:
    cvtps2pd xmm0, xmm0
L529f1d:
    addsd xmm0, qword ptr [ebp - 038h]
L529f22:
    movsd qword ptr [ebp - 038h], xmm0
L529f27:
    mov dword ptr [ebp - 014h], eax
L529f2a:
    cmp eax, ecx
L529f2c:
    jl near ptr L529e61
L529f32:
    xorps xmm1, xmm1
L529f35:
    ucomisd xmm0, xmm1
L529f39:
    lahf 
L529f3a:
    test ah, 044h
L529f3d:
    jnp near ptr L52a0c9
L529f43:
    mov eax, dword ptr [edi + 068h]
L529f46:
    mov edx, dword ptr [ebp - 010h]
L529f49:
    mov esi, dword ptr [eax + edx*4]
L529f4c:
    mov eax, dword ptr [eax + ecx*4]
L529f4f:
    sub eax, esi
L529f51:
    mov dword ptr [ebp - 01ch], esi
L529f54:
    lea esi, [edx + 1]
L529f57:
    mov dword ptr [ebp - 018h], eax
L529f5a:
    movsd qword ptr [ebp - 040h], xmm1
L529f5f:
    cmp esi, ecx
L529f61:
    jge near ptr L52a0c0
L529f67:
    movsd xmm1, qword ptr [__real@3ff0000000000000]
L529f6f:
    lea eax, [esi + esi*2]
L529f72:
    add eax, eax
L529f74:
    add eax, eax
L529f76:
    divsd xmm1, xmm0
L529f7a:
    movsd qword ptr [ebp - 048h], xmm1
L529f7f:
    mov dword ptr [ebp - 8], eax
L529f82:
    mov edx, dword ptr [edi]
L529f84:
    mov eax, dword ptr [edx + 0d0h]
L529f8a:
    mov ecx, edi
L529f8c:
    call eax
L529f8e:
    test al, al
L529f90:
    jne short L529fa1
L529f92:
    mov ecx, dword ptr [edi + 098h]
L529f98:
    mov edx, dword ptr [ebp - 8]
L529f9b:
    db 08dh, 07ch, 011h, 0f4h
L529f9f:
    jmp short L529fb9
L529fa1:
    mov eax, 1
L529fa6:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], al
L529fac:
    jne short L529fb4
L529fae:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], eax
L529fb4:
    mov edi, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@4V3@A
L529fb9:
    mov ecx, dword ptr [ebp - 4]
L529fbc:
    mov eax, dword ptr [ecx]
L529fbe:
    mov edx, dword ptr [eax + 0d0h]
L529fc4:
    call edx
L529fc6:
    test al, al
L529fc8:
    jne short L529fd8
L529fca:
    mov eax, dword ptr [ebp - 4]
L529fcd:
    mov eax, dword ptr [eax + 098h]
L529fd3:
    add eax, dword ptr [ebp - 8]
L529fd6:
    jmp short L529ff0
L529fd8:
    mov eax, 1
L529fdd:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], al
L529fe3:
    jne short L529feb
L529fe5:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@54], eax
L529feb:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@H@Z@4V3@A
L529ff0:
    movss xmm1, dword ptr [edi + 4]
L529ff5:
    subss xmm1, dword ptr [eax + 4]
L529ffa:
    movss xmm0, dword ptr [edi]
L529ffe:
    subss xmm0, dword ptr [eax]
L52a002:
    movss xmm2, dword ptr [edi + 8]
L52a007:
    subss xmm2, dword ptr [eax + 8]
L52a00c:
    mov ecx, dword ptr [ebp - 018h]
L52a00f:
    mulss xmm0, xmm0
L52a013:
    mulss xmm1, xmm1
L52a017:
    mulss xmm2, xmm2
L52a01b:
    addss xmm2, xmm1
L52a01f:
    movsd xmm1, qword ptr [ebp - 048h]
L52a024:
    addss xmm2, xmm0
L52a028:
    xorps xmm0, xmm0
L52a02b:
    movss xmm0, xmm2
L52a02f:
    sqrtss xmm0, xmm0
L52a033:
    movaps xmmword ptr [ebp - 060h], xmm0
L52a037:
    movss xmm0, dword ptr [ebp - 060h]
L52a03c:
    cvtps2pd xmm0, xmm0
L52a03f:
    addsd xmm0, qword ptr [ebp - 040h]
L52a044:
    push ecx
L52a045:
    movsd qword ptr [ebp - 040h], xmm0
L52a04a:
    mulsd xmm1, xmm0
L52a04e:
    lea edx, [ebp - 02ch]
L52a051:
    mov dword ptr [ebp - 014h], ecx
L52a054:
    cvtpd2ps xmm0, xmm1
L52a058:
    movss dword ptr [esp], xmm0
L52a05d:
    push edx
L52a05e:
    lea ecx, [ebp - 014h]
L52a061:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L52a066:
    mov eax, dword ptr [ebp - 4]
L52a069:
    mov eax, dword ptr [eax + 068h]
L52a06c:
    mov ecx, dword ptr [ebp - 014h]
L52a06f:
    sub ecx, dword ptr [eax + esi*4]
L52a072:
    movss xmm0, dword ptr [ebx + 0ch]
L52a077:
    add ecx, dword ptr [ebp - 01ch]
L52a07a:
    lea edi, [eax + esi*4]
L52a07d:
    push ecx
L52a07e:
    lea edx, [ebp - 034h]
L52a081:
    mov dword ptr [ebp - 014h], ecx
L52a084:
    movss dword ptr [esp], xmm0
L52a089:
    push edx
L52a08a:
    lea ecx, [ebp - 014h]
L52a08d:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L52a092:
    mov edi, dword ptr [edi]
L52a094:
    add edi, dword ptr [ebp - 014h]
L52a097:
    lea ecx, [ebp - 020h]
L52a09a:
    push ecx
L52a09b:
    mov ecx, dword ptr [ebp - 4]
L52a09e:
    push esi
L52a09f:
    add ecx, 068h
L52a0a2:
    mov dword ptr [ebp - 020h], edi
L52a0a5:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L52a0aa:
    mov ecx, dword ptr [ebp - 0ch]
L52a0ad:
    add dword ptr [ebp - 8], 0ch
L52a0b1:
    mov edi, dword ptr [ebp - 4]
L52a0b4:
    inc esi
L52a0b5:
    cmp esi, ecx
L52a0b7:
    jl near ptr L529f82
L52a0bd:
    mov edx, dword ptr [ebp - 010h]
L52a0c0:
    push ecx
L52a0c1:
    push edx
L52a0c2:
    mov ecx, edi
L52a0c4:
    call ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z
L52a0c9:
    pop edi
L52a0ca:
    pop esi
L52a0cb:
    mov esp, ebp
L52a0cd:
    pop ebp
L52a0ce:
    mov esp, ebx
L52a0d0:
    pop ebx
L52a0d1:
    ret 0ch
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VQAngle@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z ENDP
END
