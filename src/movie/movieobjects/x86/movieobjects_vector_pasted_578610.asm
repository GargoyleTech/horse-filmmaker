.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_213e30:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN helper_time_splice:NEAR
EXTERN helper_vector_splice:NEAR
EXTERN helper_vector_resample:NEAR
EXTERN fn_5166e0:NEAR
EXTERN fn_54f560:NEAR
EXTERN fn_974fe0:NEAR
EXTERN fn_97b780:NEAR
EXTERN fn_a38ec0:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN ref_a8a56c:DWORD
.code
PUBLIC vector_pasted
vector_pasted PROC
L578610:
    push ebp
L578611:
    mov ebp, esp
L578613:
    sub esp, 088h
L578619:
    push esi
L57861a:
    mov esi, ecx
L57861c:
    mov eax, dword ptr [esi + 074h]
L57861f:
    push edi
L578620:
    xor edi, edi
L578622:
    mov dword ptr [ebp - 8], esi
L578625:
    mov dword ptr [ebp - 070h], eax
L578628:
    cmp eax, edi
L57862a:
    je near ptr L57894b
L578630:
    mov eax, dword ptr [ebp + 0ch]
L578633:
    push ebx
L578634:
    mov ebx, dword ptr [eax + 0ch]
L578637:
    cmp ebx, edi
L578639:
    je near ptr L57894a
L57863f:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L578645:
    mov ecx, dword ptr [ecx]
L578647:
    mov edx, dword ptr [ecx]
L578649:
    mov edx, dword ptr [edx + 4]
L57864c:
    lea eax, [ebx*4]
L578653:
    push eax
L578654:
    mov dword ptr [ebp - 030h], ebx
L578657:
    mov dword ptr [ebp - 02ch], edi
L57865a:
    call edx
L57865c:
    mov dword ptr [ebp - 034h], eax
L57865f:
    mov dword ptr [ebp - 024h], eax
L578662:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L578667:
    mov ecx, dword ptr [eax]
L578669:
    mov edx, dword ptr [ecx]
L57866b:
    mov edx, dword ptr [edx + 4]
L57866e:
    lea eax, [ebx + ebx*2]
L578671:
    add eax, eax
L578673:
    add eax, eax
L578675:
    push eax
L578676:
    mov dword ptr [ebp - 028h], edi
L578679:
    mov dword ptr [ebp - 068h], ebx
L57867c:
    mov dword ptr [ebp - 064h], edi
L57867f:
    call edx
L578681:
    mov dword ptr [ebp - 06ch], eax
L578684:
    mov dword ptr [ebp - 05ch], eax
L578687:
    mov eax, dword ptr [ebp + 8]
L57868a:
    mov ecx, dword ptr [eax]
L57868c:
    push ecx
L57868d:
    mov ecx, esi
L57868f:
    mov dword ptr [ebp - 060h], edi
L578692:
    call fn_5166e0
L578697:
    mov ecx, dword ptr [ebp + 8]
L57869a:
    mov edi, eax
L57869c:
    mov dword ptr [ebp - 014h], eax
L57869f:
    test edi, edi
L5786a1:
    js short L5786ad
L5786a3:
    mov edx, dword ptr [esi + 068h]
L5786a6:
    mov eax, dword ptr [edx + edi*4]
L5786a9:
    cmp eax, dword ptr [ecx]
L5786ab:
    jge short L5786b1
L5786ad:
    inc edi
L5786ae:
    mov dword ptr [ebp - 014h], edi
L5786b1:
    lea eax, [edi + edi*2]
L5786b4:
    xor edx, edx
L5786b6:
    add eax, eax
L5786b8:
    add eax, eax
L5786ba:
    mov dword ptr [ebp - 0ch], edi
L5786bd:
    mov dword ptr [ebp - 4], edx
L5786c0:
    mov dword ptr [ebp - 01ch], edx
L5786c3:
    mov dword ptr [ebp - 020h], eax
L5786c6:
    jmp short L5786d6
L5786c8:
    jmp short L5786d0
L5786ca:
    db 08dh,09bh,0,0,0,0 ; alignment nop
L5786d0:
    mov esi, dword ptr [ebp - 8]
L5786d3:
    mov edi, dword ptr [ebp - 014h]
L5786d6:
    mov eax, dword ptr [ebp - 0ch]
L5786d9:
    cmp eax, dword ptr [ebp - 070h]
L5786dc:
    jl short L578703
L5786de:
    cmp edx, ebx
L5786e0:
    jge near ptr L5788f8
L5786e6:
    mov dword ptr [ebp - 054h], 07fffffffh
L5786ed:
    lea eax, [ebp - 054h]
L5786f0:
    mov edi, dword ptr [eax]
L5786f2:
    mov dword ptr [ebp - 010h], edi
L5786f5:
    cmp edx, ebx
L5786f7:
    jge short L57870b
L5786f9:
    mov eax, dword ptr [ebp + 0ch]
L5786fc:
    mov eax, dword ptr [eax]
L5786fe:
    lea eax, [eax + edx*4]
L578701:
    jmp short L578715
L578703:
    mov esi, dword ptr [esi + 068h]
L578706:
    lea eax, [esi + eax*4]
L578709:
    jmp short L5786f0
L57870b:
    mov dword ptr [ebp - 058h], 07fffffffh
L578712:
    lea eax, [ebp - 058h]
L578715:
    mov esi, dword ptr [eax]
L578717:
    mov dword ptr [ebp - 038h], esi
L57871a:
    lea eax, [ebp - 010h]
L57871d:
    cmp edi, esi
L57871f:
    jl short L578724
L578721:
    lea eax, [ebp - 038h]
L578724:
    mov edi, dword ptr [eax]
L578726:
    cmp edi, dword ptr [ecx]
L578728:
    jl near ptr L5788d2
L57872e:
    cmp edi, dword ptr [ecx + 0ch]
L578731:
    jg near ptr L5788f5
L578737:
    movss xmm0, dword ptr [ebp + 014h]
L57873c:
    movss dword ptr [ebp - 018h], xmm0
L578741:
    cmp edi, dword ptr [ecx + 4]
L578744:
    jge short L57874d
L578746:
    mov edx, dword ptr [ecx + 4]
L578749:
    mov eax, dword ptr [ecx]
L57874b:
    jmp short L578758
L57874d:
    cmp edi, dword ptr [ecx + 8]
L578750:
    jle short L57876e
L578752:
    mov edx, dword ptr [ecx + 8]
L578755:
    mov eax, dword ptr [ecx + 0ch]
L578758:
    push 0
L57875a:
    push edx
L57875b:
    push eax
L57875c:
    push edi
L57875d:
    call fn_97b780
L578762:
    fmul dword ptr [ebp + 014h]
L578765:
    mov edx, dword ptr [ebp - 4]
L578768:
    add esp, 010h
L57876b:
    fstp dword ptr [ebp - 018h]
L57876e:
    mov ecx, dword ptr [ebp - 8]
L578771:
    cmp dword ptr [ebp - 010h], esi
L578774:
    jg short L578781
L578776:
    mov eax, dword ptr [ecx + 098h]
L57877c:
    add eax, dword ptr [ebp - 020h]
L57877f:
    jmp short L57878a
L578781:
    push edi
L578782:
    call fn_54f560
L578787:
    mov edx, dword ptr [ebp - 4]
L57878a:
    movq xmm0, qword ptr [eax]
L57878e:
    mov eax, dword ptr [eax + 8]
L578791:
    movq qword ptr [ebp - 050h], xmm0
L578796:
    mov dword ptr [ebp - 048h], eax
L578799:
    cmp esi, dword ptr [ebp - 010h]
L57879c:
    jg short L5787a8
L57879e:
    mov ecx, dword ptr [ebp + 010h]
L5787a1:
    mov eax, dword ptr [ecx]
L5787a3:
    add eax, dword ptr [ebp - 01ch]
L5787a6:
    jmp short L5787c3
L5787a8:
    mov eax, dword ptr [ebp + 010h]
L5787ab:
    mov ecx, dword ptr [ebp + 0ch]
L5787ae:
    push eax
L5787af:
    push ecx
L5787b0:
    push edx
L5787b1:
    dec edx
L5787b2:
    push edx
L5787b3:
    lea edx, [ebp - 088h]
L5787b9:
    push edi
L5787ba:
    push edx
L5787bb:
    call helper_vector_resample
L5787c0:
    add esp, 018h
L5787c3:
    movq xmm0, qword ptr [eax]
L5787c7:
    mov eax, dword ptr [eax + 8]
L5787ca:
    movss xmm7, dword ptr [ebp - 018h]
L5787cf:
    movss xmm4, dword ptr [ebp - 04ch]
L5787d4:
    movss xmm5, dword ptr [ebp - 048h]
L5787d9:
    movss xmm6, dword ptr [ebp - 050h]
L5787de:
    movq qword ptr [ebp - 07ch], xmm0
L5787e3:
    movss xmm0, dword ptr [ref_a8a56c]
L5787eb:
    movss xmm1, dword ptr [ebp - 078h]
L5787f0:
    subss xmm0, xmm7
L5787f4:
    mov dword ptr [ebp - 074h], eax
L5787f7:
    mov eax, dword ptr [ebp + 018h]
L5787fa:
    movss xmm2, dword ptr [ebp - 074h]
L5787ff:
    movaps xmm3, xmm0
L578802:
    mulss xmm4, xmm0
L578806:
    mulss xmm5, xmm0
L57880a:
    movss xmm0, dword ptr [ebp - 07ch]
L57880f:
    mov ecx, eax
L578811:
    and ecx, 7
L578814:
    mulss xmm3, xmm6
L578818:
    mulss xmm0, xmm7
L57881c:
    mulss xmm1, xmm7
L578820:
    mulss xmm2, xmm7
L578824:
    addss xmm0, xmm3
L578828:
    addss xmm1, xmm4
L57882c:
    addss xmm2, xmm5
L578830:
    movss dword ptr [ebp - 044h], xmm0
L578835:
    movss dword ptr [ebp - 040h], xmm1
L57883a:
    movss dword ptr [ebp - 03ch], xmm2
L57883f:
    cmp cl, 7
L578842:
    je short L578869
L578844:
    test al, 1
L578846:
    jne short L57884d
L578848:
    movss dword ptr [ebp - 044h], xmm6
L57884d:
    test al, 2
L57884f:
    jne short L57885b
L578851:
    movss xmm0, dword ptr [ebp - 04ch]
L578856:
    movss dword ptr [ebp - 040h], xmm0
L57885b:
    test al, 4
L57885d:
    jne short L578869
L57885f:
    movss xmm0, dword ptr [ebp - 048h]
L578864:
    movss dword ptr [ebp - 03ch], xmm0
L578869:
    mov eax, dword ptr [ebp - 028h]
L57886c:
    mov ecx, dword ptr [ebp - 030h]
L57886f:
    lea edx, [eax + 1]
L578872:
    mov esi, eax
L578874:
    cmp edx, ecx
L578876:
    jle short L578887
L578878:
    sub eax, ecx
L57887a:
    inc eax
L57887b:
    push eax
L57887c:
    lea ecx, [ebp - 034h]
L57887f:
    call fn_2bdbd0
L578884:
    mov eax, dword ptr [ebp - 028h]
L578887:
    mov ecx, dword ptr [ebp - 034h]
L57888a:
    inc eax
L57888b:
    mov dword ptr [ebp - 028h], eax
L57888e:
    sub eax, esi
L578890:
    dec eax
L578891:
    mov dword ptr [ebp - 024h], ecx
L578894:
    test eax, eax
L578896:
    jle short L5788b0
L578898:
    add eax, eax
L57889a:
    add eax, eax
L57889c:
    lea ecx, [ecx + esi*4]
L57889f:
    push eax
L5788a0:
    push ecx
L5788a1:
    add ecx, 4
L5788a4:
    push ecx
L5788a5:
    call fn_974fe0
L5788aa:
    mov ecx, dword ptr [ebp - 034h]
L5788ad:
    add esp, 0ch
L5788b0:
    lea eax, [ecx + esi*4]
L5788b3:
    test eax, eax
L5788b5:
    je short L5788b9
L5788b7:
    mov dword ptr [eax], edi
L5788b9:
    mov edx, dword ptr [ebp - 060h]
L5788bc:
    lea ecx, [ebp - 044h]
L5788bf:
    push ecx
L5788c0:
    push edx
L5788c1:
    lea ecx, [ebp - 06ch]
L5788c4:
    call fn_213e30
L5788c9:
    mov esi, dword ptr [ebp - 038h]
L5788cc:
    mov edx, dword ptr [ebp - 4]
L5788cf:
    mov ecx, dword ptr [ebp + 8]
L5788d2:
    mov eax, dword ptr [ebp - 010h]
L5788d5:
    cmp esi, eax
L5788d7:
    jl short L5788e8
L5788d9:
    inc dword ptr [ebp - 0ch]
L5788dc:
    add dword ptr [ebp - 020h], 0ch
L5788e0:
    cmp esi, eax
L5788e2:
    jg near ptr L5786d0
L5788e8:
    inc edx
L5788e9:
    add dword ptr [ebp - 01ch], 0ch
L5788ed:
    mov dword ptr [ebp - 4], edx
L5788f0:
    jmp near ptr L5786d0
L5788f5:
    mov edi, dword ptr [ebp - 014h]
L5788f8:
    mov eax, dword ptr [ebp - 0ch]
L5788fb:
    mov edx, dword ptr [ebp - 028h]
L5788fe:
    mov ebx, dword ptr [ebp - 8]
L578901:
    dec eax
L578902:
    xor ecx, ecx
L578904:
    test eax, eax
L578906:
    setle cl
L578909:
    push edx
L57890a:
    lea esi, [ecx - 1]
L57890d:
    and esi, eax
L57890f:
    mov eax, dword ptr [ebp - 034h]
L578912:
    push eax
L578913:
    sub esi, edi
L578915:
    inc esi
L578916:
    push esi
L578917:
    lea ecx, [ebx + 068h]
L57891a:
    push edi
L57891b:
    push ecx
L57891c:
    call helper_time_splice
L578921:
    mov edx, dword ptr [ebp - 060h]
L578924:
    mov eax, dword ptr [ebp - 06ch]
L578927:
    push edx
L578928:
    push eax
L578929:
    push esi
L57892a:
    push edi
L57892b:
    add ebx, 098h
L578931:
    push ebx
L578932:
    call helper_vector_splice
L578937:
    add esp, 028h
L57893a:
    lea ecx, [ebp - 06ch]
L57893d:
    call fn_a38ec0
L578942:
    lea ecx, [ebp - 034h]
L578945:
    call fn_a38ec0
L57894a:
    pop ebx
L57894b:
    pop edi
L57894c:
    pop esi
L57894d:
    mov esp, ebp
L57894f:
    pop ebp
L578950:
    ret 014h
vector_pasted ENDP
END
