.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z:NEAR
EXTERN ??XDmeTime_t@@QAE?AV0@M@Z:NEAR
EXTERN __real@3f800000:DWORD
EXTERN __real@3ff0000000000000:DWORD
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@_N@@QBEAB_NH@Z@4_NA:DWORD
.code
PUBLIC ?InsertKeysAndSteady@?$CDmeTypedLogLayer@_N@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z
?InsertKeysAndSteady@?$CDmeTypedLogLayer@_N@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z PROC
L51d000:
    push ebp
L51d001:
    mov ebp, esp
L51d003:
    sub esp, 038h
L51d006:
    push ebx
L51d007:
    push edi
L51d008:
    mov edi, ecx
L51d00a:
    mov ecx, dword ptr [ebp + 010h]
L51d00d:
    mov eax, dword ptr [edi]
L51d00f:
    mov eax, dword ptr [eax + 054h]
L51d012:
    push ecx
L51d013:
    lea edx, [ebp + 010h]
L51d016:
    push edx
L51d017:
    lea ecx, [ebp - 018h]
L51d01a:
    push ecx
L51d01b:
    lea edx, [ebp - 01ch]
L51d01e:
    push edx
L51d01f:
    mov edx, dword ptr [ebp + 8]
L51d022:
    lea ecx, [ebp + 8]
L51d025:
    push ecx
L51d026:
    push edx
L51d027:
    mov ecx, edi
L51d029:
    mov dword ptr [ebp - 8], edi
L51d02c:
    call eax
L51d02e:
    mov eax, dword ptr [ebp + 010h]
L51d031:
    mov ebx, dword ptr [ebp + 8]
L51d034:
    mov ecx, eax
L51d036:
    sub ecx, ebx
L51d038:
    cmp ecx, 2
L51d03b:
    jl near ptr L51d1c4
L51d041:
    xorps xmm0, xmm0
L51d044:
    movsd qword ptr [ebp - 028h], xmm0
L51d049:
    cmp ebx, eax
L51d04b:
    jge near ptr L51d1c4
L51d051:
    push esi
L51d052:
    mov edx, dword ptr [edi]
L51d054:
    mov eax, dword ptr [edx + 0d0h]
L51d05a:
    mov ecx, edi
L51d05c:
    call eax
L51d05e:
    test al, al
L51d060:
    jne short L51d06c
L51d062:
    mov esi, dword ptr [edi + 098h]
L51d068:
    add esi, ebx
L51d06a:
    jmp short L51d071
L51d06c:
    mov esi, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@_N@@QBEAB_NH@Z@4_NA
L51d071:
    mov edx, dword ptr [edi]
L51d073:
    mov eax, dword ptr [edx + 0d0h]
L51d079:
    mov ecx, edi
L51d07b:
    call eax
L51d07d:
    cmp byte ptr [esi], 0
L51d080:
    je short L51d08c
L51d082:
    movss xmm0, dword ptr [__real@3f800000]
L51d08a:
    jmp short L51d08f
L51d08c:
    xorps xmm0, xmm0
L51d08f:
    mov ecx, dword ptr [ebp + 010h]
L51d092:
    inc ebx
L51d093:
    cvtps2pd xmm0, xmm0
L51d096:
    addsd xmm0, qword ptr [ebp - 028h]
L51d09b:
    movsd qword ptr [ebp - 028h], xmm0
L51d0a0:
    cmp ebx, ecx
L51d0a2:
    jl short L51d052
L51d0a4:
    xorps xmm1, xmm1
L51d0a7:
    ucomisd xmm0, xmm1
L51d0ab:
    lahf 
L51d0ac:
    test ah, 044h
L51d0af:
    jnp near ptr L51d1c3
L51d0b5:
    mov eax, dword ptr [edi + 068h]
L51d0b8:
    mov edx, dword ptr [ebp + 8]
L51d0bb:
    mov esi, dword ptr [eax + edx*4]
L51d0be:
    mov eax, dword ptr [eax + ecx*4]
L51d0c1:
    lea ebx, [edi + 068h]
L51d0c4:
    sub eax, esi
L51d0c6:
    mov dword ptr [ebp - 010h], esi
L51d0c9:
    lea esi, [edx + 1]
L51d0cc:
    mov dword ptr [ebp - 0ch], eax
L51d0cf:
    movsd qword ptr [ebp - 030h], xmm1
L51d0d4:
    cmp esi, ecx
L51d0d6:
    jge near ptr L51d1ba
L51d0dc:
    movsd xmm1, qword ptr [__real@3ff0000000000000]
L51d0e4:
    divsd xmm1, xmm0
L51d0e8:
    movsd qword ptr [ebp - 038h], xmm1
L51d0ed:
    db 08dh, 049h, 000h
L51d0f0:
    mov edx, dword ptr [edi]
L51d0f2:
    mov eax, dword ptr [edx + 0d0h]
L51d0f8:
    mov ecx, edi
L51d0fa:
    call eax
L51d0fc:
    test al, al
L51d0fe:
    jne short L51d10f
L51d100:
    mov ecx, dword ptr [edi + 098h]
L51d106:
    db 08dh, 054h, 031h, 0ffh
L51d10a:
    mov dword ptr [ebp - 4], edx
L51d10d:
    jmp short L51d116
L51d10f:
    mov dword ptr [ebp - 4], OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@_N@@QBEAB_NH@Z@4_NA
L51d116:
    mov eax, dword ptr [edi]
L51d118:
    mov edx, dword ptr [eax + 0d0h]
L51d11e:
    mov ecx, edi
L51d120:
    call edx
L51d122:
    mov eax, dword ptr [ebp - 4]
L51d125:
    cmp byte ptr [eax], 0
L51d128:
    je short L51d134
L51d12a:
    movss xmm0, dword ptr [__real@3f800000]
L51d132:
    jmp short L51d137
L51d134:
    xorps xmm0, xmm0
L51d137:
    mov ecx, dword ptr [ebp - 0ch]
L51d13a:
    movsd xmm1, qword ptr [ebp - 038h]
L51d13f:
    cvtps2pd xmm0, xmm0
L51d142:
    addsd xmm0, qword ptr [ebp - 030h]
L51d147:
    movsd qword ptr [ebp - 030h], xmm0
L51d14c:
    mulsd xmm1, xmm0
L51d150:
    push ecx
L51d151:
    xorps xmm0, xmm0
L51d154:
    cvtpd2ps xmm0, xmm1
L51d158:
    lea edx, [ebp - 020h]
L51d15b:
    mov dword ptr [ebp - 4], ecx
L51d15e:
    movss dword ptr [esp], xmm0
L51d163:
    push edx
L51d164:
    lea ecx, [ebp - 4]
L51d167:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L51d16c:
    mov eax, dword ptr [ebx]
L51d16e:
    mov ecx, dword ptr [ebp - 4]
L51d171:
    sub ecx, dword ptr [eax + esi*4]
L51d174:
    movss xmm0, dword ptr [ebp + 0ch]
L51d179:
    add ecx, dword ptr [ebp - 010h]
L51d17c:
    lea edi, [eax + esi*4]
L51d17f:
    push ecx
L51d180:
    lea edx, [ebp - 024h]
L51d183:
    mov dword ptr [ebp - 4], ecx
L51d186:
    movss dword ptr [esp], xmm0
L51d18b:
    push edx
L51d18c:
    lea ecx, [ebp - 4]
L51d18f:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L51d194:
    mov edi, dword ptr [edi]
L51d196:
    add edi, dword ptr [ebp - 4]
L51d199:
    lea ecx, [ebp - 014h]
L51d19c:
    push ecx
L51d19d:
    push esi
L51d19e:
    mov ecx, ebx
L51d1a0:
    mov dword ptr [ebp - 014h], edi
L51d1a3:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L51d1a8:
    mov ecx, dword ptr [ebp + 010h]
L51d1ab:
    mov edi, dword ptr [ebp - 8]
L51d1ae:
    inc esi
L51d1af:
    cmp esi, ecx
L51d1b1:
    jl near ptr L51d0f0
L51d1b7:
    mov edx, dword ptr [ebp + 8]
L51d1ba:
    push ecx
L51d1bb:
    push edx
L51d1bc:
    mov ecx, edi
L51d1be:
    call ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z
L51d1c3:
    pop esi
L51d1c4:
    pop edi
L51d1c5:
    pop ebx
L51d1c6:
    mov esp, ebp
L51d1c8:
    pop ebp
L51d1c9:
    ret 0ch
?InsertKeysAndSteady@?$CDmeTypedLogLayer@_N@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z ENDP
END
