.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_f6019c:DWORD
EXTERN ref_f60194:DWORD
EXTERN ref_f60198:DWORD
EXTERN ref_97b780:NEAR
EXTERN ref_a8a56c:DWORD
.code
PUBLIC sample_505060
sample_505060 PROC
    push ebp
    mov ebp, esp
    mov ecx, dword ptr [ebp + 018h]
    mov eax, dword ptr [ecx + 0ch]
    test eax, eax
    jne SHORT L_5050a1
    mov eax, 1
    test byte ptr [ref_f6019c], al
    jne SHORT L_505080
    or dword ptr [ref_f6019c], eax
L_505080:
    xorps xmm0, xmm0
    mov eax, dword ptr [ebp + 8]
    movss dword ptr [ref_f60194], xmm0
    movss dword ptr [ref_f60198], xmm0
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 4], xmm0
    pop ebp
    ret 
L_5050a1:
    push edi
    mov edi, dword ptr [ebp + 010h]
    test edi, edi
    jns SHORT L_5050be
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp + 8]
    fld dword ptr [ecx]
    fstp dword ptr [eax]
    pop edi
    fld dword ptr [ecx + 4]
    fstp dword ptr [eax + 4]
    pop ebp
    ret 
L_5050be:
    push esi
    mov esi, dword ptr [ebp + 014h]
    cmp esi, eax
    jl SHORT L_5050e2
    mov ecx, dword ptr [ebp + 01ch]
    mov edx, dword ptr [ecx]
    fld dword ptr [edx + eax*8 - 8]
    lea ecx, [edx + eax*8 - 8]
    mov eax, dword ptr [ebp + 8]
    fstp dword ptr [eax]
    pop esi
    fld dword ptr [ecx + 4]
    pop edi
    fstp dword ptr [eax + 4]
    pop ebp
    ret 
L_5050e2:
    mov eax, dword ptr [ecx]
    mov ecx, dword ptr [eax + esi*4]
    mov edx, dword ptr [eax + edi*4]
    mov eax, dword ptr [ebp + 0ch]
    push 0
    push ecx
    push edx
    push eax
    call ref_97b780
    fstp dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebp + 01ch]
    mov eax, dword ptr [ecx]
    movss xmm4, dword ptr [ebp + 018h]
    movss xmm2, dword ptr [eax + edi*8]
    movss xmm3, dword ptr [eax + edi*8 + 4]
    movss xmm0, dword ptr [ref_a8a56c]
    movss xmm1, dword ptr [eax + esi*8 + 4]
    subss xmm0, xmm4
    mulss xmm3, xmm0
    mulss xmm2, xmm0
    movss xmm0, dword ptr [eax + esi*8]
    mov eax, dword ptr [ebp + 8]
    add esp, 010h
    mulss xmm0, xmm4
    mulss xmm1, xmm4
    pop esi
    addss xmm0, xmm2
    addss xmm1, xmm3
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 4], xmm1
    pop edi
    pop ebp
    ret 
sample_505060 ENDP
END
