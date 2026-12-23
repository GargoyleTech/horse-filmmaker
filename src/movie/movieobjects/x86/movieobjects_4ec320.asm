.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_363ed0:NEAR
EXTERN fn_363f10:NEAR
EXTERN fn_366260:NEAR
EXTERN fn_36c4b0:NEAR
EXTERN fn_4db930:NEAR
EXTERN fn_4dbd00:NEAR
EXTERN fn_4dc550:NEAR
EXTERN fn_4dc5e0:NEAR
EXTERN fn_4dc630:NEAR
EXTERN fn_4e13c0:NEAR
EXTERN fn_4e2510:NEAR
EXTERN fn_4ebd30:NEAR
EXTERN fn_5e6f00:NEAR
EXTERN fn_9ad590:NEAR
EXTERN data_model:DWORD
EXTERN delta_class_type:DWORD
EXTERN bind_string:DWORD
EXTERN delta_epsilon:DWORD
EXTERN abs_mask:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC mesh_correct_positions
mesh_correct_positions PROC
L4ec320:
    push ebp
L4ec321:
    mov ebp, esp
L4ec323:
    sub esp, 080h
L4ec329:
    push ebx
L4ec32a:
    mov ebx, ecx
L4ec32c:
    mov ecx, dword ptr [data_model]
L4ec332:
    mov eax, dword ptr [ecx]
L4ec334:
    mov edx, dword ptr [ebx + 064h]
L4ec337:
    mov eax, dword ptr [eax + 048h]
L4ec33a:
    push esi
L4ec33b:
    push edi
L4ec33c:
    push edx
L4ec33d:
    mov dword ptr [ebp - 024h], ebx
L4ec340:
    call eax
L4ec342:
    test eax, eax
L4ec344:
    je short L4ec359
L4ec346:
    mov ecx, dword ptr [data_model]
L4ec34c:
    mov edx, dword ptr [ecx]
L4ec34e:
    mov eax, dword ptr [ebx + 064h]
L4ec351:
    mov edx, dword ptr [edx + 048h]
L4ec354:
    push eax
L4ec355:
    call edx
L4ec357:
    jmp short L4ec365
L4ec359:
    push OFFSET bind_string
L4ec35e:
    mov ecx, ebx
L4ec360:
    call fn_4e2510
L4ec365:
    xor edi, edi
L4ec367:
    mov dword ptr [ebp - 014h], eax
L4ec36a:
    cmp eax, edi
L4ec36c:
    je near ptr L4ec8ba
L4ec372:
    lea eax, [ebp - 080h]
L4ec375:
    push eax
L4ec376:
    mov ecx, ebx
L4ec378:
    mov dword ptr [ebp - 034h], edi
L4ec37b:
    mov dword ptr [ebp - 030h], 1
L4ec382:
    mov dword ptr [ebp - 080h], edi
L4ec385:
    mov dword ptr [ebp - 07ch], edi
L4ec388:
    mov dword ptr [ebp - 078h], edi
L4ec38b:
    mov dword ptr [ebp - 074h], edi
L4ec38e:
    mov dword ptr [ebp - 070h], edi
L4ec391:
    call fn_4ebd30
L4ec396:
    mov eax, dword ptr [ebp - 074h]
L4ec399:
    xor esi, esi
L4ec39b:
    xor edx, edx
L4ec39d:
    mov dword ptr [ebp - 058h], esi
L4ec3a0:
    mov dword ptr [ebp - 054h], edi
L4ec3a3:
    mov dword ptr [ebp - 050h], edi
L4ec3a6:
    mov dword ptr [ebp - 04ch], edi
L4ec3a9:
    mov dword ptr [ebp - 048h], edi
L4ec3ac:
    mov dword ptr [ebp - 06ch], edx
L4ec3af:
    mov dword ptr [ebp - 068h], edi
L4ec3b2:
    mov dword ptr [ebp - 064h], edi
L4ec3b5:
    mov dword ptr [ebp - 060h], edi
L4ec3b8:
    mov dword ptr [ebp - 05ch], edi
L4ec3bb:
    cmp eax, edi
L4ec3bd:
    jle near ptr L4ec866
L4ec3c3:
    mov ecx, dword ptr [ebp - 080h]
L4ec3c6:
    mov dword ptr [ebp - 010h], ecx
L4ec3c9:
    mov dword ptr [ebp - 028h], eax
L4ec3cc:
    db 08dh, 064h, 024h, 000h ; four-byte alignment NOP
L4ec3d0:
    mov edx, dword ptr [ebp - 010h]
L4ec3d3:
    mov eax, dword ptr [edx]
L4ec3d5:
    cmp eax, edi
L4ec3d7:
    jl short L4ec41d
L4ec3d9:
    cmp eax, dword ptr [ebx + 0a4h]
L4ec3df:
    jge short L4ec41d
L4ec3e1:
    mov ecx, dword ptr [ebx + 098h]
L4ec3e7:
    mov eax, dword ptr [ecx + eax*4]
L4ec3ea:
    mov ecx, dword ptr [data_model]
L4ec3f0:
    mov edx, dword ptr [ecx]
L4ec3f2:
    push eax
L4ec3f3:
    mov eax, dword ptr [edx + 048h]
L4ec3f6:
    call eax
L4ec3f8:
    mov esi, eax
L4ec3fa:
    cmp esi, edi
L4ec3fc:
    je short L4ec416
L4ec3fe:
    push ecx
L4ec3ff:
    mov ecx, dword ptr [delta_class_type]
L4ec405:
    mov eax, esp
L4ec407:
    mov dword ptr [eax], ecx
L4ec409:
    mov edx, dword ptr [esi]
L4ec40b:
    mov eax, dword ptr [edx + 010h]
L4ec40e:
    mov ecx, esi
L4ec410:
    call eax
L4ec412:
    test al, al
L4ec414:
    jne short L4ec418
L4ec416:
    xor esi, esi
L4ec418:
    mov dword ptr [ebp - 8], esi
L4ec41b:
    jmp short L4ec420
L4ec41d:
    mov dword ptr [ebp - 8], edi
L4ec420:
    mov ecx, dword ptr [ebp - 8]
L4ec423:
    cmp byte ptr [ecx + 0c8h], 0
L4ec42a:
    jne near ptr L4ec853
L4ec430:
    xor eax, eax
L4ec432:
    mov dword ptr [ebp - 020h], eax
L4ec435:
    jmp short L4ec440
L4ec437:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h ; seven-byte alignment NOP
L4ec43e:
    mov edi, edi
L4ec440:
    mov ebx, dword ptr [ebp + eax*4 - 034h]
L4ec444:
    mov edx, dword ptr [ebp - 014h]
L4ec447:
    mov eax, dword ptr [edx + ebx*4 + 098h]
L4ec44e:
    mov dword ptr [ebp - 018h], ebx
L4ec451:
    cmp eax, edi
L4ec453:
    jl near ptr L4ec82a
L4ec459:
    mov ecx, dword ptr [ebp - 8]
L4ec45c:
    mov ecx, dword ptr [ecx + ebx*4 + 098h]
L4ec463:
    mov dword ptr [ebp - 02ch], ecx
L4ec466:
    cmp ecx, edi
L4ec468:
    jl near ptr L4ec82a
L4ec46e:
    mov ecx, dword ptr [edx + 084h]
L4ec474:
    lea eax, [eax + eax*2]
L4ec477:
    add eax, eax
L4ec479:
    mov esi, dword ptr [ecx + eax*8 + 010h]
L4ec47d:
    cmp esi, edi
L4ec47f:
    je near ptr L4ec82a
L4ec485:
    mov dl, byte ptr [esi + 010h]
L4ec488:
    and dl, 01fh
L4ec48b:
    cmp dl, 018h
L4ec48e:
    jne near ptr L4ec82a
L4ec494:
    lea ecx, [ebp - 03ch]
L4ec497:
    call fn_363f10
L4ec49c:
    push esi
L4ec49d:
    lea ecx, [ebp - 03ch]
L4ec4a0:
    call fn_363ed0
L4ec4a5:
    mov eax, dword ptr [ebp - 03ch]
L4ec4a8:
    mov edi, dword ptr [eax + 0ch]
L4ec4ab:
    mov dword ptr [ebp - 0ch], edi
L4ec4ae:
    test edi, edi
L4ec4b0:
    jle near ptr L4ec828
L4ec4b6:
    mov ecx, dword ptr [ebp - 04ch]
L4ec4b9:
    mov eax, edi
L4ec4bb:
    sub eax, ecx
L4ec4bd:
    test eax, eax
L4ec4bf:
    jle short L4ec4cd
L4ec4c1:
    push eax
L4ec4c2:
    push ecx
L4ec4c3:
    lea ecx, [ebp - 058h]
L4ec4c6:
    call fn_36c4b0
L4ec4cb:
    jmp short L4ec4d6
L4ec4cd:
    jns short L4ec4d6
L4ec4cf:
    neg eax
L4ec4d1:
    sub ecx, eax
L4ec4d3:
    mov dword ptr [ebp - 04ch], ecx
L4ec4d6:
    mov ecx, dword ptr [ebp - 060h]
L4ec4d9:
    mov eax, edi
L4ec4db:
    sub eax, ecx
L4ec4dd:
    test eax, eax
L4ec4df:
    jle short L4ec4ed
L4ec4e1:
    push eax
L4ec4e2:
    push ecx
L4ec4e3:
    lea ecx, [ebp - 06ch]
L4ec4e6:
    call fn_5e6f00
L4ec4eb:
    jmp short L4ec4f6
L4ec4ed:
    jns short L4ec4f6
L4ec4ef:
    neg eax
L4ec4f1:
    sub ecx, eax
L4ec4f3:
    mov dword ptr [ebp - 060h], ecx
L4ec4f6:
    mov ecx, dword ptr [ebp - 058h]
L4ec4f9:
    mov edx, dword ptr [ebp - 8]
L4ec4fc:
    push ebx
L4ec4fd:
    push edi
L4ec4fe:
    push ecx
L4ec4ff:
    push edx
L4ec500:
    call fn_4e13c0
L4ec505:
    mov ecx, dword ptr [ebp - 010h]
L4ec508:
    xor eax, eax
L4ec50a:
    add esp, 010h
L4ec50d:
    mov dword ptr [ebp - 01ch], eax
L4ec510:
    cmp dword ptr [ecx + 014h], eax
L4ec513:
    jle near ptr L4ec622
L4ec519:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h ; seven-byte alignment NOP
L4ec520:
    mov ecx, dword ptr [ecx + 8]
L4ec523:
    mov eax, dword ptr [ecx + eax*4]
L4ec526:
    test eax, eax
L4ec528:
    js near ptr L4ec60f
L4ec52e:
    mov ecx, dword ptr [ebp - 024h]
L4ec531:
    cmp eax, dword ptr [ecx + 0a4h]
L4ec537:
    jge near ptr L4ec60f
L4ec53d:
    mov edx, dword ptr [ecx + 098h]
L4ec543:
    mov eax, dword ptr [edx + eax*4]
L4ec546:
    mov ecx, dword ptr [data_model]
L4ec54c:
    mov edx, dword ptr [ecx]
L4ec54e:
    push eax
L4ec54f:
    mov eax, dword ptr [edx + 048h]
L4ec552:
    call eax
L4ec554:
    mov esi, eax
L4ec556:
    test esi, esi
L4ec558:
    je near ptr L4ec60f
L4ec55e:
    push ecx
L4ec55f:
    mov ecx, dword ptr [delta_class_type]
L4ec565:
    mov eax, esp
L4ec567:
    mov dword ptr [eax], ecx
L4ec569:
    mov edx, dword ptr [esi]
L4ec56b:
    mov eax, dword ptr [edx + 010h]
L4ec56e:
    mov ecx, esi
L4ec570:
    call eax
L4ec572:
    test al, al
L4ec574:
    je near ptr L4ec60f
L4ec57a:
    mov edi, dword ptr [esi + ebx*4 + 098h]
L4ec581:
    test edi, edi
L4ec583:
    js near ptr L4ec60c
L4ec589:
    mov edx, dword ptr [esi + 084h]
L4ec58f:
    lea ecx, [edi + edi*2]
L4ec592:
    add ecx, ecx
L4ec594:
    mov ebx, dword ptr [edx + ecx*8 + 010h]
L4ec598:
    test ebx, ebx
L4ec59a:
    je short L4ec609
L4ec59c:
    lea ecx, [ebp - 044h]
L4ec59f:
    call fn_363f10
L4ec5a4:
    push ebx
L4ec5a5:
    lea ecx, [ebp - 044h]
L4ec5a8:
    call fn_363ed0
L4ec5ad:
    push edi
L4ec5ae:
    mov ecx, esi
L4ec5b0:
    call fn_4dbd00
L4ec5b5:
    mov ecx, dword ptr [ebp - 044h]
L4ec5b8:
    mov edi, dword ptr [ecx + 0ch]
L4ec5bb:
    xor edx, edx
L4ec5bd:
    test edi, edi
L4ec5bf:
    jle short L4ec609
L4ec5c1:
    mov ecx, dword ptr [ecx]
L4ec5c3:
    mov esi, dword ptr [eax]
L4ec5c5:
    mov eax, dword ptr [esi]
L4ec5c7:
    mov ebx, dword ptr [ebp - 058h]
L4ec5ca:
    cmp eax, edx
L4ec5cc:
    cmovg edx, eax
L4ec5cf:
    lea eax, [edx + edx*2]
L4ec5d2:
    movss xmm0, dword ptr [ebx + eax*4]
L4ec5d7:
    subss xmm0, dword ptr [ecx]
L4ec5db:
    lea eax, [ebx + eax*4]
L4ec5de:
    movss dword ptr [eax], xmm0
L4ec5e2:
    movss xmm0, dword ptr [eax + 4]
L4ec5e7:
    subss xmm0, dword ptr [ecx + 4]
L4ec5ec:
    movss dword ptr [eax + 4], xmm0
L4ec5f1:
    movss xmm0, dword ptr [eax + 8]
L4ec5f6:
    subss xmm0, dword ptr [ecx + 8]
L4ec5fb:
    add esi, 4
L4ec5fe:
    add ecx, 0ch
L4ec601:
    dec edi
L4ec602:
    movss dword ptr [eax + 8], xmm0
L4ec607:
    jne short L4ec5c5
L4ec609:
    mov ebx, dword ptr [ebp - 018h]
L4ec60c:
    mov edi, dword ptr [ebp - 0ch]
L4ec60f:
    mov eax, dword ptr [ebp - 01ch]
L4ec612:
    mov ecx, dword ptr [ebp - 010h]
L4ec615:
    inc eax
L4ec616:
    mov dword ptr [ebp - 01ch], eax
L4ec619:
    cmp eax, dword ptr [ecx + 014h]
L4ec61c:
    jl near ptr L4ec520
L4ec622:
    movss xmm1, dword ptr [delta_epsilon]
L4ec62a:
    movss xmm0, dword ptr [abs_mask]
L4ec632:
    xor esi, esi
L4ec634:
    xor edx, edx
L4ec636:
    cmp edi, 4
L4ec639:
    jl near ptr L4ec783
L4ec63f:
    mov eax, dword ptr [ebp - 058h]
L4ec642:
    mov edi, 2
L4ec647:
    mov dword ptr [ebp - 018h], edi
L4ec64a:
    lea ecx, [eax + 014h]
L4ec64d:
    db 08dh, 049h, 000h ; three-byte alignment NOP
L4ec650:
    movss xmm2, dword ptr [ecx - 014h]
L4ec655:
    movaps xmm3, xmm2
L4ec658:
    andps xmm3, xmm0
L4ec65b:
    comiss xmm3, xmm1
L4ec65e:
    jae short L4ec67a
L4ec660:
    movss xmm3, dword ptr [ecx - 010h]
L4ec665:
    andps xmm3, xmm0
L4ec668:
    comiss xmm3, xmm1
L4ec66b:
    jae short L4ec67a
L4ec66d:
    movss xmm3, dword ptr [ecx - 0ch]
L4ec672:
    andps xmm3, xmm0
L4ec675:
    comiss xmm3, xmm1
L4ec678:
    jb short L4ec697
L4ec67a:
    mov ebx, dword ptr [ebp - 06ch]
L4ec67d:
    movss dword ptr [eax], xmm2
L4ec681:
    fld dword ptr [ecx - 010h]
L4ec684:
    fstp dword ptr [eax + 4]
L4ec687:
    inc esi
L4ec688:
    fld dword ptr [ecx - 0ch]
L4ec68b:
    add eax, 0ch
L4ec68e:
    fstp dword ptr [eax - 4]
L4ec691:
    mov dword ptr [ebx + esi*4 - 4], edx
L4ec695:
    jmp short L4ec69a
L4ec697:
    mov ebx, dword ptr [ebp - 06ch]
L4ec69a:
    movss xmm2, dword ptr [ecx - 8]
L4ec69f:
    movaps xmm3, xmm2
L4ec6a2:
    andps xmm3, xmm0
L4ec6a5:
    comiss xmm3, xmm1
L4ec6a8:
    jae short L4ec6c3
L4ec6aa:
    movss xmm3, dword ptr [ecx - 4]
L4ec6af:
    andps xmm3, xmm0
L4ec6b2:
    comiss xmm3, xmm1
L4ec6b5:
    jae short L4ec6c3
L4ec6b7:
    movss xmm3, dword ptr [ecx]
L4ec6bb:
    andps xmm3, xmm0
L4ec6be:
    comiss xmm3, xmm1
L4ec6c1:
    jb short L4ec6de
L4ec6c3:
    movss dword ptr [eax], xmm2
L4ec6c7:
    fld dword ptr [ecx - 4]
L4ec6ca:
    fstp dword ptr [eax + 4]
L4ec6cd:
    dec edi
L4ec6ce:
    fld dword ptr [ecx]
L4ec6d0:
    inc esi
L4ec6d1:
    fstp dword ptr [eax + 8]
L4ec6d4:
    mov dword ptr [ebx + esi*4 - 4], edi
L4ec6d8:
    mov edi, dword ptr [ebp - 018h]
L4ec6db:
    add eax, 0ch
L4ec6de:
    movss xmm2, dword ptr [ecx + 4]
L4ec6e3:
    movaps xmm3, xmm2
L4ec6e6:
    andps xmm3, xmm0
L4ec6e9:
    comiss xmm3, xmm1
L4ec6ec:
    jae short L4ec708
L4ec6ee:
    movss xmm3, dword ptr [ecx + 8]
L4ec6f3:
    andps xmm3, xmm0
L4ec6f6:
    comiss xmm3, xmm1
L4ec6f9:
    jae short L4ec708
L4ec6fb:
    movss xmm3, dword ptr [ecx + 0ch]
L4ec700:
    andps xmm3, xmm0
L4ec703:
    comiss xmm3, xmm1
L4ec706:
    jb short L4ec720
L4ec708:
    movss dword ptr [eax], xmm2
L4ec70c:
    fld dword ptr [ecx + 8]
L4ec70f:
    fstp dword ptr [eax + 4]
L4ec712:
    inc esi
L4ec713:
    fld dword ptr [ecx + 0ch]
L4ec716:
    add eax, 0ch
L4ec719:
    fstp dword ptr [eax - 4]
L4ec71c:
    mov dword ptr [ebx + esi*4 - 4], edi
L4ec720:
    movss xmm2, dword ptr [ecx + 010h]
L4ec725:
    movaps xmm3, xmm2
L4ec728:
    andps xmm3, xmm0
L4ec72b:
    comiss xmm3, xmm1
L4ec72e:
    jae short L4ec74a
L4ec730:
    movss xmm3, dword ptr [ecx + 014h]
L4ec735:
    andps xmm3, xmm0
L4ec738:
    comiss xmm3, xmm1
L4ec73b:
    jae short L4ec74a
L4ec73d:
    movss xmm3, dword ptr [ecx + 018h]
L4ec742:
    andps xmm3, xmm0
L4ec745:
    comiss xmm3, xmm1
L4ec748:
    jb short L4ec766
L4ec74a:
    movss dword ptr [eax], xmm2
L4ec74e:
    fld dword ptr [ecx + 014h]
L4ec751:
    fstp dword ptr [eax + 4]
L4ec754:
    inc edi
L4ec755:
    fld dword ptr [ecx + 018h]
L4ec758:
    inc esi
L4ec759:
    fstp dword ptr [eax + 8]
L4ec75c:
    mov dword ptr [ebx + esi*4 - 4], edi
L4ec760:
    mov edi, dword ptr [ebp - 018h]
L4ec763:
    add eax, 0ch
L4ec766:
    mov ebx, dword ptr [ebp - 0ch]
L4ec769:
    add edx, 4
L4ec76c:
    add edi, 4
L4ec76f:
    add ebx, -3
L4ec772:
    add ecx, 030h
L4ec775:
    mov dword ptr [ebp - 018h], edi
L4ec778:
    cmp edx, ebx
L4ec77a:
    jl near ptr L4ec650
L4ec780:
    mov edi, dword ptr [ebp - 0ch]
L4ec783:
    cmp edx, edi
L4ec785:
    jge short L4ec7ec
L4ec787:
    mov ecx, dword ptr [ebp - 058h]
L4ec78a:
    lea eax, [esi + esi*2]
L4ec78d:
    lea ebx, [edx + edx*2]
L4ec790:
    lea eax, [ecx + eax*4 + 8]
L4ec794:
    lea ecx, [ecx + ebx*4 + 8]
L4ec798:
    jmp short L4ec7a0
L4ec79a:
    db 08dh, 09bh, 000h, 000h, 000h, 000h ; six-byte alignment NOP
L4ec7a0:
    movss xmm2, dword ptr [ecx - 8]
L4ec7a5:
    movaps xmm3, xmm2
L4ec7a8:
    andps xmm3, xmm0
L4ec7ab:
    comiss xmm3, xmm1
L4ec7ae:
    jae short L4ec7c9
L4ec7b0:
    movss xmm3, dword ptr [ecx - 4]
L4ec7b5:
    andps xmm3, xmm0
L4ec7b8:
    comiss xmm3, xmm1
L4ec7bb:
    jae short L4ec7c9
L4ec7bd:
    movss xmm3, dword ptr [ecx]
L4ec7c1:
    andps xmm3, xmm0
L4ec7c4:
    comiss xmm3, xmm1
L4ec7c7:
    jb short L4ec7e4
L4ec7c9:
    mov ebx, dword ptr [ebp - 06ch]
L4ec7cc:
    movss dword ptr [eax - 8], xmm2
L4ec7d1:
    fld dword ptr [ecx - 4]
L4ec7d4:
    fstp dword ptr [eax - 4]
L4ec7d7:
    inc esi
L4ec7d8:
    fld dword ptr [ecx]
L4ec7da:
    add eax, 0ch
L4ec7dd:
    fstp dword ptr [eax - 0ch]
L4ec7e0:
    mov dword ptr [ebx + esi*4 - 4], edx
L4ec7e4:
    inc edx
L4ec7e5:
    add ecx, 0ch
L4ec7e8:
    cmp edx, edi
L4ec7ea:
    jl short L4ec7a0
L4ec7ec:
    mov edi, dword ptr [ebp - 02ch]
L4ec7ef:
    mov ecx, dword ptr [ebp - 8]
L4ec7f2:
    push edi
L4ec7f3:
    call fn_4dc630
L4ec7f8:
    test esi, esi
L4ec7fa:
    je short L4ec828
L4ec7fc:
    mov ebx, dword ptr [ebp - 8]
L4ec7ff:
    push esi
L4ec800:
    push edi
L4ec801:
    mov ecx, ebx
L4ec803:
    call fn_4dc550
L4ec808:
    mov ecx, dword ptr [ebp - 058h]
L4ec80b:
    push ecx
L4ec80c:
    push 0ah
L4ec80e:
    push esi
L4ec80f:
    push 0
L4ec811:
    push edi
L4ec812:
    mov ecx, ebx
L4ec814:
    call fn_4db930
L4ec819:
    mov edx, dword ptr [ebp - 06ch]
L4ec81c:
    push edx
L4ec81d:
    push esi
L4ec81e:
    push 0
L4ec820:
    push edi
L4ec821:
    mov ecx, ebx
L4ec823:
    call fn_4dc5e0
L4ec828:
    xor edi, edi
L4ec82a:
    mov eax, dword ptr [ebp - 020h]
L4ec82d:
    inc eax
L4ec82e:
    mov dword ptr [ebp - 020h], eax
L4ec831:
    cmp eax, 2
L4ec834:
    jb near ptr L4ec440
L4ec83a:
    mov ecx, dword ptr [ebp - 8]
L4ec83d:
    mov ecx, dword ptr [ecx + 0cch]
L4ec843:
    lea eax, [ebp - 1]
L4ec846:
    push eax
L4ec847:
    mov byte ptr [ebp - 1], 1
L4ec84b:
    call fn_366260
L4ec850:
    mov ebx, dword ptr [ebp - 024h]
L4ec853:
    add dword ptr [ebp - 010h], 01ch
L4ec857:
    dec dword ptr [ebp - 028h]
L4ec85a:
    jne near ptr L4ec3d0
L4ec860:
    mov esi, dword ptr [ebp - 058h]
L4ec863:
    mov edx, dword ptr [ebp - 06ch]
L4ec866:
    cmp dword ptr [ebp - 064h], edi
L4ec869:
    jl short L4ec87e
L4ec86b:
    cmp edx, edi
L4ec86d:
    je short L4ec87e
L4ec86f:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L4ec874:
    mov ecx, dword ptr [eax]
L4ec876:
    mov eax, dword ptr [ecx]
L4ec878:
    push edx
L4ec879:
    mov edx, dword ptr [eax + 014h]
L4ec87c:
    call edx
L4ec87e:
    cmp dword ptr [ebp - 050h], edi
L4ec881:
    jl short L4ec896
L4ec883:
    cmp esi, edi
L4ec885:
    je short L4ec896
L4ec887:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L4ec88c:
    mov ecx, dword ptr [eax]
L4ec88e:
    mov edx, dword ptr [ecx]
L4ec890:
    mov eax, dword ptr [edx + 014h]
L4ec893:
    push esi
L4ec894:
    call eax
L4ec896:
    lea ecx, [ebp - 080h]
L4ec899:
    call fn_9ad590
L4ec89e:
    cmp dword ptr [ebp - 078h], edi
L4ec8a1:
    jl short L4ec8ba
L4ec8a3:
    mov eax, dword ptr [ebp - 080h]
L4ec8a6:
    cmp eax, edi
L4ec8a8:
    je short L4ec8ba
L4ec8aa:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L4ec8b0:
    mov ecx, dword ptr [ecx]
L4ec8b2:
    mov edx, dword ptr [ecx]
L4ec8b4:
    push eax
L4ec8b5:
    mov eax, dword ptr [edx + 014h]
L4ec8b8:
    call eax
L4ec8ba:
    pop edi
L4ec8bb:
    pop esi
L4ec8bc:
    pop ebx
L4ec8bd:
    mov esp, ebp
L4ec8bf:
    pop ebp
L4ec8c0:
    ret 
mesh_correct_positions ENDP
END
