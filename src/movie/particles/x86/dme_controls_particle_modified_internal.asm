.386
.model flat
option casemap:none
EXTERN SortConVarParent:DWORD
EXTERN SetSort:PROC
EXTERN RefreshList:PROC
EXTERN KVNew:PROC
EXTERN KVCtor:PROC
EXTERN ModifiedName:BYTE
.code
PUBLIC dme_controls_particle_modified_internal
dme_controls_particle_modified_internal PROC
    push esi
    mov esi, ecx
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0408h]
    call edx
    mov eax, dword ptr [SortConVarParent]
    cmp dword ptr [eax + 030h], 0
    setne cl
    movzx edx, cl
    mov ecx, dword ptr [esi + 0260h]
    push edx
    call SetSort
    mov ecx, dword ptr [esi + 025ch]
    call RefreshList
    mov ecx, dword ptr [esi + 0260h]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 040ch]
    push 0
    push 2
    call edx
    push 024h
    call KVNew
    add esp, 4
    test eax, eax
    je short no_message
    push OFFSET ModifiedName
    mov ecx, eax
    call KVCtor
    mov edx, dword ptr [esi]
    push eax
    mov eax, dword ptr [edx + 0d8h]
    mov ecx, esi
    call eax
    pop esi
    ret
no_message:
    mov edx, dword ptr [esi]
    xor eax, eax
    push eax
    mov eax, dword ptr [edx + 0d8h]
    mov ecx, esi
    call eax
    pop esi
    ret
dme_controls_particle_modified_internal ENDP
END
