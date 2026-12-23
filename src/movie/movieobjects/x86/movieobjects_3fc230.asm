.686p
.xmm
.model flat
EXTERN find_ops:PROC, key_times:PROC, world_xforms:PROC, matrix_angles:PROC
EXTERN fmt:BYTE, __imp__Msg:DWORD, __imp__g_pMemAlloc:DWORD
.code
PUBLIC dump_dag_transforms
dump_dag_transforms PROC
    push ebp
    mov ebp, esp
    sub esp, 058h
    push ebx
    push esi
    push edi
    mov edi, dword ptr [ebp + 8]
    xor esi, esi
    lea eax, [ebp - 030h]
    push eax
    mov ecx, edi
    mov dword ptr [ebp - 030h], esi
    mov dword ptr [ebp - 02ch], esi
    mov dword ptr [ebp - 028h], esi
    mov dword ptr [ebp - 024h], esi
    mov dword ptr [ebp - 020h], esi
    call find_ops
    mov ebx, dword ptr [ebp + 010h]
    mov ecx, dword ptr [ebp + 0ch]
    push ebx
    push ecx
    mov eax, 080000000h
    push eax
    push esi
    lea edx, [ebp - 058h]
    push edx
    lea eax, [ebp - 030h]
    push eax
    mov dword ptr [ebp - 058h], esi
    mov dword ptr [ebp - 054h], esi
    mov dword ptr [ebp - 050h], esi
    mov dword ptr [ebp - 04ch], esi
    mov dword ptr [ebp - 048h], esi
    call key_times
    mov ecx, dword ptr [ebp + 0ch]
    push ebx
    push ecx
    lea edx, [ebp - 044h]
    push edx
    lea eax, [ebp - 058h]
    push eax
    push edi
    mov dword ptr [ebp - 044h], esi
    mov dword ptr [ebp - 040h], esi
    mov dword ptr [ebp - 03ch], esi
    mov dword ptr [ebp - 038h], esi
    mov dword ptr [ebp - 034h], esi
    call world_xforms
    add esp, 02ch
    xor edi, edi
    cmp dword ptr [ebp - 038h], esi
    jle L103fc33f
    mov ebx, dword ptr [ebp - 044h]
L103fc2b6:
    lea ecx, [ebp - 4]
    push ecx
    lea edx, [ebp - 01ch]
    push edx
    lea eax, [ebp - 010h]
    push eax
    push ebx
    call matrix_angles
    movss xmm0, dword ptr [ebp - 8]
    mov ecx, dword ptr [ebp - 058h]
    mov edx, dword ptr [ecx + edi*4]
    cvtps2pd xmm0, xmm0
    movsd qword ptr [esp + 8], xmm0
    movss xmm0, dword ptr [ebp - 0ch]
    cvtps2pd xmm0, xmm0
    movsd qword ptr [esp], xmm0
    movss xmm0, dword ptr [ebp - 010h]
    cvtps2pd xmm0, xmm0
    sub esp, 020h
    movsd qword ptr [esp + 018h], xmm0
    movss xmm0, dword ptr [ebp - 014h]
    cvtps2pd xmm0, xmm0
    movsd qword ptr [esp + 010h], xmm0
    movss xmm0, dword ptr [ebp - 018h]
    cvtps2pd xmm0, xmm0
    movsd qword ptr [esp + 8], xmm0
    movss xmm0, dword ptr [ebp - 01ch]
    cvtps2pd xmm0, xmm0
    movsd qword ptr [esp], xmm0
    push edx
    push OFFSET fmt
    call dword ptr [__imp__Msg]
    inc edi
    add esp, 038h
    add ebx, 030h
    cmp edi, dword ptr [ebp - 038h]
    jl L103fc2b6
L103fc33f:
    cmp dword ptr [ebp - 03ch], esi
    jl L103fc35b
    mov eax, dword ptr [ebp - 044h]
    cmp eax, esi
    je L103fc35b
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L103fc35b:
    cmp dword ptr [ebp - 050h], esi
    jl L103fc377
    mov eax, dword ptr [ebp - 058h]
    cmp eax, esi
    je L103fc377
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L103fc377:
    mov eax, dword ptr [ebp - 030h]
    mov dword ptr [ebp - 024h], esi
    cmp dword ptr [ebp - 028h], esi
    jl L103fc39e
    cmp eax, esi
    je L103fc39b
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    mov dword ptr [ebp - 030h], eax
L103fc39b:
    mov dword ptr [ebp - 02ch], esi
L103fc39e:
    mov dword ptr [ebp - 020h], eax
    cmp dword ptr [ebp - 028h], esi
    jl L103fc3ba
    cmp eax, esi
    je L103fc3ba
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L103fc3ba:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
dump_dag_transforms ENDP
END


