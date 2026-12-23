; CDmeCombinationOperator raw-control wrinkle update, x86 mnemonic reconstruction.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN find_raw:NEAR
EXTERN array_set:NEAR
EXTERN find_meshes:NEAR
EXTERN bind_state:NEAR
EXTERN find_delta:NEAR
EXTERN update_wrinkle:NEAR
EXTERN rebuild_raw:NEAR
EXTERN data_model:DWORD
EXTERN input_class:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC combination_raw_wrinkle
combination_raw_wrinkle PROC
    push ebp
    mov ebp, esp
    sub esp, 01ch
    push ebx
    mov ebx, ecx
    mov eax, dword ptr [ebx + 064h]
    mov ecx, dword ptr [ebp + 8]
    mov eax, dword ptr [eax + ecx*4]
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    push esi
    push edi
    push eax
    mov eax, dword ptr [edx + 048h]
    mov dword ptr [ebp - 8], ebx
    call eax
    mov esi, eax
    test esi, esi
    je short L_4f89d3
    push ecx
    mov ecx, dword ptr [input_class]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    jne short L_4f89d5
L_4f89d3:
    xor esi, esi
L_4f89d5:
    mov edi, dword ptr [ebp + 0ch]
    push edi
    mov ecx, esi
    call find_raw
    test eax, eax
    js short L_4f89f9
    cmp eax, dword ptr [esi + 090h]
    jge short L_4f89f9
    mov ecx, dword ptr [esi + 084h]
    movss xmm0, dword ptr [ecx + eax*4]
    jmp short L_4f89fc
L_4f89f9:
    xorps xmm0, xmm0
L_4f89fc:
    movss dword ptr [ebp + 8], xmm0
    movss xmm0, dword ptr [ebp + 010h]
    push edi
    mov ecx, esi
    movss dword ptr [ebp - 4], xmm0
    call find_raw
    xor edi, edi
    cmp eax, edi
    jl short L_4f8a31
    cmp eax, dword ptr [esi + 090h]
    jge short L_4f8a31
    lea edx, [ebp - 4]
    push edx
    push eax
    lea ecx, [esi + 084h]
    call array_set
L_4f8a31:
    lea eax, [ebp - 01ch]
    push ebx
    push eax
    mov dword ptr [ebp - 01ch], edi
    mov dword ptr [ebp - 018h], edi
    mov dword ptr [ebp - 014h], edi
    mov dword ptr [ebp - 010h], edi
    mov dword ptr [ebp - 0ch], edi
    call find_meshes
    add esp, 8
    cmp dword ptr [ebp - 010h], edi
    jle short L_4f8aa3
L_4f8a52:
    mov ecx, dword ptr [ebp - 01ch]
    mov esi, dword ptr [ecx + edi*4]
    test esi, esi
    je short L_4f8a9a
    mov ecx, esi
    call bind_state
    mov ebx, eax
    test ebx, ebx
    je short L_4f8a9a
    mov edx, dword ptr [ebp + 0ch]
    push 1
    push edx
    mov ecx, esi
    call find_delta
    test eax, eax
    je short L_4f8a9a
    movss xmm0, dword ptr [ebp + 010h]
    sub esp, 8
    movss dword ptr [esp + 4], xmm0
    movss xmm0, dword ptr [ebp + 8]
    movss dword ptr [esp], xmm0
    push ebx
    mov ecx, eax
    call update_wrinkle
L_4f8a9a:
    inc edi
    cmp edi, dword ptr [ebp - 010h]
    jl short L_4f8a52
    mov ebx, dword ptr [ebp - 8]
L_4f8aa3:
    mov ecx, ebx
    call rebuild_raw
    cmp dword ptr [ebp - 014h], 0
    jl short L_4f8ac7
    mov eax, dword ptr [ebp - 01ch]
    test eax, eax
    je short L_4f8ac7
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_4f8ac7:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 0ch
combination_raw_wrinkle ENDP
END
