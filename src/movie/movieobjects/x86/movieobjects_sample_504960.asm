.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_f60138:DWORD
EXTERN ref_f60128:DWORD
EXTERN ref_f6012c:DWORD
EXTERN ref_f60130:DWORD
EXTERN ref_a8a56c:DWORD
EXTERN ref_f60134:DWORD
EXTERN ref_97b780:NEAR
EXTERN ref_49dd00:NEAR
EXTERN ref_499870:NEAR
.code
PUBLIC sample_504960
sample_504960 PROC
    push ebp
    mov ebp, esp
    mov ecx, dword ptr [ebp + 018h]
    mov eax, dword ptr [ecx + 0ch]
    test eax, eax
    jne SHORT L_5049c9
    mov eax, 1
    test byte ptr [ref_f60138], al
    jne SHORT L_504980
    or dword ptr [ref_f60138], eax
L_504980:
    xorps xmm0, xmm0
    mov eax, dword ptr [ebp + 8]
    movss dword ptr [ref_f60128], xmm0
    movss dword ptr [ref_f6012c], xmm0
    movss dword ptr [ref_f60130], xmm0
    movss xmm0, dword ptr [ref_a8a56c]
    movss dword ptr [ref_f60134], xmm0
    movq xmm0, qword ptr [ref_f60128]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ref_f60130]
    movq qword ptr [eax + 8], xmm0
    pop ebp
    ret 
L_5049c9:
    push edi
    mov edi, dword ptr [ebp + 010h]
    test edi, edi
    jns SHORT L_5049ee
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [eax]
    movq xmm0, qword ptr [ecx]
    mov eax, dword ptr [ebp + 8]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ecx + 8]
    movq qword ptr [eax + 8], xmm0
    pop edi
    pop ebp
    ret 
L_5049ee:
    push esi
    mov esi, dword ptr [ebp + 014h]
    cmp esi, eax
    jl SHORT L_504a1c
    mov ecx, dword ptr [ebp + 01ch]
    mov edx, dword ptr [ecx]
    add eax, eax
    movq xmm0, qword ptr [edx + eax*8 - 010h]
    lea ecx, [edx + eax*8 - 010h]
    mov eax, dword ptr [ebp + 8]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ecx + 8]
    pop esi
    movq qword ptr [eax + 8], xmm0
    pop edi
    pop ebp
    ret 
L_504a1c:
    mov eax, dword ptr [ecx]
    mov ecx, dword ptr [eax + esi*4]
    mov edx, dword ptr [eax + edi*4]
    mov eax, dword ptr [ebp + 0ch]
    push ebx
    push 0
    push ecx
    push edx
    push eax
    call ref_97b780
    fstp dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebp + 01ch]
    mov ebx, dword ptr [ebp + 8]
    mov eax, dword ptr [ecx]
    movss xmm0, dword ptr [ebp + 018h]
    add esp, 010h
    push ebx
    push ecx
    shl esi, 4
    movss dword ptr [esp], xmm0
    add esi, eax
    shl edi, 4
    add edi, eax
    push esi
    push edi
    call ref_49dd00
    push ebx
    call ref_499870
    fstp st(0)
    add esp, 014h
    mov eax, ebx
    pop ebx
    pop esi
    pop edi
    pop ebp
    ret 
sample_504960 ENDP
END
