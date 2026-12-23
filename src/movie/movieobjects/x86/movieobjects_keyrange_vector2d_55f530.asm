.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_1a7400:NEAR
EXTERN fn_267dd0:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN bulk_vec2:NEAR
EXTERN find_key_range:NEAR
EXTERN fn_5278d0:NEAR
EXTERN fn_974fe0:NEAR
.code
PUBLIC keyrange_vector2d
keyrange_vector2d PROC
L55f530:
    push ebp
L55f531:
    mov ebp, esp
L55f533:
    push ecx
L55f534:
    push ebx
L55f535:
    push esi
L55f536:
    mov esi, dword ptr [ebp + 010h]
L55f539:
    xor eax, eax
L55f53b:
    push edi
L55f53c:
    mov edi, dword ptr [ebp + 014h]
L55f53f:
    mov dword ptr [esi + 0ch], eax
L55f542:
    mov ebx, ecx
L55f544:
    mov dword ptr [edi + 0ch], eax
L55f547:
    cmp dword ptr [ebx + 074h], eax
L55f54a:
    je near ptr L55f735
L55f550:
    mov edx, dword ptr [ebp + 0ch]
L55f553:
    lea eax, [ebp + 010h]
L55f556:
    push eax
L55f557:
    mov eax, dword ptr [ebp + 8]
L55f55a:
    lea ecx, [ebp - 4]
L55f55d:
    push ecx
L55f55e:
    push edx
L55f55f:
    push eax
L55f560:
    mov ecx, ebx
L55f562:
    call find_key_range
L55f567:
    cmp byte ptr [ebp + 018h], 0
L55f56b:
    je near ptr L55f5f2
L55f571:
    mov eax, dword ptr [ebp + 8]
L55f574:
    cmp eax, 080000001h
L55f579:
    je short L55f5f2
L55f57b:
    cmp dword ptr [ebp + 010h], 0
L55f57f:
    je short L55f58c
L55f581:
    mov ecx, dword ptr [ebx + 068h]
L55f584:
    mov edx, dword ptr [ebp - 4]
L55f587:
    cmp eax, dword ptr [ecx + edx*4]
L55f58a:
    jge short L55f5f2
L55f58c:
    push eax
L55f58d:
    mov ecx, ebx
L55f58f:
    call fn_5278d0
L55f594:
    push eax
L55f595:
    mov eax, dword ptr [edi + 0ch]
L55f598:
    push eax
L55f599:
    mov ecx, edi
L55f59b:
    call fn_1a7400
L55f5a0:
    mov edi, dword ptr [esi + 0ch]
L55f5a3:
    mov eax, dword ptr [esi + 4]
L55f5a6:
    lea ecx, [edi + 1]
L55f5a9:
    cmp ecx, eax
L55f5ab:
    jle short L55f5ba
L55f5ad:
    mov edx, edi
L55f5af:
    sub edx, eax
L55f5b1:
    inc edx
L55f5b2:
    push edx
L55f5b3:
    mov ecx, esi
L55f5b5:
    call fn_2bdbd0
L55f5ba:
    inc dword ptr [esi + 0ch]
L55f5bd:
    mov eax, dword ptr [esi + 0ch]
L55f5c0:
    mov ecx, dword ptr [esi]
L55f5c2:
    sub eax, edi
L55f5c4:
    dec eax
L55f5c5:
    mov dword ptr [esi + 010h], ecx
L55f5c8:
    test eax, eax
L55f5ca:
    jle short L55f5e1
L55f5cc:
    add eax, eax
L55f5ce:
    add eax, eax
L55f5d0:
    lea ecx, [ecx + edi*4]
L55f5d3:
    push eax
L55f5d4:
    push ecx
L55f5d5:
    add ecx, 4
L55f5d8:
    push ecx
L55f5d9:
    call fn_974fe0
L55f5de:
    add esp, 0ch
L55f5e1:
    mov ecx, dword ptr [esi]
L55f5e3:
    lea edi, [ecx + edi*4]
L55f5e6:
    test edi, edi
L55f5e8:
    je short L55f5ef
L55f5ea:
    mov edx, dword ptr [ebp + 8]
L55f5ed:
    mov dword ptr [edi], edx
L55f5ef:
    mov edi, dword ptr [ebp + 014h]
L55f5f2:
    mov eax, dword ptr [ebx + 098h]
L55f5f8:
    mov ecx, dword ptr [ebp - 4]
L55f5fb:
    lea edx, [eax + ecx*8]
L55f5fe:
    mov eax, dword ptr [ebp + 010h]
L55f601:
    mov ecx, dword ptr [edi + 0ch]
L55f604:
    push edx
L55f605:
    push eax
L55f606:
    push ecx
L55f607:
    mov ecx, edi
L55f609:
    call bulk_vec2
L55f60e:
    mov edx, dword ptr [ebx + 068h]
L55f611:
    mov eax, dword ptr [ebp - 4]
L55f614:
    lea ecx, [edx + eax*4]
L55f617:
    mov edx, dword ptr [ebp + 010h]
L55f61a:
    mov eax, dword ptr [esi + 0ch]
L55f61d:
    push ecx
L55f61e:
    push edx
L55f61f:
    push eax
L55f620:
    mov ecx, esi
L55f622:
    call fn_267dd0
L55f627:
    cmp byte ptr [ebp + 018h], 0
L55f62b:
    je near ptr L55f735
L55f631:
    mov eax, dword ptr [ebp + 0ch]
L55f634:
    cmp eax, 07fffffffh
L55f639:
    je short L55f6b9
L55f63b:
    mov ecx, dword ptr [ebp + 010h]
L55f63e:
    test ecx, ecx
L55f640:
    je short L55f650
L55f642:
    mov edx, dword ptr [ebp - 4]
L55f645:
    add edx, ecx
L55f647:
    mov ecx, dword ptr [ebx + 068h]
L55f64a:
    cmp eax, dword ptr [ecx + edx*4 - 4]
L55f64e:
    jle short L55f6b9
L55f650:
    push eax
L55f651:
    mov ecx, ebx
L55f653:
    call fn_5278d0
L55f658:
    mov edx, dword ptr [edi + 0ch]
L55f65b:
    push eax
L55f65c:
    push edx
L55f65d:
    mov ecx, edi
L55f65f:
    call fn_1a7400
L55f664:
    mov edi, dword ptr [esi + 0ch]
L55f667:
    mov eax, dword ptr [esi + 4]
L55f66a:
    lea ecx, [edi + 1]
L55f66d:
    cmp ecx, eax
L55f66f:
    jle short L55f67e
L55f671:
    mov edx, edi
L55f673:
    sub edx, eax
L55f675:
    inc edx
L55f676:
    push edx
L55f677:
    mov ecx, esi
L55f679:
    call fn_2bdbd0
L55f67e:
    inc dword ptr [esi + 0ch]
L55f681:
    mov eax, dword ptr [esi + 0ch]
L55f684:
    mov ecx, dword ptr [esi]
L55f686:
    sub eax, edi
L55f688:
    dec eax
L55f689:
    mov dword ptr [esi + 010h], ecx
L55f68c:
    test eax, eax
L55f68e:
    jle short L55f6a5
L55f690:
    add eax, eax
L55f692:
    add eax, eax
L55f694:
    lea ecx, [ecx + edi*4]
L55f697:
    push eax
L55f698:
    push ecx
L55f699:
    add ecx, 4
L55f69c:
    push ecx
L55f69d:
    call fn_974fe0
L55f6a2:
    add esp, 0ch
L55f6a5:
    mov ecx, dword ptr [esi]
L55f6a7:
    lea edi, [ecx + edi*4]
L55f6aa:
    test edi, edi
L55f6ac:
    je short L55f6b3
L55f6ae:
    mov edx, dword ptr [ebp + 0ch]
L55f6b1:
    mov dword ptr [edi], edx
L55f6b3:
    mov edi, dword ptr [ebp + 014h]
L55f6b6:
    mov eax, dword ptr [ebp + 0ch]
L55f6b9:
    cmp dword ptr [ebp + 010h], 0
L55f6bd:
    jne short L55f735
L55f6bf:
    cmp dword ptr [ebp + 8], 080000001h
L55f6c6:
    jne short L55f735
L55f6c8:
    cmp eax, 07fffffffh
L55f6cd:
    jne short L55f735
L55f6cf:
    xor eax, eax
L55f6d1:
    push eax
L55f6d2:
    mov ecx, ebx
L55f6d4:
    call fn_5278d0
L55f6d9:
    push eax
L55f6da:
    mov eax, dword ptr [edi + 0ch]
L55f6dd:
    push eax
L55f6de:
    mov ecx, edi
L55f6e0:
    call fn_1a7400
L55f6e5:
    mov edi, dword ptr [esi + 0ch]
L55f6e8:
    mov eax, dword ptr [esi + 4]
L55f6eb:
    lea ecx, [edi + 1]
L55f6ee:
    cmp ecx, eax
L55f6f0:
    jle short L55f6ff
L55f6f2:
    mov edx, edi
L55f6f4:
    sub edx, eax
L55f6f6:
    inc edx
L55f6f7:
    push edx
L55f6f8:
    mov ecx, esi
L55f6fa:
    call fn_2bdbd0
L55f6ff:
    inc dword ptr [esi + 0ch]
L55f702:
    mov eax, dword ptr [esi + 0ch]
L55f705:
    mov ecx, dword ptr [esi]
L55f707:
    sub eax, edi
L55f709:
    dec eax
L55f70a:
    mov dword ptr [esi + 010h], ecx
L55f70d:
    test eax, eax
L55f70f:
    jle short L55f726
L55f711:
    add eax, eax
L55f713:
    add eax, eax
L55f715:
    lea ecx, [ecx + edi*4]
L55f718:
    push eax
L55f719:
    push ecx
L55f71a:
    add ecx, 4
L55f71d:
    push ecx
L55f71e:
    call fn_974fe0
L55f723:
    add esp, 0ch
L55f726:
    mov ecx, dword ptr [esi]
L55f728:
    lea edi, [ecx + edi*4]
L55f72b:
    test edi, edi
L55f72d:
    je short L55f735
L55f72f:
    mov dword ptr [edi], 0
L55f735:
    pop edi
L55f736:
    pop esi
L55f737:
    pop ebx
L55f738:
    mov esp, ebp
L55f73a:
    pop ebp
L55f73b:
    ret 014h
keyrange_vector2d ENDP
END
