.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@HH@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN movieobjects_weighted_dmetime_sum:NEAR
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
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@VDmeTime_t@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@VDmeTime_t@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L569810:
    push ebp
L569811:
    mov ebp, esp
L569813:
    sub esp, 048h
L569816:
    mov eax, dword ptr [___security_cookie]
L56981b:
    xor eax, ebp
L56981d:
    mov dword ptr [ebp - 4], eax
L569820:
    mov eax, dword ptr [ecx]
L569822:
    mov edx, dword ptr [eax + 0cch]
L569828:
    push ebx
L569829:
    push esi
L56982a:
    push edi
L56982b:
    mov dword ptr [ebp - 020h], ecx
L56982e:
    call edx
L569830:
    mov ebx, dword ptr [ebp + 010h]
L569833:
    mov eax, ebx
L569835:
    imul eax, ebx
L569838:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L56983f:
    mov dword ptr [ebp - 010h], eax
L569842:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L569847:
    jb short L56986b
L569849:
    lea esi, [ebx + ebx + 1]
L56984d:
    lea eax, [esi*4 + 0fh]
L569854:
    and eax, 0fffffff0h
L569857:
    call __alloca_probe_16
L56985c:
    mov eax, esp
L56985e:
    push esi
L56985f:
    push eax
L569860:
    mov dword ptr [ebp - 010h], eax
L569863:
    call movieobjects_generate_binomial_kernel
L569868:
    add esp, 8
L56986b:
    mov eax, dword ptr [ebp + 0ch]
L56986e:
    mov edi, dword ptr [ebp + 8]
L569871:
    sub eax, edi
L569873:
    xor esi, esi
L569875:
    inc eax
L569876:
    mov dword ptr [ebp - 034h], esi
L569879:
    mov dword ptr [ebp - 014h], eax
L56987c:
    mov dword ptr [ebp - 030h], eax
L56987f:
    mov dword ptr [ebp - 02ch], esi
L569882:
    cmp eax, esi
L569884:
    je short L56989d
L569886:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L56988c:
    mov ecx, dword ptr [ecx]
L56988e:
    mov edx, dword ptr [ecx]
L569890:
    mov edx, dword ptr [edx + 4]
L569893:
    add eax, eax
L569895:
    add eax, eax
L569897:
    push eax
L569898:
    call edx
L56989a:
    mov dword ptr [ebp - 034h], eax
L56989d:
    mov eax, dword ptr [ebp - 034h]
L5698a0:
    mov dword ptr [ebp - 024h], eax
L5698a3:
    lea eax, [ebx + ebx + 1]
L5698a7:
    mov dword ptr [ebp - 038h], eax
L5698aa:
    lea eax, [eax*4 + 0fh]
L5698b1:
    and eax, 0fffffff0h
L5698b4:
    mov dword ptr [ebp - 028h], esi
L5698b7:
    call __alloca_probe_16
L5698bc:
    mov esi, esp
L5698be:
    cmp edi, dword ptr [ebp + 0ch]
L5698c1:
    jg near ptr L569bb9
L5698c7:
    mov edx, dword ptr [ebp - 014h]
L5698ca:
    add ebx, edi
L5698cc:
    mov eax, edi
L5698ce:
    sub eax, dword ptr [ebp + 010h]
L5698d1:
    mov dword ptr [ebp - 01ch], ebx
L5698d4:
    lea ecx, [eax*4]
L5698db:
    mov dword ptr [ebp - 0ch], eax
L5698de:
    mov dword ptr [ebp - 8], ecx
L5698e1:
    mov dword ptr [ebp - 014h], edx
L5698e4:
    jmp short L5698e9
L5698e6:
    mov eax, dword ptr [ebp - 0ch]
L5698e9:
    mov ecx, dword ptr [ebp - 010h]
L5698ec:
    mov edx, dword ptr [ebp - 020h]
L5698ef:
    mov dword ptr [ebp - 03ch], ecx
L5698f2:
    mov ecx, dword ptr [edx + 098h]
L5698f8:
    mov edx, dword ptr [ebp - 8]
L5698fb:
    add edx, ecx
L5698fd:
    mov dword ptr [ebp - 040h], edx
L569900:
    mov edx, dword ptr [ebp - 038h]
L569903:
    mov dword ptr [ebp - 044h], edx
L569906:
    mov edx, dword ptr [ebp + 0ch]
L569909:
    cmp eax, edi
L56990b:
    jl short L569915
L56990d:
    cmp ebx, edx
L56990f:
    jle near ptr L569a59
L569915:
    mov dword ptr [ebp - 03ch], esi
L569918:
    cmp eax, edx
L56991a:
    jle short L569920
L56991c:
    mov edi, edx
L56991e:
    jmp short L569926
L569920:
    cmp eax, edi
L569922:
    jl short L569926
L569924:
    mov edi, eax
L569926:
    mov eax, dword ptr [ebp + 0ch]
L569929:
    cmp ebx, eax
L56992b:
    jg short L569936
L56992d:
    mov eax, dword ptr [ebp + 8]
L569930:
    cmp ebx, eax
L569932:
    jl short L569936
L569934:
    mov eax, ebx
L569936:
    sub eax, edi
L569938:
    inc eax
L569939:
    lea edx, [eax*4]
L569940:
    push edx
L569941:
    lea ecx, [ecx + edi*4]
L569944:
    push 0
L569946:
    push esi
L569947:
    mov dword ptr [ebp - 044h], eax
L56994a:
    mov dword ptr [ebp - 040h], ecx
L56994d:
    call ?_V_memset@@YAXPAXHH@Z
L569952:
    mov edx, dword ptr [ebp - 0ch]
L569955:
    add esp, 0ch
L569958:
    cmp edx, ebx
L56995a:
    jg near ptr L569a59
L569960:
    mov ecx, ebx
L569962:
    mov eax, edx
L569964:
    sub ecx, eax
L569966:
    inc ecx
L569967:
    cmp ecx, 4
L56996a:
    jl near ptr L569a22
L569970:
    mov ecx, dword ptr [ebp - 010h]
L569973:
    add eax, 2
L569976:
    mov dword ptr [ebp - 018h], eax
L569979:
    add ecx, 8
L56997c:
    mov ebx, dword ptr [ebp + 0ch]
L56997f:
    cmp edx, ebx
L569981:
    jle short L569987
L569983:
    mov eax, ebx
L569985:
    jmp short L569990
L569987:
    mov eax, dword ptr [ebp + 8]
L56998a:
    cmp edx, eax
L56998c:
    jl short L569990
L56998e:
    mov eax, edx
L569990:
    movss xmm0, dword ptr [ecx - 8]
L569995:
    sub eax, edi
L569997:
    addss xmm0, dword ptr [esi + eax*4]
L56999c:
    movss dword ptr [esi + eax*4], xmm0
L5699a1:
    mov eax, dword ptr [ebp - 018h]
L5699a4:
    dec eax
L5699a5:
    cmp eax, ebx
L5699a7:
    jg short L5699b0
L5699a9:
    mov ebx, dword ptr [ebp + 8]
L5699ac:
    cmp eax, ebx
L5699ae:
    jge short L5699b2
L5699b0:
    mov eax, ebx
L5699b2:
    movss xmm0, dword ptr [ecx - 4]
L5699b7:
    mov ebx, dword ptr [ebp - 018h]
L5699ba:
    sub eax, edi
L5699bc:
    addss xmm0, dword ptr [esi + eax*4]
L5699c1:
    movss dword ptr [esi + eax*4], xmm0
L5699c6:
    mov eax, dword ptr [ebp + 0ch]
L5699c9:
    cmp ebx, eax
L5699cb:
    jg short L5699d6
L5699cd:
    mov eax, dword ptr [ebp + 8]
L5699d0:
    cmp ebx, eax
L5699d2:
    jl short L5699d6
L5699d4:
    mov eax, ebx
L5699d6:
    movss xmm0, dword ptr [ecx]
L5699da:
    sub eax, edi
L5699dc:
    addss xmm0, dword ptr [esi + eax*4]
L5699e1:
    movss dword ptr [esi + eax*4], xmm0
L5699e6:
    lea eax, [ebx + 1]
L5699e9:
    mov ebx, dword ptr [ebp + 0ch]
L5699ec:
    cmp eax, ebx
L5699ee:
    jg short L5699f7
L5699f0:
    mov ebx, dword ptr [ebp + 8]
L5699f3:
    cmp eax, ebx
L5699f5:
    jge short L5699f9
L5699f7:
    mov eax, ebx
L5699f9:
    movss xmm0, dword ptr [ecx + 4]
L5699fe:
    mov ebx, dword ptr [ebp - 01ch]
L569a01:
    add dword ptr [ebp - 018h], 4
L569a05:
    sub eax, edi
L569a07:
    addss xmm0, dword ptr [esi + eax*4]
L569a0c:
    movss dword ptr [esi + eax*4], xmm0
L569a11:
    add edx, 4
L569a14:
    lea eax, [ebx - 3]
L569a17:
    add ecx, 010h
L569a1a:
    cmp edx, eax
L569a1c:
    jle near ptr L56997c
L569a22:
    cmp edx, ebx
L569a24:
    jg short L569a59
L569a26:
    mov ecx, dword ptr [ebp - 010h]
L569a29:
    mov eax, edx
L569a2b:
    sub eax, dword ptr [ebp - 0ch]
L569a2e:
    lea ecx, [ecx + eax*4]
L569a31:
    mov eax, dword ptr [ebp + 0ch]
L569a34:
    cmp edx, eax
L569a36:
    jg short L569a41
L569a38:
    mov eax, dword ptr [ebp + 8]
L569a3b:
    cmp edx, eax
L569a3d:
    jl short L569a41
L569a3f:
    mov eax, edx
L569a41:
    movss xmm0, dword ptr [ecx]
L569a45:
    sub eax, edi
L569a47:
    addss xmm0, dword ptr [esi + eax*4]
L569a4c:
    inc edx
L569a4d:
    add ecx, 4
L569a50:
    movss dword ptr [esi + eax*4], xmm0
L569a55:
    cmp edx, ebx
L569a57:
    jle short L569a31
L569a59:
    mov edx, dword ptr [ebp - 044h]
L569a5c:
    mov eax, dword ptr [ebp - 03ch]
L569a5f:
    mov ecx, dword ptr [ebp - 040h]
L569a62:
    push edx
L569a63:
    push eax
L569a64:
    push ecx
L569a65:
    lea edx, [ebp - 048h]
L569a68:
    push edx
L569a69:
    call movieobjects_weighted_dmetime_sum
L569a6e:
    mov edi, dword ptr [ebp - 028h]
L569a71:
    mov ecx, dword ptr [ebp - 030h]
L569a74:
    mov dword ptr [ebp - 01ch], eax
L569a77:
    mov eax, edi
L569a79:
    lea edx, [eax + 1]
L569a7c:
    add esp, 010h
L569a7f:
    cmp edx, ecx
L569a81:
    jle short L569a92
L569a83:
    sub eax, ecx
L569a85:
    inc eax
L569a86:
    push eax
L569a87:
    lea ecx, [ebp - 034h]
L569a8a:
    call ?Grow@?$CUtlMemory@HH@@QAEXH@Z
L569a8f:
    mov eax, dword ptr [ebp - 028h]
L569a92:
    mov ecx, dword ptr [ebp - 034h]
L569a95:
    inc eax
L569a96:
    mov dword ptr [ebp - 028h], eax
L569a99:
    sub eax, edi
L569a9b:
    dec eax
L569a9c:
    mov dword ptr [ebp - 024h], ecx
L569a9f:
    test eax, eax
L569aa1:
    jle short L569abb
L569aa3:
    add eax, eax
L569aa5:
    add eax, eax
L569aa7:
    lea ecx, [ecx + edi*4]
L569aaa:
    push eax
L569aab:
    push ecx
L569aac:
    add ecx, 4
L569aaf:
    push ecx
L569ab0:
    call ?_V_memmove@@YAXPAXPBXH@Z
L569ab5:
    mov ecx, dword ptr [ebp - 034h]
L569ab8:
    add esp, 0ch
L569abb:
    lea edi, [ecx + edi*4]
L569abe:
    test edi, edi
L569ac0:
    je short L569ac9
L569ac2:
    mov ecx, dword ptr [ebp - 01ch]
L569ac5:
    mov edx, dword ptr [ecx]
L569ac7:
    mov dword ptr [edi], edx
L569ac9:
    add dword ptr [ebp - 8], 4
L569acd:
    mov edi, dword ptr [ebp + 8]
L569ad0:
    mov eax, 1
L569ad5:
    add dword ptr [ebp - 0ch], eax
L569ad8:
    add ebx, eax
L569ada:
    sub dword ptr [ebp - 014h], eax
L569add:
    mov dword ptr [ebp - 01ch], ebx
L569ae0:
    jne near ptr L5698e6
L569ae6:
    cmp edi, dword ptr [ebp + 0ch]
L569ae9:
    jg near ptr L569bb9
L569aef:
    mov eax, dword ptr [ebp - 034h]
L569af2:
    movss xmm1, dword ptr [ebp + 018h]
L569af7:
    mov ebx, dword ptr [ebp + 014h]
L569afa:
    mov dword ptr [ebp - 8], eax
L569afd:
    db 08dh, 049h, 000h
L569b00:
    mov ecx, dword ptr [ebp - 020h]
L569b03:
    mov edx, dword ptr [ecx + 068h]
L569b06:
    mov eax, dword ptr [edx + edi*4]
L569b09:
    mov edx, dword ptr [ebx]
L569b0b:
    cmp eax, edx
L569b0d:
    jl near ptr L569bab
L569b13:
    mov esi, dword ptr [ebx + 0ch]
L569b16:
    cmp eax, esi
L569b18:
    jg near ptr L569bab
L569b1e:
    mov ecx, dword ptr [ebx + 4]
L569b21:
    movaps xmm0, xmm1
L569b24:
    cmp eax, ecx
L569b26:
    jge short L569b2e
L569b28:
    sub eax, edx
L569b2a:
    sub ecx, edx
L569b2c:
    jmp short L569b39
L569b2e:
    mov ecx, dword ptr [ebx + 8]
L569b31:
    cmp eax, ecx
L569b33:
    jle short L569b53
L569b35:
    sub eax, esi
L569b37:
    sub ecx, esi
L569b39:
    xorps xmm0, xmm0
L569b3c:
    cvtsi2sd xmm0, eax
L569b40:
    xorps xmm2, xmm2
L569b43:
    cvtsi2sd xmm2, ecx
L569b47:
    divsd xmm0, xmm2
L569b4b:
    cvtpd2ps xmm0, xmm0
L569b4f:
    mulss xmm0, xmm1
L569b53:
    mov ecx, dword ptr [ebp - 020h]
L569b56:
    mov eax, dword ptr [ecx + 098h]
L569b5c:
    movss xmm2, dword ptr [__real@3f800000]
L569b64:
    movd xmm1, dword ptr [eax + edi*4]
L569b69:
    mov edx, dword ptr [ebp - 8]
L569b6c:
    add ecx, 098h
L569b72:
    subss xmm2, xmm0
L569b76:
    cvtps2pd xmm2, xmm2
L569b79:
    cvtdq2pd xmm1, xmm1
L569b7d:
    mulsd xmm1, xmm2
L569b81:
    movd xmm2, dword ptr [edx]
L569b85:
    lea edx, [ebp - 038h]
L569b88:
    cvtdq2pd xmm2, xmm2
L569b8c:
    cvtss2sd xmm0, xmm0
L569b90:
    mulsd xmm2, xmm0
L569b94:
    push edx
L569b95:
    addsd xmm1, xmm2
L569b99:
    cvttsd2si eax, xmm1
L569b9d:
    push edi
L569b9e:
    mov dword ptr [ebp - 038h], eax
L569ba1:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L569ba6:
    movss xmm1, dword ptr [ebp + 018h]
L569bab:
    add dword ptr [ebp - 8], 4
L569baf:
    inc edi
L569bb0:
    cmp edi, dword ptr [ebp + 0ch]
L569bb3:
    jle near ptr L569b00
L569bb9:
    cmp dword ptr [ebp - 02ch], 0
L569bbd:
    jl short L569bd7
L569bbf:
    cmp dword ptr [ebp - 034h], 0
L569bc3:
    je short L569bd7
L569bc5:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L569bca:
    mov ecx, dword ptr [eax]
L569bcc:
    mov edx, dword ptr [ecx]
L569bce:
    mov eax, dword ptr [ebp - 034h]
L569bd1:
    mov edx, dword ptr [edx + 014h]
L569bd4:
    push eax
L569bd5:
    call edx
L569bd7:
    lea esp, [ebp - 054h]
L569bda:
    pop edi
L569bdb:
    pop esi
L569bdc:
    pop ebx
L569bdd:
    mov ecx, dword ptr [ebp - 4]
L569be0:
    xor ecx, ebp
L569be2:
    call @__security_check_cookie@4
L569be7:
    mov esp, ebp
L569be9:
    pop ebp
L569bea:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@VDmeTime_t@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
