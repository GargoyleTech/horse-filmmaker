.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_f601c0:DWORD
EXTERN ref_f601bc:DWORD
EXTERN ref_f601b4:DWORD
EXTERN ref_f601b8:DWORD
EXTERN ref_97b780:NEAR
EXTERN ref_4fc9f0:NEAR
.code
PUBLIC sample_5052e0
sample_5052e0 PROC
    push ebp
    mov ebp, esp
    mov ecx, dword ptr [ebp + 018h]
    mov eax, dword ptr [ecx + 0ch]
    test eax, eax
    jne SHORT L_505335
    mov eax, 1
    test byte ptr [ref_f601c0], al
    jne SHORT L_505300
    or dword ptr [ref_f601c0], eax
L_505300:
    xorps xmm0, xmm0
    mov eax, dword ptr [ebp + 8]
    movss dword ptr [ref_f601bc], xmm0
    movss dword ptr [ref_f601b4], xmm0
    movss dword ptr [ref_f601b8], xmm0
    movq xmm0, qword ptr [ref_f601b4]
    movq qword ptr [eax], xmm0
    mov ecx, dword ptr [ref_f601bc]
    mov dword ptr [eax + 8], ecx
    pop ebp
    ret 
L_505335:
    push edi
    mov edi, dword ptr [ebp + 010h]
    test edi, edi
    jns SHORT L_505356
    mov edx, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [edx]
    movq xmm0, qword ptr [ecx]
    mov eax, dword ptr [ebp + 8]
    movq qword ptr [eax], xmm0
    mov ecx, dword ptr [ecx + 8]
    mov dword ptr [eax + 8], ecx
    pop edi
    pop ebp
    ret 
L_505356:
    push esi
    mov esi, dword ptr [ebp + 014h]
    cmp esi, eax
    jl SHORT L_505381
    lea edx, [eax + eax*2]
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [ebp + 8]
    movq xmm0, qword ptr [ecx + edx*4 - 0ch]
    lea ecx, [ecx + edx*4 - 0ch]
    movq qword ptr [eax], xmm0
    mov edx, dword ptr [ecx + 8]
    pop esi
    mov dword ptr [eax + 8], edx
    pop edi
    pop ebp
    ret 
L_505381:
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
    movss xmm0, dword ptr [ebp + 018h]
    add esp, 010h
    lea edx, [esi + esi*2]
    mov esi, dword ptr [ebp + 8]
    lea ecx, [eax + edx*4]
    push 7
    push ecx
    lea edx, [edi + edi*2]
    lea eax, [eax + edx*4]
    push eax
    push ecx
    movss dword ptr [esp], xmm0
    push esi
    call ref_4fc9f0
    add esp, 014h
    mov eax, esi
    pop esi
    pop edi
    pop ebp
    ret 
sample_5052e0 ENDP
END
