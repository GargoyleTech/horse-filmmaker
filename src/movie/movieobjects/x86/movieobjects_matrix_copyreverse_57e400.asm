; VMatrix reverse layer copy; x86 mnemonic reconstruction.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN insert_times:NEAR
EXTERN insert_matrices:NEAR
EXTERN matrix_assign:NEAR
EXTERN binary_ctor:NEAR
EXTERN binary_set:NEAR
EXTERN grow_ints:NEAR
EXTERN vector_memmove:NEAR
EXTERN copy_times:NEAR
EXTERN copy_matrices:NEAR
EXTERN copy_ints:NEAR
EXTERN data_model:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC matrix_copy_reverse
matrix_copy_reverse PROC
    push ebp
    mov ebp, esp
    sub esp, 058h
    push ebx
    xor ebx, ebx
    push esi
    push edi
    mov edi, dword ptr [ebp + 8]
    mov esi, dword ptr [edi + 074h]
    push esi
    mov dword ptr [ebp - 0ch], ecx
    push ebx
    lea ecx, [ebp - 044h]
    mov dword ptr [ebp - 058h], ebx
    mov dword ptr [ebp - 054h], ebx
    mov dword ptr [ebp - 050h], ebx
    mov dword ptr [ebp - 048h], ebx
    mov dword ptr [ebp - 044h], ebx
    mov dword ptr [ebp - 040h], ebx
    mov dword ptr [ebp - 03ch], ebx
    mov dword ptr [ebp - 034h], ebx
    mov dword ptr [ebp - 030h], ebx
    mov dword ptr [ebp - 02ch], ebx
    mov dword ptr [ebp - 028h], ebx
    mov dword ptr [ebp - 024h], ebx
    mov dword ptr [ebp - 020h], ebx
    mov dword ptr [ebp - 038h], ebx
    call insert_times
    push esi
    push ebx
    lea ecx, [ebp - 058h]
    mov dword ptr [ebp - 04ch], ebx
    call insert_matrices
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, edi
    call edx
    test al, al
    je short L_57e48e
    xor eax, eax
    cmp esi, ebx
    jle near ptr L_57e521
    mov ecx, dword ptr [ebp - 044h]
    lea ecx, [ecx + esi*4 - 4]
L_57e476:
    mov edx, dword ptr [edi + 068h]
    mov ebx, dword ptr [ebp + 0ch]
    sub ebx, dword ptr [edx + eax*4]
    inc eax
    mov dword ptr [ecx], ebx
    sub ecx, 4
    cmp eax, esi
    jl short L_57e476
    jmp near ptr L_57e51f
L_57e48e:
    test esi, esi
    jle short L_57e4e4
    mov ecx, dword ptr [ebp - 058h]
    mov eax, esi
    shl eax, 6
    lea edx, [ecx + eax - 040h]
    mov eax, dword ptr [ebp - 044h]
    lea ecx, [eax + esi*4 - 4]
    mov dword ptr [ebp - 8], ebx
    mov dword ptr [ebp - 4], edx
    mov dword ptr [ebp + 8], ecx
    mov edi, edi
L_57e4b0:
    mov edx, dword ptr [edi + 068h]
    mov eax, dword ptr [ebp + 0ch]
    sub eax, dword ptr [edx + ebx*4]
    mov ecx, dword ptr [ebp + 8]
    mov dword ptr [ecx], eax
    mov edx, dword ptr [edi + 098h]
    add edx, dword ptr [ebp - 8]
    mov ecx, dword ptr [ebp - 4]
    push edx
    call matrix_assign
    sub dword ptr [ebp + 8], 4
    mov eax, 040h
    sub dword ptr [ebp - 4], eax
    add dword ptr [ebp - 8], eax
    inc ebx
    cmp ebx, esi
    jl short L_57e4b0
L_57e4e4:
    push 0
    push 0
    lea ecx, [ebp - 01ch]
    call binary_ctor
    mov ecx, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ecx + 0c0h]
    lea eax, [ebp - 01ch]
    push eax
    call binary_set
    cmp dword ptr [ebp - 014h], 0
    jl short L_57e51f
    mov eax, dword ptr [ebp - 01ch]
    test eax, eax
    je short L_57e51f
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_57e51f:
    xor ebx, ebx
L_57e521:
    mov eax, dword ptr [edi + 05ch]
    cmp eax, ebx
    je near ptr L_57e5a7
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L_57e5a7
    cmp dword ptr [edi + 08ch], esi
    jne short L_57e5a7
    mov dword ptr [ebp - 024h], ebx
    cmp esi, ebx
    je short L_57e587
    jle short L_57e560
    push esi
    lea ecx, [ebp - 030h]
    call grow_ints
L_57e560:
    mov eax, dword ptr [ebp - 024h]
    add eax, esi
    mov dword ptr [ebp - 024h], eax
    sub eax, esi
    cmp eax, ebx
    jle short L_57e587
    cmp esi, ebx
    jle short L_57e587
    add eax, eax
    add eax, eax
    push eax
    mov eax, dword ptr [ebp - 030h]
    push eax
    lea ecx, [eax + esi*4]
    push ecx
    call vector_memmove
    add esp, 0ch
L_57e587:
    xor eax, eax
    cmp esi, ebx
    jle short L_57e5a7
    mov edx, dword ptr [ebp - 030h]
    lea ecx, [edx + esi*4 - 4]
L_57e594:
    mov edx, dword ptr [edi + 080h]
    mov edx, dword ptr [edx + eax*4]
    mov dword ptr [ecx], edx
    inc eax
    sub ecx, 4
    cmp eax, esi
    jl short L_57e594
L_57e5a7:
    mov eax, dword ptr [ebp - 038h]
    mov ecx, dword ptr [ebp - 044h]
    mov esi, dword ptr [ebp - 0ch]
    push eax
    push ecx
    lea ecx, [esi + 068h]
    call copy_times
    mov edx, dword ptr [ebp - 04ch]
    mov eax, dword ptr [ebp - 058h]
    push edx
    push eax
    lea ecx, [esi + 098h]
    call copy_matrices
    mov ecx, dword ptr [ebp - 024h]
    mov edx, dword ptr [ebp - 030h]
    push ecx
    push edx
    lea ecx, [esi + 080h]
    call copy_ints
    mov eax, dword ptr [edi + 060h]
    mov dword ptr [esi + 060h], eax
    mov cl, byte ptr [edi + 064h]
    mov byte ptr [esi + 064h], cl
    mov dl, byte ptr [edi + 065h]
    mov byte ptr [esi + 065h], dl
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, edi
    call edx
    test al, al
    je short L_57e60e
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0c8h]
    mov ecx, esi
    call edx
L_57e60e:
    cmp dword ptr [ebp - 028h], ebx
    jl short L_57e62a
    mov eax, dword ptr [ebp - 030h]
    cmp eax, ebx
    je short L_57e62a
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_57e62a:
    cmp dword ptr [ebp - 03ch], ebx
    jl short L_57e646
    mov eax, dword ptr [ebp - 044h]
    cmp eax, ebx
    je short L_57e646
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_57e646:
    cmp dword ptr [ebp - 050h], ebx
    jl short L_57e662
    mov eax, dword ptr [ebp - 058h]
    cmp eax, ebx
    je short L_57e662
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_57e662:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 8
matrix_copy_reverse ENDP
END

