.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN GetHandle:NEAR
EXTERN FilterFilm:NEAR
EXTERN GrowVector:NEAR
EXTERN Memmove:NEAR
EXTERN DataModel:DWORD
.code
PUBLIC FilmAncestor
FilmAncestor PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push ebx
    push esi
    push edi
    mov edi, dword ptr [ebp + 0ch]
    test edi, edi
    je SHORT L_3f87d5
    mov eax, dword ptr [DataModel]
    mov esi, dword ptr [eax]
    mov ecx, edi
    call GetHandle
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [esi + 01cch]
    push eax
    call edx
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [edi + 038h]
    jmp SHORT L_3f87df
L_3f87d5:
    mov dword ptr [ebp - 8], 0
    or eax, 0ffffffffh
L_3f87df:
    cmp dword ptr [ebp - 8], 0
    mov esi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 4], eax
    je L_3f8879
    nop 
L_3f87f0:
    mov eax, dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebp + 014h]
    mov edx, dword ptr [ebp + 010h]
    push eax
    push ecx
    push ecx
    mov eax, esp
    lea ecx, [ebp - 8]
    mov dword ptr [eax], edx
    call FilterFilm
    mov ebx, eax
    test ebx, ebx
    je SHORT L_3f885a
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [edi + 1]
    cmp ecx, eax
    jle SHORT L_3f8828
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call GrowVector
L_3f8828:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle SHORT L_3f884f
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call Memmove
    add esp, 0ch
L_3f884f:
    mov ecx, dword ptr [esi]
    lea eax, [ecx + edi*4]
    test eax, eax
    je SHORT L_3f885a
    mov dword ptr [eax], ebx
L_3f885a:
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 8]
    mov edx, dword ptr [edx + 01d0h]
    push eax
    call edx
    mov dword ptr [ebp - 8], eax
    test eax, eax
    jne L_3f87f0
L_3f8879:
    xor eax, eax
    cmp dword ptr [esi + 0ch], eax
    pop edi
    pop esi
    setg al
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
FilmAncestor ENDP
END
