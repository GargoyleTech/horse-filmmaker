.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_f601b0:DWORD
EXTERN ref_f601a0:DWORD
EXTERN ref_f601a4:DWORD
EXTERN ref_f601a8:DWORD
EXTERN ref_f601ac:DWORD
EXTERN ref_97b780:NEAR
.code
PUBLIC sample_505160
sample_505160 PROC
    push ebp
    mov ebp, esp
    mov edx, dword ptr [ebp + 018h]
    mov eax, dword ptr [edx + 0ch]
    test eax, eax
    jne L105051bb
    mov eax, 1
    test byte ptr [ref_f601b0], al
    jne L10505180
    or dword ptr [ref_f601b0], eax
L10505180:
    xorps xmm0, xmm0
    mov eax, dword ptr [ebp + 8]
    movss dword ptr [ref_f601a0], xmm0
    movss dword ptr [ref_f601a4], xmm0
    movss dword ptr [ref_f601a8], xmm0
    movss dword ptr [ref_f601ac], xmm0
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 4], xmm0
    movss dword ptr [eax + 8], xmm0
    movss dword ptr [eax + 0ch], xmm0
    pop ebp
    ret 
L105051bb:
    push esi
    mov esi, dword ptr [ebp + 010h]
    test esi, esi
    jns L105051e4
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [eax]
L105051c8:
    mov eax, dword ptr [ebp + 8]
    fld dword ptr [ecx]
    fstp dword ptr [eax]
    pop esi
    fld dword ptr [ecx + 4]
    fstp dword ptr [eax + 4]
    fld dword ptr [ecx + 8]
    fstp dword ptr [eax + 8]
    fld dword ptr [ecx + 0ch]
    fstp dword ptr [eax + 0ch]
    pop ebp
    ret 
L105051e4:
    mov ecx, dword ptr [ebp + 014h]
    cmp ecx, eax
    jl L105051f8
    mov ecx, dword ptr [ebp + 01ch]
    mov edx, dword ptr [ecx]
    add eax, eax
    lea ecx, [edx + eax*8 - 010h]
    jmp L105051c8
L105051f8:
    mov eax, dword ptr [edx]
    mov ecx, dword ptr [eax + ecx*4]
    mov edx, dword ptr [eax + esi*4]
    mov eax, dword ptr [ebp + 0ch]
    push 0
    push ecx
    push edx
    push eax
    call ref_97b780
    fstp st(0)
    mov ecx, dword ptr [ebp + 01ch]
    mov eax, dword ptr [ebp + 8]
    shl esi, 4
    add esp, 010h
    add esi, dword ptr [ecx]
    fld dword ptr [esi]
    fstp dword ptr [eax]
    fld dword ptr [esi + 4]
    fstp dword ptr [eax + 4]
    fld dword ptr [esi + 8]
    fstp dword ptr [eax + 8]
    fld dword ptr [esi + 0ch]
    pop esi
    fstp dword ptr [eax + 0ch]
    pop ebp
    ret 
sample_505160 ENDP
END
