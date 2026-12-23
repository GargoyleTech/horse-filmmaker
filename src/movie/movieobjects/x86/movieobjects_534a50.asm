.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD, LogLayerType:DWORD
EXTERN GetHandle:NEAR, SetHandle:NEAR
.code
PUBLIC undo_layer_added
undo_layer_added PROC
    push esi
    mov esi, ecx
    mov edx, dword ptr [esi + 014h]
    mov byte ptr [esi + 018h], 1
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 048h]
    push edi
    push edx
    call eax
    mov ecx, dword ptr [DataModel]
    mov edi, dword ptr [eax + 068h]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + 014h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    lea ecx, [edi - 1]
    test ecx, ecx
    js L10534abb
    cmp ecx, dword ptr [eax + 068h]
    jge L10534abb
    mov eax, dword ptr [eax + 05ch]
    mov eax, dword ptr [eax + ecx*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov edi, eax
    test edi, edi
    je L10534abb
    push ecx
    mov ecx, dword ptr [LogLayerType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, edi
    call eax
    test al, al
    jne L10534abd
L10534abb:
    xor edi, edi
L10534abd:
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + 014h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    mov edx, dword ptr [eax]
    mov ecx, eax
    mov eax, dword ptr [edx + 0e0h]
    call eax
    test edi, edi
    je L10534ae7
    mov ecx, edi
    call GetHandle
    jmp L10534aea
L10534ae7:
    or eax, 0ffffffffh
L10534aea:
    push eax
    lea ecx, [esi + 01ch]
    call SetHandle
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + 01ch]
    mov edx, dword ptr [edx + 01bch]
    push eax
    call edx
    pop edi
    pop esi
    ret 
undo_layer_added ENDP
END
