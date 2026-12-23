; Float CDmeTypedLogLayer::BlendTowardsRoundFilter; reconstructed from stock x86.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN float_get_value:NEAR
EXTERN time_scale:NEAR
EXTERN float_bezier_sample:NEAR
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN time_fraction:NEAR
EXTERN float_set:NEAR
EXTERN check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN float_three:DWORD
EXTERN double_twothirds_a:DWORD
EXTERN double_third_a:DWORD
EXTERN float_epsilon:DWORD
EXTERN abs_float_mask:DWORD
EXTERN float_cent:DWORD
EXTERN double_third_b:DWORD
EXTERN double_twothirds_b:DWORD
EXTERN double_half:DWORD
EXTERN float_half:DWORD
.code
PUBLIC float_round_filter
float_round_filter PROC
    push ebp
    mov ebp, esp
    sub esp, 090h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    sub eax, dword ptr [ebp + 8]
    push esi
    mov esi, dword ptr [ebp + 014h]
    inc eax
    push edi
    mov edi, ecx
    mov dword ptr [ebp - 054h], eax
    cmp eax, 2
    jle near ptr L0884
    cmp dword ptr [esi], 080000001h
    lea ecx, [esi + 0ch]
    sete al
    cmp dword ptr [ecx], 07fffffffh
    mov dword ptr [ebp - 038h], ecx
    sete cl
    mov byte ptr [ebp - 039h], al
    mov byte ptr [ebp - 03ah], cl
    test al, al
    je short L0057
    test cl, cl
    jne near ptr L0884
L0057:
    mov eax, dword ptr [esi]
    push ebx
    push eax
    mov ecx, edi
    call float_get_value
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [esi + 4]
    lea eax, [esi + 4]
    push ecx
    mov ecx, edi
    movss dword ptr [ebp - 014h], xmm0
    mov dword ptr [ebp - 050h], eax
    call float_get_value
    movss xmm0, dword ptr [eax]
    mov edx, dword ptr [esi + 8]
    lea eax, [esi + 8]
    push edx
    mov ecx, edi
    movss dword ptr [ebp - 010h], xmm0
    mov dword ptr [ebp - 04ch], eax
    call float_get_value
    movss xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 038h]
    mov ecx, dword ptr [eax]
    push ecx
    mov ecx, edi
    movss dword ptr [ebp - 0ch], xmm0
    call float_get_value
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    movss xmm0, dword ptr [eax]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 020h
    movss dword ptr [ebp - 8], xmm0
    mov dword ptr [ebp - 068h], 8
    mov dword ptr [ebp - 064h], 0
    call edx
    mov ebx, eax
    xor eax, eax
    mov dword ptr [ebp - 060h], eax
    mov dword ptr [ebp - 078h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push 020h
    mov dword ptr [ebp - 06ch], ebx
    mov dword ptr [ebp - 05ch], ebx
    mov dword ptr [ebp - 07ch], 8
    call eax
    mov ecx, dword ptr [ebp + 010h]
    movss xmm0, dword ptr [float_three]
    push ecx
    lea edx, [ebp - 02ch]
    mov dword ptr [ebp - 034h], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 034h]
    mov dword ptr [ebp - 080h], eax
    mov dword ptr [ebp - 074h], 0
    mov dword ptr [ebp - 070h], eax
    call time_scale
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 050h]
    cmp dword ptr [ecx], eax
    jle near ptr L03B2
    mov edx, dword ptr [ebp + 010h]
    lea ecx, [eax + 1]
    lea eax, [eax + edx*1 - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 040h], ecx
    mov dword ptr [ebp - 030h], eax
    cmp eax, edx
    jg short L014F
    mov dword ptr [ebp - 030h], edx
L014F:
    lea eax, [ebp - 030h]
    mov ebx, dword ptr [eax]
    push ecx
    mov ecx, edi
    call float_get_value
    movss xmm0, dword ptr [eax]
    push ebx
    mov ecx, edi
    movss dword ptr [ebp - 048h], xmm0
    call float_get_value
    mov ecx, dword ptr [ebp - 050h]
    movss xmm1, dword ptr [eax]
    mov eax, dword ptr [esi]
    movd xmm2, dword ptr [ecx]
    mov edx, dword ptr [ebp - 034h]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    mulsd xmm0, qword ptr [double_twothirds_a]
    cvtdq2pd xmm2, xmm2
    mulsd xmm2, qword ptr [double_third_a]
    addsd xmm0, xmm2
    cvttsd2si ecx, xmm0
    add edx, eax
    mov dword ptr [ebp - 058h], ecx
    cmp ecx, edx
    jge short L01AE
    lea edx, [ebp - 058h]
    jmp short L01B4
L01AE:
    mov dword ptr [ebp - 030h], edx
    lea edx, [ebp - 030h]
L01B4:
    sub ebx, dword ptr [ebp - 040h]
    mov edx, dword ptr [edx]
    movss xmm2, dword ptr [float_epsilon]
    subss xmm1, dword ptr [ebp - 048h]
    movss xmm3, dword ptr [ebp - 014h]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ebx
    mulss xmm0, xmm2
    divss xmm1, xmm0
    mov ebx, edx
    xorps xmm0, xmm0
    sub ebx, eax
    cvtsi2ss xmm0, ebx
    mulss xmm0, xmm2
    mulss xmm0, xmm1
    addss xmm0, xmm3
    mov dword ptr [ebp - 044h], edx
    movss dword ptr [ebp - 040h], xmm1
    movss dword ptr [ebp - 030h], xmm0
    cmp edx, ecx
    jge near ptr L02CA
    jmp short L0223
    jmp short L0210
    DB 08Dh, 09Bh, 0, 0, 0, 0 ; lea ebx, [ebx] (long alignment form)
L0210:
    movss xmm2, dword ptr [float_epsilon]
    movss xmm1, dword ptr [ebp - 040h]
    mov edx, dword ptr [ebp - 044h]
    mov ecx, dword ptr [ebp - 058h]
L0223:
    mov eax, dword ptr [ebp + 010h]
    add eax, edx
    cmp ecx, eax
    jge short L0231
    lea eax, [ebp - 058h]
    jmp short L0237
L0231:
    mov dword ptr [ebp - 048h], eax
    lea eax, [ebp - 048h]
L0237:
    mov ebx, dword ptr [eax]
    mov ecx, ebx
    sub ecx, dword ptr [esi]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm2
    mulss xmm0, xmm1
    addss xmm0, xmm3
    push ebx
    mov ecx, edi
    movss dword ptr [ebp - 02ch], xmm0
    call float_get_value
    movss xmm1, dword ptr [eax]
    movss xmm3, dword ptr [ebp - 014h]
    movss xmm4, dword ptr [abs_float_mask]
    movss xmm2, dword ptr [float_cent]
    movaps xmm0, xmm1
    subss xmm0, xmm3
    andps xmm0, xmm4
    mulss xmm0, xmm2
    comiss xmm0, xmm2
    jbe short L028C
    movaps xmm2, xmm0
L028C:
    movss xmm0, dword ptr [ebp - 02ch]
    movaps xmm5, xmm0
    subss xmm5, xmm1
    andps xmm5, xmm4
    comiss xmm2, xmm5
    ja short L02AF
    movaps xmm1, xmm0
    subss xmm1, xmm3
    andps xmm1, xmm4
    comiss xmm2, xmm1
    jbe short L02C2
L02AF:
    mov dword ptr [ebp - 044h], ebx
    movss dword ptr [ebp - 030h], xmm0
    cmp ebx, dword ptr [ebp - 058h]
    jl near ptr L0210
    jmp short L02C7
L02C2:
    movss xmm0, dword ptr [ebp - 030h]
L02C7:
    mov edx, dword ptr [ebp - 044h]
L02CA:
    mov esi, dword ptr [esi]
    mov eax, dword ptr [ebp - 050h]
    mov dword ptr [ebp - 020h], edx
    mov dl, byte ptr [ebp - 03ah]
    mov dword ptr [ebp - 024h], esi
    test dl, dl
    je short L030B
    movd xmm2, dword ptr [eax]
    xorps xmm1, xmm1
    cvtsi2sd xmm1, esi
    mulsd xmm1, qword ptr [double_third_b]
    cvtdq2pd xmm2, xmm2
    mulsd xmm2, qword ptr [double_twothirds_b]
    addsd xmm1, xmm2
    cvttsd2si ecx, xmm1
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 02ch]
    jmp short L030D
L030B:
    mov ecx, eax
L030D:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 01ch], ecx
    test dl, dl
    jne short L033F
    movd xmm1, dword ptr [eax]
    mov eax, dword ptr [ebp - 04ch]
    movd xmm2, dword ptr [eax]
    cvtdq2pd xmm1, xmm1
    cvtdq2pd xmm2, xmm2
    addsd xmm1, xmm2
    mulsd xmm1, qword ptr [double_half]
    cvttsd2si ecx, xmm1
    mov dword ptr [ebp - 02ch], ecx
    lea eax, [ebp - 02ch]
L033F:
    mov eax, dword ptr [eax]
    movss dword ptr [ebp - 08ch], xmm0
    movss xmm0, dword ptr [ebp - 010h]
    mov dword ptr [ebp - 018h], eax
    movss dword ptr [ebp - 090h], xmm3
    movss dword ptr [ebp - 088h], xmm0
    test dl, dl
    je short L036F
    movss dword ptr [ebp - 084h], xmm0
    jmp short L0388
L036F:
    movss xmm1, dword ptr [ebp - 0ch]
    addss xmm1, xmm0
    mulss xmm1, dword ptr [float_half]
    movss dword ptr [ebp - 084h], xmm1
L0388:
    lea ecx, [ebp - 080h]
    push ecx
    lea edx, [ebp - 06ch]
    push edx
    mov edx, dword ptr [ebp + 010h]
    lea eax, [ebp - 090h]
    push eax
    lea ecx, [ebp - 024h]
    push ecx
    push edx
    call float_bezier_sample
    mov ebx, dword ptr [ebp - 06ch]
    mov esi, dword ptr [ebp - 074h]
    mov ecx, dword ptr [ebp - 060h]
    add esp, 014h
    jmp short L03E2
L03B2:
    mov ecx, 1
    mov dword ptr [ebp - 060h], ecx
    mov dword ptr [ebp - 05ch], ebx
    test ebx, ebx
    je short L03C3
    mov dword ptr [ebx], eax
L03C3:
    cmp byte ptr [ebp - 039h], 0
    lea edx, [ebp - 0ch]
    jne short L03CF
    lea edx, [ebp - 014h]
L03CF:
    mov eax, dword ptr [ebp - 080h]
    mov esi, ecx
    mov dword ptr [ebp - 074h], esi
    mov dword ptr [ebp - 070h], eax
    test eax, eax
    je short L03E2
    fld dword ptr [edx]
    fstp dword ptr [eax]
L03E2:
    mov eax, dword ptr [ebp - 038h]
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebp - 04ch]
    cmp eax, dword ptr [edx]
    jle near ptr L0675
    lea ecx, [eax - 1]
    sub eax, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 030h], ecx
    inc eax
    dec ecx
    mov dword ptr [ebp - 02ch], eax
    cmp eax, ecx
    jl short L0407
    mov dword ptr [ebp - 02ch], ecx
L0407:
    lea eax, [ebp - 02ch]
    mov esi, dword ptr [eax]
    mov eax, dword ptr [ebp - 030h]
    push eax
    mov ecx, edi
    call float_get_value
    movss xmm0, dword ptr [eax]
    push esi
    mov ecx, edi
    movss dword ptr [ebp - 040h], xmm0
    call float_get_value
    mov ecx, dword ptr [ebp - 038h]
    movss xmm1, dword ptr [eax]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [ebp - 04ch]
    movd xmm2, dword ptr [edx]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    mulsd xmm0, qword ptr [double_twothirds_a]
    mov ecx, eax
    sub ecx, dword ptr [ebp - 034h]
    cvtdq2pd xmm2, xmm2
    mulsd xmm2, qword ptr [double_third_a]
    addsd xmm0, xmm2
    cvttsd2si ebx, xmm0
    mov dword ptr [ebp - 044h], ebx
    cmp ebx, ecx
    jle short L046C
    lea ecx, [ebp - 044h]
    jmp short L0472
L046C:
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 02ch]
L0472:
    mov ecx, dword ptr [ecx]
    sub esi, dword ptr [ebp - 030h]
    movss xmm2, dword ptr [float_epsilon]
    subss xmm1, dword ptr [ebp - 040h]
    movss xmm3, dword ptr [ebp - 8]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, esi
    mulss xmm0, xmm2
    divss xmm1, xmm0
    mov edx, ecx
    xorps xmm0, xmm0
    sub edx, eax
    cvtsi2ss xmm0, edx
    mulss xmm0, xmm2
    mulss xmm0, xmm1
    addss xmm0, xmm3
    mov dword ptr [ebp - 034h], ecx
    movss dword ptr [ebp - 02ch], xmm1
    movss dword ptr [ebp - 030h], xmm0
    cmp ecx, ebx
    jle near ptr L0584
    jmp short L04DD
    jmp short L04D0
    DB 08Dh, 0A4h, 024h, 0, 0, 0, 0 ; lea esp, [esp] (long alignment form)
    nop 
L04D0:
    movss xmm2, dword ptr [float_epsilon]
    movss xmm1, dword ptr [ebp - 02ch]
L04DD:
    mov eax, dword ptr [ebp - 034h]
    sub eax, dword ptr [ebp + 010h]
    cmp ebx, eax
    jle short L04EC
    lea eax, [ebp - 044h]
    jmp short L04F2
L04EC:
    mov dword ptr [ebp - 040h], eax
    lea eax, [ebp - 040h]
L04F2:
    mov esi, dword ptr [eax]
    mov ecx, dword ptr [ebp - 038h]
    mov eax, esi
    sub eax, dword ptr [ecx]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, eax
    mulss xmm0, xmm2
    mulss xmm0, xmm1
    addss xmm0, xmm3
    push esi
    mov ecx, edi
    movss dword ptr [ebp - 048h], xmm0
    call float_get_value
    movss xmm1, dword ptr [eax]
    movss xmm3, dword ptr [ebp - 8]
    movss xmm4, dword ptr [abs_float_mask]
    movss xmm2, dword ptr [float_cent]
    movaps xmm0, xmm1
    subss xmm0, xmm3
    andps xmm0, xmm4
    mulss xmm0, xmm2
    comiss xmm0, xmm2
    jbe short L054A
    movaps xmm2, xmm0
L054A:
    movss xmm0, dword ptr [ebp - 048h]
    movaps xmm5, xmm0
    subss xmm5, xmm1
    andps xmm5, xmm4
    comiss xmm2, xmm5
    ja short L056D
    movaps xmm1, xmm0
    subss xmm1, xmm3
    andps xmm1, xmm4
    comiss xmm2, xmm1
    jbe short L057F
L056D:
    mov dword ptr [ebp - 034h], esi
    movss dword ptr [ebp - 030h], xmm0
    cmp esi, ebx
    jg near ptr L04D0
    jmp short L0584
L057F:
    movss xmm0, dword ptr [ebp - 030h]
L0584:
    mov dl, byte ptr [ebp - 039h]
    test dl, dl
    je short L0592
    mov eax, dword ptr [ebp - 04ch]
    mov ecx, eax
    jmp short L05BE
L0592:
    mov eax, dword ptr [ebp - 050h]
    movd xmm1, dword ptr [eax]
    mov eax, dword ptr [ebp - 04ch]
    movd xmm2, dword ptr [eax]
    cvtdq2pd xmm1, xmm1
    cvtdq2pd xmm2, xmm2
    addsd xmm1, xmm2
    mulsd xmm1, qword ptr [double_half]
    cvttsd2si ecx, xmm1
    mov dword ptr [ebp - 02ch], ecx
    lea ecx, [ebp - 02ch]
L05BE:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 024h], ecx
    test dl, dl
    je short L05F8
    mov ecx, dword ptr [ebp - 038h]
    movd xmm2, dword ptr [eax]
    movd xmm1, dword ptr [ecx]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [double_third_a]
    cvtdq2pd xmm2, xmm2
    mulsd xmm2, qword ptr [double_twothirds_a]
    addsd xmm1, xmm2
    cvttsd2si eax, xmm1
    mov dword ptr [ebp - 02ch], eax
    lea eax, [ebp - 02ch]
L05F8:
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 034h]
    movss xmm1, dword ptr [ebp - 0ch]
    mov dword ptr [ebp - 020h], ecx
    mov ecx, dword ptr [ebp - 038h]
    mov dword ptr [ebp - 01ch], eax
    mov eax, dword ptr [ecx]
    mov dword ptr [ebp - 018h], eax
    test dl, dl
    je short L061E
    movss dword ptr [ebp - 090h], xmm1
    jmp short L0636
L061E:
    movaps xmm2, xmm1
    addss xmm2, dword ptr [ebp - 010h]
    mulss xmm2, dword ptr [float_half]
    movss dword ptr [ebp - 090h], xmm2
L0636:
    lea ecx, [ebp - 080h]
    push ecx
    lea edx, [ebp - 06ch]
    push edx
    mov edx, dword ptr [ebp + 010h]
    lea eax, [ebp - 090h]
    push eax
    lea ecx, [ebp - 024h]
    push ecx
    push edx
    movss dword ptr [ebp - 08ch], xmm1
    movss dword ptr [ebp - 088h], xmm0
    movss dword ptr [ebp - 084h], xmm3
    call float_bezier_sample
    mov ebx, dword ptr [ebp - 06ch]
    add esp, 014h
    jmp near ptr L0739
L0675:
    mov eax, dword ptr [ebp - 068h]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 034h], ecx
    cmp edx, eax
    jle short L0694
    sub ecx, eax
    inc ecx
    push ecx
    lea ecx, [ebp - 06ch]
    call time_vector_grow
    mov ecx, dword ptr [ebp - 060h]
    mov ebx, dword ptr [ebp - 06ch]
L0694:
    inc ecx
    mov eax, ecx
    sub eax, dword ptr [ebp - 034h]
    mov dword ptr [ebp - 060h], ecx
    dec eax
    test eax, eax
    jle short L06BD
    mov ecx, dword ptr [ebp - 034h]
    lea edx, [eax*4]
    lea ecx, [ebx + ecx*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L06BD:
    mov eax, dword ptr [ebp - 034h]
    lea eax, [ebx + eax*4]
    test eax, eax
    je short L06CE
    mov ecx, dword ptr [ebp - 038h]
    mov edx, dword ptr [ecx]
    mov dword ptr [eax], edx
L06CE:
    cmp byte ptr [ebp - 03ah], 0
    je short L06DC
    lea eax, [ebp - 010h]
    mov dword ptr [ebp - 030h], eax
    jmp short L06E2
L06DC:
    lea ecx, [ebp - 8]
    mov dword ptr [ebp - 030h], ecx
L06E2:
    mov eax, dword ptr [ebp - 07ch]
    lea edx, [esi + 1]
    mov dword ptr [ebp - 034h], esi
    cmp edx, eax
    jle short L06FE
    sub esi, eax
    inc esi
    push esi
    lea ecx, [ebp - 080h]
    call time_vector_grow
    mov esi, dword ptr [ebp - 074h]
L06FE:
    inc esi
    sub esi, dword ptr [ebp - 034h]
    dec esi
    test esi, esi
    jle short L0725
    mov ecx, dword ptr [ebp - 034h]
    mov eax, dword ptr [ebp - 080h]
    lea edx, [esi*4]
    lea eax, [eax + ecx*4]
    push edx
    push eax
    add eax, 4
    push eax
    call vector_memmove
    add esp, 0ch
L0725:
    mov eax, dword ptr [ebp - 080h]
    mov ecx, dword ptr [ebp - 034h]
    lea eax, [eax + ecx*4]
    test eax, eax
    je short L0739
    mov edx, dword ptr [ebp - 030h]
    fld dword ptr [edx]
    fstp dword ptr [eax]
L0739:
    xor esi, esi
    mov dword ptr [ebp - 028h], esi
    cmp dword ptr [ebp - 054h], esi
    je short L075C
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp - 054h]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    add eax, eax
    add eax, eax
    push eax
    call edx
    mov dword ptr [ebp - 028h], eax
L075C:
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [ebp - 038h], eax
    cmp eax, dword ptr [ebp + 0ch]
    jg near ptr L0832
    mov edx, dword ptr [ebp - 060h]
    mov edi, edi
L0770:
    mov ecx, dword ptr [ebp - 038h]
    mov eax, dword ptr [edi + 068h]
    mov eax, dword ptr [eax + ecx*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short L078D
    cmp esi, edx
    jge short L078D
L0783:
    cmp eax, dword ptr [ebx + esi*4]
    jle short L078D
    inc esi
    cmp esi, edx
    jl short L0783
L078D:
    test esi, esi
    jle short L07E4
    cmp esi, edx
    jge short L07E2
    mov edx, dword ptr [ebx + esi*4]
    mov ecx, dword ptr [ebx + esi*4 - 4]
    push 1
    push edx
    push ecx
    push eax
    call time_fraction
    fld1 
    mov eax, dword ptr [ebp - 080h]
    fld st(0)
    mov edx, dword ptr [edi + 098h]
    fsub st(0), st(2)
    lea ecx, [edi + 098h]
    add esp, 010h
    fmul dword ptr [eax + esi*4 - 4]
    fxch st(2)
    fmul dword ptr [eax + esi*4]
    mov eax, dword ptr [ebp - 038h]
    faddp st(2), st(0)
    fld dword ptr [ebp + 018h]
    fmul st(2), st(0)
    fsubp st(1), st(0)
    fmul dword ptr [edx + eax*4]
    lea edx, [ebp - 02ch]
    push edx
    push eax
    faddp st(1), st(0)
    fstp dword ptr [ebp - 02ch]
    jmp short L081A
L07E2:
    test esi, esi
L07E4:
    jne short L0822
    cmp eax, ecx
    jne short L0822
    cmp dword ptr [ebp + 01ch], 0
    jne short L0800
    mov eax, dword ptr [edi + 098h]
    mov ecx, dword ptr [ebp - 038h]
    movss xmm0, dword ptr [eax + ecx*4]
    jmp short L0807
L0800:
    mov edx, dword ptr [ebp - 080h]
    movss xmm0, dword ptr [edx]
L0807:
    mov ecx, dword ptr [ebp - 038h]
    lea eax, [ebp - 054h]
    push eax
    push ecx
    movss dword ptr [ebp - 054h], xmm0
    lea ecx, [edi + 098h]
L081A:
    call float_set
    mov edx, dword ptr [ebp - 060h]
L0822:
    mov eax, dword ptr [ebp - 038h]
    inc eax
    mov dword ptr [ebp - 038h], eax
    cmp eax, dword ptr [ebp + 0ch]
    jle near ptr L0770
L0832:
    cmp dword ptr [ebp - 028h], 0
    je short L084B
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [ebp - 028h]
    mov eax, dword ptr [eax + 014h]
    push edx
    call eax
L084B:
    cmp dword ptr [ebp - 078h], 0
    jl short L086A
    cmp dword ptr [ebp - 080h], 0
    je short L086A
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 080h]
    mov edx, dword ptr [edx + 014h]
    push eax
    call edx
L086A:
    cmp dword ptr [ebp - 064h], 0
    jl short L0883
    test ebx, ebx
    je short L0883
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 014h]
    push ebx
    call eax
L0883:
    pop ebx
L0884:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
float_round_filter ENDP
END


