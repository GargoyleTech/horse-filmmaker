.686p
.model flat
OPTION CASEMAP:NONE

EXTERN ?g_pDmElementFrameworkImp@@3PAVCDmElementFramework@@A:DWORD
EXTERN ?g_elementChangedPool@@3VCUtlMemoryPool@@A:BYTE
EXTERN ?NotifyElementDeleted@CDmElement@@QAEXXZ:NEAR
EXTERN ?AddElementToDirtyList@CDmElementFramework@@QAEXW4DmElementHandle_t@@@Z:NEAR
EXTERN ?NotifyChangedInternal@CDmElement@@QAEXH@Z:NEAR
EXTERN ?Alloc@CUtlMemoryPool@@QAEPAXI@Z:NEAR
EXTERN ?AddElementToChangeNotifyList@CDmElementFramework@@QAEXW4DmElementHandle_t@@@Z:NEAR
EXTERN ?Clear@List35e640@@QAEXXZ:NEAR
EXTERN ?Clear@List35e680@@QAEXXZ:NEAR
EXTERN ?Clear@List35e6c0@@QAEXXZ:NEAR
EXTERN ?Clear@List35e700@@QAEXXZ:NEAR
EXTERN ?Clear@List35e740@@QAEXXZ:NEAR

elementHandle EQU 1ch
stateFlags EQU 3eh
listenerFlags EQU 40h
changedListeners EQU 44h
attributeChangedListeners EQU 48h
pendingAttributeChangedListeners EQU 4ch
deletedListeners EQU 50h
attributeAddedListeners EQU 54h
attributeRemovedListeners EQU 58h

.code
PUBLIC ?SetOnlyInUndo@CDmElement@@QAEX_N@Z

; Dispatch deletion before setting the undo-only flag, then clear listener state.
?SetOnlyInUndo@CDmElement@@QAEX_N@Z PROC
    push ebp
    mov ebp, esp
    push ebx
    mov bl, byte ptr [ebp + 8]
    push esi
    mov esi, ecx
    mov al, byte ptr [esi + stateFlags]
    shr al, 3
    and al, 1
    cmp bl, al
    je short finish_undo
    test bl, bl
    je short store_undo_flag
    call ?NotifyElementDeleted@CDmElement@@QAEXXZ
store_undo_flag:
    add bl, bl
    add bl, bl
    add bl, bl
    xor bl, byte ptr [esi + stateFlags]
    and bl, 8
    xor byte ptr [esi + stateFlags], bl
    test byte ptr [esi + stateFlags], 1
    jne short clear_listeners
    mov ecx, dword ptr [esi + elementHandle]
    push ecx
    mov ecx, dword ptr [?g_pDmElementFrameworkImp@@3PAVCDmElementFramework@@A]
    call ?AddElementToDirtyList@CDmElementFramework@@QAEXW4DmElementHandle_t@@@Z
clear_listeners:
    or byte ptr [esi + stateFlags], 3
    push 3
    mov ecx, esi
    call ?NotifyChangedInternal@CDmElement@@QAEXH@Z
    lea ecx, [esi + changedListeners]
    call ?Clear@List35e640@@QAEXXZ
    lea ecx, [esi + attributeChangedListeners]
    call ?Clear@List35e680@@QAEXXZ
    lea ecx, [esi + pendingAttributeChangedListeners]
    call ?Clear@List35e680@@QAEXXZ
    lea ecx, [esi + attributeAddedListeners]
    call ?Clear@List35e700@@QAEXXZ
    lea ecx, [esi + attributeRemovedListeners]
    call ?Clear@List35e740@@QAEXXZ
    lea ecx, [esi + deletedListeners]
    call ?Clear@List35e6c0@@QAEXXZ
    and dword ptr [esi + listenerFlags], -16
    push 3
    mov ecx, esi
    call ?NotifyChangedInternal@CDmElement@@QAEXH@Z
finish_undo:
    pop esi
    pop ebx
    pop ebp
    ret 4
?SetOnlyInUndo@CDmElement@@QAEX_N@Z ENDP

PUBLIC _IfmAddElementChangedListener

; Allocate and prepend the listener record, then refresh its notification mask.
_IfmAddElementChangedListener PROC
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov edi, ecx
    push 0ch
    mov ecx, OFFSET ?g_elementChangedPool@@3VCUtlMemoryPool@@A
    call ?Alloc@CUtlMemoryPool@@QAEPAXI@Z
    mov ebx, dword ptr [ebp + 0ch]
    test eax, eax
    je short no_allocation
    mov ecx, dword ptr [ebp + 8]
    mov dword ptr [eax], ecx
    mov dword ptr [eax + 4], ebx
    mov dword ptr [eax + 8], 0
    jmp short link_listener
no_allocation:
    xor eax, eax
link_listener:
    test eax, eax
    je short check_notify
    mov edx, dword ptr [edi + changedListeners]
    mov dword ptr [eax + 8], edx
    mov dword ptr [edi + changedListeners], eax
check_notify:
    mov edx, dword ptr [edi + listenerFlags]
    mov eax, edx
    shr eax, 2
    mov ecx, eax
    and ecx, 3
    mov esi, ecx
    and esi, ebx
    test byte ptr [edi + stateFlags], 10h
    je short store_listener_mask
    mov ebx, edx
    and ebx, esi
    and ebx, 3
    cmp ebx, esi
    jne short store_listener_mask
    and eax, edx
    and eax, 3
    cmp eax, ecx
    je short store_listener_mask
    mov eax, dword ptr [edi + elementHandle]
    mov ecx, dword ptr [?g_pDmElementFrameworkImp@@3PAVCDmElementFramework@@A]
    push eax
    call ?AddElementToChangeNotifyList@CDmElementFramework@@QAEXW4DmElementHandle_t@@@Z
store_listener_mask:
    lea ecx, [esi*4]
    xor ecx, dword ptr [edi + listenerFlags]
    and ecx, 0ch
    xor dword ptr [edi + listenerFlags], ecx
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret 8
_IfmAddElementChangedListener ENDP
END
