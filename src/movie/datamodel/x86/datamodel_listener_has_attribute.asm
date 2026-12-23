; Attribute listener list operation; pool and framework targets are
; checked independently by the isolated binder.
.686p
.xmm
.model flat
.code
PUBLIC listener_has_attribute
listener_has_attribute PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0ch]
    DB 08Dh, 0A4h, 024h, 000h, 000h, 000h, 000h ; alignment NOP
L010:
    test eax, eax
    je short L02A
    mov eax, dword ptr [eax]
    test eax, eax
    je short L02A
    cmp dword ptr [eax + 4], ecx
    je short L024
    add eax, 8
    jmp short L010
L024:
    mov al, 1
    pop ebp
    ret 8
L02A:
    xor al, al
    pop ebp
    ret 8
listener_has_attribute ENDP
END
