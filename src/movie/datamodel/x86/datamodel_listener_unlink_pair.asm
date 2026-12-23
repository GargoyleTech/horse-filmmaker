; Attribute listener list operation; pool and framework targets are
; checked independently by the isolated binder.
.686p
.xmm
.model flat
EXTERN attribute_listener_pool:DWORD
EXTERN pool_free:NEAR
.code
PUBLIC listener_unlink_pair
listener_unlink_pair PROC
    push ebp
    mov ebp, esp
    mov ecx, dword ptr [ebp + 8]
    mov edx, dword ptr [ebp + 010h]
    push esi
    mov esi, dword ptr [ebp + 0ch]
    DB 08Dh, 049h, 000h ; alignment NOP
L010:
    test ecx, ecx
    je short L043
    mov eax, dword ptr [ecx]
    test eax, eax
    je short L043
    cmp dword ptr [eax], esi
    jne short L023
    cmp dword ptr [eax + 4], edx
    je short L028
L023:
    lea ecx, [eax + 8]
    jmp short L010
L028:
    test eax, eax
    je short L03C
    mov edx, dword ptr [eax + 8]
    mov dword ptr [ecx], edx
    push eax
    mov ecx, OFFSET attribute_listener_pool
    call pool_free
L03C:
    mov al, 1
    pop esi
    pop ebp
    ret 0ch
L043:
    xor al, al
    pop esi
    pop ebp
    ret 0ch
listener_unlink_pair ENDP
END
