; Attribute listener list operation; pool and framework targets are
; checked independently by the isolated binder.
.686p
.xmm
.model flat
EXTERN data_model:DWORD
EXTERN element_framework:DWORD
EXTERN queue_element_notification:NEAR
.code
PUBLIC listener_on_attribute_dirty
listener_on_attribute_dirty PROC
    push ebp
    mov ebp, esp
    push esi
    mov esi, ecx
    mov ecx, dword ptr [data_model]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 01dch]
    call edx
    test al, al
    jne short L059
    mov edx, dword ptr [ebp + 8]
    lea ecx, [esi + 048h]
    push edi
L021:
    test ecx, ecx
    je short L049
    mov eax, dword ptr [ecx]
    test eax, eax
    je short L049
    cmp edx, dword ptr [eax + 4]
    jne short L044
    mov edi, dword ptr [eax + 8]
    mov dword ptr [ecx], edi
    test eax, eax
    je short L021
    mov edi, dword ptr [esi + 04ch]
    mov dword ptr [eax + 8], edi
    mov dword ptr [esi + 04ch], eax
    jmp short L021
L044:
    lea ecx, [eax + 8]
    jmp short L021
L049:
    mov eax, dword ptr [esi + 01ch]
    mov ecx, dword ptr [element_framework]
    push eax
    call queue_element_notification
    pop edi
L059:
    pop esi
    pop ebp
    ret 4
listener_on_attribute_dirty ENDP
END
