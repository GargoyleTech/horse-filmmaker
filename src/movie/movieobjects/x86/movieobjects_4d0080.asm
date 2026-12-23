.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN undo_base_vtable:BYTE
EXTERN undo_selection_vtable:BYTE
EXTERN data_model:DWORD
EXTERN vector_assign:NEAR
.code
PUBLIC undo_selection_ctor
undo_selection_ctor PROC
    push ebp
    mov ebp, esp
    push ebx
    push esi
    mov esi, ecx
    or eax, 0ffffffffh
    mov dword ptr [esi], OFFSET undo_base_vtable
    mov dword ptr [esi + 8], eax
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [esi + 0ch], eax
    mov ecx, dword ptr [data_model]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 0140h]
    push edi
    lea edx, [ebp + 8]
    push edx
    call eax
    mov ecx, dword ptr [eax]
    mov dword ptr [esi + 8], ecx
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 0144h]
    push edi
    lea eax, [ebp + 8]
    push eax
    call edx
    mov eax, dword ptr [eax]
    mov dword ptr [esi + 0ch], eax
    mov ecx, dword ptr [ebp + 0ch]
    mov edx, dword ptr [ebp + 010h]
    mov dword ptr [esi + 014h], ecx
    mov dword ptr [esi + 4], edi
    mov dword ptr [esi], OFFSET undo_selection_vtable
    xor eax, eax
    mov byte ptr [esi + 010h], al
    mov dword ptr [esi + 018h], eax
    mov dword ptr [esi + 01ch], eax
    mov dword ptr [esi + 020h], eax
    mov dword ptr [esi + 024h], eax
    mov dword ptr [esi + 028h], eax
    mov dword ptr [esi + 02ch], eax
    mov dword ptr [esi + 030h], eax
    mov dword ptr [esi + 034h], eax
    mov dword ptr [esi + 038h], eax
    mov dword ptr [esi + 03ch], eax
    movq xmm0, qword ptr [edx]
    movq qword ptr [esi + 040h], xmm0
    movq xmm0, qword ptr [edx + 8]
    movq qword ptr [esi + 048h], xmm0
    mov ebx, dword ptr [edx + 010h]
    mov dword ptr [esi + 050h], ebx
    mov ebx, dword ptr [edx + 014h]
    lea ecx, [esi + 018h]
    mov dword ptr [esi + 054h], ebx
    mov bl, byte ptr [edx + 044h]
    mov byte ptr [esi + 058h], bl
    movzx edx, byte ptr [edx + 045h]
    mov byte ptr [esi + 059h], dl
    mov dl, byte ptr [ebp + 014h]
    mov byte ptr [esi + 05ah], dl
    mov dword ptr [esi + 05ch], eax
    mov dword ptr [esi + 060h], eax
    mov dword ptr [esi + 064h], eax
    mov dword ptr [esi + 068h], eax
    mov dword ptr [esi + 06ch], eax
    mov edx, 080000000h
    mov dword ptr [esi + 070h], eax
    mov dword ptr [esi + 074h], eax
    mov dword ptr [esi + 078h], eax
    mov dword ptr [esi + 07ch], eax
    mov dword ptr [esi + 080h], eax
    mov dword ptr [esi + 084h], edx
    mov dword ptr [esi + 088h], edx
    mov dword ptr [esi + 08ch], edx
    mov dword ptr [esi + 090h], edx
    mov edx, dword ptr [esi + 014h]
    cmp edx, eax
    je short done
    movq xmm0, qword ptr [edx + 0ch]
    movq qword ptr [esi + 084h], xmm0
    movq xmm0, qword ptr [edx + 014h]
    movq qword ptr [esi + 08ch], xmm0
    mov eax, dword ptr [edx + 01ch]
    mov dword ptr [esi + 094h], eax
    mov eax, dword ptr [edx + 020h]
    mov dword ptr [esi + 098h], eax
    movzx eax, byte ptr [edx + 050h]
    mov byte ptr [esi + 09ch], al
    movzx eax, byte ptr [edx + 051h]
    mov byte ptr [esi + 09dh], al
    mov dl, byte ptr [edx]
    mov eax, dword ptr [ebp + 01ch]
    shr dl, 3
    and dl, 1
    push eax
    mov byte ptr [esi + 09eh], dl
    call vector_assign
    mov ecx, dword ptr [ebp + 018h]
    push ecx
    lea ecx, [esi + 05ch]
    call vector_assign
    mov edx, dword ptr [ebp + 024h]
    push edx
    lea ecx, [esi + 02ch]
    call vector_assign
    mov eax, dword ptr [ebp + 020h]
    push eax
    lea ecx, [esi + 070h]
    call vector_assign
done:
    pop edi
    mov eax, esi
    pop esi
    pop ebx
    pop ebp
    ret 020h
undo_selection_ctor ENDP
END
