.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_17ee80:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN fn_34da00:NEAR
EXTERN fn_36c530:NEAR
EXTERN fn_384460:NEAR
EXTERN fn_38b870:NEAR
EXTERN fn_38c5f0:NEAR
EXTERN fn_38cd00:NEAR
EXTERN fn_49a2b0:NEAR
EXTERN fn_974fe0:NEAR
EXTERN fn_97a7a0:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN ref_e9a51c:DWORD
.code
PUBLIC copy_reverse_quaternion
copy_reverse_quaternion PROC
L579760:
    push ebp
L579761:
    mov ebp, esp
L579763:
    sub esp, 058h
L579766:
    push ebx
L579767:
    mov ebx, dword ptr [ebp + 8]
L57976a:
    push esi
L57976b:
    xor esi, esi
L57976d:
    push edi
L57976e:
    mov edi, dword ptr [ebx + 074h]
L579771:
    push edi
L579772:
    mov dword ptr [ebp - 0ch], ecx
L579775:
    push esi
L579776:
    lea ecx, [ebp - 044h]
L579779:
    mov dword ptr [ebp - 058h], esi
L57977c:
    mov dword ptr [ebp - 054h], esi
L57977f:
    mov dword ptr [ebp - 050h], esi
L579782:
    mov dword ptr [ebp - 048h], esi
L579785:
    mov dword ptr [ebp - 044h], esi
L579788:
    mov dword ptr [ebp - 040h], esi
L57978b:
    mov dword ptr [ebp - 03ch], esi
L57978e:
    mov dword ptr [ebp - 034h], esi
L579791:
    mov dword ptr [ebp - 030h], esi
L579794:
    mov dword ptr [ebp - 02ch], esi
L579797:
    mov dword ptr [ebp - 028h], esi
L57979a:
    mov dword ptr [ebp - 024h], esi
L57979d:
    mov dword ptr [ebp - 020h], esi
L5797a0:
    mov dword ptr [ebp - 038h], esi
L5797a3:
    call fn_17ee80
L5797a8:
    push edi
L5797a9:
    push esi
L5797aa:
    lea ecx, [ebp - 058h]
L5797ad:
    mov dword ptr [ebp - 04ch], esi
L5797b0:
    call fn_36c530
L5797b5:
    mov eax, dword ptr [ebx]
L5797b7:
    mov edx, dword ptr [eax + 0d0h]
L5797bd:
    mov ecx, ebx
L5797bf:
    call edx
L5797c1:
    test al, al
L5797c3:
    je near ptr L5798be
L5797c9:
    xor eax, eax
L5797cb:
    mov dword ptr [ebp + 8], eax
L5797ce:
    cmp edi, esi
L5797d0:
    jle near ptr L579957
L5797d6:
    mov edx, dword ptr [ebp - 058h]
L5797d9:
    mov ecx, edi
L5797db:
    add ecx, ecx
L5797dd:
    lea ecx, [edx + ecx*8 - 010h]
L5797e1:
    mov edx, dword ptr [ebp - 044h]
L5797e4:
    mov dword ptr [ebp - 8], ecx
L5797e7:
    lea ecx, [edx + edi*4 - 4]
L5797eb:
    mov dword ptr [ebp - 4], ecx
L5797ee:
    jmp short L5797f3
L5797f0:
    mov eax, dword ptr [ebp + 8]
L5797f3:
    mov edx, dword ptr [ebx + 068h]
L5797f6:
    mov ecx, dword ptr [ebp + 0ch]
L5797f9:
    sub ecx, dword ptr [edx + eax*4]
L5797fc:
    mov edx, dword ptr [ebp - 4]
L5797ff:
    mov dword ptr [edx], ecx
L579801:
    mov esi, dword ptr [ebx + 0b0h]
L579807:
    movss xmm0, dword ptr [esi]
L57980b:
    lea ecx, [ebp - 018h]
L57980e:
    push ecx
L57980f:
    push ecx
L579810:
    movss dword ptr [esp], xmm0
L579815:
    lea edx, [esi + 020h]
L579818:
    push edx
L579819:
    push eax
L57981a:
    call fn_34da00
L57981f:
    movss xmm0, dword ptr [esi + 4]
L579824:
    mov edx, dword ptr [ebp + 8]
L579827:
    add esp, 010h
L57982a:
    lea eax, [ebp - 014h]
L57982d:
    push eax
L57982e:
    push ecx
L57982f:
    mov ecx, dword ptr [esi + 018h]
L579832:
    movss dword ptr [esp], xmm0
L579837:
    add ecx, esi
L579839:
    push ecx
L57983a:
    push edx
L57983b:
    call fn_34da00
L579840:
    movss xmm0, dword ptr [esi + 8]
L579845:
    mov edx, dword ptr [ebp + 8]
L579848:
    add esp, 010h
L57984b:
    lea eax, [ebp - 010h]
L57984e:
    push eax
L57984f:
    push ecx
L579850:
    mov ecx, dword ptr [esi + 01ch]
L579853:
    movss dword ptr [esp], xmm0
L579858:
    add ecx, esi
L57985a:
    push ecx
L57985b:
    push edx
L57985c:
    call fn_34da00
L579861:
    movss xmm0, dword ptr [esi + 0ch]
L579866:
    addss xmm0, dword ptr [ebp - 018h]
L57986b:
    movss dword ptr [ebp - 018h], xmm0
L579870:
    movss xmm0, dword ptr [esi + 010h]
L579875:
    addss xmm0, dword ptr [ebp - 014h]
L57987a:
    movss dword ptr [ebp - 014h], xmm0
L57987f:
    movss xmm0, dword ptr [esi + 014h]
L579884:
    mov esi, dword ptr [ebp - 8]
L579887:
    addss xmm0, dword ptr [ebp - 010h]
L57988c:
    lea eax, [ebp - 018h]
L57988f:
    push esi
L579890:
    push eax
L579891:
    movss dword ptr [ebp - 010h], xmm0
L579896:
    call fn_49a2b0
L57989b:
    mov eax, dword ptr [ebp + 8]
L57989e:
    sub dword ptr [ebp - 4], 4
L5798a2:
    inc eax
L5798a3:
    sub esi, 010h
L5798a6:
    add esp, 018h
L5798a9:
    mov dword ptr [ebp + 8], eax
L5798ac:
    mov dword ptr [ebp - 8], esi
L5798af:
    cmp eax, edi
L5798b1:
    jl near ptr L5797f0
L5798b7:
    xor esi, esi
L5798b9:
    jmp near ptr L579957
L5798be:
    xor edx, edx
L5798c0:
    cmp edi, esi
L5798c2:
    jle short L57991f
L5798c4:
    mov eax, dword ptr [ebp - 058h]
L5798c7:
    mov ecx, edi
L5798c9:
    add ecx, ecx
L5798cb:
    lea ecx, [eax + ecx*8 - 010h]
L5798cf:
    mov eax, dword ptr [ebp - 044h]
L5798d2:
    lea eax, [eax + edi*4 - 4]
L5798d6:
    mov dword ptr [ebp - 8], esi
L5798d9:
    mov dword ptr [ebp + 8], eax
L5798dc:
    db 08dh,064h,024h,0 ; alignment nop
L5798e0:
    mov eax, dword ptr [ebx + 068h]
L5798e3:
    mov esi, dword ptr [ebp + 0ch]
L5798e6:
    sub esi, dword ptr [eax + edx*4]
L5798e9:
    mov eax, dword ptr [ebp + 8]
L5798ec:
    sub dword ptr [ebp + 8], 4
L5798f0:
    mov dword ptr [eax], esi
L5798f2:
    mov eax, dword ptr [ebx + 098h]
L5798f8:
    mov esi, dword ptr [ebp - 8]
L5798fb:
    movq xmm0, qword ptr [esi + eax]
L579900:
    movq qword ptr [ecx], xmm0
L579904:
    movq xmm0, qword ptr [esi + eax + 8]
L57990a:
    movq qword ptr [ecx + 8], xmm0
L57990f:
    inc edx
L579910:
    add esi, 010h
L579913:
    sub ecx, 010h
L579916:
    mov dword ptr [ebp - 8], esi
L579919:
    cmp edx, edi
L57991b:
    jl short L5798e0
L57991d:
    xor esi, esi
L57991f:
    push esi
L579920:
    push esi
L579921:
    lea ecx, [ebp - 01ch]
L579924:
    call fn_97a7a0
L579929:
    mov edx, dword ptr [ebp - 0ch]
L57992c:
    lea ecx, [ebp - 01ch]
L57992f:
    push ecx
L579930:
    mov ecx, dword ptr [edx + 0c0h]
L579936:
    call fn_384460
L57993b:
    cmp dword ptr [ebp - 014h], esi
L57993e:
    jl short L579957
L579940:
    mov eax, dword ptr [ebp - 01ch]
L579943:
    cmp eax, esi
L579945:
    je short L579957
L579947:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L57994d:
    mov ecx, dword ptr [ecx]
L57994f:
    mov edx, dword ptr [ecx]
L579951:
    push eax
L579952:
    mov eax, dword ptr [edx + 014h]
L579955:
    call eax
L579957:
    mov eax, dword ptr [ebx + 05ch]
L57995a:
    cmp eax, esi
L57995c:
    je near ptr L5799e3
L579962:
    mov ecx, dword ptr [ref_e9a51c]
L579968:
    mov edx, dword ptr [ecx]
L57996a:
    mov eax, dword ptr [eax + 078h]
L57996d:
    mov edx, dword ptr [edx + 048h]
L579970:
    push eax
L579971:
    call edx
L579973:
    test eax, eax
L579975:
    setne al
L579978:
    test al, al
L57997a:
    je short L5799e3
L57997c:
    cmp dword ptr [ebx + 08ch], edi
L579982:
    jne short L5799e3
L579984:
    mov dword ptr [ebp - 024h], esi
L579987:
    cmp edi, esi
L579989:
    je short L5799bd
L57998b:
    jle short L579996
L57998d:
    push edi
L57998e:
    lea ecx, [ebp - 030h]
L579991:
    call fn_2bdbd0
L579996:
    mov eax, dword ptr [ebp - 024h]
L579999:
    add eax, edi
L57999b:
    mov dword ptr [ebp - 024h], eax
L57999e:
    sub eax, edi
L5799a0:
    cmp eax, esi
L5799a2:
    jle short L5799bd
L5799a4:
    cmp edi, esi
L5799a6:
    jle short L5799bd
L5799a8:
    add eax, eax
L5799aa:
    add eax, eax
L5799ac:
    push eax
L5799ad:
    mov eax, dword ptr [ebp - 030h]
L5799b0:
    push eax
L5799b1:
    lea ecx, [eax + edi*4]
L5799b4:
    push ecx
L5799b5:
    call fn_974fe0
L5799ba:
    add esp, 0ch
L5799bd:
    xor eax, eax
L5799bf:
    cmp edi, esi
L5799c1:
    jle short L5799e3
L5799c3:
    mov edx, dword ptr [ebp - 030h]
L5799c6:
    lea ecx, [edx + edi*4 - 4]
L5799ca:
    db 08dh,09bh,0,0,0,0 ; alignment nop
L5799d0:
    mov edx, dword ptr [ebx + 080h]
L5799d6:
    mov edx, dword ptr [edx + eax*4]
L5799d9:
    mov dword ptr [ecx], edx
L5799db:
    inc eax
L5799dc:
    sub ecx, 4
L5799df:
    cmp eax, edi
L5799e1:
    jl short L5799d0
L5799e3:
    mov eax, dword ptr [ebp - 038h]
L5799e6:
    mov ecx, dword ptr [ebp - 044h]
L5799e9:
    mov edi, dword ptr [ebp - 0ch]
L5799ec:
    push eax
L5799ed:
    push ecx
L5799ee:
    lea ecx, [edi + 068h]
L5799f1:
    call fn_38cd00
L5799f6:
    mov edx, dword ptr [ebp - 04ch]
L5799f9:
    mov eax, dword ptr [ebp - 058h]
L5799fc:
    push edx
L5799fd:
    push eax
L5799fe:
    lea ecx, [edi + 098h]
L579a04:
    call fn_38c5f0
L579a09:
    mov ecx, dword ptr [ebp - 024h]
L579a0c:
    mov edx, dword ptr [ebp - 030h]
L579a0f:
    push ecx
L579a10:
    push edx
L579a11:
    lea ecx, [edi + 080h]
L579a17:
    call fn_38b870
L579a1c:
    mov eax, dword ptr [ebx + 060h]
L579a1f:
    mov dword ptr [edi + 060h], eax
L579a22:
    mov cl, byte ptr [ebx + 064h]
L579a25:
    mov byte ptr [edi + 064h], cl
L579a28:
    mov dl, byte ptr [ebx + 065h]
L579a2b:
    mov byte ptr [edi + 065h], dl
L579a2e:
    mov eax, dword ptr [ebx]
L579a30:
    mov edx, dword ptr [eax + 0d0h]
L579a36:
    mov ecx, ebx
L579a38:
    call edx
L579a3a:
    test al, al
L579a3c:
    je short L579a4a
L579a3e:
    mov eax, dword ptr [edi]
L579a40:
    mov edx, dword ptr [eax + 0c8h]
L579a46:
    mov ecx, edi
L579a48:
    call edx
L579a4a:
    cmp dword ptr [ebp - 028h], esi
L579a4d:
    jl short L579a66
L579a4f:
    mov eax, dword ptr [ebp - 030h]
L579a52:
    cmp eax, esi
L579a54:
    je short L579a66
L579a56:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L579a5c:
    mov ecx, dword ptr [ecx]
L579a5e:
    mov edx, dword ptr [ecx]
L579a60:
    push eax
L579a61:
    mov eax, dword ptr [edx + 014h]
L579a64:
    call eax
L579a66:
    cmp dword ptr [ebp - 03ch], esi
L579a69:
    jl short L579a82
L579a6b:
    mov eax, dword ptr [ebp - 044h]
L579a6e:
    cmp eax, esi
L579a70:
    je short L579a82
L579a72:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L579a78:
    mov ecx, dword ptr [ecx]
L579a7a:
    mov edx, dword ptr [ecx]
L579a7c:
    push eax
L579a7d:
    mov eax, dword ptr [edx + 014h]
L579a80:
    call eax
L579a82:
    cmp dword ptr [ebp - 050h], esi
L579a85:
    jl short L579a9e
L579a87:
    mov eax, dword ptr [ebp - 058h]
L579a8a:
    cmp eax, esi
L579a8c:
    je short L579a9e
L579a8e:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L579a94:
    mov ecx, dword ptr [ecx]
L579a96:
    mov edx, dword ptr [ecx]
L579a98:
    push eax
L579a99:
    mov eax, dword ptr [edx + 014h]
L579a9c:
    call eax
L579a9e:
    pop edi
L579a9f:
    pop esi
L579aa0:
    pop ebx
L579aa1:
    mov esp, ebp
L579aa3:
    pop ebp
L579aa4:
    ret 8
copy_reverse_quaternion ENDP
END
