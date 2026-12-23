; Delegate attribute listener removal to the owning CDmElement.
.686p
.model flat
EXTERN element_remove_attribute_listener:NEAR
.code
PUBLIC attribute_remove_listener
attribute_remove_listener PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 8]
    push ecx
    mov ecx, dword ptr [ecx + 8]
    push eax
    call element_remove_attribute_listener
    pop ebp
    ret 4
attribute_remove_listener ENDP
END
