; Attribute listener list operation; pool and framework targets are
; checked independently by the isolated binder.
.686p
.xmm
.model flat
EXTERN attribute_listener_pool:DWORD
EXTERN pool_alloc:NEAR
.code
PUBLIC listener_add_attribute
listener_add_attribute PROC
    push ebp
    mov ebp, esp
    push esi
    mov esi, dword ptr [ebp + 0ch]
    push edi
    mov edi, ecx
    test esi, esi
    je short L047
    push 0ch
    mov ecx, OFFSET attribute_listener_pool
    call pool_alloc
    test eax, eax
    je short L02F
    mov ecx, dword ptr [ebp + 8]
    mov dword ptr [eax], ecx
    mov dword ptr [eax + 4], esi
    mov dword ptr [eax + 8], 0
    jmp short L031
L02F:
    xor eax, eax
L031:
    test eax, eax
    je short L03E
    mov edx, dword ptr [edi + 048h]
    mov dword ptr [eax + 8], edx
    mov dword ptr [edi + 048h], eax
L03E:
    mov eax, 02000h
    or word ptr [esi + 010h], ax
L047:
    pop edi
    pop esi
    pop ebp
    ret 8
listener_add_attribute ENDP
END
