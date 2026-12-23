.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN CheckOperator:NEAR
EXTERN InitNew:NEAR
EXTERN InitAttributesSubset:NEAR
EXTERN InitAttributes:NEAR
EXTERN CopyInitial:NEAR
EXTERN ProfileGroup:DWORD
EXTERN ProfileName:DWORD
EXTERN __imp__g_VProfCurrentProfile:DWORD
EXTERN __imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z:DWORD
EXTERN __imp_?ExitScope@CVProfile@@QAEXXZ:DWORD

.code
PUBLIC _IfmInitializeNewParticles
_IfmInitializeNewParticles PROC
loc_5e5610:
    push ebp
loc_5e5611:
    mov ebp, esp
loc_5e5613:
    sub esp, 010h
loc_5e5616:
    push ebx
loc_5e5617:
    push esi
loc_5e5618:
    push edi
loc_5e5619:
    push 4
loc_5e561b:
    push 0
loc_5e561d:
    push OFFSET ProfileGroup
loc_5e5622:
    push 0
loc_5e5624:
    mov esi, ecx
loc_5e5626:
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
loc_5e562c:
    push OFFSET ProfileName
loc_5e5631:
    call dword ptr [__imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z]
loc_5e5637:
    mov edi, dword ptr [esi + 0f0h]
loc_5e563d:
    mov eax, dword ptr [ebp + 010h]
loc_5e5640:
    or edi, dword ptr [esi + 0ech]
loc_5e5646:
    mov ecx, dword ptr [esi + 060h]
loc_5e5649:
    not eax
loc_5e564b:
    and edi, eax
loc_5e564d:
    mov eax, dword ptr [ecx + 045ch]
loc_5e5653:
    mov dword ptr [ebp - 8], eax
loc_5e5656:
    mov dword ptr [ebp + 010h], 0
loc_5e565d:
    test eax, eax
loc_5e565f:
    jle near ptr loc_5e5766
loc_5e5665:
    jmp short loc_5e5670
loc_5e5667:
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment nop
loc_5e566e:
    mov edi, edi
loc_5e5670:
    mov edx, dword ptr [esi + 060h]
loc_5e5673:
    mov eax, dword ptr [edx + 0450h]
loc_5e5679:
    mov ecx, dword ptr [ebp + 010h]
loc_5e567c:
    mov ebx, dword ptr [eax + ecx*4]
loc_5e567f:
    mov edx, dword ptr [ebx]
loc_5e5681:
    mov eax, dword ptr [edx + 0ch]
loc_5e5684:
    mov ecx, ebx
loc_5e5686:
    call eax
loc_5e5688:
    cmp byte ptr [ebp + 014h], 0
loc_5e568c:
    mov dword ptr [ebp - 010h], eax
loc_5e568f:
    jne short loc_5e56a7
loc_5e5691:
    push 0
loc_5e5693:
    lea ecx, [ebp - 0ch]
loc_5e5696:
    push ecx
loc_5e5697:
    push ebx
loc_5e5698:
    mov ecx, esi
loc_5e569a:
    call CheckOperator
loc_5e569f:
    test al, al
loc_5e56a1:
    je near ptr loc_5e5753
loc_5e56a7:
    test dword ptr [ebp - 010h], edi
loc_5e56aa:
    je near ptr loc_5e5753
loc_5e56b0:
    mov edx, dword ptr [ebx]
loc_5e56b2:
    mov eax, dword ptr [edx + 074h]
loc_5e56b5:
    mov ecx, ebx
loc_5e56b7:
    call eax
loc_5e56b9:
    test al, al
loc_5e56bb:
    jne near ptr loc_5e5753
loc_5e56c1:
    mov edx, dword ptr [ebx]
loc_5e56c3:
    mov eax, dword ptr [ebp + 014h]
loc_5e56c6:
    mov edx, dword ptr [edx + 044h]
loc_5e56c9:
    push eax
loc_5e56ca:
    mov ecx, ebx
loc_5e56cc:
    call edx
loc_5e56ce:
    test al, al
loc_5e56d0:
    je near ptr loc_5e5753
loc_5e56d6:
    mov eax, dword ptr [esi + 060h]
loc_5e56d9:
    mov ecx, dword ptr [eax + 04dch]
loc_5e56df:
    mov edx, dword ptr [ebp + 010h]
loc_5e56e2:
    mov eax, dword ptr [ecx + edx*4]
loc_5e56e5:
    add eax, dword ptr [esi + 084h]
loc_5e56eb:
    test byte ptr [esi + 0354h], 1
loc_5e56f2:
    mov dword ptr [ebp - 0ch], eax
loc_5e56f5:
    je short loc_5e573a
loc_5e56f7:
    mov eax, dword ptr [ebx]
loc_5e56f9:
    mov edx, dword ptr [eax + 078h]
loc_5e56fc:
    mov ecx, ebx
loc_5e56fe:
    call edx
loc_5e5700:
    test al, al
loc_5e5702:
    jne short loc_5e5737
loc_5e5704:
    cmp dword ptr [ebp + 0ch], 0
loc_5e5708:
    mov dword ptr [ebp - 4], 0
loc_5e570f:
    jle short loc_5e574c
loc_5e5711:
    mov ecx, dword ptr [ebp - 0ch]
loc_5e5714:
    mov eax, dword ptr [ebx]
loc_5e5716:
    mov edx, dword ptr [eax + 07ch]
loc_5e5719:
    push ecx
loc_5e571a:
    mov ecx, dword ptr [ebp - 4]
loc_5e571d:
    add ecx, dword ptr [ebp + 8]
loc_5e5720:
    push edi
loc_5e5721:
    push 1
loc_5e5723:
    push ecx
loc_5e5724:
    push esi
loc_5e5725:
    mov ecx, ebx
loc_5e5727:
    call edx
loc_5e5729:
    mov eax, dword ptr [ebp - 4]
loc_5e572c:
    inc eax
loc_5e572d:
    mov dword ptr [ebp - 4], eax
loc_5e5730:
    cmp eax, dword ptr [ebp + 0ch]
loc_5e5733:
    jl short loc_5e5711
loc_5e5735:
    jmp short loc_5e574c
loc_5e5737:
    mov eax, dword ptr [ebp - 0ch]
loc_5e573a:
    mov ecx, dword ptr [ebp + 8]
loc_5e573d:
    push eax
loc_5e573e:
    mov eax, dword ptr [ebp + 0ch]
loc_5e5741:
    push edi
loc_5e5742:
    push eax
loc_5e5743:
    push ecx
loc_5e5744:
    push esi
loc_5e5745:
    mov ecx, ebx
loc_5e5747:
    call InitNew
loc_5e574c:
    mov eax, dword ptr [ebp - 010h]
loc_5e574f:
    not eax
loc_5e5751:
    and edi, eax
loc_5e5753:
    mov eax, dword ptr [ebp + 010h]
loc_5e5756:
    inc eax
loc_5e5757:
    mov dword ptr [ebp + 010h], eax
loc_5e575a:
    cmp eax, dword ptr [ebp - 8]
loc_5e575d:
    jl near ptr loc_5e5670
loc_5e5763:
    mov eax, dword ptr [ebp - 8]
loc_5e5766:
    xor ebx, ebx
loc_5e5768:
    mov dword ptr [ebp + 010h], ebx
loc_5e576b:
    test eax, eax
loc_5e576d:
    jle near ptr loc_5e5889
loc_5e5773:
    jmp short loc_5e5783
loc_5e5775:
    jmp short loc_5e5780
loc_5e5777:
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment nop
loc_5e577e:
    mov edi, edi
loc_5e5780:
    mov ebx, dword ptr [ebp + 010h]
loc_5e5783:
    mov edx, dword ptr [esi + 060h]
loc_5e5786:
    mov eax, dword ptr [edx + 0450h]
loc_5e578c:
    mov ecx, dword ptr [eax + ebx*4]
loc_5e578f:
    mov edx, dword ptr [ecx]
loc_5e5791:
    mov eax, dword ptr [edx + 0ch]
loc_5e5794:
    call eax
loc_5e5796:
    mov ecx, dword ptr [esi + 060h]
loc_5e5799:
    mov edx, dword ptr [ecx + 0450h]
loc_5e579f:
    mov ebx, dword ptr [edx + ebx*4]
loc_5e57a2:
    mov dword ptr [ebp - 0ch], eax
loc_5e57a5:
    mov eax, dword ptr [ebx]
loc_5e57a7:
    mov edx, dword ptr [eax + 074h]
loc_5e57aa:
    mov ecx, ebx
loc_5e57ac:
    call edx
loc_5e57ae:
    test al, al
loc_5e57b0:
    je near ptr loc_5e5879
loc_5e57b6:
    cmp byte ptr [ebp + 014h], 0
loc_5e57ba:
    jne short loc_5e57d2
loc_5e57bc:
    push 0
loc_5e57be:
    lea eax, [ebp - 010h]
loc_5e57c1:
    push eax
loc_5e57c2:
    push ebx
loc_5e57c3:
    mov ecx, esi
loc_5e57c5:
    call CheckOperator
loc_5e57ca:
    test al, al
loc_5e57cc:
    je near ptr loc_5e5879
loc_5e57d2:
    mov edx, dword ptr [ebx]
loc_5e57d4:
    mov eax, dword ptr [ebp + 014h]
loc_5e57d7:
    mov edx, dword ptr [edx + 044h]
loc_5e57da:
    push eax
loc_5e57db:
    mov ecx, ebx
loc_5e57dd:
    call edx
loc_5e57df:
    test al, al
loc_5e57e1:
    je near ptr loc_5e5879
loc_5e57e7:
    mov eax, dword ptr [ebp - 0ch]
loc_5e57ea:
    mov ecx, dword ptr [ebp + 0ch]
loc_5e57ed:
    mov edx, dword ptr [ebp + 8]
loc_5e57f0:
    and eax, edi
loc_5e57f2:
    push eax
loc_5e57f3:
    push ecx
loc_5e57f4:
    push edx
loc_5e57f5:
    mov ecx, esi
loc_5e57f7:
    call InitAttributesSubset
loc_5e57fc:
    mov eax, dword ptr [esi + 060h]
loc_5e57ff:
    mov ecx, dword ptr [eax + 04dch]
loc_5e5805:
    mov edx, dword ptr [ebp + 010h]
loc_5e5808:
    mov eax, dword ptr [ecx + edx*4]
loc_5e580b:
    add eax, dword ptr [esi + 084h]
loc_5e5811:
    test byte ptr [esi + 0354h], 1
loc_5e5818:
    mov dword ptr [ebp - 010h], eax
loc_5e581b:
    je short loc_5e5860
loc_5e581d:
    mov eax, dword ptr [ebx]
loc_5e581f:
    mov edx, dword ptr [eax + 078h]
loc_5e5822:
    mov ecx, ebx
loc_5e5824:
    call edx
loc_5e5826:
    test al, al
loc_5e5828:
    jne short loc_5e585d
loc_5e582a:
    cmp dword ptr [ebp + 0ch], 0
loc_5e582e:
    mov dword ptr [ebp - 4], 0
loc_5e5835:
    jle short loc_5e5872
loc_5e5837:
    mov ecx, dword ptr [ebp - 010h]
loc_5e583a:
    mov eax, dword ptr [ebx]
loc_5e583c:
    mov edx, dword ptr [eax + 07ch]
loc_5e583f:
    push ecx
loc_5e5840:
    mov ecx, dword ptr [ebp - 4]
loc_5e5843:
    add ecx, dword ptr [ebp + 8]
loc_5e5846:
    push edi
loc_5e5847:
    push 1
loc_5e5849:
    push ecx
loc_5e584a:
    push esi
loc_5e584b:
    mov ecx, ebx
loc_5e584d:
    call edx
loc_5e584f:
    mov eax, dword ptr [ebp - 4]
loc_5e5852:
    inc eax
loc_5e5853:
    mov dword ptr [ebp - 4], eax
loc_5e5856:
    cmp eax, dword ptr [ebp + 0ch]
loc_5e5859:
    jl short loc_5e5837
loc_5e585b:
    jmp short loc_5e5872
loc_5e585d:
    mov eax, dword ptr [ebp - 010h]
loc_5e5860:
    mov ecx, dword ptr [ebp + 8]
loc_5e5863:
    push eax
loc_5e5864:
    mov eax, dword ptr [ebp + 0ch]
loc_5e5867:
    push edi
loc_5e5868:
    push eax
loc_5e5869:
    push ecx
loc_5e586a:
    push esi
loc_5e586b:
    mov ecx, ebx
loc_5e586d:
    call InitNew
loc_5e5872:
    mov eax, dword ptr [ebp - 0ch]
loc_5e5875:
    not eax
loc_5e5877:
    and edi, eax
loc_5e5879:
    mov eax, dword ptr [ebp + 010h]
loc_5e587c:
    inc eax
loc_5e587d:
    mov dword ptr [ebp + 010h], eax
loc_5e5880:
    cmp eax, dword ptr [ebp - 8]
loc_5e5883:
    jl near ptr loc_5e5780
loc_5e5889:
    mov edx, dword ptr [esi + 060h]
loc_5e588c:
    mov eax, dword ptr [edx + 0434h]
loc_5e5892:
    mov dword ptr [ebp + 010h], eax
loc_5e5895:
    mov dword ptr [ebp + 014h], 0
loc_5e589c:
    test eax, eax
loc_5e589e:
    jle short loc_5e58da
loc_5e58a0:
    mov eax, dword ptr [esi + 060h]
loc_5e58a3:
    mov ecx, dword ptr [eax + 0428h]
loc_5e58a9:
    mov edx, dword ptr [ebp + 014h]
loc_5e58ac:
    mov ecx, dword ptr [ecx + edx*4]
loc_5e58af:
    mov eax, dword ptr [ecx]
loc_5e58b1:
    mov edx, dword ptr [eax + 024h]
loc_5e58b4:
    call edx
loc_5e58b6:
    mov ecx, dword ptr [ebp + 0ch]
loc_5e58b9:
    mov edx, dword ptr [ebp + 8]
loc_5e58bc:
    mov ebx, eax
loc_5e58be:
    and eax, edi
loc_5e58c0:
    push eax
loc_5e58c1:
    push ecx
loc_5e58c2:
    push edx
loc_5e58c3:
    mov ecx, esi
loc_5e58c5:
    call InitAttributesSubset
loc_5e58ca:
    mov eax, dword ptr [ebp + 014h]
loc_5e58cd:
    not ebx
loc_5e58cf:
    inc eax
loc_5e58d0:
    and edi, ebx
loc_5e58d2:
    mov dword ptr [ebp + 014h], eax
loc_5e58d5:
    cmp eax, dword ptr [ebp + 010h]
loc_5e58d8:
    jl short loc_5e58a0
loc_5e58da:
    mov ebx, dword ptr [ebp + 8]
loc_5e58dd:
    push edi
loc_5e58de:
    mov edi, dword ptr [ebp + 0ch]
loc_5e58e1:
    push edi
loc_5e58e2:
    push ebx
loc_5e58e3:
    mov ecx, esi
loc_5e58e5:
    call InitAttributes
loc_5e58ea:
    push edi
loc_5e58eb:
    push ebx
loc_5e58ec:
    call CopyInitial
loc_5e58f1:
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
loc_5e58f7:
    call dword ptr [__imp_?ExitScope@CVProfile@@QAEXXZ]
loc_5e58fd:
    pop edi
loc_5e58fe:
    pop esi
loc_5e58ff:
    pop ebx
loc_5e5900:
    mov esp, ebp
loc_5e5902:
    pop ebp
loc_5e5903:
    ret 010h
_IfmInitializeNewParticles ENDP
END
