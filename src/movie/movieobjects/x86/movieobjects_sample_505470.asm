.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_f601d0:DWORD
EXTERN ref_f601cc:DWORD
EXTERN ref_97b780:NEAR
EXTERN ref_a8a56c:DWORD
.code
PUBLIC sample_505470
sample_505470 PROC
    push ebp
    mov ebp, esp
    mov edx, dword ptr [ebp + 018h]
    push esi
    mov esi, dword ptr [edx + 0ch]
    test esi, esi
    jne L105054a7
    mov eax, 1
    test byte ptr [ref_f601d0], al
    jne L10505491
    or dword ptr [ref_f601d0], eax
L10505491:
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [ref_f601cc], 0
    mov dword ptr [eax], 0
    pop esi
    pop ebp
    ret 
L105054a7:
    mov ecx, dword ptr [ebp + 010h]
    test ecx, ecx
    jns L105054bd
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [eax], edx
    pop esi
    pop ebp
    ret 
L105054bd:
    mov eax, dword ptr [ebp + 014h]
    cmp eax, esi
    jl L105054d5
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx + esi*4 - 4]
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [eax], edx
    pop esi
    pop ebp
    ret 
L105054d5:
    push edi
    lea esi, [eax*4]
    mov eax, dword ptr [edx]
    lea edi, [ecx*4]
    mov ecx, dword ptr [esi + eax]
    mov edx, dword ptr [eax + edi]
    mov eax, dword ptr [ebp + 0ch]
    push 0
    push ecx
    push edx
    push eax
    call ref_97b780
    fstp dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebp + 01ch]
    mov eax, dword ptr [ecx]
    movss xmm2, dword ptr [ref_a8a56c]
    movd xmm1, dword ptr [eax + edi]
    movss xmm0, dword ptr [ebp + 018h]
    subss xmm2, xmm0
    cvtps2pd xmm2, xmm2
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, xmm2
    movd xmm2, dword ptr [eax + esi]
    mov eax, dword ptr [ebp + 8]
    add esp, 010h
    cvtdq2pd xmm2, xmm2
    cvtps2pd xmm0, xmm0
    mulsd xmm2, xmm0
    addsd xmm1, xmm2
    pop edi
    cvttsd2si edx, xmm1
    mov dword ptr [eax], edx
    pop esi
    pop ebp
    ret 
sample_505470 ENDP
END

