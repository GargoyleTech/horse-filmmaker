.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD, BookmarkType:DWORD
EXTERN SetTime:NEAR
.code
PUBLIC bookmark_set_offset_times
bookmark_set_offset_times PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push ebx
    push esi
    mov ebx, ecx
    mov eax, dword ptr [ebx + 068h]
    push edi
    xor edi, edi
    mov dword ptr [ebp - 8], eax
    test eax, eax
    jle L105dcc4d
    jmp L105dcc00
    db 08dh,0a4h,024h,0,0,0,0
L105dcc00:
    mov eax, dword ptr [ebx + 05ch]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L105dcc47
    push ecx
    mov ecx, dword ptr [BookmarkType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L105dcc47
    mov eax, dword ptr [esi + 064h]
    add eax, dword ptr [ebp + 8]
    mov ecx, dword ptr [esi + 068h]
    lea edx, [ebp - 4]
    push edx
    mov dword ptr [ebp - 4], eax
    call SetTime
L105dcc47:
    inc edi
    cmp edi, dword ptr [ebp - 8]
    jl L105dcc00
L105dcc4d:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 4
bookmark_set_offset_times ENDP
END

