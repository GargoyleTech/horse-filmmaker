; bool typed GetKeysInTimeRange, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN find_key_range:NEAR
EXTERN vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN insert_times:NEAR
EXTERN typed_get:NEAR
EXTERN typed_bulk:NEAR
EXTERN insert_value:NEAR
.code
PUBLIC bool_keyrange
bool_keyrange PROC
    push ebp
    mov ebp, esp
    push ecx
    push ebx
    push esi
    mov esi, dword ptr [ebp + 010h]
    xor eax, eax
    push edi
    mov edi, dword ptr [ebp + 014h]
    mov dword ptr [esi + 0ch], eax
    mov ebx, ecx
    mov dword ptr [edi + 0ch], eax
    cmp dword ptr [ebx + 074h], eax
    je near ptr L_554708
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp + 010h]
    push eax
    mov eax, dword ptr [ebp + 8]
    lea ecx, [ebp - 4]
    push ecx
    push edx
    push eax
    mov ecx, ebx
    call find_key_range
    cmp byte ptr [ebp + 018h], 0
    je short L_5545ca
    mov eax, dword ptr [ebp + 8]
    cmp eax, 080000001h
    je short L_5545ca
    cmp dword ptr [ebp + 010h], 0
    je short L_554568
    mov ecx, dword ptr [ebx + 068h]
    mov edx, dword ptr [ebp - 4]
    cmp eax, dword ptr [ecx + edx*4]
    jge short L_5545ca
L_554568:
    push eax
    mov ecx, ebx
    call typed_get
    push eax
    mov ecx, edi
    call insert_value
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [edi + 1]
    cmp ecx, eax
    jle short L_554592
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call vector_grow
L_554592:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L_5545b9
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L_5545b9:
    mov ecx, dword ptr [esi]
    lea edi, [ecx + edi*4]
    test edi, edi
    je short L_5545c7
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [edi], edx
L_5545c7:
    mov edi, dword ptr [ebp + 014h]
L_5545ca:
    mov eax, dword ptr [ebx + 098h]
    add eax, dword ptr [ebp - 4]
    mov ecx, dword ptr [ebp + 010h]
    mov edx, dword ptr [edi + 0ch]
    push eax
    push ecx
    push edx
    mov ecx, edi
    call typed_bulk
    mov eax, dword ptr [ebx + 068h]
    mov ecx, dword ptr [ebp - 4]
    lea edx, [eax + ecx*4]
    mov eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [esi + 0ch]
    push edx
    push eax
    push ecx
    mov ecx, esi
    call insert_times
    cmp byte ptr [ebp + 018h], 0
    je near ptr L_554708
    mov eax, dword ptr [ebp + 0ch]
    cmp eax, 07fffffffh
    je short L_55468d
    mov ecx, dword ptr [ebp + 010h]
    test ecx, ecx
    je short L_554625
    mov edx, dword ptr [ebp - 4]
    add edx, ecx
    mov ecx, dword ptr [ebx + 068h]
    cmp eax, dword ptr [ecx + edx*4 - 4]
    jle short L_55468d
L_554625:
    push eax
    mov ecx, ebx
    call typed_get
    push eax
    mov ecx, edi
    call insert_value
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea edx, [edi + 1]
    cmp edx, eax
    jle short L_55464f
    mov ecx, edi
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, esi
    call vector_grow
L_55464f:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L_554679
    lea edx, [eax*4]
    lea ecx, [ecx + edi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L_554679:
    mov eax, dword ptr [esi]
    lea edi, [eax + edi*4]
    test edi, edi
    je short L_554687
    mov ecx, dword ptr [ebp + 0ch]
    mov dword ptr [edi], ecx
L_554687:
    mov edi, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 0ch]
L_55468d:
    cmp dword ptr [ebp + 010h], 0
    jne short L_554708
    cmp dword ptr [ebp + 8], 080000001h
    jne short L_554708
    cmp eax, 07fffffffh
    jne short L_554708
    xor eax, eax
    push eax
    mov ecx, ebx
    call typed_get
    push eax
    mov ecx, edi
    call insert_value
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea edx, [edi + 1]
    cmp edx, eax
    jle short L_5546cf
    mov ecx, edi
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, esi
    call vector_grow
L_5546cf:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L_5546f9
    lea edx, [eax*4]
    lea ecx, [ecx + edi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L_5546f9:
    mov eax, dword ptr [esi]
    lea edi, [eax + edi*4]
    test edi, edi
    je short L_554708
    mov dword ptr [edi], 0
L_554708:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 014h
bool_keyrange ENDP
END
