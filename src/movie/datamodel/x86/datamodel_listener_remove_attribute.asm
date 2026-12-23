; Attribute listener list operation; pool and framework targets are
; checked independently by the isolated binder.
.686p
.xmm
.model flat
EXTERN listener_unlink_pair:NEAR
EXTERN listener_has_attribute:NEAR
.code
PUBLIC listener_remove_attribute
listener_remove_attribute PROC
    push ebp
    mov ebp, esp
    push esi
    push edi
    mov edi, dword ptr [ebp + 0ch]
    mov esi, ecx
    test edi, edi
    je short L05C
    mov eax, dword ptr [ebp + 8]
    push ebx
    push edi
    push eax
    lea ebx, [esi + 048h]
    push ebx
    call listener_unlink_pair
    test al, al
    jne short L035
    mov ecx, dword ptr [ebp + 8]
    push edi
    push ecx
    lea edx, [esi + 04ch]
    push edx
    mov ecx, esi
    call listener_unlink_pair
    test al, al
    je short L05B
L035:
    push edi
    push ebx
    mov ecx, esi
    call listener_has_attribute
    test al, al
    jne short L05B
    push edi
    lea eax, [esi + 04ch]
    push eax
    mov ecx, esi
    call listener_has_attribute
    test al, al
    jne short L05B
    mov ecx, 0dfffh
    and word ptr [edi + 010h], cx
L05B:
    pop ebx
L05C:
    pop edi
    pop esi
    pop ebp
    ret 8
listener_remove_attribute ENDP
END
