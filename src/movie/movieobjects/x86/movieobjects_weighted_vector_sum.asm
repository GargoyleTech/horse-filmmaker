.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __real@3f800000:DWORD
EXTERN __real@3f000000:DWORD
.code
PUBLIC movieobjects_weighted_vector_sum
movieobjects_weighted_vector_sum PROC
L4fc650:
    push ebp
L4fc651:
    mov ebp, esp
L4fc653:
    mov eax, dword ptr [ebp + 8]
L4fc656:
    xorps xmm0, xmm0
L4fc659:
    push ebx
L4fc65a:
    mov ebx, dword ptr [ebp + 014h]
L4fc65d:
    push esi
L4fc65e:
    xor esi, esi
L4fc660:
    movss dword ptr [eax], xmm0
L4fc664:
    movss dword ptr [eax + 4], xmm0
L4fc669:
    movss dword ptr [eax + 8], xmm0
L4fc66e:
    cmp ebx, 4
L4fc671:
    jl near ptr L4fc786
L4fc677:
    mov edx, dword ptr [ebp + 010h]
L4fc67a:
    mov ecx, dword ptr [ebp + 0ch]
L4fc67d:
    push edi
L4fc67e:
    lea edi, [ebx - 4]
L4fc681:
    shr edi, 2
L4fc684:
    add edx, 8
L4fc687:
    add ecx, 014h
L4fc68a:
    inc edi
L4fc68b:
    movaps xmm1, xmm0
L4fc68e:
    lea esi, [edi*4]
L4fc695:
    jmp short L4fc6a0
L4fc697:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L4fc69e:
    mov edi, edi
L4fc6a0:
    movss xmm2, dword ptr [edx - 8]
L4fc6a5:
    movss xmm3, dword ptr [ecx - 014h]
L4fc6aa:
    movss xmm4, dword ptr [ecx - 010h]
L4fc6af:
    movss xmm5, dword ptr [ecx - 0ch]
L4fc6b4:
    mulss xmm4, xmm2
L4fc6b8:
    mulss xmm5, xmm2
L4fc6bc:
    mulss xmm3, xmm2
L4fc6c0:
    movss xmm2, dword ptr [eax]
L4fc6c4:
    addss xmm2, xmm3
L4fc6c8:
    movss xmm3, dword ptr [ecx - 8]
L4fc6cd:
    movss dword ptr [eax], xmm2
L4fc6d1:
    movss xmm2, dword ptr [edx - 4]
L4fc6d6:
    mulss xmm3, xmm2
L4fc6da:
    addss xmm0, xmm4
L4fc6de:
    movss xmm4, dword ptr [ecx - 4]
L4fc6e3:
    mulss xmm4, xmm2
L4fc6e7:
    addss xmm1, xmm5
L4fc6eb:
    movss xmm5, dword ptr [ecx]
L4fc6ef:
    mulss xmm5, xmm2
L4fc6f3:
    movss xmm2, dword ptr [eax]
L4fc6f7:
    addss xmm2, xmm3
L4fc6fb:
    movss xmm3, dword ptr [ecx + 4]
L4fc700:
    movss dword ptr [eax], xmm2
L4fc704:
    movss xmm2, dword ptr [edx]
L4fc708:
    addss xmm0, xmm4
L4fc70c:
    movss xmm4, dword ptr [ecx + 8]
L4fc711:
    addss xmm1, xmm5
L4fc715:
    movss xmm5, dword ptr [ecx + 0ch]
L4fc71a:
    mulss xmm4, xmm2
L4fc71e:
    mulss xmm5, xmm2
L4fc722:
    mulss xmm3, xmm2
L4fc726:
    movss xmm2, dword ptr [eax]
L4fc72a:
    addss xmm2, xmm3
L4fc72e:
    movss xmm3, dword ptr [ecx + 010h]
L4fc733:
    movss dword ptr [eax], xmm2
L4fc737:
    movss xmm2, dword ptr [edx + 4]
L4fc73c:
    addss xmm0, xmm4
L4fc740:
    movss xmm4, dword ptr [ecx + 014h]
L4fc745:
    addss xmm1, xmm5
L4fc749:
    movss xmm5, dword ptr [ecx + 018h]
L4fc74e:
    mulss xmm4, xmm2
L4fc752:
    mulss xmm5, xmm2
L4fc756:
    mulss xmm3, xmm2
L4fc75a:
    movss xmm2, dword ptr [eax]
L4fc75e:
    add ecx, 030h
L4fc761:
    add edx, 010h
L4fc764:
    dec edi
L4fc765:
    addss xmm2, xmm3
L4fc769:
    movss dword ptr [eax], xmm2
L4fc76d:
    addss xmm0, xmm4
L4fc771:
    addss xmm1, xmm5
L4fc775:
    jne near ptr L4fc6a0
L4fc77b:
    movss dword ptr [eax + 4], xmm0
L4fc780:
    movss dword ptr [eax + 8], xmm1
L4fc785:
    pop edi
L4fc786:
    cmp esi, ebx
L4fc788:
    jge short L4fc7ec
L4fc78a:
    mov edx, dword ptr [ebp + 0ch]
L4fc78d:
    movss xmm4, dword ptr [eax + 4]
L4fc792:
    movss xmm5, dword ptr [eax + 8]
L4fc797:
    movss xmm6, dword ptr [eax]
L4fc79b:
    lea ecx, [esi + esi*2]
L4fc79e:
    lea ecx, [edx + ecx*4 + 8]
L4fc7a2:
    mov edx, dword ptr [ebp + 010h]
L4fc7a5:
    movss xmm0, dword ptr [edx + esi*4]
L4fc7aa:
    movss xmm1, dword ptr [ecx - 8]
L4fc7af:
    movss xmm2, dword ptr [ecx - 4]
L4fc7b4:
    movss xmm3, dword ptr [ecx]
L4fc7b8:
    mulss xmm2, xmm0
L4fc7bc:
    mulss xmm3, xmm0
L4fc7c0:
    mulss xmm1, xmm0
L4fc7c4:
    movaps xmm0, xmm6
L4fc7c7:
    inc esi
L4fc7c8:
    add ecx, 0ch
L4fc7cb:
    addss xmm0, xmm1
L4fc7cf:
    movaps xmm6, xmm0
L4fc7d2:
    addss xmm4, xmm2
L4fc7d6:
    addss xmm5, xmm3
L4fc7da:
    cmp esi, ebx
L4fc7dc:
    jl short L4fc7a2
L4fc7de:
    movss dword ptr [eax], xmm6
L4fc7e2:
    movss dword ptr [eax + 4], xmm4
L4fc7e7:
    movss dword ptr [eax + 8], xmm5
L4fc7ec:
    pop esi
L4fc7ed:
    pop ebx
L4fc7ee:
    pop ebp
L4fc7ef:
    ret 
movieobjects_weighted_vector_sum ENDP
END
