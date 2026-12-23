; matrix log Gaussian filter reconstructed as x86 mnemonics.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN alloca_probe:NEAR
EXTERN check_cookie:NEAR
EXTERN generate_kernel:NEAR
EXTERN grow_matrix:NEAR
EXTERN set_matrix:NEAR
EXTERN vector_memmove:NEAR
EXTERN vector_memset:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN kernel_table:DWORD
EXTERN kernel_table_end:DWORD
.code
PUBLIC gaussian_matrix
gaussian_matrix PROC
    push ebp
    mov ebp, esp
    sub esp, 088h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    mov edx, dword ptr [ecx]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 010h]
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 048h], eax
    mov eax, dword ptr [edx + 0cch]
    mov dword ptr [ebp - 07ch], ecx
    mov dword ptr [ebp - 04ch], edi
    call eax
    mov ecx, esi
    imul ecx, esi
    lea eax, [ecx*4 + kernel_table]
    mov dword ptr [ebp - 064h], eax
    cmp eax, OFFSET kernel_table_end
    jb short L_55be4a
    lea ebx, [esi + esi + 1]
    lea eax, [ebx*4 + 0fh]
    and eax, 0fffffff0h
    call alloca_probe
    mov eax, esp
    push ebx
    push eax
    mov dword ptr [ebp - 064h], eax
    call generate_kernel
    add esp, 8
L_55be4a:
    mov eax, dword ptr [ebp - 048h]
    sub eax, edi
    xor ebx, ebx
    inc eax
    mov dword ptr [ebp - 078h], ebx
    mov dword ptr [ebp - 058h], eax
    mov dword ptr [ebp - 074h], eax
    mov dword ptr [ebp - 070h], ebx
    cmp eax, ebx
    je short L_55be78
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    shl eax, 6
    push eax
    mov eax, dword ptr [edx + 4]
    call eax
    mov dword ptr [ebp - 078h], eax
L_55be78:
    mov ecx, dword ptr [ebp - 078h]
    lea eax, [esi + esi + 1]
    mov dword ptr [ebp - 084h], eax
    lea eax, [eax*4 + 0fh]
    and eax, 0fffffff0h
    mov dword ptr [ebp - 06ch], ebx
    mov dword ptr [ebp - 068h], ecx
    call alloca_probe
    mov edx, dword ptr [ebp - 048h]
    mov ebx, esp
    cmp edi, edx
    jg near ptr L_55c0d0
    mov ecx, dword ptr [ebp - 058h]
    lea eax, [edi + esi]
    mov dword ptr [ebp - 050h], eax
    mov eax, edi
    sub eax, esi
    mov dword ptr [ebp - 054h], eax
    shl eax, 6
    mov dword ptr [ebp - 060h], eax
    mov dword ptr [ebp - 058h], ecx
L_55bec0:
    mov eax, dword ptr [ebp - 07ch]
    mov ecx, dword ptr [eax + 098h]
    mov eax, dword ptr [ebp - 060h]
    lea esi, [eax + ecx]
    mov eax, dword ptr [ebp - 084h]
    mov dword ptr [ebp - 080h], eax
    mov eax, dword ptr [ebp - 054h]
    cmp eax, edi
    jl short L_55bee8
    cmp dword ptr [ebp - 050h], edx
    jle near ptr L_55c040
L_55bee8:
    cmp eax, edx
    jle short L_55bef0
    mov edi, edx
    jmp short L_55bef6
L_55bef0:
    cmp eax, edi
    jl short L_55bef6
    mov edi, eax
L_55bef6:
    mov eax, dword ptr [ebp - 048h]
    mov edx, dword ptr [ebp - 050h]
    cmp edx, eax
    jg short L_55bf09
    mov eax, dword ptr [ebp - 04ch]
    cmp edx, eax
    jl short L_55bf09
    mov eax, edx
L_55bf09:
    sub eax, edi
    mov esi, edi
    inc eax
    shl esi, 6
    add esi, ecx
    lea ecx, [eax*4]
    push ecx
    push 0
    push ebx
    mov dword ptr [ebp - 080h], eax
    mov dword ptr [ebp - 088h], esi
    call vector_memset
    mov edx, dword ptr [ebp - 054h]
    add esp, 0ch
    cmp edx, dword ptr [ebp - 050h]
    jg near ptr L_55c03d
    mov ecx, dword ptr [ebp - 050h]
    mov eax, edx
    sub ecx, eax
    inc ecx
    cmp ecx, 4
    jl near ptr L_55c004
    mov ecx, dword ptr [ebp - 064h]
    add eax, 2
    mov dword ptr [ebp - 05ch], eax
    add ecx, 8
L_55bf58:
    mov esi, dword ptr [ebp - 048h]
    cmp edx, esi
    jle short L_55bf63
    mov eax, esi
    jmp short L_55bf6c
L_55bf63:
    mov eax, dword ptr [ebp - 04ch]
    cmp edx, eax
    jl short L_55bf6c
    mov eax, edx
L_55bf6c:
    movss xmm0, dword ptr [ecx - 8]
    sub eax, edi
    addss xmm0, dword ptr [ebx + eax*4]
    movss dword ptr [ebx + eax*4], xmm0
    mov eax, dword ptr [ebp - 05ch]
    dec eax
    cmp eax, esi
    jg short L_55bf8c
    mov esi, dword ptr [ebp - 04ch]
    cmp eax, esi
    jge short L_55bf8e
L_55bf8c:
    mov eax, esi
L_55bf8e:
    movss xmm0, dword ptr [ecx - 4]
    mov esi, dword ptr [ebp - 05ch]
    sub eax, edi
    addss xmm0, dword ptr [ebx + eax*4]
    movss dword ptr [ebx + eax*4], xmm0
    mov eax, dword ptr [ebp - 048h]
    cmp esi, eax
    jg short L_55bfb2
    mov eax, dword ptr [ebp - 04ch]
    cmp esi, eax
    jl short L_55bfb2
    mov eax, esi
L_55bfb2:
    movss xmm0, dword ptr [ecx]
    sub eax, edi
    addss xmm0, dword ptr [ebx + eax*4]
    movss dword ptr [ebx + eax*4], xmm0
    lea eax, [esi + 1]
    mov esi, dword ptr [ebp - 048h]
    cmp eax, esi
    jg short L_55bfd3
    mov esi, dword ptr [ebp - 04ch]
    cmp eax, esi
    jge short L_55bfd5
L_55bfd3:
    mov eax, esi
L_55bfd5:
    movss xmm0, dword ptr [ecx + 4]
    add dword ptr [ebp - 05ch], 4
    sub eax, edi
    addss xmm0, dword ptr [ebx + eax*4]
    movss dword ptr [ebx + eax*4], xmm0
    mov eax, dword ptr [ebp - 050h]
    add edx, 4
    add eax, -3
    add ecx, 010h
    cmp edx, eax
    jle near ptr L_55bf58
    mov esi, dword ptr [ebp - 088h]
L_55c004:
    cmp edx, dword ptr [ebp - 050h]
    jg short L_55c03d
    mov ecx, dword ptr [ebp - 064h]
    mov eax, edx
    sub eax, dword ptr [ebp - 054h]
    lea ecx, [ecx + eax*4]
L_55c014:
    mov eax, dword ptr [ebp - 048h]
    cmp edx, eax
    jg short L_55c024
    mov eax, dword ptr [ebp - 04ch]
    cmp edx, eax
    jl short L_55c024
    mov eax, edx
L_55c024:
    movss xmm0, dword ptr [ecx]
    sub eax, edi
    addss xmm0, dword ptr [ebx + eax*4]
    inc edx
    add ecx, 4
    movss dword ptr [ebx + eax*4], xmm0
    cmp edx, dword ptr [ebp - 050h]
    jle short L_55c014
L_55c03d:
    mov edi, dword ptr [ebp - 04ch]
L_55c040:
    cmp dword ptr [ebp - 080h], 0
    jle short L_55c053
    mov ecx, 010h
    lea edi, [ebp - 044h]
    rep movsd dword ptr es:[edi], dword ptr [esi]
    mov edi, dword ptr [ebp - 04ch]
L_55c053:
    mov eax, dword ptr [ebp - 06ch]
    mov ecx, dword ptr [ebp - 074h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L_55c071
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 078h]
    call grow_matrix
    mov eax, dword ptr [ebp - 06ch]
L_55c071:
    mov ecx, dword ptr [ebp - 078h]
    inc eax
    mov dword ptr [ebp - 06ch], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 068h], ecx
    test eax, eax
    jle short L_55c09d
    mov edx, esi
    shl edx, 6
    shl eax, 6
    add ecx, edx
    push eax
    push ecx
    add ecx, 040h
    push ecx
    call vector_memmove
    mov ecx, dword ptr [ebp - 078h]
    add esp, 0ch
L_55c09d:
    shl esi, 6
    add esi, ecx
    mov eax, esi
    je short L_55c0b5
    mov ecx, 010h
    lea esi, [ebp - 044h]
    mov edi, eax
    rep movsd dword ptr es:[edi], dword ptr [esi]
    mov edi, dword ptr [ebp - 04ch]
L_55c0b5:
    add dword ptr [ebp - 060h], 040h
    mov edx, dword ptr [ebp - 048h]
    mov eax, 1
    add dword ptr [ebp - 054h], eax
    add dword ptr [ebp - 050h], eax
    sub dword ptr [ebp - 058h], eax
    jne near ptr L_55bec0
L_55c0d0:
    mov ebx, edi
    cmp edi, edx
    jg short L_55c126
    shl edi, 6
    mov dword ptr [ebp - 058h], edi
    db 08dh, 064h, 024h, 0 ; four-byte alignment nop
L_55c0e0:
    mov eax, dword ptr [ebp - 07ch]
    mov ecx, dword ptr [eax + 068h]
    mov ecx, dword ptr [ecx + ebx*4]
    mov edx, dword ptr [ebp + 014h]
    cmp ecx, dword ptr [edx]
    jl short L_55c117
    cmp ecx, dword ptr [edx + 0ch]
    jg short L_55c117
    mov esi, dword ptr [eax + 098h]
    add esi, edi
    lea edx, [ebp - 044h]
    mov ecx, 010h
    lea edi, [ebp - 044h]
    push edx
    rep movsd dword ptr es:[edi], dword ptr [esi]
    push ebx
    lea ecx, [eax + 098h]
    call set_matrix
L_55c117:
    mov edi, dword ptr [ebp - 058h]
    inc ebx
    add edi, 040h
    mov dword ptr [ebp - 058h], edi
    cmp ebx, dword ptr [ebp - 048h]
    jle short L_55c0e0
L_55c126:
    cmp dword ptr [ebp - 070h], 0
    jl short L_55c143
    mov eax, dword ptr [ebp - 078h]
    test eax, eax
    je short L_55c143
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_55c143:
    lea esp, [ebp - 094h]
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
gaussian_matrix ENDP
END


