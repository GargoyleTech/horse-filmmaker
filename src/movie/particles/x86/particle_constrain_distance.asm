; C_OP_ConstrainDistance::EnforceConstraint, RVA 0x5eb8f0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN get_control_point_at_time:NEAR
EXTERN four_halves:DWORD
EXTERN four_zeroes:DWORD
EXTERN four_threes:DWORD
EXTERN four_epsilon:DWORD
.code
PUBLIC constrain_distance
constrain_distance PROC
L5eb8f0:
    push ebx
L5eb8f1:
    mov ebx, esp
L5eb8f3:
    sub esp, 8
L5eb8f6:
    and esp, 0fffffff0h
L5eb8f9:
    add esp, 4
L5eb8fc:
    push ebp
L5eb8fd:
    mov ebp, dword ptr [ebx + 4]
L5eb900:
    mov dword ptr [esp + 4], ebp
L5eb904:
    mov ebp, esp
L5eb906:
    sub esp, 0148h
L5eb90c:
    push esi
L5eb90d:
    push edi
L5eb90e:
    mov edi, ecx
L5eb910:
    mov eax, dword ptr [edi + 078h]
L5eb913:
    movss xmm1, dword ptr [edi + 06ch]
L5eb918:
    movss xmm2, dword ptr [edi + 070h]
L5eb91d:
    mov ecx, dword ptr [ebx + 010h]
L5eb920:
    cmp eax, -1
L5eb923:
    je short L5eb954
L5eb925:
    mov edx, dword ptr [ecx + 07ch]
L5eb928:
    dec edx
L5eb929:
    cmp eax, edx
L5eb92b:
    jl short L5eb92f
L5eb92d:
    mov eax, edx
L5eb92f:
    lea eax, [eax + eax*4]
L5eb932:
    shl eax, 5
L5eb935:
    add eax, dword ptr [ecx + 080h]
L5eb93b:
    movq xmm0, qword ptr [eax]
L5eb93f:
    movq qword ptr [ebp - 0ch], xmm0
L5eb944:
    mov eax, dword ptr [eax + 8]
L5eb947:
    mulss xmm1, dword ptr [ebp - 0ch]
L5eb94c:
    mulss xmm2, dword ptr [ebp - 8]
L5eb951:
    mov dword ptr [ebp - 4], eax
L5eb954:
    mov eax, 0aaaaaaabh
L5eb959:
    mul dword ptr [ecx + 0158h]
L5eb95f:
    xorps xmm0, xmm0
L5eb962:
    movss xmm0, xmm1
L5eb966:
    shr edx, 3
L5eb969:
    shufps xmm0, xmm0, 0
L5eb96d:
    movaps xmmword ptr [ebp - 0e0h], xmm0
L5eb974:
    mov esi, edx
L5eb976:
    imul esi, dword ptr [ebx + 8]
L5eb97a:
    xorps xmm0, xmm0
L5eb97d:
    movss xmm0, xmm2
L5eb981:
    shufps xmm0, xmm0, 0
L5eb985:
    movaps xmmword ptr [ebp - 080h], xmm0
L5eb989:
    xorps xmm0, xmm0
L5eb98c:
    lea esi, [esi + esi*2]
L5eb98f:
    mulss xmm1, xmm1
L5eb993:
    movss xmm0, xmm1
L5eb997:
    shufps xmm0, xmm0, 0
L5eb99b:
    movaps xmmword ptr [ebp - 0d0h], xmm0
L5eb9a2:
    shl esi, 4
L5eb9a5:
    add esi, dword ptr [ecx + 0f8h]
L5eb9ab:
    cmp byte ptr [edi + 088h], 0
L5eb9b2:
    xorps xmm0, xmm0
L5eb9b5:
    mulss xmm2, xmm2
L5eb9b9:
    movss xmm0, xmm2
L5eb9bd:
    shufps xmm0, xmm0, 0
L5eb9c1:
    mov dword ptr [ebp - 024h], edx
L5eb9c4:
    movaps xmmword ptr [ebp - 090h], xmm0
L5eb9cb:
    je short L5eb9e7
L5eb9cd:
    movss xmm0, dword ptr [edi + 07ch]
L5eb9d2:
    movss xmm1, dword ptr [edi + 080h]
L5eb9da:
    movss xmm2, dword ptr [edi + 084h]
L5eb9e2:
    jmp near ptr L5ebab6
L5eb9e7:
    movss xmm0, dword ptr [ecx + 034h]
L5eb9ec:
    mov eax, dword ptr [edi + 074h]
L5eb9ef:
    lea edx, [ebp - 0ch]
L5eb9f2:
    push edx
L5eb9f3:
    push ecx
L5eb9f4:
    movss dword ptr [esp], xmm0
L5eb9f9:
    push eax
L5eb9fa:
    call get_control_point_at_time
L5eb9ff:
    mov edx, dword ptr [ebx + 010h]
L5eba02:
    mov ecx, dword ptr [edx + 07ch]
L5eba05:
    mov eax, dword ptr [edi + 074h]
L5eba08:
    dec ecx
L5eba09:
    cmp eax, ecx
L5eba0b:
    jl short L5eba0f
L5eba0d:
    mov eax, ecx
L5eba0f:
    movss xmm0, dword ptr [edi + 084h]
L5eba17:
    movss xmm7, dword ptr [edi + 07ch]
L5eba1c:
    lea eax, [eax + eax*4]
L5eba1f:
    shl eax, 5
L5eba22:
    add eax, dword ptr [edx + 080h]
L5eba28:
    mov edx, dword ptr [ebp - 024h]
L5eba2b:
    movss xmm3, dword ptr [eax + 024h]
L5eba30:
    movss xmm4, dword ptr [eax + 028h]
L5eba35:
    movss xmm5, dword ptr [eax + 02ch]
L5eba3a:
    movss xmm1, dword ptr [eax + 01ch]
L5eba3f:
    movss xmm2, dword ptr [eax + 038h]
L5eba44:
    mulss xmm4, xmm0
L5eba48:
    mulss xmm5, xmm0
L5eba4c:
    mulss xmm3, xmm0
L5eba50:
    movss xmm0, dword ptr [edi + 080h]
L5eba58:
    mulss xmm1, xmm0
L5eba5c:
    movss dword ptr [ebp - 018h], xmm1
L5eba61:
    movss xmm1, dword ptr [eax + 020h]
L5eba66:
    mulss xmm1, xmm0
L5eba6a:
    movaps xmm6, xmm0
L5eba6d:
    movss xmm0, dword ptr [eax + 030h]
L5eba72:
    mulss xmm6, dword ptr [eax + 018h]
L5eba77:
    movss dword ptr [ebp - 014h], xmm1
L5eba7c:
    movss xmm1, dword ptr [eax + 034h]
L5eba81:
    mulss xmm0, xmm7
L5eba85:
    mulss xmm1, xmm7
L5eba89:
    addss xmm1, dword ptr [ebp - 018h]
L5eba8e:
    mulss xmm2, xmm7
L5eba92:
    addss xmm2, dword ptr [ebp - 014h]
L5eba97:
    addss xmm0, xmm6
L5eba9b:
    addss xmm0, xmm3
L5eba9f:
    addss xmm0, dword ptr [ebp - 0ch]
L5ebaa4:
    addss xmm1, xmm4
L5ebaa8:
    addss xmm1, dword ptr [ebp - 8]
L5ebaad:
    addss xmm2, xmm5
L5ebab1:
    addss xmm2, dword ptr [ebp - 4]
L5ebab6:
    movss dword ptr [ebp - 0ch], xmm0
L5ebabb:
    xorps xmm3, xmm3
L5ebabe:
    movss xmm3, xmm0
L5ebac2:
    movaps xmm0, xmm3
L5ebac5:
    shufps xmm0, xmm0, 0
L5ebac9:
    movaps xmmword ptr [ebp - 060h], xmm0
L5ebacd:
    xorps xmm0, xmm0
L5ebad0:
    movss xmm0, xmm1
L5ebad4:
    shufps xmm0, xmm0, 0
L5ebad8:
    movaps xmmword ptr [ebp - 050h], xmm0
L5ebadc:
    xorps xmm0, xmm0
L5ebadf:
    lea ecx, [edx + edx*2]
L5ebae2:
    mov edx, dword ptr [ebx + 0ch]
L5ebae5:
    movss xmm0, xmm2
L5ebae9:
    shufps xmm0, xmm0, 0
L5ebaed:
    xor al, al
L5ebaef:
    movss dword ptr [ebp - 4], xmm2
L5ebaf4:
    movss dword ptr [ebp - 8], xmm1
L5ebaf9:
    movaps xmmword ptr [ebp - 040h], xmm0
L5ebafd:
    shl ecx, 4
L5ebb00:
    movaps xmm3, xmmword ptr [esi]
L5ebb03:
    movaps xmm4, xmmword ptr [esi + 010h]
L5ebb07:
    subps xmm3, xmmword ptr [ebp - 060h]
L5ebb0b:
    subps xmm4, xmmword ptr [ebp - 050h]
L5ebb0f:
    movaps xmm5, xmmword ptr [esi + 020h]
L5ebb13:
    subps xmm5, xmmword ptr [ebp - 040h]
L5ebb17:
    movaps xmm0, xmm4
L5ebb1a:
    mulps xmm0, xmm4
L5ebb1d:
    movaps xmm1, xmm3
L5ebb20:
    mulps xmm1, xmm3
L5ebb23:
    addps xmm0, xmm1
L5ebb26:
    movaps xmm1, xmm5
L5ebb29:
    mulps xmm1, xmm5
L5ebb2c:
    addps xmm0, xmm1
L5ebb2f:
    movaps xmm1, xmmword ptr [ebp - 090h]
L5ebb36:
    movaps xmm2, xmm0
L5ebb39:
    cmpltps xmm2, xmmword ptr [ebp - 0d0h]
L5ebb41:
    cmpltps xmm1, xmm0
L5ebb45:
    movaps xmm6, xmm2
L5ebb48:
    orps xmm6, xmm1
L5ebb4b:
    movmskps edi, xmm6
L5ebb4e:
    test edi, edi
L5ebb50:
    je near ptr L5ebc9b
L5ebb56:
    movaps xmm6, xmmword ptr [four_zeroes]
L5ebb5d:
    cmpeqps xmm6, xmm0
L5ebb61:
    andps xmm6, xmmword ptr [four_epsilon]
L5ebb68:
    orps xmm6, xmm0
L5ebb6b:
    rsqrtps xmm6, xmm6
L5ebb6e:
    movaps xmm7, xmm6
L5ebb71:
    mulps xmm7, xmm6
L5ebb74:
    mulps xmm7, xmm0
L5ebb77:
    movaps xmm0, xmmword ptr [four_threes]
L5ebb7e:
    subps xmm0, xmm7
L5ebb81:
    mulps xmm0, xmm6
L5ebb84:
    mulps xmm0, xmmword ptr [four_halves]
L5ebb8b:
    mulps xmm3, xmm0
L5ebb8e:
    mulps xmm4, xmm0
L5ebb91:
    mulps xmm5, xmm0
L5ebb94:
    movaps xmm7, xmm3
L5ebb97:
    movaps xmm3, xmmword ptr [ebp - 080h]
L5ebb9b:
    movaps xmm0, xmm7
L5ebb9e:
    mulps xmm0, xmm3
L5ebba1:
    addps xmm0, xmmword ptr [ebp - 060h]
L5ebba5:
    movaps xmmword ptr [ebp - 0c0h], xmm0
L5ebbac:
    movaps xmm0, xmmword ptr [ebp - 0e0h]
L5ebbb3:
    mulps xmm7, xmm0
L5ebbb6:
    addps xmm7, xmmword ptr [ebp - 060h]
L5ebbba:
    movaps xmm6, xmm4
L5ebbbd:
    mulps xmm6, xmm0
L5ebbc0:
    mulps xmm0, xmm5
L5ebbc3:
    mulps xmm4, xmm3
L5ebbc6:
    movaps xmmword ptr [ebp - 0b0h], xmm4
L5ebbcd:
    movaps xmmword ptr [ebp - 0110h], xmm7
L5ebbd4:
    movaps xmm4, xmm5
L5ebbd7:
    movaps xmm5, xmmword ptr [ebp - 050h]
L5ebbdb:
    addps xmm5, xmm6
L5ebbde:
    movaps xmm6, xmmword ptr [ebp - 040h]
L5ebbe2:
    addps xmm6, xmm0
L5ebbe5:
    movaps xmm0, xmm1
L5ebbe8:
    movaps xmmword ptr [ebp - 020h], xmm0
L5ebbec:
    movaps xmm0, xmmword ptr [esi]
L5ebbef:
    movaps xmm7, xmmword ptr [ebp - 020h]
L5ebbf3:
    andnps xmm7, xmm0
L5ebbf6:
    movaps xmm0, xmmword ptr [ebp - 0c0h]
L5ebbfd:
    andps xmm0, xmm1
L5ebc00:
    orps xmm7, xmm0
L5ebc03:
    movaps xmmword ptr [ebp - 020h], xmm7
L5ebc07:
    movaps xmm0, xmmword ptr [ebp - 020h]
L5ebc0b:
    mulps xmm4, xmm3
L5ebc0e:
    movaps xmm3, xmmword ptr [ebp - 050h]
L5ebc12:
    addps xmm3, xmmword ptr [ebp - 0b0h]
L5ebc19:
    movaps xmmword ptr [ebp - 070h], xmm2
L5ebc1d:
    movaps xmm7, xmmword ptr [ebp - 070h]
L5ebc21:
    andnps xmm7, xmm0
L5ebc24:
    movaps xmm0, xmmword ptr [ebp - 0110h]
L5ebc2b:
    andps xmm0, xmm2
L5ebc2e:
    orps xmm7, xmm0
L5ebc31:
    movaps xmm0, xmmword ptr [esi + 010h]
L5ebc35:
    movaps xmmword ptr [ebp - 0140h], xmm7
L5ebc3c:
    andps xmm3, xmm1
L5ebc3f:
    movaps xmm7, xmm1
L5ebc42:
    andnps xmm7, xmm0
L5ebc45:
    orps xmm7, xmm3
L5ebc48:
    movaps xmmword ptr [ebp - 070h], xmm2
L5ebc4c:
    movaps xmm3, xmmword ptr [ebp - 070h]
L5ebc50:
    andnps xmm3, xmm7
L5ebc53:
    movaps xmmword ptr [ebp - 0a0h], xmm4
L5ebc5a:
    movaps xmm4, xmmword ptr [ebp - 040h]
L5ebc5e:
    addps xmm4, xmmword ptr [ebp - 0a0h]
L5ebc65:
    andps xmm5, xmm2
L5ebc68:
    orps xmm3, xmm5
L5ebc6b:
    movaps xmm5, xmmword ptr [esi + 020h]
L5ebc6f:
    movaps xmm7, xmm1
L5ebc72:
    andps xmm4, xmm1
L5ebc75:
    movaps xmm1, xmmword ptr [ebp - 0140h]
L5ebc7c:
    andnps xmm7, xmm5
L5ebc7f:
    movaps xmm0, xmm2
L5ebc82:
    orps xmm7, xmm4
L5ebc85:
    andnps xmm0, xmm7
L5ebc88:
    andps xmm6, xmm2
L5ebc8b:
    orps xmm0, xmm6
L5ebc8e:
    movaps xmmword ptr [esi], xmm1
L5ebc91:
    movaps xmmword ptr [esi + 010h], xmm3
L5ebc95:
    movaps xmmword ptr [esi + 020h], xmm0
L5ebc99:
    mov al, 1
L5ebc9b:
    add esi, ecx
L5ebc9d:
    dec edx
L5ebc9e:
    jne near ptr L5ebb00
L5ebca4:
    pop edi
L5ebca5:
    pop esi
L5ebca6:
    mov esp, ebp
L5ebca8:
    pop ebp
L5ebca9:
    mov esp, ebx
L5ebcab:
    pop ebx
L5ebcac:
    ret 014h
constrain_distance ENDP
END
