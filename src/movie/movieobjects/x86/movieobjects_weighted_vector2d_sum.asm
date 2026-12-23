.686p
.xmm
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC movieobjects_weighted_vector2d_sum
movieobjects_weighted_vector2d_sum PROC
L4fc530:
    push ebp
L4fc531:
    mov ebp, esp
L4fc533:
    mov eax, dword ptr [ebp + 8]
L4fc536:
    xorps xmm0, xmm0
L4fc539:
    push ebx
L4fc53a:
    mov ebx, dword ptr [ebp + 0ch]
L4fc53d:
    push esi
L4fc53e:
    push edi
L4fc53f:
    mov edi, dword ptr [ebp + 014h]
L4fc542:
    xor esi, esi
L4fc544:
    movss dword ptr [eax], xmm0
L4fc548:
    movss dword ptr [eax + 4], xmm0
L4fc54d:
    cmp edi, 4
L4fc550:
    jl near ptr L4fc5f6
L4fc556:
    mov edx, dword ptr [ebp + 010h]
L4fc559:
    add edi, -4
L4fc55c:
    shr edi, 2
L4fc55f:
    add edx, 8
L4fc562:
    inc edi
L4fc563:
    lea ecx, [ebx + 014h]
L4fc566:
    lea esi, [edi*4]
L4fc56d:
    db 08dh, 049h, 000h
L4fc570:
    movss xmm1, dword ptr [ecx - 014h]
L4fc575:
    mulss xmm1, dword ptr [edx - 8]
L4fc57a:
    movss xmm2, dword ptr [ecx - 010h]
L4fc57f:
    mulss xmm2, dword ptr [edx - 8]
L4fc584:
    movss xmm3, dword ptr [eax]
L4fc588:
    addss xmm3, xmm1
L4fc58c:
    movss xmm1, dword ptr [ecx - 0ch]
L4fc591:
    mulss xmm1, dword ptr [edx - 4]
L4fc596:
    addss xmm0, xmm2
L4fc59a:
    movss xmm2, dword ptr [ecx - 8]
L4fc59f:
    mulss xmm2, dword ptr [edx - 4]
L4fc5a4:
    addss xmm3, xmm1
L4fc5a8:
    movss xmm1, dword ptr [ecx - 4]
L4fc5ad:
    mulss xmm1, dword ptr [edx]
L4fc5b1:
    addss xmm0, xmm2
L4fc5b5:
    movss xmm2, dword ptr [ecx]
L4fc5b9:
    mulss xmm2, dword ptr [edx]
L4fc5bd:
    addss xmm3, xmm1
L4fc5c1:
    movss xmm1, dword ptr [ecx + 4]
L4fc5c6:
    mulss xmm1, dword ptr [edx + 4]
L4fc5cb:
    addss xmm0, xmm2
L4fc5cf:
    movss xmm2, dword ptr [ecx + 8]
L4fc5d4:
    mulss xmm2, dword ptr [edx + 4]
L4fc5d9:
    add ecx, 020h
L4fc5dc:
    add edx, 010h
L4fc5df:
    dec edi
L4fc5e0:
    addss xmm3, xmm1
L4fc5e4:
    movss dword ptr [eax], xmm3
L4fc5e8:
    addss xmm0, xmm2
L4fc5ec:
    jne short L4fc570
L4fc5ee:
    mov edi, dword ptr [ebp + 014h]
L4fc5f1:
    movss dword ptr [eax + 4], xmm0
L4fc5f6:
    cmp esi, edi
L4fc5f8:
    jge short L4fc644
L4fc5fa:
    movss xmm3, dword ptr [eax + 4]
L4fc5ff:
    movss xmm4, dword ptr [eax]
L4fc603:
    jmp short L4fc610
L4fc605:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L4fc60c:
    db 08dh, 064h, 024h, 000h
L4fc610:
    mov ecx, dword ptr [ebp + 010h]
L4fc613:
    movss xmm0, dword ptr [ebx + esi*8]
L4fc618:
    movss xmm1, dword ptr [ebx + esi*8 + 4]
L4fc61e:
    mulss xmm0, dword ptr [ecx + esi*4]
L4fc623:
    mulss xmm1, dword ptr [ecx + esi*4]
L4fc628:
    movaps xmm2, xmm4
L4fc62b:
    inc esi
L4fc62c:
    addss xmm2, xmm0
L4fc630:
    movaps xmm4, xmm2
L4fc633:
    addss xmm3, xmm1
L4fc637:
    cmp esi, edi
L4fc639:
    jl short L4fc610
L4fc63b:
    movss dword ptr [eax], xmm4
L4fc63f:
    movss dword ptr [eax + 4], xmm3
L4fc644:
    pop edi
L4fc645:
    pop esi
L4fc646:
    pop ebx
L4fc647:
    pop ebp
L4fc648:
    ret 
movieobjects_weighted_vector2d_sum ENDP
END
