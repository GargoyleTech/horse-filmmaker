.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD, TrackType:DWORD
EXTERN SwapHandles:NEAR
.code
PUBLIC track_group_swap
track_group_swap PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 0ch]
    sub esp, 8
    push ebx
    push esi
    push edi
    cmp dword ptr [ebp + 8], eax
    je L104fb880
    mov edi, dword ptr [ecx + 068h]
    or eax, 0ffffffffh
    dec edi
    mov dword ptr [ebp - 4], eax
    mov dword ptr [ebp - 8], eax
    js L104fb880
    lea ebx, [ecx + 05ch]
    jmp L104fb7f0
    db 08dh,049h,00h
L104fb7f0:
    mov ecx, dword ptr [ebx]
    mov eax, dword ptr [ecx + edi*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L104fb821
    push ecx
    mov ecx, dword ptr [TrackType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    jne L104fb823
L104fb821:
    xor esi, esi
L104fb823:
    cmp esi, dword ptr [ebp + 8]
    jne L104fb82b
    mov dword ptr [ebp - 4], edi
L104fb82b:
    mov ecx, dword ptr [ebx]
    mov eax, dword ptr [ecx + edi*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L104fb85c
    push ecx
    mov ecx, dword ptr [TrackType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    jne L104fb85e
L104fb85c:
    xor esi, esi
L104fb85e:
    cmp esi, dword ptr [ebp + 0ch]
    jne L104fb866
    mov dword ptr [ebp - 8], edi
L104fb866:
    dec edi
    jns L104fb7f0
    mov ecx, dword ptr [ebp - 4]
    test ecx, ecx
    js L104fb880
    mov eax, dword ptr [ebp - 8]
    test eax, eax
    js L104fb880
    push eax
    push ecx
    mov ecx, ebx
    call SwapHandles
L104fb880:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 8
track_group_swap ENDP
END
