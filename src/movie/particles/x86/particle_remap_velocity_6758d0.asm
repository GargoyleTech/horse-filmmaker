.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN four_zeros:DWORD
EXTERN four_threes:DWORD
EXTERN four_halves:DWORD
EXTERN epsilon:DWORD
.code
PUBLIC remap_velocity
remap_velocity PROC
loc_6758d0:
    push ebp
loc_6758d1:
    mov ebp, esp
loc_6758d3:
    sub esp, 01ch
loc_6758d6:
    push esi
loc_6758d7:
    mov esi, dword ptr [ecx + 06ch]
loc_6758da:
    mov dword ptr [ebp - 0ch], ecx
loc_6758dd:
    mov eax, 1
loc_6758e2:
    mov ecx, esi
loc_6758e4:
    shl eax, cl
loc_6758e6:
    mov dword ptr [ebp - 4], esi
loc_6758e9:
    test al, 5
loc_6758eb:
    jne near ptr loc_675ad7
loc_6758f1:
    push edi
loc_6758f2:
    mov edi, dword ptr [ebp + 8]
loc_6758f5:
    mov eax, 0aaaaaaabh
loc_6758fa:
    mul dword ptr [edi + 0160h]
loc_675900:
    shr edx, 3
loc_675903:
    mov dword ptr [ebp - 018h], edx
loc_675906:
    mov eax, 0aaaaaaabh
loc_67590b:
    mul dword ptr [edi + 0158h]
loc_675911:
    mov ecx, dword ptr [edi + 0100h]
loc_675917:
    shr edx, 3
loc_67591a:
    mov esi, dword ptr [edi + 0f8h]
loc_675920:
    mov dword ptr [ebp - 010h], edx
loc_675923:
    mov edx, dword ptr [ebp - 4]
loc_675926:
    mov eax, 0aaaaaaabh
loc_67592b:
    mul dword ptr [edi + edx*4 + 0158h]
loc_675932:
    mov eax, dword ptr [ebp - 0ch]
loc_675935:
    mov eax, dword ptr [eax + 06ch]
loc_675938:
    mov eax, dword ptr [edi + eax*4 + 0f8h]
loc_67593f:
    shr edx, 3
loc_675942:
    mov dword ptr [ebp - 4], edx
loc_675945:
    mov edx, dword ptr [edi + 030h]
loc_675948:
    mov dword ptr [ebp + 8], edx
loc_67594b:
    mov edx, dword ptr [ebp - 0ch]
loc_67594e:
    cmp byte ptr [edx + 074h], 0
loc_675952:
    je near ptr loc_675a4a
loc_675958:
    mov edi, dword ptr [ebp - 010h]
loc_67595b:
    movss xmm6, dword ptr [edx + 070h]
loc_675960:
    mov edx, dword ptr [ebp - 4]
loc_675963:
    lea edi, [edi + edi*2]
loc_675966:
    shl edi, 4
loc_675969:
    mov dword ptr [ebp - 4], edi
loc_67596c:
    mov edi, dword ptr [ebp - 018h]
loc_67596f:
    lea edx, [edx + edx*2]
loc_675972:
    lea edi, [edi + edi*2]
loc_675975:
    shl edx, 4
loc_675978:
    shl edi, 4
loc_67597b:
    shufps xmm6, xmm6, 0
loc_67597f:
    mov dword ptr [ebp - 0ch], edi
loc_675982:
    movaps xmm5, xmmword ptr [esi]
loc_675985:
    subps xmm5, xmmword ptr [ecx]
loc_675988:
    movaps xmm2, xmmword ptr [esi + 010h]
loc_67598c:
    subps xmm2, xmmword ptr [ecx + 010h]
loc_675990:
    movaps xmm3, xmmword ptr [esi + 020h]
loc_675994:
    subps xmm3, xmmword ptr [ecx + 020h]
loc_675998:
    movaps xmm0, xmm2
loc_67599b:
    mulps xmm0, xmm2
loc_67599e:
    movaps xmm1, xmm5
loc_6759a1:
    mulps xmm1, xmm5
loc_6759a4:
    addps xmm0, xmm1
loc_6759a7:
    movaps xmm1, xmm3
loc_6759aa:
    mulps xmm1, xmm3
loc_6759ad:
    addps xmm0, xmm1
loc_6759b0:
    movaps xmm1, xmmword ptr [four_zeros]
loc_6759b7:
    sqrtps xmm4, xmm0
loc_6759ba:
    cmpltps xmm1, xmm4
loc_6759be:
    rsqrtps xmm4, xmm0
loc_6759c1:
    movaps xmm7, xmm4
loc_6759c4:
    mulps xmm7, xmm4
loc_6759c7:
    mulps xmm7, xmm0
loc_6759ca:
    movaps xmm0, xmmword ptr [four_threes]
loc_6759d1:
    subps xmm0, xmm7
loc_6759d4:
    mulps xmm0, xmm4
loc_6759d7:
    mulps xmm0, xmmword ptr [four_halves]
loc_6759de:
    movaps xmm4, xmm0
loc_6759e1:
    movmskps edi, xmm1
loc_6759e4:
    mulps xmm4, xmm5
loc_6759e7:
    mulps xmm2, xmm0
loc_6759ea:
    mulps xmm3, xmm0
loc_6759ed:
    mulps xmm4, xmm6
loc_6759f0:
    mulps xmm2, xmm6
loc_6759f3:
    mulps xmm3, xmm6
loc_6759f6:
    test edi, edi
loc_6759f8:
    je short loc_675a31
loc_6759fa:
    movaps xmm5, xmmword ptr [eax]
loc_6759fd:
    andps xmm4, xmm1
loc_675a00:
    movaps xmm0, xmm1
loc_675a03:
    andnps xmm0, xmm5
loc_675a06:
    movaps xmm5, xmmword ptr [eax + 010h]
loc_675a0a:
    orps xmm0, xmm4
loc_675a0d:
    movaps xmm4, xmm1
loc_675a10:
    andps xmm2, xmm1
loc_675a13:
    andnps xmm4, xmm5
loc_675a16:
    orps xmm2, xmm4
loc_675a19:
    movaps xmm4, xmmword ptr [eax + 020h]
loc_675a1d:
    andps xmm3, xmm1
loc_675a20:
    andnps xmm1, xmm4
loc_675a23:
    orps xmm3, xmm1
loc_675a26:
    movaps xmmword ptr [eax], xmm0
loc_675a29:
    movaps xmmword ptr [eax + 010h], xmm2
loc_675a2d:
    movaps xmmword ptr [eax + 020h], xmm3
loc_675a31:
    add esi, dword ptr [ebp - 4]
loc_675a34:
    add ecx, dword ptr [ebp - 0ch]
loc_675a37:
    add eax, edx
loc_675a39:
    dec dword ptr [ebp + 8]
loc_675a3c:
    jne near ptr loc_675982
loc_675a42:
    pop edi
loc_675a43:
    pop esi
loc_675a44:
    mov esp, ebp
loc_675a46:
    pop ebp
loc_675a47:
    ret 0ch
loc_675a4a:
    movss xmm1, dword ptr [edi + 04ch]
loc_675a4f:
    movsd xmm0, qword ptr [epsilon]
loc_675a57:
    cvtps2pd xmm2, xmm1
loc_675a5a:
    comisd xmm0, xmm2
loc_675a5e:
    ja short loc_675a66
loc_675a60:
    xorps xmm0, xmm0
loc_675a63:
    cvtps2pd xmm0, xmm1
loc_675a66:
    mov edi, dword ptr [ebp - 010h]
loc_675a69:
    movss xmm1, dword ptr [edx + 070h]
loc_675a6e:
    mov edx, dword ptr [ebp - 4]
loc_675a71:
    lea edi, [edi + edi*2]
loc_675a74:
    shl edi, 4
loc_675a77:
    mov dword ptr [ebp - 4], edi
loc_675a7a:
    mov edi, dword ptr [ebp - 018h]
loc_675a7d:
    cvtps2pd xmm1, xmm1
loc_675a80:
    divsd xmm1, xmm0
loc_675a84:
    xorps xmm3, xmm3
loc_675a87:
    lea edx, [edx + edx*2]
loc_675a8a:
    cvtpd2ps xmm0, xmm1
loc_675a8e:
    lea edi, [edi + edi*2]
loc_675a91:
    movss xmm3, xmm0
loc_675a95:
    shl edx, 4
loc_675a98:
    shufps xmm3, xmm3, 0
loc_675a9c:
    shl edi, 4
loc_675a9f:
    nop 
loc_675aa0:
    movaps xmm0, xmmword ptr [esi]
loc_675aa3:
    movaps xmm1, xmmword ptr [esi + 010h]
loc_675aa7:
    movaps xmm2, xmmword ptr [esi + 020h]
loc_675aab:
    subps xmm0, xmmword ptr [ecx]
loc_675aae:
    subps xmm1, xmmword ptr [ecx + 010h]
loc_675ab2:
    subps xmm2, xmmword ptr [ecx + 020h]
loc_675ab6:
    add esi, dword ptr [ebp - 4]
loc_675ab9:
    mulps xmm0, xmm3
loc_675abc:
    mulps xmm1, xmm3
loc_675abf:
    mulps xmm2, xmm3
loc_675ac2:
    movaps xmmword ptr [eax], xmm0
loc_675ac5:
    movaps xmmword ptr [eax + 010h], xmm1
loc_675ac9:
    movaps xmmword ptr [eax + 020h], xmm2
loc_675acd:
    add eax, edx
loc_675acf:
    add ecx, edi
loc_675ad1:
    dec dword ptr [ebp + 8]
loc_675ad4:
    jne short loc_675aa0
loc_675ad6:
    pop edi
loc_675ad7:
    pop esi
loc_675ad8:
    mov esp, ebp
loc_675ada:
    pop ebp
loc_675adb:
    ret 0ch
remap_velocity ENDP
END
