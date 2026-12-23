.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_17ee80:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN fn_36c360:NEAR
EXTERN fn_384460:NEAR
EXTERN fn_38b870:NEAR
EXTERN fn_38bd80:NEAR
EXTERN fn_38cd00:NEAR
EXTERN fn_974fe0:NEAR
EXTERN fn_97a7a0:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN ref_e9a51c:DWORD
.code
PUBLIC copy_reverse_color
copy_reverse_color PROC
L57d590:
    push ebp
L57d591:
    mov ebp, esp
L57d593:
    sub esp, 050h
L57d596:
    push ebx
L57d597:
    xor ebx, ebx
L57d599:
    push esi
L57d59a:
    push edi
L57d59b:
    mov edi, dword ptr [ebp + 8]
L57d59e:
    mov esi, dword ptr [edi + 074h]
L57d5a1:
    push esi
L57d5a2:
    mov dword ptr [ebp - 4], ecx
L57d5a5:
    push ebx
L57d5a6:
    lea ecx, [ebp - 03ch]
L57d5a9:
    mov dword ptr [ebp - 050h], ebx
L57d5ac:
    mov dword ptr [ebp - 04ch], ebx
L57d5af:
    mov dword ptr [ebp - 048h], ebx
L57d5b2:
    mov dword ptr [ebp - 040h], ebx
L57d5b5:
    mov dword ptr [ebp - 03ch], ebx
L57d5b8:
    mov dword ptr [ebp - 038h], ebx
L57d5bb:
    mov dword ptr [ebp - 034h], ebx
L57d5be:
    mov dword ptr [ebp - 02ch], ebx
L57d5c1:
    mov dword ptr [ebp - 028h], ebx
L57d5c4:
    mov dword ptr [ebp - 024h], ebx
L57d5c7:
    mov dword ptr [ebp - 020h], ebx
L57d5ca:
    mov dword ptr [ebp - 01ch], ebx
L57d5cd:
    mov dword ptr [ebp - 018h], ebx
L57d5d0:
    mov dword ptr [ebp - 030h], ebx
L57d5d3:
    call fn_17ee80
L57d5d8:
    push esi
L57d5d9:
    push ebx
L57d5da:
    lea ecx, [ebp - 050h]
L57d5dd:
    mov dword ptr [ebp - 044h], ebx
L57d5e0:
    call fn_36c360
L57d5e5:
    mov eax, dword ptr [edi]
L57d5e7:
    mov edx, dword ptr [eax + 0d0h]
L57d5ed:
    mov ecx, edi
L57d5ef:
    call edx
L57d5f1:
    test al, al
L57d5f3:
    je short L57d62b
L57d5f5:
    xor eax, eax
L57d5f7:
    cmp esi, ebx
L57d5f9:
    jle near ptr L57d69c
L57d5ff:
    mov ecx, dword ptr [ebp - 03ch]
L57d602:
    lea edx, [ecx + esi*4 - 4]
L57d606:
    mov dword ptr [ebp + 8], edx
L57d609:
    db 08dh,0a4h,024h,0,0,0,0 ; alignment nop
L57d610:
    mov ecx, dword ptr [edi + 068h]
L57d613:
    mov edx, dword ptr [ebp + 0ch]
L57d616:
    sub edx, dword ptr [ecx + eax*4]
L57d619:
    mov ecx, dword ptr [ebp + 8]
L57d61c:
    mov dword ptr [ecx], edx
L57d61e:
    inc eax
L57d61f:
    sub ecx, 4
L57d622:
    mov dword ptr [ebp + 8], ecx
L57d625:
    cmp eax, esi
L57d627:
    jl short L57d610
L57d629:
    jmp short L57d69c
L57d62b:
    xor eax, eax
L57d62d:
    cmp esi, ebx
L57d62f:
    jle short L57d664
L57d631:
    mov ebx, dword ptr [ebp - 050h]
L57d634:
    mov edx, dword ptr [ebp - 03ch]
L57d637:
    sub edx, ebx
L57d639:
    lea ecx, [ebx + esi*4 - 4]
L57d63d:
    mov dword ptr [ebp + 8], edx
L57d640:
    mov edx, dword ptr [edi + 068h]
L57d643:
    mov ebx, dword ptr [ebp + 0ch]
L57d646:
    sub ebx, dword ptr [edx + eax*4]
L57d649:
    mov edx, dword ptr [ebp + 8]
L57d64c:
    mov dword ptr [ecx + edx], ebx
L57d64f:
    mov edx, dword ptr [edi + 098h]
L57d655:
    mov edx, dword ptr [edx + eax*4]
L57d658:
    mov dword ptr [ecx], edx
L57d65a:
    inc eax
L57d65b:
    sub ecx, 4
L57d65e:
    cmp eax, esi
L57d660:
    jl short L57d640
L57d662:
    xor ebx, ebx
L57d664:
    push ebx
L57d665:
    push ebx
L57d666:
    lea ecx, [ebp - 014h]
L57d669:
    call fn_97a7a0
L57d66e:
    mov ecx, dword ptr [ebp - 4]
L57d671:
    mov ecx, dword ptr [ecx + 0c0h]
L57d677:
    lea eax, [ebp - 014h]
L57d67a:
    push eax
L57d67b:
    call fn_384460
L57d680:
    cmp dword ptr [ebp - 0ch], ebx
L57d683:
    jl short L57d69c
L57d685:
    mov eax, dword ptr [ebp - 014h]
L57d688:
    cmp eax, ebx
L57d68a:
    je short L57d69c
L57d68c:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L57d692:
    mov ecx, dword ptr [edx]
L57d694:
    mov edx, dword ptr [ecx]
L57d696:
    push eax
L57d697:
    mov eax, dword ptr [edx + 014h]
L57d69a:
    call eax
L57d69c:
    mov eax, dword ptr [edi + 05ch]
L57d69f:
    cmp eax, ebx
L57d6a1:
    je near ptr L57d723
L57d6a7:
    mov ecx, dword ptr [ref_e9a51c]
L57d6ad:
    mov edx, dword ptr [ecx]
L57d6af:
    mov eax, dword ptr [eax + 078h]
L57d6b2:
    mov edx, dword ptr [edx + 048h]
L57d6b5:
    push eax
L57d6b6:
    call edx
L57d6b8:
    test eax, eax
L57d6ba:
    setne al
L57d6bd:
    cmp al, bl
L57d6bf:
    je short L57d723
L57d6c1:
    cmp dword ptr [edi + 08ch], esi
L57d6c7:
    jne short L57d723
L57d6c9:
    mov dword ptr [ebp - 01ch], ebx
L57d6cc:
    cmp esi, ebx
L57d6ce:
    je short L57d702
L57d6d0:
    jle short L57d6db
L57d6d2:
    push esi
L57d6d3:
    lea ecx, [ebp - 028h]
L57d6d6:
    call fn_2bdbd0
L57d6db:
    mov eax, dword ptr [ebp - 01ch]
L57d6de:
    add eax, esi
L57d6e0:
    mov dword ptr [ebp - 01ch], eax
L57d6e3:
    sub eax, esi
L57d6e5:
    cmp eax, ebx
L57d6e7:
    jle short L57d702
L57d6e9:
    cmp esi, ebx
L57d6eb:
    jle short L57d702
L57d6ed:
    add eax, eax
L57d6ef:
    add eax, eax
L57d6f1:
    push eax
L57d6f2:
    mov eax, dword ptr [ebp - 028h]
L57d6f5:
    push eax
L57d6f6:
    lea ecx, [eax + esi*4]
L57d6f9:
    push ecx
L57d6fa:
    call fn_974fe0
L57d6ff:
    add esp, 0ch
L57d702:
    xor eax, eax
L57d704:
    cmp esi, ebx
L57d706:
    jle short L57d723
L57d708:
    mov edx, dword ptr [ebp - 028h]
L57d70b:
    lea ecx, [edx + esi*4 - 4]
L57d70f:
    nop 
L57d710:
    mov edx, dword ptr [edi + 080h]
L57d716:
    mov edx, dword ptr [edx + eax*4]
L57d719:
    mov dword ptr [ecx], edx
L57d71b:
    inc eax
L57d71c:
    sub ecx, 4
L57d71f:
    cmp eax, esi
L57d721:
    jl short L57d710
L57d723:
    mov eax, dword ptr [ebp - 030h]
L57d726:
    mov ecx, dword ptr [ebp - 03ch]
L57d729:
    mov esi, dword ptr [ebp - 4]
L57d72c:
    push eax
L57d72d:
    push ecx
L57d72e:
    lea ecx, [esi + 068h]
L57d731:
    call fn_38cd00
L57d736:
    mov edx, dword ptr [ebp - 044h]
L57d739:
    mov eax, dword ptr [ebp - 050h]
L57d73c:
    push edx
L57d73d:
    push eax
L57d73e:
    lea ecx, [esi + 098h]
L57d744:
    call fn_38bd80
L57d749:
    mov ecx, dword ptr [ebp - 01ch]
L57d74c:
    mov edx, dword ptr [ebp - 028h]
L57d74f:
    push ecx
L57d750:
    push edx
L57d751:
    lea ecx, [esi + 080h]
L57d757:
    call fn_38b870
L57d75c:
    mov eax, dword ptr [edi + 060h]
L57d75f:
    mov dword ptr [esi + 060h], eax
L57d762:
    mov cl, byte ptr [edi + 064h]
L57d765:
    mov byte ptr [esi + 064h], cl
L57d768:
    mov dl, byte ptr [edi + 065h]
L57d76b:
    mov byte ptr [esi + 065h], dl
L57d76e:
    mov eax, dword ptr [edi]
L57d770:
    mov edx, dword ptr [eax + 0d0h]
L57d776:
    mov ecx, edi
L57d778:
    call edx
L57d77a:
    test al, al
L57d77c:
    je short L57d78a
L57d77e:
    mov eax, dword ptr [esi]
L57d780:
    mov edx, dword ptr [eax + 0c8h]
L57d786:
    mov ecx, esi
L57d788:
    call edx
L57d78a:
    cmp dword ptr [ebp - 020h], ebx
L57d78d:
    jl short L57d7a6
L57d78f:
    mov eax, dword ptr [ebp - 028h]
L57d792:
    cmp eax, ebx
L57d794:
    je short L57d7a6
L57d796:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L57d79c:
    mov ecx, dword ptr [ecx]
L57d79e:
    mov edx, dword ptr [ecx]
L57d7a0:
    push eax
L57d7a1:
    mov eax, dword ptr [edx + 014h]
L57d7a4:
    call eax
L57d7a6:
    cmp dword ptr [ebp - 034h], ebx
L57d7a9:
    jl short L57d7c2
L57d7ab:
    mov eax, dword ptr [ebp - 03ch]
L57d7ae:
    cmp eax, ebx
L57d7b0:
    je short L57d7c2
L57d7b2:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L57d7b8:
    mov ecx, dword ptr [ecx]
L57d7ba:
    mov edx, dword ptr [ecx]
L57d7bc:
    push eax
L57d7bd:
    mov eax, dword ptr [edx + 014h]
L57d7c0:
    call eax
L57d7c2:
    cmp dword ptr [ebp - 048h], ebx
L57d7c5:
    jl short L57d7de
L57d7c7:
    mov eax, dword ptr [ebp - 050h]
L57d7ca:
    cmp eax, ebx
L57d7cc:
    je short L57d7de
L57d7ce:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L57d7d4:
    mov ecx, dword ptr [ecx]
L57d7d6:
    mov edx, dword ptr [ecx]
L57d7d8:
    push eax
L57d7d9:
    mov eax, dword ptr [edx + 014h]
L57d7dc:
    call eax
L57d7de:
    pop edi
L57d7df:
    pop esi
L57d7e0:
    pop ebx
L57d7e1:
    mov esp, ebp
L57d7e3:
    pop ebp
L57d7e4:
    ret 8
copy_reverse_color ENDP
END
