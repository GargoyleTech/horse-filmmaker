.686p
.model flat
OPTION CASEMAP:NONE

EXTERN ?Free@CUtlMemoryPool@@QAEXPAX@Z:NEAR
EXTERN ?g_elementChangedPool@@3VCUtlMemoryPool@@A:BYTE
EXTERN ?g_attributeAddedPool@@3VCUtlMemoryPool@@A:BYTE
EXTERN ?g_attributeRemovedPool@@3VCUtlMemoryPool@@A:BYTE
EXTERN ?g_elementDeletedPool@@3VCUtlMemoryPool@@A:BYTE

REMOVE_LISTENER MACRO entry, listOffset, pool
    LOCAL scan, found, finish
    PUBLIC entry
entry PROC
    push ebp
    mov ebp, esp
    mov edx, dword ptr [ebp + 8]
    lea eax, [ecx + listOffset]
    ALIGN 16
scan:
    test eax, eax
    je short finish
    mov ecx, dword ptr [eax]
    test ecx, ecx
    je short finish
    cmp dword ptr [ecx], edx
    je short found
    lea eax, [ecx + 4]
    jmp short scan
found:
    test ecx, ecx
    je short finish
    mov edx, dword ptr [ecx + 4]
    push ecx
    mov ecx, OFFSET pool
    mov dword ptr [eax], edx
    call ?Free@CUtlMemoryPool@@QAEXPAX@Z
finish:
    pop ebp
    ret 4
entry ENDP
ENDM

.code
IF LISTENER_TYPE EQ 0
PUBLIC _IfmRemoveElementChangedListener

; Changed-listener nodes carry a mask, so rebuild the cached mask after removal.
_IfmRemoveElementChangedListener PROC
    push ebp
    mov ebp, esp
    mov edx, dword ptr [ebp + 8]
    push esi
    mov esi, ecx
    push edi
    lea eax, [esi + 44h]
    ALIGN 16
scan_changed:
    test eax, eax
    je short finish_changed
    mov ecx, dword ptr [eax]
    test ecx, ecx
    je short finish_changed
    cmp dword ptr [ecx], edx
    je short found_changed
    lea eax, [ecx + 8]
    jmp short scan_changed
found_changed:
    test ecx, ecx
    je short compute_mask
    mov edx, dword ptr [ecx + 8]
    push ecx
    mov ecx, OFFSET ?g_elementChangedPool@@3VCUtlMemoryPool@@A
    mov dword ptr [eax], edx
    call ?Free@CUtlMemoryPool@@QAEXPAX@Z
compute_mask:
    mov eax, dword ptr [esi + 44h]
    or dword ptr [esi + 40h], 0ch
    test eax, eax
    je short finish_changed
accumulate_mask:
    mov ecx, dword ptr [eax + 4]
    add ecx, ecx
    add ecx, ecx
    or ecx, -13
    and dword ptr [esi + 40h], ecx
    mov eax, dword ptr [eax + 8]
    test eax, eax
    jne short accumulate_mask
finish_changed:
    pop edi
    pop esi
    pop ebp
    ret 4
_IfmRemoveElementChangedListener ENDP
ELSEIF LISTENER_TYPE EQ 1
REMOVE_LISTENER _IfmRemoveAttributeAddedListener, 54h, ?g_attributeAddedPool@@3VCUtlMemoryPool@@A
ELSEIF LISTENER_TYPE EQ 2
REMOVE_LISTENER _IfmRemoveAttributeRemovedListener, 58h, ?g_attributeRemovedPool@@3VCUtlMemoryPool@@A
ELSE
REMOVE_LISTENER _IfmRemoveElementDeletedListener, 50h, ?g_elementDeletedPool@@3VCUtlMemoryPool@@A
ENDIF
END
