.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN GetParent:NEAR
EXTERN FilmAncestor:NEAR
EXTERN GetScene:NEAR
EXTERN GetCamera:NEAR
EXTERN TrackAncestor:NEAR
EXTERN GetFilmElement:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN DataModel:DWORD
EXTERN ActiveClip:DWORD
.code
PUBLIC FindShotMovie
FindShotMovie PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [ebp + 010h]
    sub esp, 028h
    push ebx
    push esi
    push edi
    xor edi, edi
    mov dword ptr [eax], edi
    mov dword ptr [ecx], edi
    mov ecx, dword ptr [ebp + 8]
    cmp ecx, edi
    je L_3f9eae
    mov ebx, ecx
    call GetParent
    cmp eax, edi
    je SHORT L_3f9d2d
    jmp SHORT L_3f9d20
    db 08dh, 049h, 000h ; lea ecx, [ecx+0]
L_3f9d20:
    mov ecx, eax
    mov ebx, eax
    call GetParent
    cmp eax, edi
    jne SHORT L_3f9d20
L_3f9d2d:
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push 010h
    mov dword ptr [ebp - 010h], 4
    mov dword ptr [ebp - 0ch], edi
    call edx
    push edi
    push edi
    push ecx
    mov dword ptr [ebp - 014h], eax
    mov dword ptr [ebp - 4], eax
    mov eax, esp
    mov dword ptr [eax], 0ffffffffh
    lea eax, [ebp - 014h]
    push ebx
    push eax
    mov dword ptr [ebp - 8], edi
    call FilmAncestor
    add esp, 014h
    cmp dword ptr [ebp - 8], edi
    jle SHORT L_3f9da4
    mov edi, edi
L_3f9d70:
    mov ecx, dword ptr [ebp - 014h]
    mov esi, dword ptr [ecx + edi*4]
    test esi, esi
    je SHORT L_3f9d90
    mov ecx, esi
    call GetScene
    cmp eax, ebx
    je SHORT L_3f9d98
    mov ecx, esi
    call GetCamera
    cmp ebx, eax
    je SHORT L_3f9d9f
L_3f9d90:
    inc edi
    cmp edi, dword ptr [ebp - 8]
    jl SHORT L_3f9d70
    jmp SHORT L_3f9da4
L_3f9d98:
    mov edx, dword ptr [ebp + 0ch]
    mov dword ptr [edx], esi
    jmp SHORT L_3f9da4
L_3f9d9f:
    mov eax, dword ptr [ebp + 0ch]
    mov dword ptr [eax], esi
L_3f9da4:
    mov ecx, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [ecx]
    xor esi, esi
    cmp ecx, esi
    jne SHORT L_3f9dda
    cmp dword ptr [ebp - 0ch], esi
    jl L_3f9eae
    mov eax, dword ptr [ebp - 014h]
    cmp eax, esi
    je L_3f9eae
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L_3f9dda:
    push esi
    push esi
    push ecx
    mov eax, esp
    push ecx
    lea ecx, [ebp - 028h]
    push ecx
    mov dword ptr [ebp - 028h], esi
    mov dword ptr [ebp - 024h], esi
    mov dword ptr [ebp - 020h], esi
    mov dword ptr [ebp - 01ch], esi
    mov dword ptr [ebp - 018h], esi
    mov dword ptr [eax], 0ffffffffh
    call TrackAncestor
    add esp, 014h
    xor ebx, ebx
    cmp dword ptr [ebp - 01ch], esi
    jle SHORT L_3f9e74
    jmp SHORT L_3f9e12
    db 08dh, 09bh, 000h, 000h, 000h, 000h ; lea ebx, [ebx+0]
L_3f9e10:
    xor esi, esi
L_3f9e12:
    mov edx, dword ptr [ebp - 028h]
    mov edi, dword ptr [edx + ebx*4]
    cmp edi, esi
    je SHORT L_3f9e67
    mov eax, dword ptr [edi + 038h]
    mov ecx, dword ptr [DataModel]
    mov esi, dword ptr [ecx]
    push eax
    mov eax, dword ptr [esi + 0194h]
    call eax
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [esi + 048h]
    push eax
    call edx
    test eax, eax
    je SHORT L_3f9e67
    push OFFSET ActiveClip
    mov ecx, eax
    call GetFilmElement
    mov esi, eax
    test esi, esi
    je SHORT L_3f9e67
    mov ecx, dword ptr [ebp + 0ch]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi]
    mov eax, dword ptr [eax + 048h]
    push 0
    push edx
    mov ecx, esi
    call eax
    cmp eax, edi
    je SHORT L_3f9e6f
L_3f9e67:
    inc ebx
    cmp ebx, dword ptr [ebp - 01ch]
    jl SHORT L_3f9e10
    jmp SHORT L_3f9e74
L_3f9e6f:
    mov ecx, dword ptr [ebp + 010h]
    mov dword ptr [ecx], esi
L_3f9e74:
    cmp dword ptr [ebp - 020h], 0
    jl SHORT L_3f9e91
    mov eax, dword ptr [ebp - 028h]
    test eax, eax
    je SHORT L_3f9e91
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_3f9e91:
    cmp dword ptr [ebp - 0ch], 0
    jl SHORT L_3f9eae
    mov eax, dword ptr [ebp - 014h]
    test eax, eax
    je SHORT L_3f9eae
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_3f9eae:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
FindShotMovie ENDP
END


