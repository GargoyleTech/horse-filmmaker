.686p
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD
EXTERN ref_aa7da4:DWORD
EXTERN ref_17d5b0:NEAR
EXTERN ref_4bc1f0:NEAR
EXTERN ref_5d70c0:NEAR
EXTERN ref_5d5500:NEAR
EXTERN ref_974fe0:NEAR
.code
PUBLIC collect_rigs
collect_rigs PROC
    push ebp
    mov ebp, esp
    push ecx
    mov ecx, dword ptr [ref_e9a51c]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 0c8h]
    push ebx
    push esi
    push edi
    push OFFSET ref_aa7da4
    lea edx, [ebp - 4]
    push edx
    call eax
    mov eax, dword ptr [eax]
    mov ebx, dword ptr [ebp + 8]
    push 0
    push 1
    push ecx
    mov ecx, esp
    push ebx
    mov dword ptr [ecx], eax
    call ref_17d5b0
    add esp, 010h
    test eax, eax
    je L105d789b
    mov ecx, eax
    call ref_4bc1f0
    test eax, eax
    je L105d789b
    test ebx, ebx
    je L105d789b
    mov edi, dword ptr [ebp + 0ch]
    push edi
    mov ecx, eax
    call ref_5d70c0
    mov esi, dword ptr [edi + 0ch]
    dec esi
    js L105d789b
    jmp L105d7860
    db 08dh,049h,00h
L105d7860:
    mov ecx, dword ptr [edi]
    mov ecx, dword ptr [ecx + esi*4]
    test ecx, ecx
    je L105d7874
    push ebx
    call ref_5d5500
    cmp eax, -1
    jne L105d7898
L105d7874:
    mov eax, dword ptr [edi + 0ch]
    sub eax, esi
    dec eax
    test eax, eax
    jle L105d7895
    mov edx, dword ptr [edi]
    add eax, eax
    lea ecx, [edx + esi*4]
    add eax, eax
    push eax
    lea edx, [ecx + 4]
    push edx
    push ecx
    call ref_974fe0
    add esp, 0ch
L105d7895:
    dec dword ptr [edi + 0ch]
L105d7898:
    dec esi
    jns L105d7860
L105d789b:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
collect_rigs ENDP
END
