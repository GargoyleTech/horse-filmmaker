.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ext_0 :NEAR
EXTERN ext_1 :DWORD
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
EXTERN ext_4 :NEAR
EXTERN ext_5 :NEAR
EXTERN ext_6 :DWORD
EXTERN ext_7 :DWORD
EXTERN ext_8 :NEAR
EXTERN ext_9 :NEAR
EXTERN ext_10 :NEAR
EXTERN ext_11 :NEAR
EXTERN ext_12 :DWORD
EXTERN ext_13 :NEAR
EXTERN ext_14 :DWORD
EXTERN ext_15 :DWORD
EXTERN ext_16 :NEAR
.code
PUBLIC vector_blend_two_layers
vector_blend_two_layers PROC
    push ebp
    mov ebp, esp
    sub esp, 040h
    push ebx
    push esi
    push edi
    mov edi, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 01ch], ecx
    test edi, edi
    je near ptr L1059D3D1
    mov eax, dword ptr [ebp + 8]
    test eax, eax
    je near ptr L1059D3D1
    mov esi, dword ptr [ebp + 010h]
    test esi, esi
    je near ptr L1059D3D1
    cmp byte ptr [ebp + 018h], 0
    mov ebx, dword ptr [ebp + 014h]
    mov ecx, dword ptr [ebx + 040h]
    mov dword ptr [ebp + 010h], ecx
    mov ecx, dword ptr [eax + 074h]
    mov dword ptr [ebp - 4], ecx
    je near ptr L1059CFB3
    xor eax, eax
    mov dword ptr [ebp + 018h], eax
    test ecx, ecx
    jle near ptr L1059CFB3
L1059CEE3:
    mov edx, dword ptr [ebp + 8]
    mov edx, dword ptr [edx + 068h]
    mov edi, dword ptr [edx + eax*4]
    cmp edi, dword ptr [ebx]
    jl near ptr L1059CFA4
    cmp edi, dword ptr [ebx + 0ch]
    jg near ptr L1059CFB0
    cmp byte ptr [ebp + 01ch], 0
    je short L1059CF19
    lea eax, [ebx + 010h]
    push eax
    push ebx
    push edi
    call ext_0
    fstp dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 018h]
    add esp, 0ch
    jmp short L1059CF26
L1059CF19:
    movss xmm0, dword ptr [ext_1]
    movss dword ptr [ebp + 014h], xmm0
L1059CF26:
    movss xmm0, dword ptr [ebx + 01ch]
    mov ecx, dword ptr [ebp + 8]
    push eax
    movss dword ptr [ebp - 0ch], xmm0
    call ext_2
    mov ecx, dword ptr [eax + 8]
    movq xmm0, qword ptr [eax]
    mov dword ptr [ebp - 02ch], ecx
    mov ecx, dword ptr [ebp + 0ch]
    push edi
    movq qword ptr [ebp - 034h], xmm0
    call ext_3
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [eax + 8]
    mov eax, dword ptr [ebp + 010h]
    push eax
    lea ecx, [ebp - 040h]
    push ecx
    mov dword ptr [ebp - 038h], edx
    lea edx, [ebp - 034h]
    push edx
    movq qword ptr [ebp - 040h], xmm0
    movss xmm0, dword ptr [ebp - 0ch]
    mulss xmm0, dword ptr [ebp + 014h]
    push ecx
    lea eax, [ebp - 028h]
    movss dword ptr [esp], xmm0
    push eax
    call ext_4
    mov ecx, dword ptr [ebp + 024h]
    add esp, 014h
    push 0
    push 0
    lea edx, [ebp - 028h]
    lea eax, [ecx + edi]
    push edx
    push eax
    mov ecx, esi
    call ext_5
    mov eax, dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebp - 4]
L1059CFA4:
    inc eax
    mov dword ptr [ebp + 018h], eax
    cmp eax, ecx
    jl near ptr L1059CEE3
L1059CFB0:
    mov edi, dword ptr [ebp + 0ch]
L1059CFB3:
    mov ecx, dword ptr [edi + 074h]
    xor eax, eax
    mov dword ptr [ebp - 4], ecx
    mov dword ptr [ebp + 018h], eax
    cmp ecx, eax
    jle near ptr L1059D1B7
    mov dword ptr [ebp + 014h], eax
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment nop
L1059CFD0:
    mov ecx, dword ptr [edi + 068h]
    mov ecx, dword ptr [ecx + eax*4]
    mov edx, dword ptr [ebp + 024h]
    lea eax, [edx + ecx]
    mov dword ptr [ebp - 0ch], ecx
    mov dword ptr [ebp - 014h], eax
    cmp eax, dword ptr [ebx]
    jl near ptr L1059D1A3
    cmp eax, dword ptr [ebx + 0ch]
    jg near ptr L1059D1B7
    cmp byte ptr [ebp + 01ch], 0
    je short L1059D00F
    lea ecx, [ebx + 010h]
    push ecx
    push ebx
    push eax
    call ext_0
    fstp dword ptr [ebp - 8]
    mov ecx, dword ptr [ebp - 0ch]
    add esp, 0ch
    jmp short L1059D01C
L1059D00F:
    movss xmm0, dword ptr [ext_1]
    movss dword ptr [ebp - 8], xmm0
L1059D01C:
    movss xmm0, dword ptr [ebx + 01ch]
    push ecx
    mov ecx, dword ptr [ebp + 8]
    movss dword ptr [ebp - 010h], xmm0
    call ext_3
    mov edx, dword ptr [eax + 8]
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [edi]
    mov dword ptr [ebp - 02ch], edx
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, edi
    movq qword ptr [ebp - 034h], xmm0
    call edx
    test al, al
    jne short L1059D059
    mov eax, dword ptr [edi + 098h]
    add eax, dword ptr [ebp + 014h]
    jmp short L1059D07E
L1059D059:
    test byte ptr [ext_6], 1
    jne short L1059D069
    or dword ptr [ext_6], 1
L1059D069:
    mov eax, dword ptr [ebp + 018h]
    push OFFSET ext_7
    push eax
    mov ecx, edi
    call ext_8
    mov eax, OFFSET ext_7
L1059D07E:
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [eax + 8]
    mov eax, dword ptr [ebp + 010h]
    movss xmm4, dword ptr [ebp - 010h]
    mulss xmm4, dword ptr [ebp - 8]
    movss xmm7, dword ptr [ebp - 034h]
    movq qword ptr [ebp - 040h], xmm0
    movss xmm0, dword ptr [ext_1]
    movss xmm1, dword ptr [ebp - 040h]
    movss xmm2, dword ptr [ebp - 03ch]
    subss xmm0, xmm4
    mov edx, eax
    mov dword ptr [ebp - 038h], ecx
    movss xmm3, dword ptr [ebp - 038h]
    movaps xmm5, xmm0
    movaps xmm6, xmm0
    mulss xmm6, dword ptr [ebp - 030h]
    mulss xmm0, dword ptr [ebp - 02ch]
    and edx, 7
    mulss xmm5, xmm7
    mulss xmm1, xmm4
    mulss xmm2, xmm4
    mulss xmm3, xmm4
    addss xmm1, xmm5
    addss xmm2, xmm6
    addss xmm3, xmm0
    movss dword ptr [ebp - 028h], xmm1
    movss dword ptr [ebp - 024h], xmm2
    movss dword ptr [ebp - 020h], xmm3
    cmp dl, 7
    je short L1059D124
    test al, 1
    jne short L1059D108
    movss dword ptr [ebp - 028h], xmm7
L1059D108:
    test al, 2
    jne short L1059D116
    movss xmm0, dword ptr [ebp - 030h]
    movss dword ptr [ebp - 024h], xmm0
L1059D116:
    test al, 4
    jne short L1059D124
    movss xmm0, dword ptr [ebp - 02ch]
    movss dword ptr [ebp - 020h], xmm0
L1059D124:
    mov eax, dword ptr [ebp - 014h]
    mov edx, dword ptr [esi]
    mov dword ptr [ebp - 0ch], eax
    mov eax, dword ptr [edx + 0cch]
    mov ecx, esi
    mov dword ptr [ebp - 018h], 0
    call eax
    mov edx, dword ptr [ebp - 0ch]
    xor eax, eax
    push eax
    lea ecx, [ebp - 028h]
    push ecx
    push eax
    push edx
    mov ecx, esi
    call ext_9
    mov edi, eax
    lea eax, [ebp - 0ch]
    push eax
    push edi
    lea ecx, [esi + 068h]
    call ext_10
    lea ecx, [ebp - 028h]
    push ecx
    push edi
    lea ecx, [esi + 098h]
    call ext_11
    mov eax, dword ptr [esi + 05ch]
    test eax, eax
    je short L1059D1A0
    mov ecx, dword ptr [ext_12]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L1059D1A0
    lea eax, [ebp - 018h]
    push eax
    push edi
    lea ecx, [esi + 080h]
    call ext_13
L1059D1A0:
    mov edi, dword ptr [ebp + 0ch]
L1059D1A3:
    mov eax, dword ptr [ebp + 018h]
    add dword ptr [ebp + 014h], 0ch
    inc eax
    mov dword ptr [ebp + 018h], eax
    cmp eax, dword ptr [ebp - 4]
    jl near ptr L1059CFD0
L1059D1B7:
    mov ecx, dword ptr [ext_14]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 020h]
    call eax
    test eax, eax
    jne short L1059D1E0
    mov edx, dword ptr [esi]
    movss xmm0, dword ptr [ebx + 020h]
    push eax
    mov eax, dword ptr [edx + 098h]
    push ecx
    mov ecx, esi
    movss dword ptr [esp], xmm0
    call eax
L1059D1E0:
    cmp byte ptr [ebp + 020h], 0
    je near ptr L1059D388
    mov eax, dword ptr [ebp + 010h]
    and eax, 7
    mov dword ptr [ebp + 018h], 0
    mov dword ptr [ebp - 018h], eax
    db 08dh, 09bh, 0, 0, 0, 0 ; six-byte alignment nop
L1059D200:
    cmp byte ptr [ebp + 01ch], 0
    mov ecx, dword ptr [ebp + 018h]
    mov edi, dword ptr [ebx + ecx*4]
    je short L1059D21F
    lea edx, [ebx + 010h]
    push edx
    push ebx
    push edi
    call ext_0
    fstp dword ptr [ebp + 020h]
    add esp, 0ch
    jmp short L1059D22C
L1059D21F:
    movss xmm0, dword ptr [ext_1]
    movss dword ptr [ebp + 020h], xmm0
L1059D22C:
    mov ecx, dword ptr [ebp + 8]
    mov eax, edi
    sub eax, dword ptr [ebp + 024h]
    push eax
    call ext_3
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    mov ecx, dword ptr [ebp + 0ch]
    mov dword ptr [ebp - 02ch], eax
    mov eax, edi
    sub eax, dword ptr [ebp + 024h]
    movq qword ptr [ebp - 034h], xmm0
    push eax
    call ext_3
    cmp dword ptr [ebp - 018h], 7
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [eax + 8]
    movss xmm1, dword ptr [ext_1]
    movss xmm5, dword ptr [ebp - 030h]
    movss xmm6, dword ptr [ebp - 02ch]
    movss xmm7, dword ptr [ebp - 034h]
    movq qword ptr [ebp - 040h], xmm0
    movss xmm0, dword ptr [ebx + 01ch]
    mulss xmm0, dword ptr [ebp + 020h]
    movss xmm2, dword ptr [ebp - 03ch]
    subss xmm1, xmm0
    movaps xmm4, xmm1
    mulss xmm5, xmm1
    mulss xmm6, xmm1
    movss xmm1, dword ptr [ebp - 040h]
    mov dword ptr [ebp - 038h], ecx
    movss xmm3, dword ptr [ebp - 038h]
    mulss xmm4, xmm7
    mulss xmm1, xmm0
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    addss xmm1, xmm4
    addss xmm2, xmm5
    addss xmm3, xmm6
    movss dword ptr [ebp - 028h], xmm1
    movss dword ptr [ebp - 024h], xmm2
    movss dword ptr [ebp - 020h], xmm3
    je short L1059D2FE
    mov al, byte ptr [ebp + 010h]
    test al, 1
    jne short L1059D2E2
    movss dword ptr [ebp - 028h], xmm7
L1059D2E2:
    test al, 2
    jne short L1059D2F0
    movss xmm0, dword ptr [ebp - 030h]
    movss dword ptr [ebp - 024h], xmm0
L1059D2F0:
    test al, 4
    jne short L1059D2FE
    movss xmm0, dword ptr [ebp - 02ch]
    movss dword ptr [ebp - 020h], xmm0
L1059D2FE:
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0cch]
    mov ecx, esi
    mov dword ptr [ebp - 014h], 0
    mov dword ptr [ebp + 014h], edi
    call eax
    mov edx, dword ptr [ebp + 014h]
    push 0
    lea ecx, [ebp - 028h]
    push ecx
    xor eax, eax
    push eax
    push edx
    mov ecx, esi
    call ext_9
    mov edi, eax
    lea eax, [ebp + 014h]
    push eax
    push edi
    lea ecx, [esi + 068h]
    call ext_10
    lea ecx, [ebp - 028h]
    push ecx
    push edi
    lea ecx, [esi + 098h]
    call ext_11
    mov eax, dword ptr [esi + 05ch]
    test eax, eax
    je short L1059D378
    mov ecx, dword ptr [ext_12]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L1059D378
    lea eax, [ebp - 014h]
    push eax
    push edi
    lea ecx, [esi + 080h]
    call ext_13
L1059D378:
    mov eax, dword ptr [ebp + 018h]
    inc eax
    mov dword ptr [ebp + 018h], eax
    cmp eax, 4
    jl near ptr L1059D200
L1059D388:
    cmp dword ptr [ebp + 010h], 7
    je short L1059D3D1
    mov ebx, dword ptr [ebp - 01ch]
    mov ecx, dword ptr [ebx + 05ch]
    mov eax, dword ptr [ecx]
    mov ecx, dword ptr [ext_12]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov edi, eax
    test edi, edi
    je short L1059D3C2
    push ecx
    mov ecx, dword ptr [ext_15]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, edi
    call eax
    test al, al
    jne short L1059D3C4
L1059D3C2:
    xor edi, edi
L1059D3C4:
    mov ecx, dword ptr [ebp + 010h]
    push ecx
    push edi
    push esi
    mov ecx, ebx
    call ext_16
L1059D3D1:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 020h
vector_blend_two_layers ENDP
END
