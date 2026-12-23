; symbol typed GetKeysInTimeRange, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN find_key_range:NEAR
EXTERN insert_value:NEAR
EXTERN vector_grow:NEAR
EXTERN vector_memmove:NEAR
EXTERN insert_times:NEAR
EXTERN typed_get:NEAR
EXTERN typed_bulk:NEAR
.code
PUBLIC symbol_keyrange
symbol_keyrange PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push ebx
    mov ebx, dword ptr [ebp + 014h]
    push esi
    mov esi, dword ptr [ebp + 010h]
    xor eax, eax
    push edi
    mov dword ptr [esi + 0ch], eax
    mov edi, ecx
    mov dword ptr [ebx + 0ch], eax
    cmp dword ptr [edi + 074h], eax
    je near ptr L_5662d1
    mov edx, dword ptr [ebp + 0ch]
    lea eax, [ebp + 010h]
    push eax
    mov eax, dword ptr [ebp + 8]
    lea ecx, [ebp - 4]
    push ecx
    push edx
    push eax
    mov ecx, edi
    call find_key_range
    cmp byte ptr [ebp + 018h], 0
    je near ptr L_566188
    mov eax, dword ptr [ebp + 8]
    cmp eax, 080000001h
    je short L_566188
    cmp dword ptr [ebp + 010h], 0
    je short L_56611e
    mov ecx, dword ptr [edi + 068h]
    mov edx, dword ptr [ebp - 4]
    cmp eax, dword ptr [ecx + edx*4]
    jge short L_566188
L_56611e:
    push eax
    mov ecx, edi
    call typed_get
    push eax
    mov eax, dword ptr [ebx + 0ch]
    push eax
    mov ecx, ebx
    call insert_value
    mov ecx, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 8], ecx
    cmp edx, eax
    jle short L_566150
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, esi
    call vector_grow
    mov ecx, dword ptr [ebp - 8]
L_566150:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov edx, dword ptr [esi]
    sub eax, ecx
    dec eax
    mov dword ptr [esi + 010h], edx
    test eax, eax
    jle short L_56617a
    add eax, eax
    add eax, eax
    lea ecx, [edx + ecx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 8]
    add esp, 0ch
L_56617a:
    mov edx, dword ptr [esi]
    lea ecx, [edx + ecx*4]
    test ecx, ecx
    je short L_566188
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [ecx], eax
L_566188:
    mov eax, dword ptr [ebp - 4]
    mov ecx, dword ptr [edi + 098h]
    mov edx, dword ptr [ebp + 010h]
    add eax, eax
    add eax, eax
    add ecx, eax
    mov eax, dword ptr [ebx + 0ch]
    push ecx
    push edx
    push eax
    mov ecx, ebx
    call typed_bulk
    mov eax, dword ptr [ebp - 4]
    mov ecx, dword ptr [edi + 068h]
    mov edx, dword ptr [ebp + 010h]
    add eax, eax
    add eax, eax
    add ecx, eax
    mov eax, dword ptr [esi + 0ch]
    push ecx
    push edx
    push eax
    mov ecx, esi
    call insert_times
    cmp byte ptr [ebp + 018h], 0
    je near ptr L_5662d1
    mov eax, dword ptr [ebp + 0ch]
    cmp eax, 07fffffffh
    je short L_566255
    mov ecx, dword ptr [ebp + 010h]
    test ecx, ecx
    je short L_5661ec
    mov edx, dword ptr [ebp - 4]
    add edx, ecx
    mov ecx, dword ptr [edi + 068h]
    cmp eax, dword ptr [ecx + edx*4 - 4]
    jle short L_566255
L_5661ec:
    push eax
    mov ecx, edi
    call typed_get
    mov edx, dword ptr [ebx + 0ch]
    push eax
    push edx
    mov ecx, ebx
    call insert_value
    mov ebx, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [ebx + 1]
    cmp ecx, eax
    jle short L_56621a
    mov edx, ebx
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call vector_grow
L_56621a:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, ebx
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L_566241
    add eax, eax
    add eax, eax
    lea ecx, [ecx + ebx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L_566241:
    mov ecx, dword ptr [esi]
    lea ebx, [ecx + ebx*4]
    test ebx, ebx
    je short L_56624f
    mov edx, dword ptr [ebp + 0ch]
    mov dword ptr [ebx], edx
L_56624f:
    mov ebx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp + 0ch]
L_566255:
    cmp dword ptr [ebp + 010h], 0
    jne short L_5662d1
    cmp dword ptr [ebp + 8], 080000001h
    jne short L_5662d1
    cmp eax, 07fffffffh
    jne short L_5662d1
    xor eax, eax
    push eax
    mov ecx, edi
    call typed_get
    push eax
    mov eax, dword ptr [ebx + 0ch]
    push eax
    mov ecx, ebx
    call insert_value
    mov edi, dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 4]
    lea ecx, [edi + 1]
    cmp ecx, eax
    jle short L_56629b
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call vector_grow
L_56629b:
    inc dword ptr [esi + 0ch]
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L_5662c2
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    add esp, 0ch
L_5662c2:
    mov ecx, dword ptr [esi]
    lea edi, [ecx + edi*4]
    test edi, edi
    je short L_5662d1
    mov dword ptr [edi], 0
L_5662d1:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 014h
symbol_keyrange ENDP
END
