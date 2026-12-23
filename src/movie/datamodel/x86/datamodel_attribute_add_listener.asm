; Delegate attribute listener registration to the owning CDmElement.
.686p
.model flat
EXTERN element_add_attribute_listener:NEAR
.code
PUBLIC attribute_add_listener
attribute_add_listener PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 8]
    push ecx
    mov ecx, dword ptr [ecx + 8]
    push eax
    call element_add_attribute_listener
    pop ebp
    ret 4
attribute_add_listener ENDP
END
