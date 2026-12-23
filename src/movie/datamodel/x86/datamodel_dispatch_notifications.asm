; Dispatch queued element and attribute listener notifications.
; Relocatable call and allocator targets require independent binding.
.686p
.model flat
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN vector_insert:NEAR
EXTERN crt_memcpy:NEAR
EXTERN vector_grow:NEAR
EXTERN vector_memmove:NEAR
.code
PUBLIC dispatch_notifications
dispatch_notifications PROC
    push ebp
    mov ebp, esp
    sub esp, 0118h
    push ebx
    push esi
    lea edx, [ebp - 0108h]
    push edi
    mov edi, ecx
    or ecx, 0ffffffffh
    lea eax, [ebp - 0108h]
    xor ebx, ebx
    mov dword ptr [ebp - 0c4h], edx
    lea edx, [ebp - 058h]
    mov dword ptr [ebp - 0118h], eax
    mov eax, 010h
    mov dword ptr [ebp - 0110h], ecx
    mov dword ptr [ebp - 068h], edx
    mov dword ptr [ebp - 060h], ecx
    mov dword ptr [ebp - 014h], edx
    lea edx, [ebp - 0b0h]
    mov dword ptr [ebp - 0b8h], ecx
    xor ecx, ecx
    mov dword ptr [ebp - 010h], edi
    mov dword ptr [ebp - 0114h], eax
    mov dword ptr [ebp - 010ch], ebx
    mov dword ptr [ebp - 0c8h], ebx
    mov dword ptr [ebp - 064h], eax
    mov dword ptr [ebp - 05ch], ebx
    mov dword ptr [ebp - 018h], ebx
    mov dword ptr [ebp - 0c0h], edx
    mov dword ptr [ebp - 0bch], eax
    mov dword ptr [ebp - 0b4h], ebx
    mov dword ptr [ebp - 070h], ecx
    mov dword ptr [ebp - 06ch], edx
    test byte ptr [edi + 03eh], al
    je short L0BE
    mov esi, dword ptr [edi + 044h]
    cmp esi, ebx
    je short L0BE
L092:
    mov eax, dword ptr [esi + 4]
    mov ecx, eax
    and ecx, dword ptr [edi + 040h]
    and ecx, 3
    cmp ecx, eax
    jne short L0B4
    mov edx, dword ptr [ebp - 0c8h]
    push esi
    push edx
    lea ecx, [ebp - 0118h]
    call vector_insert
L0B4:
    mov esi, dword ptr [esi + 8]
    cmp esi, ebx
    jne short L092
    mov ecx, dword ptr [ebp - 070h]
L0BE:
    lea edx, [edi + 04ch]
    mov dword ptr [ebp - 4], edx
    jmp short L0C8
L0C6:
    xor ebx, ebx
L0C8:
    cmp edx, ebx
    je near ptr L29E
    mov ebx, dword ptr [edx]
    mov dword ptr [ebp - 0ch], ebx
    test ebx, ebx
    je near ptr L278
    mov esi, dword ptr [ebp - 018h]
    lea eax, [esi + 1]
    cmp eax, dword ptr [ebp - 064h]
    jle short L14C
    mov eax, dword ptr [ebp - 064h]
    mov edi, esi
    sub edi, eax
    inc edi
    cmp dword ptr [ebp - 060h], 0
    jge short L13A
    mov ecx, dword ptr [ebp - 05ch]
    mov dword ptr [ebp - 060h], ecx
    test eax, eax
    je short L133
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    lea ebx, [eax*4]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push ebx
    call edx
    mov ecx, dword ptr [ebp - 068h]
    push ebx
    push ecx
    push eax
    mov dword ptr [ebp - 8], eax
    call crt_memcpy
    mov edx, dword ptr [ebp - 8]
    mov ebx, dword ptr [ebp - 0ch]
    add esp, 0ch
    mov dword ptr [ebp - 068h], edx
    jmp short L13A
L133:
    mov dword ptr [ebp - 068h], 0
L13A:
    push edi
    lea ecx, [ebp - 068h]
    call vector_grow
    mov ecx, dword ptr [ebp - 070h]
    mov edx, dword ptr [ebp - 4]
    mov edi, dword ptr [ebp - 010h]
L14C:
    mov eax, dword ptr [ebp - 068h]
    inc dword ptr [ebp - 018h]
    mov dword ptr [ebp - 014h], eax
    mov eax, dword ptr [ebp - 018h]
    sub eax, esi
    dec eax
    test eax, eax
    jle short L180
    mov ecx, dword ptr [ebp - 068h]
    lea edx, [eax*4]
    lea ecx, [ecx + esi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 070h]
    mov edx, dword ptr [ebp - 4]
    add esp, 0ch
L180:
    mov eax, dword ptr [ebp - 068h]
    lea eax, [eax + esi*4]
    test eax, eax
    je short L191
    mov ecx, dword ptr [ebx]
    mov dword ptr [eax], ecx
    mov ecx, dword ptr [ebp - 070h]
L191:
    mov eax, dword ptr [edx]
    mov dword ptr [ebp - 0ch], eax
    mov eax, dword ptr [ebp - 0bch]
    lea ebx, [ecx + 1]
    mov esi, ecx
    cmp ebx, eax
    jle short L218
    sub ecx, eax
    cmp dword ptr [ebp - 0b8h], 0
    lea edi, [ecx + 1]
    jge short L203
    mov ecx, dword ptr [ebp - 0b4h]
    mov dword ptr [ebp - 0b8h], ecx
    test eax, eax
    je short L1F9
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    lea ebx, [eax*4]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 4]
    push ebx
    call edx
    mov ecx, dword ptr [ebp - 0c0h]
    push ebx
    push ecx
    push eax
    mov dword ptr [ebp - 8], eax
    call crt_memcpy
    mov edx, dword ptr [ebp - 8]
    add esp, 0ch
    mov dword ptr [ebp - 0c0h], edx
    jmp short L203
L1F9:
    mov dword ptr [ebp - 0c0h], 0
L203:
    push edi
    lea ecx, [ebp - 0c0h]
    call vector_grow
    mov ecx, dword ptr [ebp - 070h]
    mov edx, dword ptr [ebp - 4]
    mov edi, dword ptr [ebp - 010h]
L218:
    mov ebx, dword ptr [ebp - 0c0h]
    inc ecx
    mov eax, ecx
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 070h], ecx
    mov dword ptr [ebp - 06ch], ebx
    test eax, eax
    jle short L24F
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 070h]
    mov ebx, dword ptr [ebp - 0c0h]
    mov edx, dword ptr [ebp - 4]
    add esp, 0ch
L24F:
    lea eax, [ebx + esi*4]
    test eax, eax
    je short L261
    mov ecx, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ecx + 4]
    mov dword ptr [eax], ecx
    mov ecx, dword ptr [ebp - 070h]
L261:
    mov eax, dword ptr [edx]
    test eax, eax
    je near ptr L0C6
    add eax, 8
    mov dword ptr [ebp - 4], eax
    mov edx, eax
    jmp near ptr L0C6
L278:
    xor ebx, ebx
    cmp edx, ebx
    je short L29E
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [edi + 048h]
    mov dword ptr [edx], eax
    mov dword ptr [edi + 048h], ebx
    cmp ecx, ebx
    je short L29E
    mov eax, dword ptr [edx]
    cmp dword ptr [eax + 8], ebx
    je short L29B
L293:
    mov eax, dword ptr [eax + 8]
    cmp dword ptr [eax + 8], ebx
    jne short L293
L29B:
    mov dword ptr [eax + 8], ecx
L29E:
    mov ecx, dword ptr [edi + 04ch]
    mov eax, dword ptr [edi + 048h]
    xor esi, esi
    mov dword ptr [edi + 048h], ecx
    mov dword ptr [edi + 04ch], eax
    cmp dword ptr [ebp - 0c8h], ebx
    jle short L2D4
L2B4:
    mov edx, dword ptr [ebp - 0118h]
    mov ecx, dword ptr [edx + esi*4]
    mov edx, dword ptr [edi + 040h]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax]
    and edx, 3
    push edx
    push edi
    call eax
    inc esi
    cmp esi, dword ptr [ebp - 0c8h]
    jl short L2B4
L2D4:
    xor esi, esi
    cmp dword ptr [ebp - 018h], ebx
    jle short L2FC
    jmp short L2E0
    db 08dh, 049h, 00h ; unreachable three-byte alignment padding
L2E0:
    mov ecx, dword ptr [ebp - 068h]
    mov ecx, dword ptr [ecx + esi*4]
    mov eax, dword ptr [ebp - 0c0h]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + esi*4]
    mov edx, dword ptr [edx]
    push eax
    call edx
    inc esi
    cmp esi, dword ptr [ebp - 018h]
    jl short L2E0
L2FC:
    mov eax, dword ptr [ebp - 0c0h]
    mov dword ptr [ebp - 070h], ebx
    cmp dword ptr [ebp - 0b8h], ebx
    jl short L32F
    cmp eax, ebx
    je short L329
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 0c0h], ebx
    mov eax, ebx
L329:
    mov dword ptr [ebp - 0bch], ebx
L32F:
    mov dword ptr [ebp - 06ch], eax
    cmp dword ptr [ebp - 0b8h], ebx
    jl short L35A
    cmp eax, ebx
    je short L354
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 0c0h], ebx
L354:
    mov dword ptr [ebp - 0bch], ebx
L35A:
    mov eax, dword ptr [ebp - 068h]
    mov dword ptr [ebp - 018h], ebx
    cmp dword ptr [ebp - 060h], ebx
    jl short L381
    cmp eax, ebx
    je short L37E
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 068h], ebx
    mov eax, ebx
L37E:
    mov dword ptr [ebp - 064h], ebx
L381:
    mov dword ptr [ebp - 014h], eax
    cmp dword ptr [ebp - 060h], ebx
    jl short L3A3
    cmp eax, ebx
    je short L3A0
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 068h], ebx
L3A0:
    mov dword ptr [ebp - 064h], ebx
L3A3:
    mov eax, dword ptr [ebp - 0118h]
    mov dword ptr [ebp - 0c8h], ebx
    cmp dword ptr [ebp - 0110h], ebx
    jl short L3D9
    cmp eax, ebx
    je short L3D3
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    mov dword ptr [ebp - 0118h], eax
L3D3:
    mov dword ptr [ebp - 0114h], ebx
L3D9:
    mov dword ptr [ebp - 0c4h], eax
    cmp dword ptr [ebp - 0110h], ebx
    jl short L3FB
    cmp eax, ebx
    je short L3FB
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L3FB:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
dispatch_notifications ENDP
END
