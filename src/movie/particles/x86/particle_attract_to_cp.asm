; C_OP_AttractToControlPoint::AddForces, RVA 0x5f4840.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN falloff_scale:DWORD
EXTERN negative_mask:DWORD
EXTERN four_zeros:DWORD
EXTERN four_epsilon:DWORD
EXTERN get_control_point_at_time:NEAR
EXTERN get_cp_transform_current:NEAR
EXTERN vector_rotate:NEAR
EXTERN four_power:NEAR
EXTERN check_cookie:NEAR
.code
PUBLIC attract_to_control_point
attract_to_control_point PROC
L5f4840:
    push ebx
L5f4841:
    mov ebx, esp
L5f4843:
    sub esp, 8
L5f4846:
    and esp, 0fffffff0h
L5f4849:
    add esp, 4
L5f484c:
    push ebp
L5f484d:
    mov ebp, dword ptr [ebx + 4]
L5f4850:
    mov dword ptr [esp + 4], ebp
L5f4854:
    mov ebp, esp
L5f4856:
    sub esp, 0f8h
L5f485c:
    mov eax, dword ptr [security_cookie]
L5f4861:
    xor eax, ebp
L5f4863:
    mov dword ptr [ebp - 4], eax
L5f4866:
    mov eax, dword ptr [ebx + 8]
L5f4869:
    push esi
L5f486a:
    mov esi, ecx
L5f486c:
    movss xmm0, dword ptr [esi + 07ch]
L5f4871:
    mulss xmm0, dword ptr [falloff_scale]
L5f4879:
    cvttss2si ecx, xmm0
L5f487d:
    movss xmm0, dword ptr [esi + 078h]
L5f4882:
    mulss xmm0, dword ptr [ebx + 014h]
L5f4887:
    xorps xmm0, xmmword ptr [negative_mask]
L5f488e:
    push edi
L5f488f:
    mov edi, dword ptr [ebx + 0ch]
L5f4892:
    xorps xmm1, xmm1
L5f4895:
    movss xmm1, xmm0
L5f4899:
    lea edx, [ebp - 064h]
L5f489c:
    push edx
L5f489d:
    movaps xmm0, xmm1
L5f48a0:
    shufps xmm0, xmm0, 0
L5f48a4:
    push ecx
L5f48a5:
    mov dword ptr [ebp - 048h], eax
L5f48a8:
    mov eax, dword ptr [esi + 080h]
L5f48ae:
    movaps xmmword ptr [ebp - 090h], xmm0
L5f48b5:
    movss xmm0, dword ptr [edi + 034h]
L5f48ba:
    mov dword ptr [ebp - 04ch], ecx
L5f48bd:
    movss dword ptr [esp], xmm0
L5f48c2:
    push eax
L5f48c3:
    mov ecx, edi
L5f48c5:
    call get_control_point_at_time
L5f48ca:
    cmp byte ptr [esi + 08ch], 0
L5f48d1:
    mov ecx, dword ptr [esi + 074h]
L5f48d4:
    movq xmm0, qword ptr [esi + 06ch]
L5f48d9:
    movq qword ptr [ebp - 058h], xmm0
L5f48de:
    mov dword ptr [ebp - 050h], ecx
L5f48e1:
    je short L5f4909
L5f48e3:
    mov eax, dword ptr [esi + 080h]
L5f48e9:
    lea edx, [ebp - 040h]
L5f48ec:
    push edx
L5f48ed:
    push eax
L5f48ee:
    mov ecx, edi
L5f48f0:
    call get_cp_transform_current
L5f48f5:
    lea ecx, [ebp - 058h]
L5f48f8:
    push ecx
L5f48f9:
    lea edx, [ebp - 040h]
L5f48fc:
    push edx
L5f48fd:
    lea eax, [esi + 06ch]
L5f4900:
    push eax
L5f4901:
    call vector_rotate
L5f4906:
    add esp, 0ch
L5f4909:
    mov eax, dword ptr [esi + 084h]
L5f490f:
    test eax, eax
L5f4911:
    js short L5f4948
L5f4913:
    movss xmm0, dword ptr [edi + 034h]
L5f4918:
    lea ecx, [ebp - 07ch]
L5f491b:
    push ecx
L5f491c:
    push ecx
L5f491d:
    movss dword ptr [esp], xmm0
L5f4922:
    push eax
L5f4923:
    mov ecx, edi
L5f4925:
    call get_control_point_at_time
L5f492a:
    mov edx, dword ptr [esi + 088h]
L5f4930:
    movss xmm0, dword ptr [ebp + edx*4 - 07ch]
L5f4936:
    shufps xmm0, xmm0, 0
L5f493a:
    mulps xmm0, xmmword ptr [ebp - 090h]
L5f4941:
    movaps xmmword ptr [ebp - 090h], xmm0
L5f4948:
    movss xmm0, dword ptr [ebp - 058h]
L5f494d:
    mov esi, dword ptr [edi + 0f8h]
L5f4953:
    shufps xmm0, xmm0, 0
L5f4957:
    movaps xmmword ptr [ebp - 040h], xmm0
L5f495b:
    movss xmm0, dword ptr [ebp - 054h]
L5f4960:
    shufps xmm0, xmm0, 0
L5f4964:
    movaps xmmword ptr [ebp - 030h], xmm0
L5f4968:
    movss xmm0, dword ptr [ebp - 050h]
L5f496d:
    shufps xmm0, xmm0, 0
L5f4971:
    mov eax, 0aaaaaaabh
L5f4976:
    mul dword ptr [edi + 0158h]
L5f497c:
    mov eax, dword ptr [ebx + 010h]
L5f497f:
    movaps xmmword ptr [ebp - 020h], xmm0
L5f4983:
    movss xmm0, dword ptr [ebp - 064h]
L5f4988:
    shufps xmm0, xmm0, 0
L5f498c:
    movaps xmmword ptr [ebp - 0c0h], xmm0
L5f4993:
    movss xmm0, dword ptr [ebp - 060h]
L5f4998:
    shufps xmm0, xmm0, 0
L5f499c:
    movaps xmmword ptr [ebp - 0b0h], xmm0
L5f49a3:
    movss xmm0, dword ptr [ebp - 05ch]
L5f49a8:
    shr edx, 3
L5f49ab:
    shufps xmm0, xmm0, 0
L5f49af:
    movaps xmmword ptr [ebp - 0a0h], xmm0
L5f49b6:
    test eax, eax
L5f49b8:
    jle near ptr L5f4ae2
L5f49be:
    lea edi, [edx + edx*2]
L5f49c1:
    shl edi, 4
L5f49c4:
    mov dword ptr [ebp - 044h], eax
L5f49c7:
    movaps xmm2, xmmword ptr [esi]
L5f49ca:
    subps xmm2, xmmword ptr [ebp - 0c0h]
L5f49d1:
    movaps xmm3, xmmword ptr [esi + 010h]
L5f49d5:
    subps xmm3, xmmword ptr [ebp - 0b0h]
L5f49dc:
    movaps xmm4, xmmword ptr [esi + 020h]
L5f49e0:
    subps xmm4, xmmword ptr [ebp - 0a0h]
L5f49e7:
    mov eax, dword ptr [ebp - 04ch]
L5f49ea:
    movaps xmm0, xmm3
L5f49ed:
    mulps xmm0, xmm3
L5f49f0:
    movaps xmm1, xmm2
L5f49f3:
    mulps xmm1, xmm2
L5f49f6:
    addps xmm0, xmm1
L5f49f9:
    movaps xmm1, xmm4
L5f49fc:
    mulps xmm1, xmm4
L5f49ff:
    addps xmm0, xmm1
L5f4a02:
    movaps xmm1, xmmword ptr [four_zeros]
L5f4a09:
    sqrtps xmm0, xmm0
L5f4a0c:
    cmpeqps xmm1, xmm0
L5f4a10:
    andps xmm1, xmmword ptr [four_epsilon]
L5f4a17:
    orps xmm1, xmm0
L5f4a1a:
    movaps xmmword ptr [ebp - 080h], xmm0
L5f4a1e:
    rcpps xmm0, xmm1
L5f4a21:
    movaps xmm5, xmm0
L5f4a24:
    mulps xmm5, xmm0
L5f4a27:
    addps xmm0, xmm0
L5f4a2a:
    mulps xmm5, xmm1
L5f4a2d:
    subps xmm0, xmm5
L5f4a30:
    mulps xmm0, xmmword ptr [ebp - 090h]
L5f4a37:
    push eax
L5f4a38:
    lea ecx, [ebp - 080h]
L5f4a3b:
    mulps xmm2, xmm0
L5f4a3e:
    mulps xmm3, xmm0
L5f4a41:
    mulps xmm4, xmm0
L5f4a44:
    push ecx
L5f4a45:
    movaps xmmword ptr [ebp - 0f0h], xmm2
L5f4a4c:
    movaps xmmword ptr [ebp - 0e0h], xmm3
L5f4a53:
    movaps xmmword ptr [ebp - 0d0h], xmm4
L5f4a5a:
    call four_power
L5f4a5f:
    movaps xmm1, xmmword ptr [ebp - 0f0h]
L5f4a66:
    movaps xmm2, xmmword ptr [ebp - 0e0h]
L5f4a6d:
    movaps xmm3, xmmword ptr [ebp - 0d0h]
L5f4a74:
    movaps xmm4, xmmword ptr [ebp - 080h]
L5f4a78:
    mov ecx, dword ptr [ebp - 048h]
L5f4a7b:
    mulps xmm1, xmm0
L5f4a7e:
    mulps xmm2, xmm0
L5f4a81:
    mulps xmm3, xmm0
L5f4a84:
    movaps xmm0, xmmword ptr [four_epsilon]
L5f4a8b:
    cmpltps xmm0, xmm4
L5f4a8f:
    andps xmm2, xmm0
L5f4a92:
    andps xmm3, xmm0
L5f4a95:
    andps xmm1, xmm0
L5f4a98:
    movaps xmm0, xmmword ptr [ebp - 040h]
L5f4a9c:
    mulps xmm0, xmm1
L5f4a9f:
    movaps xmm1, xmmword ptr [ebp - 030h]
L5f4aa3:
    mov eax, ecx
L5f4aa5:
    mulps xmm1, xmm2
L5f4aa8:
    movaps xmm2, xmmword ptr [ebp - 020h]
L5f4aac:
    mulps xmm2, xmm3
L5f4aaf:
    movaps xmm3, xmmword ptr [eax]
L5f4ab2:
    addps xmm3, xmm0
L5f4ab5:
    movaps xmm0, xmmword ptr [eax + 010h]
L5f4ab9:
    addps xmm0, xmm1
L5f4abc:
    movaps xmmword ptr [eax + 010h], xmm0
L5f4ac0:
    movaps xmm0, xmmword ptr [eax + 020h]
L5f4ac4:
    add ecx, 030h
L5f4ac7:
    add esp, 8
L5f4aca:
    add esi, edi
L5f4acc:
    dec dword ptr [ebp - 044h]
L5f4acf:
    addps xmm0, xmm2
L5f4ad2:
    mov dword ptr [ebp - 048h], ecx
L5f4ad5:
    movaps xmmword ptr [eax], xmm3
L5f4ad8:
    movaps xmmword ptr [eax + 020h], xmm0
L5f4adc:
    jne near ptr L5f49c7
L5f4ae2:
    mov ecx, dword ptr [ebp - 4]
L5f4ae5:
    pop edi
L5f4ae6:
    xor ecx, ebp
L5f4ae8:
    pop esi
L5f4ae9:
    call check_cookie
L5f4aee:
    mov esp, ebp
L5f4af0:
    pop ebp
L5f4af1:
    mov esp, ebx
L5f4af3:
    pop ebx
L5f4af4:
    ret 014h
attract_to_control_point ENDP
END
