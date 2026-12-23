.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_8c0e0:NEAR
EXTERN fn_366370:NEAR
EXTERN fn_4d31c0:NEAR
EXTERN fn_97adb0:NEAR
EXTERN ref_e9a51c:DWORD
EXTERN ref_eb195c:DWORD
EXTERN ref_eb30fc:DWORD
.code
PUBLIC clip_bake_time
clip_bake_time PROC
L4c0410:
    push ebp
L4c0411:
    mov ebp, esp
L4c0413:
    sub esp, 030h
L4c0416:
    push ebx
L4c0417:
    push esi
L4c0418:
    push edi
L4c0419:
    mov edi, ecx
L4c041b:
    mov ecx, dword ptr [ref_e9a51c]
L4c0421:
    mov eax, dword ptr [ecx]
L4c0423:
    mov edx, dword ptr [edi + 078h]
L4c0426:
    mov eax, dword ptr [eax + 048h]
L4c0429:
    push edx
L4c042a:
    mov dword ptr [ebp - 8], edi
L4c042d:
    call eax
L4c042f:
    xor ebx, ebx
L4c0431:
    cmp eax, ebx
L4c0433:
    je short L4c043c
L4c0435:
    movss xmm0, dword ptr [eax + 074h]
L4c043a:
    jmp short L4c043f
L4c043c:
    xorps xmm0, xmm0
L4c043f:
    mov ecx, dword ptr [ref_e9a51c]
L4c0445:
    mov edx, dword ptr [ecx]
L4c0447:
    mov eax, dword ptr [edi + 078h]
L4c044a:
    mov edx, dword ptr [edx + 048h]
L4c044d:
    push eax
L4c044e:
    movss dword ptr [ebp - 0ch], xmm0
L4c0453:
    call edx
L4c0455:
    cmp eax, ebx
L4c0457:
    je short L4c0461
L4c0459:
    mov eax, dword ptr [eax + 06ch]
L4c045c:
    mov dword ptr [ebp - 014h], eax
L4c045f:
    jmp short L4c0464
L4c0461:
    mov dword ptr [ebp - 014h], ebx
L4c0464:
    movss xmm0, dword ptr [ebp - 0ch]
L4c0469:
    push ecx
L4c046a:
    lea eax, [ebp - 014h]
L4c046d:
    mov eax, dword ptr [eax]
L4c046f:
    sub eax, dword ptr [ebp + 8]
L4c0472:
    lea ecx, [ebp - 030h]
L4c0475:
    movss dword ptr [esp], xmm0
L4c047a:
    push ecx
L4c047b:
    lea ecx, [ebp - 4]
L4c047e:
    mov dword ptr [ebp - 4], eax
L4c0481:
    call fn_97adb0
L4c0486:
    mov eax, dword ptr [edi + 068h]
L4c0489:
    mov dword ptr [ebp - 030h], eax
L4c048c:
    mov dword ptr [ebp - 014h], ebx
L4c048f:
    cmp eax, ebx
L4c0491:
    jle near ptr L4c05e9
L4c0497:
    test ebx, ebx
L4c0499:
    js near ptr L4c05dc
L4c049f:
    cmp ebx, dword ptr [edi + 068h]
L4c04a2:
    jge near ptr L4c05dc
L4c04a8:
    mov edx, dword ptr [edi + 05ch]
L4c04ab:
    mov eax, dword ptr [edx + ebx*4]
L4c04ae:
    mov ecx, dword ptr [ref_e9a51c]
L4c04b4:
    mov edx, dword ptr [ecx]
L4c04b6:
    push eax
L4c04b7:
    mov eax, dword ptr [edx + 048h]
L4c04ba:
    call eax
L4c04bc:
    mov esi, eax
L4c04be:
    mov dword ptr [ebp - 028h], esi
L4c04c1:
    test esi, esi
L4c04c3:
    je near ptr L4c05dc
L4c04c9:
    push ecx
L4c04ca:
    mov ecx, dword ptr [ref_eb30fc]
L4c04d0:
    mov eax, esp
L4c04d2:
    mov dword ptr [eax], ecx
L4c04d4:
    mov edx, dword ptr [esi]
L4c04d6:
    mov eax, dword ptr [edx + 010h]
L4c04d9:
    mov ecx, esi
L4c04db:
    call eax
L4c04dd:
    test al, al
L4c04df:
    je near ptr L4c05dc
L4c04e5:
    mov eax, dword ptr [esi + 068h]
L4c04e8:
    xor edi, edi
L4c04ea:
    mov dword ptr [ebp - 02ch], eax
L4c04ed:
    mov dword ptr [ebp - 010h], edi
L4c04f0:
    test eax, eax
L4c04f2:
    jle near ptr L4c05d9
L4c04f8:
    test edi, edi
L4c04fa:
    js near ptr L4c05c9
L4c0500:
    cmp edi, dword ptr [esi + 068h]
L4c0503:
    jge near ptr L4c05c9
L4c0509:
    mov ecx, dword ptr [esi + 05ch]
L4c050c:
    mov eax, dword ptr [ecx + edi*4]
L4c050f:
    mov ecx, dword ptr [ref_e9a51c]
L4c0515:
    mov edx, dword ptr [ecx]
L4c0517:
    push eax
L4c0518:
    mov eax, dword ptr [edx + 048h]
L4c051b:
    call eax
L4c051d:
    mov ebx, eax
L4c051f:
    test ebx, ebx
L4c0521:
    je near ptr L4c05c9
L4c0527:
    push ecx
L4c0528:
    mov ecx, dword ptr [ref_eb195c]
L4c052e:
    mov eax, esp
L4c0530:
    mov dword ptr [eax], ecx
L4c0532:
    mov edx, dword ptr [ebx]
L4c0534:
    mov eax, dword ptr [edx + 010h]
L4c0537:
    mov ecx, ebx
L4c0539:
    call eax
L4c053b:
    test al, al
L4c053d:
    je near ptr L4c05c9
L4c0543:
    mov ecx, ebx
L4c0545:
    call fn_8c0e0
L4c054a:
    xor ecx, ecx
L4c054c:
    mov dword ptr [ebp - 024h], eax
L4c054f:
    mov dword ptr [ebp - 0ch], ecx
L4c0552:
    test eax, eax
L4c0554:
    jle short L4c05c9
L4c0556:
    push ecx
L4c0557:
    mov ecx, ebx
L4c0559:
    call fn_4d31c0
L4c055e:
    mov esi, eax
L4c0560:
    test esi, esi
L4c0562:
    je short L4c05b7
L4c0564:
    mov ecx, dword ptr [ref_e9a51c]
L4c056a:
    mov edx, dword ptr [ecx]
L4c056c:
    mov eax, dword ptr [esi + 078h]
L4c056f:
    mov edx, dword ptr [edx + 048h]
L4c0572:
    push eax
L4c0573:
    call edx
L4c0575:
    test eax, eax
L4c0577:
    je short L4c0584
L4c0579:
    mov eax, dword ptr [eax + 05ch]
L4c057c:
    mov dword ptr [ebp - 018h], eax
L4c057f:
    lea eax, [ebp - 018h]
L4c0582:
    jmp short L4c058e
L4c0584:
    mov dword ptr [ebp - 01ch], 0
L4c058b:
    lea eax, [ebp - 01ch]
L4c058e:
    mov edi, dword ptr [eax]
L4c0590:
    mov ecx, dword ptr [ref_e9a51c]
L4c0596:
    mov edx, dword ptr [ecx]
L4c0598:
    mov eax, dword ptr [esi + 078h]
L4c059b:
    mov edx, dword ptr [edx + 048h]
L4c059e:
    sub edi, dword ptr [ebp - 4]
L4c05a1:
    push eax
L4c05a2:
    call edx
L4c05a4:
    test eax, eax
L4c05a6:
    je short L4c05b7
L4c05a8:
    lea ecx, [ebp - 020h]
L4c05ab:
    push ecx
L4c05ac:
    mov ecx, dword ptr [eax + 060h]
L4c05af:
    mov dword ptr [ebp - 020h], edi
L4c05b2:
    call fn_366370
L4c05b7:
    mov ecx, dword ptr [ebp - 0ch]
L4c05ba:
    inc ecx
L4c05bb:
    mov dword ptr [ebp - 0ch], ecx
L4c05be:
    cmp ecx, dword ptr [ebp - 024h]
L4c05c1:
    jl short L4c0556
L4c05c3:
    mov esi, dword ptr [ebp - 028h]
L4c05c6:
    mov edi, dword ptr [ebp - 010h]
L4c05c9:
    inc edi
L4c05ca:
    mov dword ptr [ebp - 010h], edi
L4c05cd:
    cmp edi, dword ptr [ebp - 02ch]
L4c05d0:
    jl near ptr L4c04f8
L4c05d6:
    mov ebx, dword ptr [ebp - 014h]
L4c05d9:
    mov edi, dword ptr [ebp - 8]
L4c05dc:
    inc ebx
L4c05dd:
    mov dword ptr [ebp - 014h], ebx
L4c05e0:
    cmp ebx, dword ptr [ebp - 030h]
L4c05e3:
    jl near ptr L4c0497
L4c05e9:
    mov edx, dword ptr [edi]
L4c05eb:
    mov eax, dword ptr [edx + 05ch]
L4c05ee:
    mov ecx, edi
L4c05f0:
    call eax
L4c05f2:
    mov esi, eax
L4c05f4:
    mov dword ptr [ebp - 030h], esi
L4c05f7:
    test esi, esi
L4c05f9:
    je near ptr L4c067e
L4c05ff:
    mov ecx, esi
L4c0601:
    call fn_8c0e0
L4c0606:
    xor ebx, ebx
L4c0608:
    mov dword ptr [ebp - 020h], eax
L4c060b:
    test eax, eax
L4c060d:
    jle short L4c067e
L4c060f:
    jmp short L4c0614
L4c0611:
    mov esi, dword ptr [ebp - 030h]
L4c0614:
    push ebx
L4c0615:
    mov ecx, esi
L4c0617:
    call fn_4d31c0
L4c061c:
    mov esi, eax
L4c061e:
    test esi, esi
L4c0620:
    je short L4c0675
L4c0622:
    mov ecx, dword ptr [ref_e9a51c]
L4c0628:
    mov edx, dword ptr [ecx]
L4c062a:
    mov eax, dword ptr [esi + 078h]
L4c062d:
    mov edx, dword ptr [edx + 048h]
L4c0630:
    push eax
L4c0631:
    call edx
L4c0633:
    test eax, eax
L4c0635:
    je short L4c0642
L4c0637:
    mov eax, dword ptr [eax + 05ch]
L4c063a:
    mov dword ptr [ebp - 02ch], eax
L4c063d:
    lea eax, [ebp - 02ch]
L4c0640:
    jmp short L4c064c
L4c0642:
    mov dword ptr [ebp - 028h], 0
L4c0649:
    lea eax, [ebp - 028h]
L4c064c:
    mov edi, dword ptr [eax]
L4c064e:
    mov ecx, dword ptr [ref_e9a51c]
L4c0654:
    mov edx, dword ptr [ecx]
L4c0656:
    mov eax, dword ptr [esi + 078h]
L4c0659:
    mov edx, dword ptr [edx + 048h]
L4c065c:
    sub edi, dword ptr [ebp - 4]
L4c065f:
    push eax
L4c0660:
    call edx
L4c0662:
    test eax, eax
L4c0664:
    je short L4c0675
L4c0666:
    lea ecx, [ebp - 024h]
L4c0669:
    push ecx
L4c066a:
    mov ecx, dword ptr [eax + 060h]
L4c066d:
    mov dword ptr [ebp - 024h], edi
L4c0670:
    call fn_366370
L4c0675:
    inc ebx
L4c0676:
    cmp ebx, dword ptr [ebp - 020h]
L4c0679:
    jl short L4c0611
L4c067b:
    mov edi, dword ptr [ebp - 8]
L4c067e:
    mov ecx, dword ptr [ref_e9a51c]
L4c0684:
    mov edx, dword ptr [ecx]
L4c0686:
    mov eax, dword ptr [edi + 078h]
L4c0689:
    mov edx, dword ptr [edx + 048h]
L4c068c:
    push eax
L4c068d:
    call edx
L4c068f:
    test eax, eax
L4c0691:
    je short L4c06a5
L4c0693:
    mov ecx, dword ptr [ebp + 8]
L4c0696:
    lea edx, [ebp - 030h]
L4c0699:
    mov dword ptr [ebp - 030h], ecx
L4c069c:
    mov ecx, dword ptr [eax + 070h]
L4c069f:
    push edx
L4c06a0:
    call fn_366370
L4c06a5:
    pop edi
L4c06a6:
    pop esi
L4c06a7:
    pop ebx
L4c06a8:
    mov esp, ebp
L4c06aa:
    pop ebp
L4c06ab:
    ret 4
clip_bake_time ENDP
END
