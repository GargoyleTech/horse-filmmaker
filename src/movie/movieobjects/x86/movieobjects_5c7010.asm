.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_97c360:NEAR
EXTERN ref_5c6e70:NEAR
EXTERN ref_f29cf0:DWORD
EXTERN ref_f29cec:DWORD
EXTERN ref_f29ce8:DWORD
EXTERN ref_a8f628:DWORD
EXTERN ref_a8f624:DWORD
EXTERN ref_35dd50:NEAR
EXTERN ref_276d0:NEAR
EXTERN ref_27990:NEAR
.code
PUBLIC mouse_is_dirty
mouse_is_dirty PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push esi
    mov esi, ecx
    call ref_97c360
    test al, al
    je L105c7029
    mov al, 1
    pop esi
    mov esp, ebp
    pop ebp
    ret 
L105c7029:
    lea eax, [ebp - 8]
    push eax
    lea ecx, [ebp - 4]
    push ecx
    mov ecx, esi
    call ref_5c6e70
    test byte ptr [ref_f29cf0], 1
    movss xmm0, dword ptr [ebp - 4]
    subss xmm0, dword ptr [esi + 064h]
    movss dword ptr [ebp - 4], xmm0
    movss xmm0, dword ptr [ebp - 8]
    subss xmm0, dword ptr [esi + 068h]
    movss dword ptr [ebp - 8], xmm0
    jne L105c707b
    xorps xmm0, xmm0
    or dword ptr [ref_f29cf0], 1
    mov dword ptr [ref_f29cec], 0
    movss dword ptr [ref_f29ce8], xmm0
L105c707b:
    push OFFSET ref_a8f628
    lea ecx, [esi + 4]
    call ref_35dd50
    test eax, eax
    je L105c7095
    mov ecx, eax
    call ref_276d0
    jmp L105c709a
L105c7095:
    mov eax, OFFSET ref_f29ce8
L105c709a:
    movss xmm0, dword ptr [ebp - 4]
    ucomiss xmm0, dword ptr [eax]
    lahf 
    test ah, 044h
    jp L105c70ca
    push OFFSET ref_a8f624
    lea ecx, [esi + 4]
    call ref_27990
    movss xmm0, dword ptr [ebp - 8]
    ucomiss xmm0, dword ptr [eax]
    lahf 
    test ah, 044h
    jp L105c70ca
    xor eax, eax
    pop esi
    mov esp, ebp
    pop ebp
    ret 
L105c70ca:
    mov eax, 1
    pop esi
    mov esp, ebp
    pop ebp
    ret 
mouse_is_dirty ENDP
END
