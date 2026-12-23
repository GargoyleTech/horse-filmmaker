.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z:NEAR
EXTERN ??XDmeTime_t@@QAE?AV0@M@Z:NEAR
EXTERN __real@3ff0000000000000:DWORD
EXTERN __real@38d1b717:DWORD
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A:DWORD
EXTERN ??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54:DWORD
.code
PUBLIC ?InsertKeysAndSteady@?$CDmeTypedLogLayer@VDmeTime_t@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VDmeTime_t@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z PROC
L52c1d0:
    push ebp
L52c1d1:
    mov ebp, esp
L52c1d3:
    sub esp, 038h
L52c1d6:
    push esi
L52c1d7:
    push edi
L52c1d8:
    mov edi, ecx
L52c1da:
    mov ecx, dword ptr [ebp + 010h]
L52c1dd:
    mov eax, dword ptr [edi]
L52c1df:
    mov eax, dword ptr [eax + 054h]
L52c1e2:
    push ecx
L52c1e3:
    lea edx, [ebp + 010h]
L52c1e6:
    push edx
L52c1e7:
    lea ecx, [ebp - 018h]
L52c1ea:
    push ecx
L52c1eb:
    lea edx, [ebp - 01ch]
L52c1ee:
    push edx
L52c1ef:
    mov edx, dword ptr [ebp + 8]
L52c1f2:
    lea ecx, [ebp + 8]
L52c1f5:
    push ecx
L52c1f6:
    push edx
L52c1f7:
    mov ecx, edi
L52c1f9:
    mov dword ptr [ebp - 8], edi
L52c1fc:
    call eax
L52c1fe:
    mov eax, dword ptr [ebp + 010h]
L52c201:
    mov esi, dword ptr [ebp + 8]
L52c204:
    mov ecx, eax
L52c206:
    sub ecx, esi
L52c208:
    cmp ecx, 2
L52c20b:
    jl near ptr L52c42d
L52c211:
    xorps xmm0, xmm0
L52c214:
    movsd qword ptr [ebp - 028h], xmm0
L52c219:
    cmp esi, eax
L52c21b:
    jge near ptr L52c42d
L52c221:
    push ebx
L52c222:
    mov edx, dword ptr [edi]
L52c224:
    mov eax, dword ptr [edx + 0d0h]
L52c22a:
    mov ecx, edi
L52c22c:
    call eax
L52c22e:
    test al, al
L52c230:
    jne short L52c23d
L52c232:
    mov ecx, dword ptr [edi + 098h]
L52c238:
    lea ebx, [ecx + esi*4]
L52c23b:
    jmp short L52c25c
L52c23d:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c244:
    jne short L52c257
L52c246:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c24d:
    mov dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A], 080000000h
L52c257:
    mov ebx, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A
L52c25c:
    mov edx, dword ptr [edi]
L52c25e:
    mov eax, dword ptr [edx + 0d0h]
L52c264:
    mov ecx, edi
L52c266:
    call eax
L52c268:
    test al, al
L52c26a:
    jne short L52c278
L52c26c:
    mov ecx, dword ptr [edi + 098h]
L52c272:
    lea eax, [ecx + esi*4 + 4]
L52c276:
    jmp short L52c297
L52c278:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c27f:
    jne short L52c292
L52c281:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c288:
    mov dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A], 080000000h
L52c292:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A
L52c297:
    mov ecx, dword ptr [eax]
L52c299:
    mov eax, dword ptr [ebx]
L52c29b:
    sub eax, ecx
L52c29d:
    mov ecx, dword ptr [ebp + 010h]
L52c2a0:
    xorps xmm0, xmm0
L52c2a3:
    cvtsi2ss xmm0, eax
L52c2a7:
    mulss xmm0, dword ptr [__real@38d1b717]
L52c2af:
    xorps xmm1, xmm1
L52c2b2:
    inc esi
L52c2b3:
    cvtps2pd xmm1, xmm0
L52c2b6:
    addsd xmm1, qword ptr [ebp - 028h]
L52c2bb:
    movsd qword ptr [ebp - 028h], xmm1
L52c2c0:
    cmp esi, ecx
L52c2c2:
    jl near ptr L52c222
L52c2c8:
    xorps xmm0, xmm0
L52c2cb:
    ucomisd xmm1, xmm0
L52c2cf:
    lahf 
L52c2d0:
    test ah, 044h
L52c2d3:
    jnp near ptr L52c42c
L52c2d9:
    mov eax, dword ptr [edi + 068h]
L52c2dc:
    mov edx, dword ptr [ebp + 8]
L52c2df:
    mov esi, dword ptr [eax + edx*4]
L52c2e2:
    mov eax, dword ptr [eax + ecx*4]
L52c2e5:
    lea ebx, [edi + 068h]
L52c2e8:
    sub eax, esi
L52c2ea:
    mov dword ptr [ebp - 010h], esi
L52c2ed:
    lea esi, [edx + 1]
L52c2f0:
    mov dword ptr [ebp - 0ch], eax
L52c2f3:
    movsd qword ptr [ebp - 030h], xmm0
L52c2f8:
    cmp esi, ecx
L52c2fa:
    jge near ptr L52c423
L52c300:
    movsd xmm0, qword ptr [__real@3ff0000000000000]
L52c308:
    divsd xmm0, xmm1
L52c30c:
    movsd qword ptr [ebp - 038h], xmm0
L52c311:
    mov edx, dword ptr [edi]
L52c313:
    mov eax, dword ptr [edx + 0d0h]
L52c319:
    mov ecx, edi
L52c31b:
    call eax
L52c31d:
    test al, al
L52c31f:
    jne short L52c330
L52c321:
    mov ecx, dword ptr [edi + 098h]
L52c327:
    lea edx, [ecx + esi*4 - 4]
L52c32b:
    mov dword ptr [ebp - 4], edx
L52c32e:
    jmp short L52c351
L52c330:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c337:
    jne short L52c34a
L52c339:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c340:
    mov dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A], 080000000h
L52c34a:
    mov dword ptr [ebp - 4], OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A
L52c351:
    mov eax, dword ptr [edi]
L52c353:
    mov edx, dword ptr [eax + 0d0h]
L52c359:
    mov ecx, edi
L52c35b:
    call edx
L52c35d:
    test al, al
L52c35f:
    jne short L52c36c
L52c361:
    mov eax, dword ptr [edi + 098h]
L52c367:
    lea eax, [eax + esi*4]
L52c36a:
    jmp short L52c38b
L52c36c:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c373:
    jne short L52c386
L52c375:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@54], 1
L52c37c:
    mov dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A], 080000000h
L52c386:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@H@Z@4V3@A
L52c38b:
    mov ecx, dword ptr [eax]
L52c38d:
    mov edx, dword ptr [ebp - 4]
L52c390:
    mov eax, dword ptr [edx]
L52c392:
    movsd xmm1, qword ptr [ebp - 038h]
L52c397:
    sub eax, ecx
L52c399:
    xorps xmm0, xmm0
L52c39c:
    cvtsi2ss xmm0, eax
L52c3a0:
    mulss xmm0, dword ptr [__real@38d1b717]
L52c3a8:
    mov eax, dword ptr [ebp - 0ch]
L52c3ab:
    cvtps2pd xmm0, xmm0
L52c3ae:
    addsd xmm0, qword ptr [ebp - 030h]
L52c3b3:
    push ecx
L52c3b4:
    movsd qword ptr [ebp - 030h], xmm0
L52c3b9:
    mulsd xmm1, xmm0
L52c3bd:
    lea ecx, [ebp - 020h]
L52c3c0:
    mov dword ptr [ebp - 4], eax
L52c3c3:
    cvtpd2ps xmm0, xmm1
L52c3c7:
    movss dword ptr [esp], xmm0
L52c3cc:
    push ecx
L52c3cd:
    lea ecx, [ebp - 4]
L52c3d0:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L52c3d5:
    mov edx, dword ptr [ebx]
L52c3d7:
    mov ecx, dword ptr [ebp - 4]
L52c3da:
    sub ecx, dword ptr [edx + esi*4]
L52c3dd:
    movss xmm0, dword ptr [ebp + 0ch]
L52c3e2:
    add ecx, dword ptr [ebp - 010h]
L52c3e5:
    lea edi, [edx + esi*4]
L52c3e8:
    push ecx
L52c3e9:
    lea edx, [ebp - 024h]
L52c3ec:
    mov dword ptr [ebp - 4], ecx
L52c3ef:
    movss dword ptr [esp], xmm0
L52c3f4:
    push edx
L52c3f5:
    lea ecx, [ebp - 4]
L52c3f8:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L52c3fd:
    mov edi, dword ptr [edi]
L52c3ff:
    add edi, dword ptr [ebp - 4]
L52c402:
    lea ecx, [ebp - 014h]
L52c405:
    push ecx
L52c406:
    push esi
L52c407:
    mov ecx, ebx
L52c409:
    mov dword ptr [ebp - 014h], edi
L52c40c:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L52c411:
    mov ecx, dword ptr [ebp + 010h]
L52c414:
    mov edi, dword ptr [ebp - 8]
L52c417:
    inc esi
L52c418:
    cmp esi, ecx
L52c41a:
    jl near ptr L52c311
L52c420:
    mov edx, dword ptr [ebp + 8]
L52c423:
    push ecx
L52c424:
    push edx
L52c425:
    mov ecx, edi
L52c427:
    call ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z
L52c42c:
    pop ebx
L52c42d:
    pop edi
L52c42e:
    pop esi
L52c42f:
    mov esp, ebp
L52c431:
    pop ebp
L52c432:
    ret 0ch
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VDmeTime_t@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z ENDP
END
