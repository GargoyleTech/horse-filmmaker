.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@HH@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHABVColor@@@Z:NEAR
EXTERN movieobjects_weighted_color_sum:NEAR
EXTERN movieobjects_generate_binomial_kernel:NEAR
EXTERN ?_V_memset@@YAXPAXHH@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __alloca_probe_16:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN __real@3f800000:DWORD
EXTERN movieobjects_binomial_kernel_table:DWORD
EXTERN movieobjects_binomial_kernel_table_end:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@VColor@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@VColor@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L559730:
    push ebp
L559731:
    mov ebp, esp
L559733:
    sub esp, 048h
L559736:
    mov eax, dword ptr [___security_cookie]
L55973b:
    xor eax, ebp
L55973d:
    mov dword ptr [ebp - 4], eax
L559740:
    mov eax, dword ptr [ecx]
L559742:
    mov edx, dword ptr [eax + 0cch]
L559748:
    push ebx
L559749:
    push esi
L55974a:
    push edi
L55974b:
    mov dword ptr [ebp - 020h], ecx
L55974e:
    call edx
L559750:
    mov ebx, dword ptr [ebp + 010h]
L559753:
    mov eax, ebx
L559755:
    imul eax, ebx
L559758:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L55975f:
    mov dword ptr [ebp - 8], eax
L559762:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L559767:
    jb short L55978b
L559769:
    lea esi, [ebx + ebx + 1]
L55976d:
    lea eax, [esi*4 + 0fh]
L559774:
    and eax, 0fffffff0h
L559777:
    call __alloca_probe_16
L55977c:
    mov eax, esp
L55977e:
    push esi
L55977f:
    push eax
L559780:
    mov dword ptr [ebp - 8], eax
L559783:
    call movieobjects_generate_binomial_kernel
L559788:
    add esp, 8
L55978b:
    mov eax, dword ptr [ebp + 0ch]
L55978e:
    mov edi, dword ptr [ebp + 8]
L559791:
    sub eax, edi
L559793:
    xor esi, esi
L559795:
    inc eax
L559796:
    mov dword ptr [ebp - 038h], esi
L559799:
    mov dword ptr [ebp - 010h], eax
L55979c:
    mov dword ptr [ebp - 034h], eax
L55979f:
    mov dword ptr [ebp - 030h], esi
L5597a2:
    cmp eax, esi
L5597a4:
    je short L5597bd
L5597a6:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L5597ac:
    mov ecx, dword ptr [ecx]
L5597ae:
    mov edx, dword ptr [ecx]
L5597b0:
    mov edx, dword ptr [edx + 4]
L5597b3:
    add eax, eax
L5597b5:
    add eax, eax
L5597b7:
    push eax
L5597b8:
    call edx
L5597ba:
    mov dword ptr [ebp - 038h], eax
L5597bd:
    mov eax, dword ptr [ebp - 038h]
L5597c0:
    mov dword ptr [ebp - 028h], eax
L5597c3:
    lea eax, [ebx + ebx + 1]
L5597c7:
    mov dword ptr [ebp - 014h], eax
L5597ca:
    lea eax, [eax*4 + 0fh]
L5597d1:
    and eax, 0fffffff0h
L5597d4:
    mov dword ptr [ebp - 02ch], esi
L5597d7:
    call __alloca_probe_16
L5597dc:
    mov esi, esp
L5597de:
    cmp edi, dword ptr [ebp + 0ch]
L5597e1:
    jg near ptr L559b6d
L5597e7:
    mov edx, dword ptr [ebp - 010h]
L5597ea:
    add ebx, edi
L5597ec:
    mov eax, edi
L5597ee:
    sub eax, dword ptr [ebp + 010h]
L5597f1:
    mov dword ptr [ebp - 01ch], ebx
L5597f4:
    lea ecx, [eax*4]
L5597fb:
    mov dword ptr [ebp - 0ch], eax
L5597fe:
    mov dword ptr [ebp - 024h], ecx
L559801:
    mov dword ptr [ebp - 010h], edx
L559804:
    jmp short L559809
L559806:
    mov eax, dword ptr [ebp - 0ch]
L559809:
    mov ecx, dword ptr [ebp - 8]
L55980c:
    mov edx, dword ptr [ebp - 020h]
L55980f:
    mov dword ptr [ebp - 03ch], ecx
L559812:
    mov ecx, dword ptr [edx + 098h]
L559818:
    mov edx, dword ptr [ebp - 024h]
L55981b:
    add edx, ecx
L55981d:
    mov dword ptr [ebp - 040h], edx
L559820:
    mov edx, dword ptr [ebp - 014h]
L559823:
    mov dword ptr [ebp - 044h], edx
L559826:
    mov edx, dword ptr [ebp + 0ch]
L559829:
    cmp eax, edi
L55982b:
    jl short L559835
L55982d:
    cmp ebx, edx
L55982f:
    jle near ptr L559979
L559835:
    mov dword ptr [ebp - 03ch], esi
L559838:
    cmp eax, edx
L55983a:
    jle short L559840
L55983c:
    mov edi, edx
L55983e:
    jmp short L559846
L559840:
    cmp eax, edi
L559842:
    jl short L559846
L559844:
    mov edi, eax
L559846:
    mov eax, dword ptr [ebp + 0ch]
L559849:
    cmp ebx, eax
L55984b:
    jg short L559856
L55984d:
    mov eax, dword ptr [ebp + 8]
L559850:
    cmp ebx, eax
L559852:
    jl short L559856
L559854:
    mov eax, ebx
L559856:
    sub eax, edi
L559858:
    inc eax
L559859:
    lea edx, [eax*4]
L559860:
    push edx
L559861:
    lea ecx, [ecx + edi*4]
L559864:
    push 0
L559866:
    push esi
L559867:
    mov dword ptr [ebp - 044h], eax
L55986a:
    mov dword ptr [ebp - 040h], ecx
L55986d:
    call ?_V_memset@@YAXPAXHH@Z
L559872:
    mov edx, dword ptr [ebp - 0ch]
L559875:
    add esp, 0ch
L559878:
    cmp edx, ebx
L55987a:
    jg near ptr L559979
L559880:
    mov ecx, ebx
L559882:
    mov eax, edx
L559884:
    sub ecx, eax
L559886:
    inc ecx
L559887:
    cmp ecx, 4
L55988a:
    jl near ptr L559942
L559890:
    mov ecx, dword ptr [ebp - 8]
L559893:
    add eax, 2
L559896:
    mov dword ptr [ebp - 018h], eax
L559899:
    add ecx, 8
L55989c:
    mov ebx, dword ptr [ebp + 0ch]
L55989f:
    cmp edx, ebx
L5598a1:
    jle short L5598a7
L5598a3:
    mov eax, ebx
L5598a5:
    jmp short L5598b0
L5598a7:
    mov eax, dword ptr [ebp + 8]
L5598aa:
    cmp edx, eax
L5598ac:
    jl short L5598b0
L5598ae:
    mov eax, edx
L5598b0:
    movss xmm0, dword ptr [ecx - 8]
L5598b5:
    sub eax, edi
L5598b7:
    addss xmm0, dword ptr [esi + eax*4]
L5598bc:
    movss dword ptr [esi + eax*4], xmm0
L5598c1:
    mov eax, dword ptr [ebp - 018h]
L5598c4:
    dec eax
L5598c5:
    cmp eax, ebx
L5598c7:
    jg short L5598d0
L5598c9:
    mov ebx, dword ptr [ebp + 8]
L5598cc:
    cmp eax, ebx
L5598ce:
    jge short L5598d2
L5598d0:
    mov eax, ebx
L5598d2:
    movss xmm0, dword ptr [ecx - 4]
L5598d7:
    mov ebx, dword ptr [ebp - 018h]
L5598da:
    sub eax, edi
L5598dc:
    addss xmm0, dword ptr [esi + eax*4]
L5598e1:
    movss dword ptr [esi + eax*4], xmm0
L5598e6:
    mov eax, dword ptr [ebp + 0ch]
L5598e9:
    cmp ebx, eax
L5598eb:
    jg short L5598f6
L5598ed:
    mov eax, dword ptr [ebp + 8]
L5598f0:
    cmp ebx, eax
L5598f2:
    jl short L5598f6
L5598f4:
    mov eax, ebx
L5598f6:
    movss xmm0, dword ptr [ecx]
L5598fa:
    sub eax, edi
L5598fc:
    addss xmm0, dword ptr [esi + eax*4]
L559901:
    movss dword ptr [esi + eax*4], xmm0
L559906:
    lea eax, [ebx + 1]
L559909:
    mov ebx, dword ptr [ebp + 0ch]
L55990c:
    cmp eax, ebx
L55990e:
    jg short L559917
L559910:
    mov ebx, dword ptr [ebp + 8]
L559913:
    cmp eax, ebx
L559915:
    jge short L559919
L559917:
    mov eax, ebx
L559919:
    movss xmm0, dword ptr [ecx + 4]
L55991e:
    mov ebx, dword ptr [ebp - 01ch]
L559921:
    add dword ptr [ebp - 018h], 4
L559925:
    sub eax, edi
L559927:
    addss xmm0, dword ptr [esi + eax*4]
L55992c:
    movss dword ptr [esi + eax*4], xmm0
L559931:
    add edx, 4
L559934:
    lea eax, [ebx - 3]
L559937:
    add ecx, 010h
L55993a:
    cmp edx, eax
L55993c:
    jle near ptr L55989c
L559942:
    cmp edx, ebx
L559944:
    jg short L559979
L559946:
    mov ecx, dword ptr [ebp - 8]
L559949:
    mov eax, edx
L55994b:
    sub eax, dword ptr [ebp - 0ch]
L55994e:
    lea ecx, [ecx + eax*4]
L559951:
    mov eax, dword ptr [ebp + 0ch]
L559954:
    cmp edx, eax
L559956:
    jg short L559961
L559958:
    mov eax, dword ptr [ebp + 8]
L55995b:
    cmp edx, eax
L55995d:
    jl short L559961
L55995f:
    mov eax, edx
L559961:
    movss xmm0, dword ptr [ecx]
L559965:
    sub eax, edi
L559967:
    addss xmm0, dword ptr [esi + eax*4]
L55996c:
    inc edx
L55996d:
    add ecx, 4
L559970:
    movss dword ptr [esi + eax*4], xmm0
L559975:
    cmp edx, ebx
L559977:
    jle short L559951
L559979:
    mov edx, dword ptr [ebp - 044h]
L55997c:
    mov eax, dword ptr [ebp - 03ch]
L55997f:
    mov ecx, dword ptr [ebp - 040h]
L559982:
    push edx
L559983:
    push eax
L559984:
    push ecx
L559985:
    lea edx, [ebp - 048h]
L559988:
    push edx
L559989:
    call movieobjects_weighted_color_sum
L55998e:
    mov edi, dword ptr [ebp - 02ch]
L559991:
    mov ecx, dword ptr [ebp - 034h]
L559994:
    mov dword ptr [ebp - 01ch], eax
L559997:
    mov eax, edi
L559999:
    lea edx, [eax + 1]
L55999c:
    add esp, 010h
L55999f:
    cmp edx, ecx
L5599a1:
    jle short L5599b2
L5599a3:
    sub eax, ecx
L5599a5:
    inc eax
L5599a6:
    push eax
L5599a7:
    lea ecx, [ebp - 038h]
L5599aa:
    call ?Grow@?$CUtlMemory@HH@@QAEXH@Z
L5599af:
    mov eax, dword ptr [ebp - 02ch]
L5599b2:
    mov ecx, dword ptr [ebp - 038h]
L5599b5:
    inc eax
L5599b6:
    mov dword ptr [ebp - 02ch], eax
L5599b9:
    sub eax, edi
L5599bb:
    dec eax
L5599bc:
    mov dword ptr [ebp - 028h], ecx
L5599bf:
    test eax, eax
L5599c1:
    jle short L5599db
L5599c3:
    add eax, eax
L5599c5:
    add eax, eax
L5599c7:
    lea ecx, [ecx + edi*4]
L5599ca:
    push eax
L5599cb:
    push ecx
L5599cc:
    add ecx, 4
L5599cf:
    push ecx
L5599d0:
    call ?_V_memmove@@YAXPAXPBXH@Z
L5599d5:
    mov ecx, dword ptr [ebp - 038h]
L5599d8:
    add esp, 0ch
L5599db:
    lea edi, [ecx + edi*4]
L5599de:
    test edi, edi
L5599e0:
    je short L5599e9
L5599e2:
    mov ecx, dword ptr [ebp - 01ch]
L5599e5:
    mov edx, dword ptr [ecx]
L5599e7:
    mov dword ptr [edi], edx
L5599e9:
    add dword ptr [ebp - 024h], 4
L5599ed:
    mov edi, dword ptr [ebp + 8]
L5599f0:
    mov eax, 1
L5599f5:
    add dword ptr [ebp - 0ch], eax
L5599f8:
    add ebx, eax
L5599fa:
    sub dword ptr [ebp - 010h], eax
L5599fd:
    mov dword ptr [ebp - 01ch], ebx
L559a00:
    jne near ptr L559806
L559a06:
    cmp edi, dword ptr [ebp + 0ch]
L559a09:
    jg near ptr L559b6d
L559a0f:
    mov esi, dword ptr [ebp - 038h]
L559a12:
    movss xmm1, dword ptr [ebp + 018h]
L559a17:
    add esi, 2
L559a1a:
    db 08dh, 09bh, 000h, 000h, 000h, 000h
L559a20:
    mov eax, dword ptr [ebp - 020h]
L559a23:
    mov ecx, dword ptr [eax + 068h]
L559a26:
    lea ebx, [edi*4]
L559a2d:
    db 08bh, 004h, 00bh
L559a30:
    mov ecx, dword ptr [ebp + 014h]
L559a33:
    mov edx, dword ptr [ecx]
L559a35:
    cmp eax, edx
L559a37:
    jl near ptr L559b60
L559a3d:
    mov ecx, dword ptr [ecx + 0ch]
L559a40:
    mov dword ptr [ebp - 014h], ecx
L559a43:
    cmp eax, ecx
L559a45:
    jg near ptr L559b60
L559a4b:
    mov ecx, dword ptr [ebp + 014h]
L559a4e:
    mov ecx, dword ptr [ecx + 4]
L559a51:
    movaps xmm0, xmm1
L559a54:
    cmp eax, ecx
L559a56:
    jl short L559a65
L559a58:
    mov edx, dword ptr [ebp + 014h]
L559a5b:
    mov ecx, dword ptr [edx + 8]
L559a5e:
    cmp eax, ecx
L559a60:
    jle short L559a83
L559a62:
    mov edx, dword ptr [ebp - 014h]
L559a65:
    sub eax, edx
L559a67:
    xorps xmm0, xmm0
L559a6a:
    sub ecx, edx
L559a6c:
    cvtsi2sd xmm0, eax
L559a70:
    xorps xmm2, xmm2
L559a73:
    cvtsi2sd xmm2, ecx
L559a77:
    divsd xmm0, xmm2
L559a7b:
    cvtpd2ps xmm0, xmm0
L559a7f:
    mulss xmm0, xmm1
L559a83:
    mov ecx, dword ptr [ebp - 020h]
L559a86:
    mov eax, dword ptr [ecx + 098h]
L559a8c:
    db 00fh, 0b6h, 054h, 018h, 003h
L559a91:
    movss xmm1, dword ptr [__real@3f800000]
L559a99:
    add eax, ebx
L559a9b:
    movzx ebx, byte ptr [eax + 2]
L559a9f:
    xorps xmm2, xmm2
L559aa2:
    cvtsi2ss xmm2, edx
L559aa6:
    movzx edx, byte ptr [esi + 1]
L559aaa:
    add ecx, 098h
L559ab0:
    xorps xmm3, xmm3
L559ab3:
    cvtsi2ss xmm3, edx
L559ab7:
    mulss xmm3, xmm0
L559abb:
    subss xmm1, xmm0
L559abf:
    mulss xmm2, xmm1
L559ac3:
    addss xmm2, xmm3
L559ac7:
    cvttss2si edx, xmm2
L559acb:
    xorps xmm2, xmm2
L559ace:
    cvtsi2ss xmm2, ebx
L559ad2:
    movzx ebx, byte ptr [esi]
L559ad5:
    mulss xmm2, xmm1
L559ad9:
    xorps xmm3, xmm3
L559adc:
    cvtsi2ss xmm3, ebx
L559ae0:
    mulss xmm3, xmm0
L559ae4:
    addss xmm2, xmm3
L559ae8:
    cvttss2si ebx, xmm2
L559aec:
    mov dword ptr [ebp - 010h], ebx
L559aef:
    movzx ebx, byte ptr [eax + 1]
L559af3:
    movzx eax, byte ptr [eax]
L559af6:
    xorps xmm2, xmm2
L559af9:
    cvtsi2ss xmm2, ebx
L559afd:
    movzx ebx, byte ptr [esi - 1]
L559b01:
    mulss xmm2, xmm1
L559b05:
    xorps xmm3, xmm3
L559b08:
    cvtsi2ss xmm3, ebx
L559b0c:
    mulss xmm3, xmm0
L559b10:
    addss xmm2, xmm3
L559b14:
    cvttss2si ebx, xmm2
L559b18:
    mov dword ptr [ebp - 014h], ebx
L559b1b:
    movzx ebx, byte ptr [esi - 2]
L559b1f:
    xorps xmm2, xmm2
L559b22:
    cvtsi2ss xmm2, ebx
L559b26:
    mulss xmm2, xmm0
L559b2a:
    xorps xmm0, xmm0
L559b2d:
    cvtsi2ss xmm0, eax
L559b31:
    mulss xmm0, xmm1
L559b35:
    addss xmm2, xmm0
L559b39:
    cvttss2si eax, xmm2
L559b3d:
    mov byte ptr [ebp - 8], al
L559b40:
    movzx eax, byte ptr [ebp - 014h]
L559b44:
    mov byte ptr [ebp - 5], dl
L559b47:
    mov byte ptr [ebp - 7], al
L559b4a:
    movzx eax, byte ptr [ebp - 010h]
L559b4e:
    lea edx, [ebp - 8]
L559b51:
    push edx
L559b52:
    push edi
L559b53:
    mov byte ptr [ebp - 6], al
L559b56:
    call ?Set@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHABVColor@@@Z
L559b5b:
    movss xmm1, dword ptr [ebp + 018h]
L559b60:
    inc edi
L559b61:
    add esi, 4
L559b64:
    cmp edi, dword ptr [ebp + 0ch]
L559b67:
    jle near ptr L559a20
L559b6d:
    cmp dword ptr [ebp - 030h], 0
L559b71:
    jl short L559b8a
L559b73:
    mov eax, dword ptr [ebp - 038h]
L559b76:
    test eax, eax
L559b78:
    je short L559b8a
L559b7a:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L559b80:
    mov ecx, dword ptr [ecx]
L559b82:
    mov edx, dword ptr [ecx]
L559b84:
    push eax
L559b85:
    mov eax, dword ptr [edx + 014h]
L559b88:
    call eax
L559b8a:
    lea esp, [ebp - 054h]
L559b8d:
    pop edi
L559b8e:
    pop esi
L559b8f:
    pop ebx
L559b90:
    mov ecx, dword ptr [ebp - 4]
L559b93:
    xor ecx, ebp
L559b95:
    call @__security_check_cookie@4
L559b9a:
    mov esp, ebp
L559b9c:
    pop ebp
L559b9d:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@VColor@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
