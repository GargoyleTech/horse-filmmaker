.686p
.model flat
OPTION CASEMAP:NONE
EXTERN ref_e9a51c:DWORD
EXTERN ref_4face0:NEAR
EXTERN ref_335830:NEAR
EXTERN ref_35ddf0:NEAR
EXTERN ref_4bf830:NEAR
EXTERN ref_4c0960:NEAR
.code
PUBLIC film_attribute_changed
film_attribute_changed PROC
    push ebp
    mov ebp, esp
    push esi
    mov esi, ecx
    mov ecx, dword ptr [ref_e9a51c]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 048h]
    push edi
    mov edi, dword ptr [ebp + 8]
    cmp edi, dword ptr [esi + 0ach]
    jne L104c0ebd
    mov edx, dword ptr [esi + 0a4h]
    push edx
    call eax
    test eax, eax
    je L104c0f0d
    mov ecx, dword ptr [ref_e9a51c]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + 0a4h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    push 1
    mov ecx, eax
    call ref_4face0
    pop edi
    pop esi
    pop ebp
    ret 4
L104c0ebd:
    mov edx, dword ptr [esi + 078h]
    push ebx
    mov ebx, dword ptr [edi + 8]
    push edx
    call eax
    cmp ebx, eax
    pop ebx
    jne L104c0ee3
    push edi
    mov ecx, esi
    call ref_335830
    push eax
    call ref_35ddf0
    add esp, 8
    pop edi
    pop esi
    pop ebp
    ret 4
L104c0ee3:
    cmp edi, dword ptr [esi + 018h]
    jne L104c0efe
    push 1
    mov ecx, esi
    call ref_4bf830
    mov ecx, esi
    call ref_4c0960
    pop edi
    pop esi
    pop ebp
    ret 4
L104c0efe:
    cmp edi, dword ptr [esi + 0154h]
    jne L104c0f0d
    mov ecx, esi
    call ref_4c0960
L104c0f0d:
    pop edi
    pop esi
    pop ebp
    ret 4
film_attribute_changed ENDP
END
