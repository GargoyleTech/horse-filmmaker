.686p
.xmm
.model flat
OPTION CASEMAP:NONE

.code
PUBLIC _IfmParticleInitDefaultsMasked
_IfmParticleInitDefaultsMasked PROC
loc_5e2860:
    push ebp
loc_5e2861:
    mov ebp, esp
loc_5e2863:
    sub esp, 018h
loc_5e2866:
    push edi
loc_5e2867:
    mov edi, ecx
loc_5e2869:
    xor ecx, ecx
loc_5e286b:
    cmp dword ptr [ebp + 010h], ecx
loc_5e286e:
    je near ptr loc_5e2ae0
loc_5e2874:
    push ebx
loc_5e2875:
    push esi
loc_5e2876:
    mov dword ptr [ebp - 018h], ecx
loc_5e2879:
    mov dword ptr [ebp - 0ch], 1
loc_5e2880:
    mov dword ptr [ebp - 014h], ecx
loc_5e2883:
    lea esi, [ecx + 060h]
loc_5e2886:
    jmp short loc_5e2890
loc_5e2888:
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; alignment nop
loc_5e288f:
    nop
loc_5e2890:
    mov eax, dword ptr [ebp - 0ch]
loc_5e2893:
    test dword ptr [ebp + 010h], eax
loc_5e2896:
    je near ptr loc_5e2abc
loc_5e289c:
    cmp dword ptr [edi + esi + 0f8h], 0
loc_5e28a4:
    jbe near ptr loc_5e2abc
loc_5e28aa:
    test dword ptr [edi + 0ech], eax
loc_5e28b0:
    je near ptr loc_5e2abc
loc_5e28b6:
    mov eax, dword ptr [ebp + 8]
loc_5e28b9:
    mov edx, dword ptr [ebp + 0ch]
loc_5e28bc:
    mov ebx, dword ptr [edi + 0338h]
loc_5e28c2:
    add ebx, dword ptr [ebp - 014h]
loc_5e28c5:
    add edx, eax
loc_5e28c7:
    mov dword ptr [ebp - 010h], edx
loc_5e28ca:
    mov edx, 1
loc_5e28cf:
    rol edx, cl
loc_5e28d1:
    mov ecx, dword ptr [ebp - 010h]
loc_5e28d4:
    mov dword ptr [ebp - 4], eax
loc_5e28d7:
    mov dword ptr [ebp - 0ch], edx
loc_5e28da:
    cmp eax, ecx
loc_5e28dc:
    jge near ptr loc_5e2abc
loc_5e28e2:
    mov edx, ecx
loc_5e28e4:
    sub edx, eax
loc_5e28e6:
    cmp edx, 4
loc_5e28e9:
    jl near ptr loc_5e2a53
loc_5e28ef:
    mov ecx, dword ptr [ebp - 0ch]
loc_5e28f2:
    and ecx, 0628045h
loc_5e28f8:
    mov dword ptr [ebp - 8], ecx
loc_5e28fb:
    lea ecx, [eax + 1]
loc_5e28fe:
    mov edi, edi
loc_5e2900:
    mov eax, dword ptr [ebp - 4]
loc_5e2903:
    cdq
loc_5e2904:
    and edx, 3
loc_5e2907:
    add eax, edx
loc_5e2909:
    mov edx, dword ptr [ebp - 4]
loc_5e290c:
    sar eax, 2
loc_5e290f:
    imul eax, dword ptr [edi + esi + 0f8h]
loc_5e2917:
    and edx, 3
loc_5e291a:
    add eax, edx
loc_5e291c:
    cmp dword ptr [ebp - 8], 0
loc_5e2920:
    mov edx, dword ptr [edi + esi + 098h]
loc_5e2927:
    lea eax, [edx + eax*4]
loc_5e292a:
    je short loc_5e294a
loc_5e292c:
    movss xmm0, dword ptr [ebx]
loc_5e2930:
    movss xmm1, dword ptr [ebx + 010h]
loc_5e2935:
    movss xmm2, dword ptr [ebx + 020h]
loc_5e293a:
    movss dword ptr [eax], xmm0
loc_5e293e:
    movss dword ptr [eax + 010h], xmm1
loc_5e2943:
    movss dword ptr [eax + 020h], xmm2
loc_5e2948:
    jmp short loc_5e294e
loc_5e294a:
    fld dword ptr [ebx]
loc_5e294c:
    fstp dword ptr [eax]
loc_5e294e:
    mov eax, ecx
loc_5e2950:
    cdq
loc_5e2951:
    and edx, 3
loc_5e2954:
    add eax, edx
loc_5e2956:
    sar eax, 2
loc_5e2959:
    imul eax, dword ptr [edi + esi + 0f8h]
loc_5e2961:
    mov edx, ecx
loc_5e2963:
    and edx, 3
loc_5e2966:
    add eax, edx
loc_5e2968:
    cmp dword ptr [ebp - 8], 0
loc_5e296c:
    mov edx, dword ptr [edi + esi + 098h]
loc_5e2973:
    lea eax, [edx + eax*4]
loc_5e2976:
    je short loc_5e2996
loc_5e2978:
    movss xmm0, dword ptr [ebx]
loc_5e297c:
    movss xmm1, dword ptr [ebx + 010h]
loc_5e2981:
    movss xmm2, dword ptr [ebx + 020h]
loc_5e2986:
    movss dword ptr [eax], xmm0
loc_5e298a:
    movss dword ptr [eax + 010h], xmm1
loc_5e298f:
    movss dword ptr [eax + 020h], xmm2
loc_5e2994:
    jmp short loc_5e299a
loc_5e2996:
    fld dword ptr [ebx]
loc_5e2998:
    fstp dword ptr [eax]
loc_5e299a:
    lea eax, [ecx + 1]
loc_5e299d:
    cdq
loc_5e299e:
    and edx, 3
loc_5e29a1:
    add eax, edx
loc_5e29a3:
    sar eax, 2
loc_5e29a6:
    imul eax, dword ptr [edi + esi + 0f8h]
loc_5e29ae:
    lea edx, [ecx + 1]
loc_5e29b1:
    and edx, 3
loc_5e29b4:
    add eax, edx
loc_5e29b6:
    cmp dword ptr [ebp - 8], 0
loc_5e29ba:
    mov edx, dword ptr [edi + esi + 098h]
loc_5e29c1:
    lea eax, [edx + eax*4]
loc_5e29c4:
    je short loc_5e29e4
loc_5e29c6:
    movss xmm0, dword ptr [ebx]
loc_5e29ca:
    movss xmm1, dword ptr [ebx + 010h]
loc_5e29cf:
    movss xmm2, dword ptr [ebx + 020h]
loc_5e29d4:
    movss dword ptr [eax], xmm0
loc_5e29d8:
    movss dword ptr [eax + 010h], xmm1
loc_5e29dd:
    movss dword ptr [eax + 020h], xmm2
loc_5e29e2:
    jmp short loc_5e29e8
loc_5e29e4:
    fld dword ptr [ebx]
loc_5e29e6:
    fstp dword ptr [eax]
loc_5e29e8:
    lea eax, [ecx + 2]
loc_5e29eb:
    cdq
loc_5e29ec:
    and edx, 3
loc_5e29ef:
    add eax, edx
loc_5e29f1:
    sar eax, 2
loc_5e29f4:
    imul eax, dword ptr [edi + esi + 0f8h]
loc_5e29fc:
    lea edx, [ecx - 2]
loc_5e29ff:
    and edx, 3
loc_5e2a02:
    add eax, edx
loc_5e2a04:
    cmp dword ptr [ebp - 8], 0
loc_5e2a08:
    mov edx, dword ptr [edi + esi + 098h]
loc_5e2a0f:
    lea eax, [edx + eax*4]
loc_5e2a12:
    je short loc_5e2a32
loc_5e2a14:
    movss xmm0, dword ptr [ebx]
loc_5e2a18:
    movss xmm1, dword ptr [ebx + 010h]
loc_5e2a1d:
    movss xmm2, dword ptr [ebx + 020h]
loc_5e2a22:
    movss dword ptr [eax], xmm0
loc_5e2a26:
    movss dword ptr [eax + 010h], xmm1
loc_5e2a2b:
    movss dword ptr [eax + 020h], xmm2
loc_5e2a30:
    jmp short loc_5e2a36
loc_5e2a32:
    fld dword ptr [ebx]
loc_5e2a34:
    fstp dword ptr [eax]
loc_5e2a36:
    mov eax, dword ptr [ebp - 4]
loc_5e2a39:
    mov edx, dword ptr [ebp - 010h]
loc_5e2a3c:
    add eax, 4
loc_5e2a3f:
    add edx, -3
loc_5e2a42:
    add ecx, 4
loc_5e2a45:
    mov dword ptr [ebp - 4], eax
loc_5e2a48:
    cmp eax, edx
loc_5e2a4a:
    jl near ptr loc_5e2900
loc_5e2a50:
    mov ecx, dword ptr [ebp - 010h]
loc_5e2a53:
    cmp dword ptr [ebp - 4], ecx
loc_5e2a56:
    jge short loc_5e2abc
loc_5e2a58:
    mov eax, dword ptr [ebp - 0ch]
loc_5e2a5b:
    and eax, 0628045h
loc_5e2a60:
    mov dword ptr [ebp - 8], eax
loc_5e2a63:
    mov eax, dword ptr [ebp - 4]
loc_5e2a66:
    cdq
loc_5e2a67:
    and edx, 3
loc_5e2a6a:
    add eax, edx
loc_5e2a6c:
    mov edx, dword ptr [ebp - 4]
loc_5e2a6f:
    sar eax, 2
loc_5e2a72:
    imul eax, dword ptr [edi + esi + 0f8h]
loc_5e2a7a:
    mov ecx, edx
loc_5e2a7c:
    and ecx, 3
loc_5e2a7f:
    add eax, ecx
loc_5e2a81:
    cmp dword ptr [ebp - 8], 0
loc_5e2a85:
    mov ecx, dword ptr [edi + esi + 098h]
loc_5e2a8c:
    lea eax, [ecx + eax*4]
loc_5e2a8f:
    je short loc_5e2aaf
loc_5e2a91:
    movss xmm0, dword ptr [ebx]
loc_5e2a95:
    movss xmm1, dword ptr [ebx + 010h]
loc_5e2a9a:
    movss xmm2, dword ptr [ebx + 020h]
loc_5e2a9f:
    movss dword ptr [eax], xmm0
loc_5e2aa3:
    movss dword ptr [eax + 010h], xmm1
loc_5e2aa8:
    movss dword ptr [eax + 020h], xmm2
loc_5e2aad:
    jmp short loc_5e2ab3
loc_5e2aaf:
    fld dword ptr [ebx]
loc_5e2ab1:
    fstp dword ptr [eax]
loc_5e2ab3:
    inc edx
loc_5e2ab4:
    mov dword ptr [ebp - 4], edx
loc_5e2ab7:
    cmp edx, dword ptr [ebp - 010h]
loc_5e2aba:
    jl short loc_5e2a63
loc_5e2abc:
    mov ecx, dword ptr [ebp - 018h]
loc_5e2abf:
    mov edx, dword ptr [ebp - 0ch]
loc_5e2ac2:
    add dword ptr [ebp - 014h], 030h
loc_5e2ac6:
    inc ecx
loc_5e2ac7:
    add esi, 4
loc_5e2aca:
    rol edx, 1
loc_5e2acc:
    mov dword ptr [ebp - 018h], ecx
loc_5e2acf:
    mov dword ptr [ebp - 0ch], edx
loc_5e2ad2:
    cmp esi, 0c0h
loc_5e2ad8:
    jl near ptr loc_5e2890
loc_5e2ade:
    pop esi
loc_5e2adf:
    pop ebx
loc_5e2ae0:
    pop edi
loc_5e2ae1:
    mov esp, ebp
loc_5e2ae3:
    pop ebp
loc_5e2ae4:
    ret 0ch
_IfmParticleInitDefaultsMasked ENDP
END
