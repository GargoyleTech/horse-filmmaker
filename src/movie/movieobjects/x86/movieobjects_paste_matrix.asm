.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@VVMatrix@@H@@QAEXH@Z:NEAR
EXTERN ?Grow@?$CUtlMemory@HH@@QAEXH@Z:NEAR
EXTERN movieobjects_paste_assign_times:NEAR
EXTERN movieobjects_paste_assign_matrix:NEAR
EXTERN movieobjects_paste_sample_matrix:NEAR
EXTERN ?FindKey@CDmeLogLayer@@IBEHVDmeTime_t@@@Z:NEAR
EXTERN ?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN ??1?$CUtlVector@HV?$CUtlMemory@HH@@@@QAE@XZ:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?BlendTowardsPastedSamples@?$CDmeTypedLogLayer@VVMatrix@@@@UAEXABUTimeSelection_t@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@MW4LogComponents_t@@@Z
?BlendTowardsPastedSamples@?$CDmeTypedLogLayer@VVMatrix@@@@UAEXABUTimeSelection_t@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@MW4LogComponents_t@@@Z PROC
L55a250:
    push ebp
L55a251:
    mov ebp, esp
L55a253:
    sub esp, 0e4h
L55a259:
    mov eax, dword ptr [___security_cookie]
L55a25e:
    xor eax, ebp
L55a260:
    mov dword ptr [ebp - 4], eax
L55a263:
    mov eax, dword ptr [ebp + 8]
L55a266:
    mov edx, dword ptr [ebp + 010h]
L55a269:
    push ebx
L55a26a:
    mov ebx, ecx
L55a26c:
    mov ecx, dword ptr [ebp + 0ch]
L55a26f:
    push edi
L55a270:
    mov dword ptr [ebp - 050h], eax
L55a273:
    mov eax, dword ptr [ebx + 074h]
L55a276:
    xor edi, edi
L55a278:
    mov dword ptr [ebp - 04ch], ebx
L55a27b:
    mov dword ptr [ebp - 068h], ecx
L55a27e:
    mov dword ptr [ebp - 098h], edx
L55a284:
    mov dword ptr [ebp - 0a0h], eax
L55a28a:
    cmp eax, edi
L55a28c:
    je near ptr L55a56c
L55a292:
    push esi
L55a293:
    mov esi, dword ptr [ecx + 0ch]
L55a296:
    mov dword ptr [ebp - 080h], esi
L55a299:
    cmp esi, edi
L55a29b:
    je near ptr L55a56b
L55a2a1:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L55a2a6:
    mov ecx, dword ptr [eax]
L55a2a8:
    mov edx, dword ptr [ecx]
L55a2aa:
    mov edx, dword ptr [edx + 4]
L55a2ad:
    lea eax, [esi*4]
L55a2b4:
    push eax
L55a2b5:
    mov dword ptr [ebp - 090h], esi
L55a2bb:
    mov dword ptr [ebp - 08ch], edi
L55a2c1:
    call edx
L55a2c3:
    mov dword ptr [ebp - 094h], eax
L55a2c9:
    mov dword ptr [ebp - 084h], eax
L55a2cf:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L55a2d4:
    mov ecx, dword ptr [eax]
L55a2d6:
    mov edx, dword ptr [ecx]
L55a2d8:
    mov edx, dword ptr [edx + 4]
L55a2db:
    mov eax, esi
L55a2dd:
    shl eax, 6
L55a2e0:
    push eax
L55a2e1:
    mov dword ptr [ebp - 088h], edi
L55a2e7:
    mov dword ptr [ebp - 078h], esi
L55a2ea:
    mov dword ptr [ebp - 074h], edi
L55a2ed:
    call edx
L55a2ef:
    mov dword ptr [ebp - 07ch], eax
L55a2f2:
    mov dword ptr [ebp - 06ch], eax
L55a2f5:
    mov eax, dword ptr [ebp - 050h]
L55a2f8:
    mov ecx, dword ptr [eax]
L55a2fa:
    push ecx
L55a2fb:
    mov ecx, ebx
L55a2fd:
    mov dword ptr [ebp - 070h], edi
L55a300:
    call ?FindKey@CDmeLogLayer@@IBEHVDmeTime_t@@@Z
L55a305:
    mov ecx, dword ptr [ebp - 050h]
L55a308:
    mov edi, eax
L55a30a:
    mov dword ptr [ebp - 05ch], eax
L55a30d:
    test edi, edi
L55a30f:
    js short L55a31b
L55a311:
    mov edx, dword ptr [ebx + 068h]
L55a314:
    mov eax, dword ptr [edx + edi*4]
L55a317:
    cmp eax, dword ptr [ecx]
L55a319:
    jge short L55a31f
L55a31b:
    inc edi
L55a31c:
    mov dword ptr [ebp - 05ch], edi
L55a31f:
    mov edx, edi
L55a321:
    mov eax, edi
L55a323:
    shl edx, 6
L55a326:
    mov dword ptr [ebp - 064h], eax
L55a329:
    mov dword ptr [ebp - 058h], 0
L55a330:
    mov dword ptr [ebp - 060h], edx
L55a333:
    cmp eax, dword ptr [ebp - 0a0h]
L55a339:
    jl short L55a36a
L55a33b:
    cmp dword ptr [ebp - 058h], esi
L55a33e:
    jge near ptr L55a516
L55a344:
    mov dword ptr [ebp - 0a4h], 07fffffffh
L55a34e:
    lea edx, [ebp - 0a4h]
L55a354:
    mov edx, dword ptr [edx]
L55a356:
    mov dword ptr [ebp - 048h], edx
L55a359:
    mov edx, dword ptr [ebp - 058h]
L55a35c:
    cmp edx, esi
L55a35e:
    jge short L55a372
L55a360:
    mov ebx, dword ptr [ebp - 068h]
L55a363:
    mov ebx, dword ptr [ebx]
L55a365:
    lea edx, [ebx + edx*4]
L55a368:
    jmp short L55a382
L55a36a:
    mov edx, dword ptr [ebx + 068h]
L55a36d:
    lea edx, [edx + eax*4]
L55a370:
    jmp short L55a354
L55a372:
    mov dword ptr [ebp - 09ch], 07fffffffh
L55a37c:
    lea edx, [ebp - 09ch]
L55a382:
    mov edx, dword ptr [edx]
L55a384:
    cmp dword ptr [ebp - 048h], edx
L55a387:
    mov dword ptr [ebp - 054h], edx
L55a38a:
    lea edx, [ebp - 048h]
L55a38d:
    jl short L55a392
L55a38f:
    lea edx, [ebp - 054h]
L55a392:
    mov ebx, dword ptr [edx]
L55a394:
    cmp ebx, dword ptr [ecx]
L55a396:
    jl near ptr L55a4ec
L55a39c:
    cmp ebx, dword ptr [ecx + 0ch]
L55a39f:
    jg near ptr L55a513
L55a3a5:
    cmp ebx, dword ptr [ecx + 4]
L55a3a8:
    jge short L55a3b5
L55a3aa:
    mov eax, dword ptr [ecx + 4]
L55a3ad:
    mov ecx, dword ptr [ecx]
L55a3af:
    push 0
L55a3b1:
    push eax
L55a3b2:
    push ecx
L55a3b3:
    jmp short L55a3c4
L55a3b5:
    cmp ebx, dword ptr [ecx + 8]
L55a3b8:
    jle short L55a3cf
L55a3ba:
    mov edx, dword ptr [ecx + 8]
L55a3bd:
    mov eax, dword ptr [ecx + 0ch]
L55a3c0:
    push 0
L55a3c2:
    push edx
L55a3c3:
    push eax
L55a3c4:
    push ebx
L55a3c5:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L55a3ca:
    fstp st(0)
L55a3cc:
    add esp, 010h
L55a3cf:
    mov ecx, dword ptr [ebp - 054h]
L55a3d2:
    cmp dword ptr [ebp - 048h], ecx
L55a3d5:
    jg short L55a3e5
L55a3d7:
    mov edx, dword ptr [ebp - 04ch]
L55a3da:
    mov eax, dword ptr [edx + 098h]
L55a3e0:
    add eax, dword ptr [ebp - 060h]
L55a3e3:
    jmp short L55a3ee
L55a3e5:
    mov ecx, dword ptr [ebp - 04ch]
L55a3e8:
    push ebx
L55a3e9:
    call ?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z
L55a3ee:
    mov esi, eax
L55a3f0:
    mov eax, dword ptr [ebp - 048h]
L55a3f3:
    mov ecx, 010h
L55a3f8:
    lea edi, [ebp - 0e4h]
L55a3fe:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L55a400:
    cmp dword ptr [ebp - 054h], eax
L55a403:
    jle short L55a423
L55a405:
    mov ecx, dword ptr [ebp - 098h]
L55a40b:
    mov edx, dword ptr [ebp - 068h]
L55a40e:
    mov eax, dword ptr [ebp - 058h]
L55a411:
    push ecx
L55a412:
    push edx
L55a413:
    push eax
L55a414:
    dec eax
L55a415:
    push eax
L55a416:
    lea eax, [ebp - 044h]
L55a419:
    push ebx
L55a41a:
    push eax
L55a41b:
    call movieobjects_paste_sample_matrix
L55a420:
    add esp, 018h
L55a423:
    mov eax, dword ptr [ebp - 088h]
L55a429:
    mov ecx, dword ptr [ebp - 090h]
L55a42f:
    lea edx, [eax + 1]
L55a432:
    mov esi, eax
L55a434:
    cmp edx, ecx
L55a436:
    jle short L55a44d
L55a438:
    sub eax, ecx
L55a43a:
    inc eax
L55a43b:
    push eax
L55a43c:
    lea ecx, [ebp - 094h]
L55a442:
    call ?Grow@?$CUtlMemory@HH@@QAEXH@Z
L55a447:
    mov eax, dword ptr [ebp - 088h]
L55a44d:
    mov edi, dword ptr [ebp - 094h]
L55a453:
    inc eax
L55a454:
    mov dword ptr [ebp - 088h], eax
L55a45a:
    sub eax, esi
L55a45c:
    dec eax
L55a45d:
    mov dword ptr [ebp - 084h], edi
L55a463:
    test eax, eax
L55a465:
    jle short L55a47c
L55a467:
    add eax, eax
L55a469:
    add eax, eax
L55a46b:
    push eax
L55a46c:
    lea ecx, [edi + esi*4]
L55a46f:
    push ecx
L55a470:
    add ecx, 4
L55a473:
    push ecx
L55a474:
    call ?_V_memmove@@YAXPAXPBXH@Z
L55a479:
    add esp, 0ch
L55a47c:
    lea esi, [edi + esi*4]
L55a47f:
    test esi, esi
L55a481:
    je short L55a485
L55a483:
    mov dword ptr [esi], ebx
L55a485:
    mov eax, dword ptr [ebp - 070h]
L55a488:
    mov ecx, dword ptr [ebp - 078h]
L55a48b:
    lea edx, [eax + 1]
L55a48e:
    mov esi, eax
L55a490:
    cmp edx, ecx
L55a492:
    jle short L55a4a3
L55a494:
    sub eax, ecx
L55a496:
    inc eax
L55a497:
    push eax
L55a498:
    lea ecx, [ebp - 07ch]
L55a49b:
    call ?Grow@?$CUtlMemory@VVMatrix@@H@@QAEXH@Z
L55a4a0:
    mov eax, dword ptr [ebp - 070h]
L55a4a3:
    mov edi, dword ptr [ebp - 07ch]
L55a4a6:
    inc eax
L55a4a7:
    mov dword ptr [ebp - 070h], eax
L55a4aa:
    sub eax, esi
L55a4ac:
    dec eax
L55a4ad:
    mov dword ptr [ebp - 06ch], edi
L55a4b0:
    test eax, eax
L55a4b2:
    jle short L55a4cc
L55a4b4:
    mov ecx, esi
L55a4b6:
    shl ecx, 6
L55a4b9:
    shl eax, 6
L55a4bc:
    add ecx, edi
L55a4be:
    push eax
L55a4bf:
    push ecx
L55a4c0:
    add ecx, 040h
L55a4c3:
    push ecx
L55a4c4:
    call ?_V_memmove@@YAXPAXPBXH@Z
L55a4c9:
    add esp, 0ch
L55a4cc:
    mov eax, dword ptr [ebp - 064h]
L55a4cf:
    shl esi, 6
L55a4d2:
    add edi, esi
L55a4d4:
    je short L55a4e3
L55a4d6:
    mov ecx, 010h
L55a4db:
    lea esi, [ebp - 0e4h]
L55a4e1:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L55a4e3:
    mov ecx, dword ptr [ebp - 050h]
L55a4e6:
    mov edi, dword ptr [ebp - 05ch]
L55a4e9:
    mov esi, dword ptr [ebp - 080h]
L55a4ec:
    mov edx, dword ptr [ebp - 054h]
L55a4ef:
    cmp dword ptr [ebp - 048h], edx
L55a4f2:
    jg short L55a4fc
L55a4f4:
    inc eax
L55a4f5:
    add dword ptr [ebp - 060h], 040h
L55a4f9:
    mov dword ptr [ebp - 064h], eax
L55a4fc:
    mov edx, dword ptr [ebp - 048h]
L55a4ff:
    mov ebx, dword ptr [ebp - 04ch]
L55a502:
    cmp dword ptr [ebp - 054h], edx
L55a505:
    jg near ptr L55a333
L55a50b:
    inc dword ptr [ebp - 058h]
L55a50e:
    jmp near ptr L55a333
L55a513:
    mov ebx, dword ptr [ebp - 04ch]
L55a516:
    mov edx, dword ptr [ebp - 088h]
L55a51c:
    dec eax
L55a51d:
    xor ecx, ecx
L55a51f:
    test eax, eax
L55a521:
    setle cl
L55a524:
    push edx
L55a525:
    lea esi, [ecx - 1]
L55a528:
    and esi, eax
L55a52a:
    mov eax, dword ptr [ebp - 094h]
L55a530:
    push eax
L55a531:
    sub esi, edi
L55a533:
    inc esi
L55a534:
    push esi
L55a535:
    lea ecx, [ebx + 068h]
L55a538:
    push edi
L55a539:
    push ecx
L55a53a:
    call movieobjects_paste_assign_times
L55a53f:
    mov edx, dword ptr [ebp - 070h]
L55a542:
    mov eax, dword ptr [ebp - 07ch]
L55a545:
    push edx
L55a546:
    push eax
L55a547:
    push esi
L55a548:
    push edi
L55a549:
    add ebx, 098h
L55a54f:
    push ebx
L55a550:
    call movieobjects_paste_assign_matrix
L55a555:
    add esp, 028h
L55a558:
    lea ecx, [ebp - 07ch]
L55a55b:
    call ??1?$CUtlVector@HV?$CUtlMemory@HH@@@@QAE@XZ
L55a560:
    lea ecx, [ebp - 094h]
L55a566:
    call ??1?$CUtlVector@HV?$CUtlMemory@HH@@@@QAE@XZ
L55a56b:
    pop esi
L55a56c:
    mov ecx, dword ptr [ebp - 4]
L55a56f:
    pop edi
L55a570:
    xor ecx, ebp
L55a572:
    pop ebx
L55a573:
    call @__security_check_cookie@4
L55a578:
    mov esp, ebp
L55a57a:
    pop ebp
L55a57b:
    ret 014h
?BlendTowardsPastedSamples@?$CDmeTypedLogLayer@VVMatrix@@@@UAEXABUTimeSelection_t@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@MW4LogComponents_t@@@Z ENDP
END
