.686p
.model flat
OPTION CASEMAP:NONE
EXTERN ref_f21548:DWORD
EXTERN ref_a0e353:NEAR
EXTERN ref_1f3690:NEAR
EXTERN ref_ac5d6c:DWORD
EXTERN ref_9757d0:NEAR
EXTERN ref_f4c76c:DWORD
EXTERN ref_aa7424:DWORD
.code
PUBLIC sound_full_path
sound_full_path PROC
    push ebp
    mov ebp, esp
    sub esp, 0108h
    mov eax, dword ptr [ref_f21548]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ecx + 05ch]
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, dword ptr [ebp + 0ch]
    cmp eax, -1
    je L105c510c
    test eax, eax
    je L105c510c
    cmp byte ptr [eax], 0
    jne L105c5123
L105c510c:
    pop edi
    mov byte ptr [esi], 0
    xor al, al
    pop esi
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call ref_a0e353
    mov esp, ebp
    pop ebp
    ret 8
L105c5123:
    push eax
    call ref_1f3690
    push eax
    push OFFSET ref_ac5d6c
    lea eax, [ebp - 0108h]
    push 0104h
    push eax
    call ref_9757d0
    mov ecx, dword ptr [ref_f4c76c]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 03ch]
    add esp, 014h
    push 0
    push 0
    push edi
    push esi
    push OFFSET ref_aa7424
    lea eax, [ebp - 0108h]
    push eax
    call edx
    mov ecx, dword ptr [ebp - 4]
    neg eax
    sbb eax, eax
    pop edi
    xor ecx, ebp
    neg eax
    pop esi
    call ref_a0e353
    mov esp, ebp
    pop ebp
    ret 8
sound_full_path ENDP
END
