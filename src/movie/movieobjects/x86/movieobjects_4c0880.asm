.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD, BookmarkType:DWORD
EXTERN TimeMultiply:NEAR, OffsetBookmarks:NEAR, BakeBase:NEAR
.code
PUBLIC film_bake_bookmarks
film_bake_bookmarks PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push ebx
    mov ebx, ecx
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [ebx + 078h]
    mov eax, dword ptr [eax + 048h]
    push esi
    push edi
    push edx
    call eax
    xor edi, edi
    cmp eax, edi
    je L104c08a9
    movss xmm0, dword ptr [eax + 074h]
    jmp L104c08ac
L104c08a9:
    xorps xmm0, xmm0
L104c08ac:
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebx + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    movss dword ptr [ebp - 4], xmm0
    call edx
    cmp eax, edi
    je L104c08ce
    mov eax, dword ptr [eax + 06ch]
    mov dword ptr [ebp - 8], eax
    jmp L104c08d1
L104c08ce:
    mov dword ptr [ebp - 8], edi
L104c08d1:
    movss xmm0, dword ptr [ebp - 4]
    lea eax, [ebp - 8]
    mov ecx, dword ptr [eax]
    push ecx
    lea edx, [ebp - 4]
    mov dword ptr [ebp - 8], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 8]
    call TimeMultiply
    mov eax, dword ptr [ebx + 0180h]
    mov dword ptr [ebp - 4], eax
    cmp eax, edi
    jle L104c0948
    db 08dh,049h,00h
L104c0900:
    mov eax, dword ptr [ebx + 0174h]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L104c0942
    push ecx
    mov ecx, dword ptr [BookmarkType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L104c0942
    mov eax, dword ptr [ebp - 8]
    neg eax
    push eax
    mov ecx, esi
    call OffsetBookmarks
L104c0942:
    inc edi
    cmp edi, dword ptr [ebp - 4]
    jl L104c0900
L104c0948:
    mov ecx, dword ptr [ebp + 8]
    push ecx
    mov ecx, ebx
    call BakeBase
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
film_bake_bookmarks ENDP
END
