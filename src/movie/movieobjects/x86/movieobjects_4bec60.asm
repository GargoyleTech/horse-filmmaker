.686p
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD
EXTERN ref_a8a7d4:DWORD
EXTERN ref_ac6294:DWORD
EXTERN ref_ac3aac:DWORD
EXTERN ref_ab719c:DWORD
EXTERN ref_17d520:NEAR
EXTERN ref_17e5f0:NEAR
EXTERN ref_4bc430:NEAR
.code
PUBLIC target_4bec60
target_4bec60 PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push esi
    mov esi, ecx
    mov ecx, dword ptr [ref_e9a51c]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 0c8h]
    push OFFSET ref_a8a7d4
    lea edx, [ebp - 4]
    push edx
    call eax
    mov eax, dword ptr [eax]
    push 0
    push 1
    push ecx
    mov ecx, esp
    push esi
    mov dword ptr [ecx], eax
    call ref_17d520
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 0c8h]
    add esp, 010h
    mov esi, eax
    push OFFSET ref_ac6294
    lea eax, [ebp - 8]
    push eax
    call edx
    mov eax, dword ptr [eax]
    push 0
    push 1
    push ecx
    mov ecx, esp
    push esi
    mov dword ptr [ecx], eax
    call ref_17e5f0
    mov ecx, dword ptr [ref_e9a51c]
    add esp, 010h
    mov esi, eax
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 0c8h]
    push OFFSET ref_ac3aac
    lea edx, [ebp - 4]
    push edx
    call eax
    mov eax, dword ptr [eax]
    push 0
    push 1
    push ecx
    mov ecx, esp
    push esi
    mov dword ptr [ecx], eax
    call ref_4bc430
    add esp, 010h
    test eax, eax
    jne L104bed25
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 0c8h]
    push OFFSET ref_ab719c
    lea eax, [ebp - 4]
    push eax
    call edx
    mov eax, dword ptr [eax]
    push 0
    push 1
    push ecx
    mov ecx, esp
    push esi
    mov dword ptr [ecx], eax
    call ref_4bc430
    add esp, 010h
L104bed25:
    pop esi
    mov esp, ebp
    pop ebp
    ret 
target_4bec60 ENDP
END
