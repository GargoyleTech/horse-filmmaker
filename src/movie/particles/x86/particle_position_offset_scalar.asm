; C_INIT_PositionOffset::InitNewParticlesScalar
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN RandomFloats:DWORD
EXTERN GetTransform:PROC
EXTERN VectorRotate:PROC
EXTERN CheckSecurityCookie:PROC
.code
PUBLIC particle_position_offset_scalar
particle_position_offset_scalar PROC
L10602960:
    push ebp
L10602961:
    mov ebp, esp
L10602963:
    sub esp, 058h
L10602966:
    mov eax, dword ptr [SecurityCookie]
L1060296b:
    xor eax, ebp
L1060296d:
    mov dword ptr [ebp - 4], eax
L10602970:
    mov eax, ecx
L10602972:
    cmp byte ptr [eax + 08ch], 0
L10602979:
    mov ecx, dword ptr [eax + 078h]
L1060297c:
    movq xmm0, qword ptr [eax + 070h]
L10602981:
    mov edx, dword ptr [eax + 084h]
L10602987:
    push ebx
L10602988:
    lea ebx, [eax + 070h]
L1060298b:
    push esi
L1060298c:
    mov esi, dword ptr [ebp + 8]
L1060298f:
    mov dword ptr [ebp - 044h], ecx
L10602992:
    lea ecx, [eax + 07ch]
L10602995:
    push edi
L10602996:
    mov edi, dword ptr [ebp + 0ch]
L10602999:
    movq qword ptr [ebp - 04ch], xmm0
L1060299e:
    movq xmm0, qword ptr [ecx]
L106029a2:
    mov dword ptr [ebp - 040h], eax
L106029a5:
    mov dword ptr [ebp - 03ch], edi
L106029a8:
    mov dword ptr [ebp - 038h], ecx
L106029ab:
    movq qword ptr [ebp - 058h], xmm0
L106029b0:
    mov dword ptr [ebp - 050h], edx
L106029b3:
    je L106029f4
L106029b5:
    movss xmm0, dword ptr [esi + 034h]
L106029ba:
    mov edx, dword ptr [eax + 088h]
L106029c0:
    lea ecx, [ebp - 034h]
L106029c3:
    push ecx
L106029c4:
    push ecx
L106029c5:
    movss dword ptr [esp], xmm0
L106029ca:
    push edx
L106029cb:
    mov ecx, esi
L106029cd:
    call GetTransform
L106029d2:
    lea eax, [ebp - 04ch]
L106029d5:
    push eax
L106029d6:
    lea ecx, [ebp - 034h]
L106029d9:
    push ecx
L106029da:
    push ebx
L106029db:
    call VectorRotate
L106029e0:
    mov ecx, dword ptr [ebp - 038h]
L106029e3:
    lea edx, [ebp - 058h]
L106029e6:
    push edx
L106029e7:
    lea eax, [ebp - 034h]
L106029ea:
    push eax
L106029eb:
    push ecx
L106029ec:
    call VectorRotate
L106029f1:
    add esp, 018h
L106029f4:
    cmp dword ptr [ebp + 010h], 0
L106029f8:
    je near ptr L10602b4e
L106029fe:
    mov edi, edi
L10602a00:
    mov eax, edi
L10602a02:
    cdq 
L10602a03:
    and edx, 3
L10602a06:
    add eax, edx
L10602a08:
    mov edx, dword ptr [esi + 0158h]
L10602a0e:
    sar eax, 2
L10602a11:
    imul edx, eax
L10602a14:
    mov ebx, dword ptr [esi + 0100h]
L10602a1a:
    mov ecx, edi
L10602a1c:
    mov edi, dword ptr [esi + 0f8h]
L10602a22:
    and ecx, 3
L10602a25:
    add edx, ecx
L10602a27:
    lea edx, [edi + edx*4]
L10602a2a:
    mov edi, dword ptr [esi + 0160h]
L10602a30:
    imul edi, eax
L10602a33:
    add edi, ecx
L10602a35:
    lea edi, [ebx + edi*4]
L10602a38:
    mov ebx, dword ptr [esi + 0164h]
L10602a3e:
    imul ebx, eax
L10602a41:
    mov eax, dword ptr [esi + 0104h]
L10602a47:
    movss xmm0, dword ptr [ebp - 058h]
L10602a4c:
    subss xmm0, dword ptr [ebp - 04ch]
L10602a51:
    movss xmm2, dword ptr [ebp - 050h]
L10602a56:
    subss xmm2, dword ptr [ebp - 044h]
L10602a5b:
    movss xmm1, dword ptr [ebp - 054h]
L10602a60:
    subss xmm1, dword ptr [ebp - 048h]
L10602a65:
    dec dword ptr [ebp + 010h]
L10602a68:
    add ebx, ecx
L10602a6a:
    lea ecx, [eax + ebx*4]
L10602a6d:
    mov eax, dword ptr [esi + 0368h]
L10602a73:
    mov dword ptr [ebp - 038h], ecx
L10602a76:
    mov ecx, dword ptr [esi + 0364h]
L10602a7c:
    db 08dh, 01ch, 001h ; lea ebx, [ecx + eax]
L10602a7f:
    db 03h, 0c3h ; add eax, ebx (alternate encoding)
L10602a81:
    mov ebx, eax
L10602a83:
    and ebx, 0fffh
L10602a89:
    mulss xmm0, dword ptr [ebx*4 + RandomFloats]
L10602a92:
    addss xmm0, dword ptr [ebp - 04ch]
L10602a97:
    lea ebx, [eax + 1]
L10602a9a:
    add eax, 2
L10602a9d:
    and eax, 0fffh
L10602aa2:
    mulss xmm2, dword ptr [eax*4 + RandomFloats]
L10602aab:
    mov eax, dword ptr [ebp - 040h]
L10602aae:
    addss xmm2, dword ptr [ebp - 044h]
L10602ab3:
    and ebx, 0fffh
L10602ab9:
    mulss xmm1, dword ptr [ebx*4 + RandomFloats]
L10602ac2:
    addss xmm1, dword ptr [ebp - 048h]
L10602ac7:
    add ecx, 3
L10602aca:
    mov dword ptr [esi + 0364h], ecx
L10602ad0:
    cmp byte ptr [eax + 08dh], 0
L10602ad7:
    je L10602aef
L10602ad9:
    mov ecx, dword ptr [ebp - 038h]
L10602adc:
    movss xmm3, dword ptr [ecx]
L10602ae0:
    movaps xmm4, xmm3
L10602ae3:
    mulss xmm0, xmm4
L10602ae7:
    mulss xmm1, xmm4
L10602aeb:
    mulss xmm2, xmm3
L10602aef:
    movss xmm3, dword ptr [edx]
L10602af3:
    addss xmm3, xmm0
L10602af7:
    movss dword ptr [edx], xmm3
L10602afb:
    movaps xmm3, xmm1
L10602afe:
    addss xmm3, dword ptr [edx + 010h]
L10602b03:
    movss dword ptr [edx + 010h], xmm3
L10602b08:
    movaps xmm3, xmm2
L10602b0b:
    addss xmm3, dword ptr [edx + 020h]
L10602b10:
    movss dword ptr [edx + 020h], xmm3
L10602b15:
    movss xmm3, dword ptr [edi]
L10602b19:
    addss xmm3, xmm0
L10602b1d:
    movss xmm0, dword ptr [edi + 010h]
L10602b22:
    addss xmm0, xmm1
L10602b26:
    movss dword ptr [edi + 010h], xmm0
L10602b2b:
    movss xmm0, dword ptr [edi + 020h]
L10602b30:
    movss dword ptr [edi], xmm3
L10602b34:
    addss xmm0, xmm2
L10602b38:
    movss dword ptr [edi + 020h], xmm0
L10602b3d:
    mov edi, dword ptr [ebp - 03ch]
L10602b40:
    inc edi
L10602b41:
    cmp dword ptr [ebp + 010h], 0
L10602b45:
    mov dword ptr [ebp - 03ch], edi
L10602b48:
    jne near ptr L10602a00
L10602b4e:
    mov ecx, dword ptr [ebp - 4]
L10602b51:
    pop edi
L10602b52:
    pop esi
L10602b53:
    xor ecx, ebp
L10602b55:
    pop ebx
L10602b56:
    call CheckSecurityCookie
L10602b5b:
    mov esp, ebp
L10602b5d:
    pop ebp
L10602b5e:
    ret 014h
particle_position_offset_scalar ENDP
END


