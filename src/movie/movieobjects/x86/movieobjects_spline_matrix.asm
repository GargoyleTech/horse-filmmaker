.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHABVVMatrix@@@Z:NEAR
EXTERN ??4VMatrix@@QAEAAV0@ABV0@@Z:NEAR
EXTERN ?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z:NEAR
EXTERN ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?BlendTowardsSpline@?$CDmeTypedLogLayer@VVMatrix@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z
?BlendTowardsSpline@?$CDmeTypedLogLayer@VVMatrix@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L55a040:
    push ebp
L55a041:
    mov ebp, esp
L55a043:
    sub esp, 0174h
L55a049:
    mov eax, dword ptr [___security_cookie]
L55a04e:
    xor eax, ebp
L55a050:
    mov dword ptr [ebp - 4], eax
L55a053:
    mov eax, dword ptr [ebp + 010h]
L55a056:
    push ebx
L55a057:
    mov dword ptr [ebp - 0164h], eax
L55a05d:
    mov eax, dword ptr [eax + 0ch]
L55a060:
    push edi
L55a061:
    mov edi, dword ptr [ebp + 014h]
L55a064:
    mov ebx, ecx
L55a066:
    mov dword ptr [ebp - 0174h], edi
L55a06c:
    mov dword ptr [ebp - 0160h], eax
L55a072:
    test eax, eax
L55a074:
    je near ptr L55a23c
L55a07a:
    mov eax, dword ptr [ebp + 8]
L55a07d:
    mov ecx, eax
L55a07f:
    mov dword ptr [ebp - 0158h], ecx
L55a085:
    cmp eax, dword ptr [ebp + 0ch]
L55a088:
    jge near ptr L55a23c
L55a08e:
    shl eax, 6
L55a091:
    mov dword ptr [ebp - 015ch], eax
L55a097:
    push esi
L55a098:
    jmp short L55a0a0
L55a09a:
    db 08dh, 09bh, 000h, 000h, 000h, 000h
L55a0a0:
    mov eax, dword ptr [ebx + 068h]
L55a0a3:
    mov esi, dword ptr [eax + ecx*4]
L55a0a6:
    mov dword ptr [ebp - 016ch], esi
L55a0ac:
    cmp esi, dword ptr [edi]
L55a0ae:
    jle near ptr L55a21e
L55a0b4:
    cmp esi, dword ptr [edi + 0ch]
L55a0b7:
    jge near ptr L55a21e
L55a0bd:
    cmp esi, dword ptr [edi + 4]
L55a0c0:
    jge short L55a0cd
L55a0c2:
    mov ecx, dword ptr [edi + 4]
L55a0c5:
    mov edx, dword ptr [edi]
L55a0c7:
    push 0
L55a0c9:
    push ecx
L55a0ca:
    push edx
L55a0cb:
    jmp short L55a0dc
L55a0cd:
    cmp esi, dword ptr [edi + 8]
L55a0d0:
    jle short L55a0e7
L55a0d2:
    mov eax, dword ptr [edi + 8]
L55a0d5:
    mov ecx, dword ptr [edi + 0ch]
L55a0d8:
    push 0
L55a0da:
    push eax
L55a0db:
    push ecx
L55a0dc:
    push esi
L55a0dd:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L55a0e2:
    fstp st(0)
L55a0e4:
    add esp, 010h
L55a0e7:
    mov edx, dword ptr [ebp - 0164h]
L55a0ed:
    mov ecx, dword ptr [edx + 0ch]
L55a0f0:
    xor eax, eax
L55a0f2:
    test ecx, ecx
L55a0f4:
    jle short L55a104
L55a0f6:
    mov edx, dword ptr [edx]
L55a0f8:
    cmp dword ptr [edx], esi
L55a0fa:
    jge short L55a148
L55a0fc:
    inc eax
L55a0fd:
    add edx, 4
L55a100:
    cmp eax, ecx
L55a102:
    jl short L55a0f8
L55a104:
    lea eax, [ecx - 1]
L55a107:
    test eax, eax
L55a109:
    js near ptr L55a21e
L55a10f:
    mov edx, dword ptr [ebp - 0160h]
L55a115:
    add edx, -2
L55a118:
    cmp eax, edx
L55a11a:
    jg near ptr L55a21e
L55a120:
    mov ecx, dword ptr [ebp - 0164h]
L55a126:
    mov ecx, dword ptr [ecx]
L55a128:
    mov esi, dword ptr [ecx + eax*4]
L55a12b:
    mov edi, dword ptr [ecx + eax*4 + 4]
L55a12f:
    cmp eax, 1
L55a132:
    jge short L55a14b
L55a134:
    lea edx, [esi + 07fffffffh]
L55a13a:
    mov dword ptr [ebp - 0170h], edx
L55a140:
    lea edx, [ebp - 0170h]
L55a146:
    jmp short L55a14f
L55a148:
    dec eax
L55a149:
    jmp short L55a107
L55a14b:
    lea edx, [ecx + eax*4 - 4]
L55a14f:
    mov edx, dword ptr [edx]
L55a151:
    mov dword ptr [ebp - 014h], edx
L55a154:
    mov edx, dword ptr [ebp - 0160h]
L55a15a:
    add edx, -3
L55a15d:
    cmp eax, edx
L55a15f:
    jle short L55a175
L55a161:
    lea eax, [edi - 07fffffffh]
L55a167:
    mov dword ptr [ebp - 0168h], eax
L55a16d:
    lea eax, [ebp - 0168h]
L55a173:
    jmp short L55a179
L55a175:
    lea eax, [ecx + eax*4 + 8]
L55a179:
    mov ecx, dword ptr [eax]
L55a17b:
    mov edx, dword ptr [ebp - 014h]
L55a17e:
    mov dword ptr [ebp - 8], ecx
L55a181:
    push edx
L55a182:
    mov ecx, ebx
L55a184:
    call ?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z
L55a189:
    push eax
L55a18a:
    lea ecx, [ebp - 0114h]
L55a190:
    call ??4VMatrix@@QAEAAV0@ABV0@@Z
L55a195:
    push esi
L55a196:
    mov ecx, ebx
L55a198:
    call ?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z
L55a19d:
    push eax
L55a19e:
    lea ecx, [ebp - 0d4h]
L55a1a4:
    call ??4VMatrix@@QAEAAV0@ABV0@@Z
L55a1a9:
    push edi
L55a1aa:
    mov ecx, ebx
L55a1ac:
    call ?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z
L55a1b1:
    push eax
L55a1b2:
    lea ecx, [ebp - 094h]
L55a1b8:
    call ??4VMatrix@@QAEAAV0@ABV0@@Z
L55a1bd:
    mov eax, dword ptr [ebp - 8]
L55a1c0:
    push eax
L55a1c1:
    mov ecx, ebx
L55a1c3:
    call ?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z
L55a1c8:
    push eax
L55a1c9:
    lea ecx, [ebp - 054h]
L55a1cc:
    call ??4VMatrix@@QAEAAV0@ABV0@@Z
L55a1d1:
    mov ecx, dword ptr [ebp - 016ch]
L55a1d7:
    push 0
L55a1d9:
    push edi
L55a1da:
    push esi
L55a1db:
    push ecx
L55a1dc:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L55a1e1:
    fstp st(0)
L55a1e3:
    mov esi, dword ptr [ebx + 098h]
L55a1e9:
    add esi, dword ptr [ebp - 015ch]
L55a1ef:
    add esp, 010h
L55a1f2:
    mov ecx, 010h
L55a1f7:
    lea edi, [ebp - 0154h]
L55a1fd:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L55a1ff:
    mov ecx, dword ptr [ebp - 0158h]
L55a205:
    lea edx, [ebp - 0154h]
L55a20b:
    push edx
L55a20c:
    push ecx
L55a20d:
    lea ecx, [ebx + 098h]
L55a213:
    call ?Set@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHABVVMatrix@@@Z
L55a218:
    mov edi, dword ptr [ebp - 0174h]
L55a21e:
    mov ecx, dword ptr [ebp - 0158h]
L55a224:
    add dword ptr [ebp - 015ch], 040h
L55a22b:
    inc ecx
L55a22c:
    mov dword ptr [ebp - 0158h], ecx
L55a232:
    cmp ecx, dword ptr [ebp + 0ch]
L55a235:
    jl near ptr L55a0a0
L55a23b:
    pop esi
L55a23c:
    mov ecx, dword ptr [ebp - 4]
L55a23f:
    pop edi
L55a240:
    xor ecx, ebp
L55a242:
    pop ebx
L55a243:
    call @__security_check_cookie@4
L55a248:
    mov esp, ebp
L55a24a:
    pop ebp
L55a24b:
    ret 018h
?BlendTowardsSpline@?$CDmeTypedLogLayer@VVMatrix@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
