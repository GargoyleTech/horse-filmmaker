.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN SecurityCookie :DWORD
EXTERN GetPrev :NEAR
EXTERN UpdateHitBox :NEAR
EXTERN BigFloat :DWORD
EXTERN DoubleOne :DWORD
EXTERN FloatOne :DWORD
EXTERN VectorTransform :NEAR
EXTERN CheckSecurityCookie :NEAR

.code
PUBLIC _IfmLockToBoneOperate
_IfmLockToBoneOperate PROC
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 0b8h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push esi
    mov esi, dword ptr [ebx + 8]
    push edi
    mov edi, ecx
    mov eax, dword ptr [edi + 06ch]
    push eax
    mov ecx, esi
    mov dword ptr [ebp - 058h], edi
    mov dword ptr [ebp - 08ch], esi
    call GetPrev
    mov ecx, dword ptr [esi + 07ch]
    mov edx, dword ptr [edi + 06ch]
    dec ecx
    cmp edx, ecx
    jge short loc_67254e
    mov ecx, edx
loc_67254e:
    lea ecx, [ecx + ecx*4]
    shl ecx, 5
    add ecx, dword ptr [esi + 080h]
    movss xmm0, dword ptr [ecx]
    subss xmm0, dword ptr [eax]
    movss xmm1, dword ptr [ecx + 4]
    subss xmm1, dword ptr [eax + 4]
    movss xmm2, dword ptr [ecx + 8]
    subss xmm2, dword ptr [eax + 8]
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    mulss xmm2, xmm2
    addss xmm1, xmm2
    addss xmm1, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    sqrtss xmm0, xmm0
    movaps xmmword ptr [ebp - 0a0h], xmm0
    movss xmm0, dword ptr [ebp - 0a0h]
    comiss xmm0, dword ptr [edi + 078h]
    ja short loc_6725ee
    mov eax, dword ptr [esi + 060h]
    movss xmm1, dword ptr [esi + 054h]
    movss xmm0, dword ptr [eax + 03c8h]
    movss xmm2, dword ptr [eax + 03bch]
    addss xmm0, xmm1
    comiss xmm2, xmm0
    jbe short loc_6725d0
    movaps xmm0, xmm2
    jmp short loc_6725dc
loc_6725d0:
    movss xmm0, dword ptr [eax + 03c8h]
    addss xmm0, xmm1
loc_6725dc:
    movss xmm1, dword ptr [esi + 048h]
    ucomiss xmm1, xmm0
    lahf 
    mov byte ptr [ebp - 051h], 0
    test ah, 044h
    jp short loc_6725f2
loc_6725ee:
    mov byte ptr [ebp - 051h], 1
loc_6725f2:
    lea ecx, [edi + 07ch]
    push ecx
    push edx
    mov ecx, esi
    call UpdateHitBox
    mov ecx, dword ptr [esi + 07ch]
    mov eax, dword ptr [edi + 06ch]
    dec ecx
    cmp eax, ecx
    jl short loc_67260b
    mov eax, ecx
loc_67260b:
    lea edx, [eax + eax*4]
    mov eax, dword ptr [esi + 080h]
    shl edx, 5
    mov ecx, dword ptr [edx + eax*1 + 090h]
    lea eax, [edx + eax*1 + 088h]
    test ecx, ecx
    je near ptr loc_672a07
    cmp dword ptr [eax + 0ch], ecx
    jne near ptr loc_672a07
    movss xmm0, dword ptr [edi + 074h]
    xorps xmm1, xmm1
    movaps xmm4, xmm0
    comiss xmm1, xmm4
    movss dword ptr [ebp - 068h], xmm4
    jb short loc_672658
    movss xmm4, dword ptr [BigFloat]
    movss dword ptr [ebp - 068h], xmm4
loc_672658:
    movss dword ptr [ebp - 074h], xmm1
    movss xmm1, dword ptr [edi + 070h]
    comiss xmm0, xmm1
    jbe short loc_672686
    subss xmm0, xmm1
    movsd xmm1, qword ptr [DoubleOne]
    cvtps2pd xmm0, xmm0
    divsd xmm1, xmm0
    xorps xmm0, xmm0
    cvtpd2ps xmm0, xmm1
    movss dword ptr [ebp - 074h], xmm0
loc_672686:
    xor ecx, ecx
    mov dword ptr [ebp - 05ch], ecx
    cmp dword ptr [esi + 044h], ecx
    jle near ptr loc_672a07
    jmp short loc_6726a5
    jmp short loc_6726a0
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; lea esp, [esp + 0]
    nop 
loc_6726a0:
    movss xmm4, dword ptr [ebp - 068h]
loc_6726a5:
    mov edi, dword ptr [esi + 0f8h]
    mov eax, ecx
    cdq 
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 0158h]
    sar eax, 2
    imul edx, eax
    and ecx, 3
    add edx, ecx
    lea edx, [edi + edx*4]
    mov edi, dword ptr [esi + 0100h]
    mov dword ptr [ebp - 06ch], edx
    mov edx, dword ptr [esi + 0160h]
    imul edx, eax
    add edx, ecx
    lea edx, [edi + edx*4]
    mov edi, dword ptr [esi + 0134h]
    mov dword ptr [ebp - 060h], edx
    mov edx, dword ptr [esi + 0194h]
    imul edx, eax
    add edx, ecx
    lea edx, [edi + edx*4]
    mov edi, dword ptr [esi + 0130h]
    mov dword ptr [ebp - 070h], edx
    mov edx, dword ptr [esi + 0190h]
    imul edx, eax
    movss xmm1, dword ptr [esi + 034h]
    movss xmm2, dword ptr [esi + 048h]
    add edx, ecx
    mov edi, dword ptr [edi + edx*4]
    mov edx, dword ptr [esi + 0178h]
    imul edx, eax
    mov eax, dword ptr [esi + 0118h]
    add edx, ecx
    subss xmm1, dword ptr [eax + edx*4]
    comiss xmm2, xmm1
    movss dword ptr [ebp - 084h], xmm1
    jbe short loc_67273e
    movaps xmm3, xmm1
    jmp short loc_672741
loc_67273e:
    movaps xmm3, xmm2
loc_672741:
    cmp byte ptr [ebp - 051h], 0
    movss xmm0, dword ptr [FloatOne]
    divss xmm0, xmm2
    mulss xmm0, xmm3
    movss dword ptr [ebp - 088h], xmm0
    jne short loc_672768
    comiss xmm4, xmm1
    jbe near ptr loc_6729f7
loc_672768:
    mov ecx, dword ptr [ebp - 058h]
    mov edx, dword ptr [esi + 07ch]
    mov eax, dword ptr [ecx + 06ch]
    dec edx
    mov dword ptr [ebp - 064h], edx
    cmp eax, edx
    jge short loc_67277b
    mov edx, eax
loc_67277b:
    mov ecx, dword ptr [esi + 080h]
    lea edx, [edx + edx*4]
    shl edx, 5
    cmp edi, dword ptr [edx + ecx*1 + 090h]
    jge near ptr loc_6729f7
    mov edx, dword ptr [ebp - 064h]
    cmp eax, edx
    jge short loc_67279d
    mov edx, eax
loc_67279d:
    lea edx, [edx + edx*4]
    shl edx, 5
    cmp edi, dword ptr [edx + ecx*1 + 094h]
    jge near ptr loc_6729f7
    test edi, edi
    js near ptr loc_6729f7
    mov edx, dword ptr [ebp - 064h]
    cmp eax, edx
    jl short loc_6727c1
    mov eax, edx
loc_6727c1:
    lea edi, [edi + edi*8]
    lea eax, [eax + eax*4]
    add edi, edi
    shl eax, 5
    mov eax, dword ptr [eax + ecx*1 + 098h]
    mov ecx, dword ptr [ebp - 070h]
    add edi, edi
    add edi, edi
    movss xmm1, dword ptr [eax + edi*1 + 0ch]
    subss xmm1, dword ptr [eax + edi*1]
    mulss xmm1, dword ptr [ecx]
    addss xmm1, dword ptr [eax + edi*1]
    add eax, edi
    movss dword ptr [ebp - 0b8h], xmm1
    movss xmm1, dword ptr [eax + 010h]
    subss xmm1, dword ptr [eax + 4]
    mulss xmm1, dword ptr [ecx + 010h]
    addss xmm1, dword ptr [eax + 4]
    movss dword ptr [ebp - 0b4h], xmm1
    movss xmm0, dword ptr [eax + 8]
    movss xmm1, dword ptr [eax + 014h]
    subss xmm1, xmm0
    mulss xmm1, dword ptr [ecx + 020h]
    lea ecx, [ebp - 080h]
    push ecx
    add eax, 018h
    push eax
    lea edx, [ebp - 0b8h]
    addss xmm1, xmm0
    push edx
    movss dword ptr [ebp - 0b0h], xmm1
    call VectorTransform
    mov eax, dword ptr [ebp - 058h]
    add esp, 0ch
    cmp byte ptr [eax + 0fch], 0
    je short loc_67287e
    mov eax, dword ptr [ebp - 06ch]
    movss xmm0, dword ptr [ebp - 080h]
    movss xmm1, dword ptr [ebp - 07ch]
    movss xmm2, dword ptr [ebp - 078h]
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 010h], xmm1
    movss dword ptr [eax + 020h], xmm2
    mov eax, dword ptr [ebp - 060h]
    jmp near ptr loc_6729e9
loc_67287e:
    mov ecx, dword ptr [esi + 07ch]
    mov eax, dword ptr [eax + 06ch]
    dec ecx
    cmp eax, ecx
    jl short loc_67288b
    mov eax, ecx
loc_67288b:
    mov ecx, dword ptr [esi + 080h]
    lea eax, [eax + eax*4]
    shl eax, 5
    mov esi, dword ptr [eax + ecx*1 + 09ch]
    mov eax, dword ptr [ebp - 070h]
    add esi, edi
    mov ecx, 012h
    lea edi, [ebp - 050h]
    rep movsd dword ptr es:[edi], dword ptr [esi]
    movss xmm1, dword ptr [ebp - 044h]
    subss xmm1, dword ptr [ebp - 050h]
    mulss xmm1, dword ptr [eax]
    addss xmm1, dword ptr [ebp - 050h]
    movss dword ptr [ebp - 0ach], xmm1
    movss xmm1, dword ptr [ebp - 040h]
    subss xmm1, dword ptr [ebp - 04ch]
    mulss xmm1, dword ptr [eax + 010h]
    addss xmm1, dword ptr [ebp - 04ch]
    movss dword ptr [ebp - 0a8h], xmm1
    movss xmm1, dword ptr [ebp - 03ch]
    subss xmm1, dword ptr [ebp - 048h]
    mulss xmm1, dword ptr [eax + 020h]
    addss xmm1, dword ptr [ebp - 048h]
    lea edx, [ebp - 09ch]
    push edx
    lea eax, [ebp - 038h]
    push eax
    lea ecx, [ebp - 0ach]
    push ecx
    movss dword ptr [ebp - 0a4h], xmm1
    call VectorTransform
    movss xmm3, dword ptr [ebp - 088h]
    movss xmm1, dword ptr [ebp - 07ch]
    movss xmm2, dword ptr [ebp - 078h]
    movss xmm0, dword ptr [ebp - 080h]
    subss xmm1, dword ptr [ebp - 098h]
    subss xmm2, dword ptr [ebp - 094h]
    subss xmm0, dword ptr [ebp - 09ch]
    add esp, 0ch
    cmp byte ptr [ebp - 051h], 0
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    mulss xmm0, xmm3
    movaps xmm4, xmm1
    movaps xmm5, xmm2
    jne short loc_67299c
    mov edx, dword ptr [ebp - 058h]
    movss xmm1, dword ptr [edx + 070h]
    movss xmm2, dword ptr [ebp - 084h]
    comiss xmm2, xmm1
    jbe short loc_67299c
    subss xmm2, xmm1
    mulss xmm2, dword ptr [ebp - 074h]
    movss xmm1, dword ptr [FloatOne]
    subss xmm1, xmm2
    mulss xmm1, dword ptr [ebx + 0ch]
    mulss xmm0, xmm1
    mulss xmm4, xmm1
    mulss xmm5, xmm1
loc_67299c:
    mov eax, dword ptr [ebp - 06ch]
    movss xmm1, dword ptr [eax + 010h]
    movss xmm2, dword ptr [eax + 020h]
    mov esi, dword ptr [ebp - 08ch]
    movaps xmm3, xmm0
    addss xmm3, dword ptr [eax]
    addss xmm1, xmm4
    movss dword ptr [eax + 010h], xmm1
    addss xmm2, xmm5
    movss dword ptr [eax + 020h], xmm2
    movss dword ptr [eax], xmm3
    mov eax, dword ptr [ebp - 060h]
    movss xmm3, dword ptr [eax]
    movss xmm1, dword ptr [eax + 010h]
    movss xmm2, dword ptr [eax + 020h]
    addss xmm0, xmm3
    addss xmm1, xmm4
    addss xmm2, xmm5
loc_6729e9:
    movss dword ptr [eax + 020h], xmm2
    movss dword ptr [eax + 010h], xmm1
    movss dword ptr [eax], xmm0
loc_6729f7:
    mov ecx, dword ptr [ebp - 05ch]
    inc ecx
    mov dword ptr [ebp - 05ch], ecx
    cmp ecx, dword ptr [esi + 044h]
    jl near ptr loc_6726a0
loc_672a07:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0ch
_IfmLockToBoneOperate ENDP
END
