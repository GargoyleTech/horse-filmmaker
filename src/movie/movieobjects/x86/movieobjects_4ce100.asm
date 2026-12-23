.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD
EXTERN SetupFromAttribute:NEAR, IsEmpty:NEAR
.code
PUBLIC set_from_attribute_at_time
set_from_attribute_at_time PROC
    push ebp
    mov ebp, esp
    push ebx
    push esi
    mov esi, ecx
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [esi + 0b0h]
    mov eax, dword ptr [eax + 0168h]
    push edx
    call eax
    mov ebx, eax
    test ebx, ebx
    jne L104ce131
    mov ecx, esi
    call SetupFromAttribute
    mov ebx, eax
    test ebx, ebx
    je L104ce195
L104ce131:
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + 0a4h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    jne L104ce159
    cmp dword ptr [esi + 0b0h], -1
    jne L104ce159
    mov ecx, esi
    call SetupFromAttribute
L104ce159:
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [esi + 0a4h]
    mov eax, dword ptr [eax + 048h]
    push edi
    push edx
    call eax
    mov edi, eax
    test edi, edi
    je L104ce194
    mov ecx, edi
    call IsEmpty
    test al, al
    jne L104ce194
    mov eax, dword ptr [esi + 078h]
    mov ecx, dword ptr [ebp + 8]
    mov edx, dword ptr [edi]
    mov edx, dword ptr [edx + 0a0h]
    push eax
    push ebx
    push ecx
    mov ecx, edi
    call edx
L104ce194:
    pop edi
L104ce195:
    pop esi
    pop ebx
    pop ebp
    ret 4
set_from_attribute_at_time ENDP
END
