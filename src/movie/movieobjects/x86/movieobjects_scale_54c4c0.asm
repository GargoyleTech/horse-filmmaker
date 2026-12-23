.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_97adb0:NEAR
EXTERN ref_3777a0:NEAR
EXTERN ref_5167b0:NEAR
.code
PUBLIC scale_54c4c0
scale_54c4c0 PROC
    push ebp
    mov ebp, esp
    sub esp, 010h
    push ebx
    mov ebx, dword ptr [ecx + 074h]
    push esi
    xor esi, esi
    mov dword ptr [ebp - 0ch], ecx
    test ebx, ebx
    jle SHORT L_54c51a
    push edi
    lea edi, [ecx + 068h]
    jmp SHORT L_54c4e0
    db 8Dh,9Bh,00h,00h,00h,00h
L_54c4e0:
    mov eax, dword ptr [edi]
    mov ecx, dword ptr [eax + esi*4]
    movss xmm0, dword ptr [ebp + 8]
    push ecx
    lea edx, [ebp - 010h]
    mov dword ptr [ebp - 4], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 4]
    call ref_97adb0
    mov eax, dword ptr [ebp - 4]
    lea ecx, [ebp - 8]
    push ecx
    push esi
    mov ecx, edi
    mov dword ptr [ebp - 8], eax
    call ref_3777a0
    inc esi
    cmp esi, ebx
    jl SHORT L_54c4e0
    mov ecx, dword ptr [ebp - 0ch]
    pop edi
L_54c51a:
    push -1
    push 0
    call ref_5167b0
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
scale_54c4c0 ENDP
END
