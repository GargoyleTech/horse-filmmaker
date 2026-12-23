.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD, LayerType:DWORD
EXTERN FindLayer:NEAR, LogValue:NEAR, LayerValue:NEAR
.code
PUBLIC skip_top_524ec0
skip_top_524ec0 PROC
    push ebp
    mov ebp, esp
    push esi
    mov esi, ecx
    mov eax, dword ptr [esi + 068h]
    dec eax
    push eax
    mov eax, dword ptr [ebp + 8]
    push eax
    call FindLayer
    test eax, eax
    jns L10524ee8
    mov ecx, dword ptr [ebp + 8]
    push ecx
    mov ecx, esi
    call LogValue
    pop esi
    pop ebp
    ret 4
L10524ee8:
    mov edx, dword ptr [esi + 05ch]
    mov eax, dword ptr [edx + eax*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L10524f2a
    push ecx
    mov ecx, dword ptr [LayerType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L10524f2a
    mov edx, dword ptr [ebp + 8]
    mov ecx, esi
    push edx
    call LayerValue
    pop esi
    pop ebp
    ret 4
L10524f2a:
    mov edx, dword ptr [ebp + 8]
    xor ecx, ecx
    push edx
    call LayerValue
    pop esi
    pop ebp
    ret 4
skip_top_524ec0 ENDP
END
