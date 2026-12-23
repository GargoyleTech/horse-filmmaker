.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ext_0 :NEAR
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
EXTERN ext_4 :NEAR
EXTERN ext_5 :NEAR
EXTERN ext_6 :NEAR
.code
PUBLIC float_get_keys_range
float_get_keys_range PROC
L10576380:
    push ebp
L10576381:
    mov ebp, esp
L10576383:
    sub esp, 8
L10576386:
    push ebx
L10576387:
    mov ebx, dword ptr [ebp + 014h]
L1057638A:
    push esi
L1057638B:
    mov esi, dword ptr [ebp + 010h]
L1057638E:
    xor eax, eax
L10576390:
    push edi
L10576391:
    mov dword ptr [esi + 0ch], eax
L10576394:
    mov edi, ecx
L10576396:
    mov dword ptr [ebx + 0ch], eax
L10576399:
    cmp dword ptr [edi + 074h], eax
L1057639C:
    je near ptr L10576591
L105763A2:
    mov edx, dword ptr [ebp + 0ch]
L105763A5:
    lea eax, [ebp + 010h]
L105763A8:
    push eax
L105763A9:
    mov eax, dword ptr [ebp + 8]
L105763AC:
    lea ecx, [ebp - 4]
L105763AF:
    push ecx
L105763B0:
    push edx
L105763B1:
    push eax
L105763B2:
    mov ecx, edi
L105763B4:
    call ext_0
L105763B9:
    cmp byte ptr [ebp + 018h], 0
L105763BD:
    je near ptr L10576448
L105763C3:
    mov eax, dword ptr [ebp + 8]
L105763C6:
    cmp eax, 080000001h
L105763CB:
    je short L10576448
L105763CD:
    cmp dword ptr [ebp + 010h], 0
L105763D1:
    je short L105763DE
L105763D3:
    mov ecx, dword ptr [edi + 068h]
L105763D6:
    mov edx, dword ptr [ebp - 4]
L105763D9:
    cmp eax, dword ptr [ecx + edx*4]
L105763DC:
    jge short L10576448
L105763DE:
    push eax
L105763DF:
    mov ecx, edi
L105763E1:
    call ext_1
L105763E6:
    push eax
L105763E7:
    mov eax, dword ptr [ebx + 0ch]
L105763EA:
    push eax
L105763EB:
    mov ecx, ebx
L105763ED:
    call ext_2
L105763F2:
    mov ecx, dword ptr [esi + 0ch]
L105763F5:
    mov eax, dword ptr [esi + 4]
L105763F8:
    lea edx, [ecx + 1]
L105763FB:
    mov dword ptr [ebp - 8], ecx
L105763FE:
    cmp edx, eax
L10576400:
    jle short L10576410
L10576402:
    sub ecx, eax
L10576404:
    inc ecx
L10576405:
    push ecx
L10576406:
    mov ecx, esi
L10576408:
    call ext_3
L1057640D:
    mov ecx, dword ptr [ebp - 8]
L10576410:
    inc dword ptr [esi + 0ch]
L10576413:
    mov eax, dword ptr [esi + 0ch]
L10576416:
    mov edx, dword ptr [esi]
L10576418:
    sub eax, ecx
L1057641A:
    dec eax
L1057641B:
    mov dword ptr [esi + 010h], edx
L1057641E:
    test eax, eax
L10576420:
    jle short L1057643A
L10576422:
    add eax, eax
L10576424:
    add eax, eax
L10576426:
    lea ecx, [edx + ecx*4]
L10576429:
    push eax
L1057642A:
    push ecx
L1057642B:
    add ecx, 4
L1057642E:
    push ecx
L1057642F:
    call ext_4
L10576434:
    mov ecx, dword ptr [ebp - 8]
L10576437:
    add esp, 0ch
L1057643A:
    mov edx, dword ptr [esi]
L1057643C:
    lea ecx, [edx + ecx*4]
L1057643F:
    test ecx, ecx
L10576441:
    je short L10576448
L10576443:
    mov eax, dword ptr [ebp + 8]
L10576446:
    mov dword ptr [ecx], eax
L10576448:
    mov eax, dword ptr [ebp - 4]
L1057644B:
    mov ecx, dword ptr [edi + 098h]
L10576451:
    mov edx, dword ptr [ebp + 010h]
L10576454:
    add eax, eax
L10576456:
    add eax, eax
L10576458:
    add ecx, eax
L1057645A:
    mov eax, dword ptr [ebx + 0ch]
L1057645D:
    push ecx
L1057645E:
    push edx
L1057645F:
    push eax
L10576460:
    mov ecx, ebx
L10576462:
    call ext_5
L10576467:
    mov eax, dword ptr [ebp - 4]
L1057646A:
    mov ecx, dword ptr [edi + 068h]
L1057646D:
    mov edx, dword ptr [ebp + 010h]
L10576470:
    add eax, eax
L10576472:
    add eax, eax
L10576474:
    add ecx, eax
L10576476:
    mov eax, dword ptr [esi + 0ch]
L10576479:
    push ecx
L1057647A:
    push edx
L1057647B:
    push eax
L1057647C:
    mov ecx, esi
L1057647E:
    call ext_6
L10576483:
    cmp byte ptr [ebp + 018h], 0
L10576487:
    je near ptr L10576591
L1057648D:
    mov eax, dword ptr [ebp + 0ch]
L10576490:
    cmp eax, 07fffffffh
L10576495:
    je short L10576515
L10576497:
    mov ecx, dword ptr [ebp + 010h]
L1057649A:
    test ecx, ecx
L1057649C:
    je short L105764AC
L1057649E:
    mov edx, dword ptr [ebp - 4]
L105764A1:
    add edx, ecx
L105764A3:
    mov ecx, dword ptr [edi + 068h]
L105764A6:
    cmp eax, dword ptr [ecx + edx*4 - 4]
L105764AA:
    jle short L10576515
L105764AC:
    push eax
L105764AD:
    mov ecx, edi
L105764AF:
    call ext_1
L105764B4:
    mov edx, dword ptr [ebx + 0ch]
L105764B7:
    push eax
L105764B8:
    push edx
L105764B9:
    mov ecx, ebx
L105764BB:
    call ext_2
L105764C0:
    mov ebx, dword ptr [esi + 0ch]
L105764C3:
    mov eax, dword ptr [esi + 4]
L105764C6:
    lea ecx, [ebx + 1]
L105764C9:
    cmp ecx, eax
L105764CB:
    jle short L105764DA
L105764CD:
    mov edx, ebx
L105764CF:
    sub edx, eax
L105764D1:
    inc edx
L105764D2:
    push edx
L105764D3:
    mov ecx, esi
L105764D5:
    call ext_3
L105764DA:
    inc dword ptr [esi + 0ch]
L105764DD:
    mov eax, dword ptr [esi + 0ch]
L105764E0:
    mov ecx, dword ptr [esi]
L105764E2:
    sub eax, ebx
L105764E4:
    dec eax
L105764E5:
    mov dword ptr [esi + 010h], ecx
L105764E8:
    test eax, eax
L105764EA:
    jle short L10576501
L105764EC:
    add eax, eax
L105764EE:
    add eax, eax
L105764F0:
    lea ecx, [ecx + ebx*4]
L105764F3:
    push eax
L105764F4:
    push ecx
L105764F5:
    add ecx, 4
L105764F8:
    push ecx
L105764F9:
    call ext_4
L105764FE:
    add esp, 0ch
L10576501:
    mov ecx, dword ptr [esi]
L10576503:
    lea ebx, [ecx + ebx*4]
L10576506:
    test ebx, ebx
L10576508:
    je short L1057650F
L1057650A:
    mov edx, dword ptr [ebp + 0ch]
L1057650D:
    mov dword ptr [ebx], edx
L1057650F:
    mov ebx, dword ptr [ebp + 014h]
L10576512:
    mov eax, dword ptr [ebp + 0ch]
L10576515:
    cmp dword ptr [ebp + 010h], 0
L10576519:
    jne short L10576591
L1057651B:
    cmp dword ptr [ebp + 8], 080000001h
L10576522:
    jne short L10576591
L10576524:
    cmp eax, 07fffffffh
L10576529:
    jne short L10576591
L1057652B:
    xor eax, eax
L1057652D:
    push eax
L1057652E:
    mov ecx, edi
L10576530:
    call ext_1
L10576535:
    push eax
L10576536:
    mov eax, dword ptr [ebx + 0ch]
L10576539:
    push eax
L1057653A:
    mov ecx, ebx
L1057653C:
    call ext_2
L10576541:
    mov edi, dword ptr [esi + 0ch]
L10576544:
    mov eax, dword ptr [esi + 4]
L10576547:
    lea ecx, [edi + 1]
L1057654A:
    cmp ecx, eax
L1057654C:
    jle short L1057655B
L1057654E:
    mov edx, edi
L10576550:
    sub edx, eax
L10576552:
    inc edx
L10576553:
    push edx
L10576554:
    mov ecx, esi
L10576556:
    call ext_3
L1057655B:
    inc dword ptr [esi + 0ch]
L1057655E:
    mov eax, dword ptr [esi + 0ch]
L10576561:
    mov ecx, dword ptr [esi]
L10576563:
    sub eax, edi
L10576565:
    dec eax
L10576566:
    mov dword ptr [esi + 010h], ecx
L10576569:
    test eax, eax
L1057656B:
    jle short L10576582
L1057656D:
    add eax, eax
L1057656F:
    add eax, eax
L10576571:
    lea ecx, [ecx + edi*4]
L10576574:
    push eax
L10576575:
    push ecx
L10576576:
    add ecx, 4
L10576579:
    push ecx
L1057657A:
    call ext_4
L1057657F:
    add esp, 0ch
L10576582:
    mov ecx, dword ptr [esi]
L10576584:
    lea edi, [ecx + edi*4]
L10576587:
    test edi, edi
L10576589:
    je short L10576591
L1057658B:
    mov dword ptr [edi], 0
L10576591:
    pop edi
L10576592:
    pop esi
L10576593:
    pop ebx
L10576594:
    mov esp, ebp
L10576596:
    pop ebp
L10576597:
    ret 014h
float_get_keys_range ENDP
END
