.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_802a0:NEAR
EXTERN fn_8bac0:NEAR
EXTERN fn_1b5110:NEAR
EXTERN fn_2230e0:NEAR
EXTERN fn_223170:NEAR
EXTERN fn_242680:NEAR
EXTERN fn_335830:NEAR
EXTERN fn_3885e0:NEAR
EXTERN fn_3f85c0:NEAR
EXTERN fn_498390:NEAR
EXTERN fn_498a60:NEAR
EXTERN fn_4990b0:NEAR
EXTERN fn_499fe0:NEAR
EXTERN fn_4bfed0:NEAR
EXTERN fn_4c0030:NEAR
EXTERN fn_4c2770:NEAR
EXTERN fn_4c4300:NEAR
EXTERN fn_4c5750:NEAR
EXTERN fn_4c5870:NEAR
EXTERN fn_4c6100:NEAR
EXTERN fn_4cd3e0:NEAR
EXTERN fn_4d27d0:NEAR
EXTERN fn_4d2860:NEAR
EXTERN fn_4fe370:NEAR
EXTERN fn_4fe3e0:NEAR
EXTERN fn_5078e0:NEAR
EXTERN fn_508cc0:NEAR
EXTERN fn_509160:NEAR
EXTERN fn_516a30:NEAR
EXTERN fn_a0e353:NEAR
EXTERN data_f5eac4:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN data_f21548:DWORD
EXTERN data_f5eac8:DWORD
EXTERN data_b8e44c:DWORD
EXTERN data_eb4bac:DWORD
EXTERN data_b8e550:DWORD
EXTERN data_a8a7d4:DWORD
EXTERN data_b8e458:DWORD
EXTERN data_e9a51c:DWORD
.code
PUBLIC dag_on_attach
dag_on_attach PROC
L4c6670:
    push ebp
L4c6671:
    mov ebp, esp
L4c6673:
    sub esp, 01c4h
L4c6679:
    mov eax, dword ptr [data_f21548]
L4c667e:
    xor eax, ebp
L4c6680:
    mov dword ptr [ebp - 4], eax
L4c6683:
    test byte ptr [data_f5eac8], 1
L4c668a:
    push ebx
L4c668b:
    push esi
L4c668c:
    push edi
L4c668d:
    mov edi, dword ptr [ebp + 8]
L4c6690:
    mov ebx, ecx
L4c6692:
    mov dword ptr [ebp - 0188h], edi
L4c6698:
    jne short L4c66bb
L4c669a:
    mov ecx, dword ptr [data_e9a51c]
L4c66a0:
    mov eax, dword ptr [ecx]
L4c66a2:
    mov edx, dword ptr [eax + 0c8h]
L4c66a8:
    or dword ptr [data_f5eac8], 1
L4c66af:
    push OFFSET data_a8a7d4
L4c66b4:
    push OFFSET data_f5eac4
L4c66b9:
    call edx
L4c66bb:
    xor esi, esi
L4c66bd:
    push esi
L4c66be:
    push esi
L4c66bf:
    push ecx
L4c66c0:
    mov ecx, dword ptr [data_f5eac4]
L4c66c6:
    mov eax, esp
L4c66c8:
    push ebx
L4c66c9:
    mov dword ptr [eax], ecx
L4c66cb:
    call fn_223170
L4c66d0:
    add esp, 010h
L4c66d3:
    cmp eax, edi
L4c66d5:
    je near ptr L4c6aaf
L4c66db:
    mov ecx, dword ptr [data_e9a51c]
L4c66e1:
    mov edx, dword ptr [ecx]
L4c66e3:
    mov eax, dword ptr [ebx + 06ch]
L4c66e6:
    mov edx, dword ptr [edx + 048h]
L4c66e9:
    push eax
L4c66ea:
    call edx
L4c66ec:
    mov dword ptr [ebp - 018ch], eax
L4c66f2:
    cmp eax, esi
L4c66f4:
    je near ptr L4c6aaf
L4c66fa:
    mov ecx, dword ptr [data_e9a51c]
L4c6700:
    mov eax, dword ptr [ecx]
L4c6702:
    mov edx, dword ptr [eax + 0108h]
L4c6708:
    push 0100h
L4c670d:
    push OFFSET data_b8e550
L4c6712:
    push OFFSET data_b8e550
L4c6717:
    call edx
L4c6719:
    cmp edi, esi
L4c671b:
    je short L4c6720
L4c671d:
    push edi
L4c671e:
    jmp short L4c6721
L4c6720:
    push ebx
L4c6721:
    call fn_4c0030
L4c6726:
    mov ecx, dword ptr [data_e9a51c]
L4c672c:
    mov edx, dword ptr [ebx + 06ch]
L4c672f:
    mov dword ptr [ebp - 0190h], eax
L4c6735:
    mov eax, dword ptr [ecx]
L4c6737:
    mov eax, dword ptr [eax + 048h]
L4c673a:
    add esp, 4
L4c673d:
    push edx
L4c673e:
    call eax
L4c6740:
    cmp eax, esi
L4c6742:
    je short L4c6751
L4c6744:
    lea ecx, [ebp - 034h]
L4c6747:
    push ecx
L4c6748:
    mov ecx, eax
L4c674a:
    call fn_4d2860
L4c674f:
    jmp short L4c675d
L4c6751:
    lea edx, [ebp - 034h]
L4c6754:
    push edx
L4c6755:
    call fn_4990b0
L4c675a:
    add esp, 4
L4c675d:
    lea eax, [ebp - 0154h]
L4c6763:
    push eax
L4c6764:
    lea ecx, [ebp - 034h]
L4c6767:
    push ecx
L4c6768:
    mov ecx, ebx
L4c676a:
    call fn_4c5750
L4c676f:
    cmp edi, esi
L4c6771:
    je short L4c678b
L4c6773:
    cmp dword ptr [ebp - 0190h], esi
L4c6779:
    je short L4c678b
L4c677b:
    lea edx, [ebp - 094h]
L4c6781:
    push edx
L4c6782:
    mov ecx, edi
L4c6784:
    call fn_4c5870
L4c6789:
    jmp short L4c679a
L4c678b:
    lea eax, [ebp - 094h]
L4c6791:
    push eax
L4c6792:
    call fn_4990b0
L4c6797:
    add esp, 4
L4c679a:
    lea ecx, [ebp - 0c4h]
L4c67a0:
    push ecx
L4c67a1:
    lea edx, [ebp - 094h]
L4c67a7:
    push edx
L4c67a8:
    call fn_8bac0
L4c67ad:
    lea eax, [ebp - 0124h]
L4c67b3:
    push eax
L4c67b4:
    lea ecx, [ebp - 0154h]
L4c67ba:
    push ecx
L4c67bb:
    lea edx, [ebp - 0c4h]
L4c67c1:
    push edx
L4c67c2:
    call fn_498a60
L4c67c7:
    mov ecx, dword ptr [ebp - 018ch]
L4c67cd:
    add esp, 014h
L4c67d0:
    lea eax, [ebp - 0124h]
L4c67d6:
    push eax
L4c67d7:
    call fn_4d27d0
L4c67dc:
    lea ecx, [ebp - 0184h]
L4c67e2:
    push ecx
L4c67e3:
    mov ecx, ebx
L4c67e5:
    call fn_4c6100
L4c67ea:
    lea edx, [ebp - 064h]
L4c67ed:
    push edx
L4c67ee:
    lea eax, [ebp - 0184h]
L4c67f4:
    push eax
L4c67f5:
    lea ecx, [ebp - 0c4h]
L4c67fb:
    push ecx
L4c67fc:
    call fn_498a60
L4c6801:
    add esp, 0ch
L4c6804:
    push esi
L4c6805:
    push esi
L4c6806:
    push ecx
L4c6807:
    mov eax, esp
L4c6809:
    lea edx, [ebp - 01a8h]
L4c680f:
    push ebx
L4c6810:
    push edx
L4c6811:
    mov dword ptr [ebp - 01a8h], esi
L4c6817:
    mov dword ptr [ebp - 01a4h], esi
L4c681d:
    mov dword ptr [ebp - 01a0h], esi
L4c6823:
    mov dword ptr [ebp - 019ch], esi
L4c6829:
    mov dword ptr [ebp - 0198h], esi
L4c682f:
    mov dword ptr [eax], 0ffffffffh
L4c6835:
    call fn_3f85c0
L4c683a:
    add esp, 014h
L4c683d:
    cmp dword ptr [ebp - 019ch], esi
L4c6843:
    jle short L4c688c
L4c6845:
    mov eax, dword ptr [ebp - 01a8h]
L4c684b:
    mov edi, dword ptr [eax + esi*4]
L4c684e:
    mov ecx, ebx
L4c6850:
    call fn_335830
L4c6855:
    lea ecx, [ebp - 018ch]
L4c685b:
    push ecx
L4c685c:
    lea ecx, [edi + 084h]
L4c6862:
    mov dword ptr [ebp - 018ch], eax
L4c6868:
    call fn_1b5110
L4c686d:
    test eax, eax
L4c686f:
    js short L4c687d
L4c6871:
    push eax
L4c6872:
    lea ecx, [edi + 084h]
L4c6878:
    call fn_3885e0
L4c687d:
    inc esi
L4c687e:
    cmp esi, dword ptr [ebp - 019ch]
L4c6884:
    jl short L4c6845
L4c6886:
    mov edi, dword ptr [ebp - 0188h]
L4c688c:
    cmp byte ptr [ebp + 0ch], 0
L4c6890:
    je near ptr L4c6a5b
L4c6896:
    mov esi, dword ptr [ebp - 0190h]
L4c689c:
    test esi, esi
L4c689e:
    je near ptr L4c6a5b
L4c68a4:
    mov ecx, dword ptr [data_e9a51c]
L4c68aa:
    mov edx, dword ptr [ecx]
L4c68ac:
    mov eax, dword ptr [ebx + 06ch]
L4c68af:
    mov edx, dword ptr [edx + 048h]
L4c68b2:
    push eax
L4c68b3:
    call edx
L4c68b5:
    push 0
L4c68b7:
    push 0
L4c68b9:
    push 0
L4c68bb:
    push OFFSET data_b8e44c
L4c68c0:
    push eax
L4c68c1:
    push esi
L4c68c2:
    mov dword ptr [ebp - 0194h], eax
L4c68c8:
    call fn_4bfed0
L4c68cd:
    add esp, 018h
L4c68d0:
    test eax, eax
L4c68d2:
    je near ptr L4c6975
L4c68d8:
    mov ecx, eax
L4c68da:
    call fn_4cd3e0
L4c68df:
    mov esi, eax
L4c68e1:
    test esi, esi
L4c68e3:
    je near ptr L4c6975
L4c68e9:
    mov ecx, esi
L4c68eb:
    call fn_5078e0
L4c68f0:
    push eax
L4c68f1:
    mov ecx, esi
L4c68f3:
    call fn_516a30
L4c68f8:
    push eax
L4c68f9:
    call fn_2230e0
L4c68fe:
    mov edi, eax
L4c6900:
    add esp, 4
L4c6903:
    test edi, edi
L4c6905:
    je short L4c696f
L4c6907:
    mov ecx, edi
L4c6909:
    call fn_242680
L4c690e:
    xor esi, esi
L4c6910:
    mov dword ptr [ebp - 018ch], eax
L4c6916:
    test eax, eax
L4c6918:
    jle short L4c696f
L4c691a:
    db 08dh, 09bh, 000h, 000h, 000h, 000h ; alignment NOP
L4c6920:
    push esi
L4c6921:
    mov ecx, edi
L4c6923:
    call fn_508cc0
L4c6928:
    movq xmm0, qword ptr [eax]
L4c692c:
    movq qword ptr [ebp - 01b4h], xmm0
L4c6934:
    mov eax, dword ptr [eax + 8]
L4c6937:
    lea ecx, [ebp - 01c4h]
L4c693d:
    push ecx
L4c693e:
    lea edx, [ebp - 064h]
L4c6941:
    mov dword ptr [ebp - 01ach], eax
L4c6947:
    push edx
L4c6948:
    lea eax, [ebp - 01b4h]
L4c694e:
    push eax
L4c694f:
    call fn_498390
L4c6954:
    add esp, 0ch
L4c6957:
    lea ecx, [ebp - 01c4h]
L4c695d:
    push ecx
L4c695e:
    push esi
L4c695f:
    mov ecx, edi
L4c6961:
    call fn_4fe370
L4c6966:
    inc esi
L4c6967:
    cmp esi, dword ptr [ebp - 018ch]
L4c696d:
    jl short L4c6920
L4c696f:
    mov edi, dword ptr [ebp - 0188h]
L4c6975:
    mov edx, dword ptr [ebp - 0194h]
L4c697b:
    mov eax, dword ptr [ebp - 0190h]
L4c6981:
    push 0
L4c6983:
    push 0
L4c6985:
    push 0
L4c6987:
    push OFFSET data_b8e458
L4c698c:
    push edx
L4c698d:
    push eax
L4c698e:
    call fn_4bfed0
L4c6993:
    add esp, 018h
L4c6996:
    test eax, eax
L4c6998:
    je near ptr L4c6a5b
L4c699e:
    mov ecx, eax
L4c69a0:
    call fn_4cd3e0
L4c69a5:
    mov esi, eax
L4c69a7:
    test esi, esi
L4c69a9:
    je near ptr L4c6a5b
L4c69af:
    mov ecx, esi
L4c69b1:
    call fn_5078e0
L4c69b6:
    push eax
L4c69b7:
    mov ecx, esi
L4c69b9:
    call fn_516a30
L4c69be:
    mov edi, eax
L4c69c0:
    test edi, edi
L4c69c2:
    je near ptr L4c6a55
L4c69c8:
    push ecx
L4c69c9:
    mov ecx, dword ptr [data_eb4bac]
L4c69cf:
    mov eax, esp
L4c69d1:
    mov dword ptr [eax], ecx
L4c69d3:
    mov edx, dword ptr [edi]
L4c69d5:
    mov eax, dword ptr [edx + 010h]
L4c69d8:
    mov ecx, edi
L4c69da:
    call eax
L4c69dc:
    test al, al
L4c69de:
    je short L4c6a55
L4c69e0:
    mov ecx, edi
L4c69e2:
    call fn_242680
L4c69e7:
    xor esi, esi
L4c69e9:
    mov dword ptr [ebp - 0194h], eax
L4c69ef:
    test eax, eax
L4c69f1:
    jle short L4c6a55
L4c69f3:
    lea ecx, [ebp - 034h]
L4c69f6:
    push ecx
L4c69f7:
    push esi
L4c69f8:
    mov ecx, edi
L4c69fa:
    call fn_509160
L4c69ff:
    push eax
L4c6a00:
    call fn_499fe0
L4c6a05:
    lea edx, [ebp - 0f4h]
L4c6a0b:
    push edx
L4c6a0c:
    lea eax, [ebp - 034h]
L4c6a0f:
    push eax
L4c6a10:
    lea ecx, [ebp - 064h]
L4c6a13:
    push ecx
L4c6a14:
    call fn_498a60
L4c6a19:
    lea edx, [ebp - 018ch]
L4c6a1f:
    push edx
L4c6a20:
    lea eax, [ebp - 01c4h]
L4c6a26:
    push eax
L4c6a27:
    lea ecx, [ebp - 01b8h]
L4c6a2d:
    push ecx
L4c6a2e:
    lea edx, [ebp - 0f4h]
L4c6a34:
    push edx
L4c6a35:
    call fn_802a0
L4c6a3a:
    add esp, 024h
L4c6a3d:
    lea eax, [ebp - 01b8h]
L4c6a43:
    push eax
L4c6a44:
    push esi
L4c6a45:
    mov ecx, edi
L4c6a47:
    call fn_4fe3e0
L4c6a4c:
    inc esi
L4c6a4d:
    cmp esi, dword ptr [ebp - 0194h]
L4c6a53:
    jl short L4c69f3
L4c6a55:
    mov edi, dword ptr [ebp - 0188h]
L4c6a5b:
    test edi, edi
L4c6a5d:
    je short L4c6a7c
L4c6a5f:
    cmp ebx, edi
L4c6a61:
    je short L4c6a7c
L4c6a63:
    push edi
L4c6a64:
    mov ecx, ebx
L4c6a66:
    call fn_4c4300
L4c6a6b:
    cmp eax, -1
L4c6a6e:
    jne short L4c6a7c
L4c6a70:
    push ebx
L4c6a71:
    lea ecx, [edi + 084h]
L4c6a77:
    call fn_4c2770
L4c6a7c:
    cmp dword ptr [ebp - 01a0h], 0
L4c6a83:
    jl short L4c6a9f
L4c6a85:
    mov eax, dword ptr [ebp - 01a8h]
L4c6a8b:
    test eax, eax
L4c6a8d:
    je short L4c6a9f
L4c6a8f:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L4c6a95:
    mov ecx, dword ptr [ecx]
L4c6a97:
    mov edx, dword ptr [ecx]
L4c6a99:
    push eax
L4c6a9a:
    mov eax, dword ptr [edx + 014h]
L4c6a9d:
    call eax
L4c6a9f:
    mov ecx, dword ptr [data_e9a51c]
L4c6aa5:
    mov edx, dword ptr [ecx]
L4c6aa7:
    mov eax, dword ptr [edx + 010ch]
L4c6aad:
    call eax
L4c6aaf:
    mov ecx, dword ptr [ebp - 4]
L4c6ab2:
    pop edi
L4c6ab3:
    pop esi
L4c6ab4:
    xor ecx, ebp
L4c6ab6:
    pop ebx
L4c6ab7:
    call fn_a0e353
L4c6abc:
    mov esp, ebp
L4c6abe:
    pop ebp
L4c6abf:
    ret 8
dag_on_attach ENDP
END
