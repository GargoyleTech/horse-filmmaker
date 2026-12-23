; Typed log layer reverse copy; see the companion verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN InsertTimes:NEAR
EXTERN GrowBool:NEAR
EXTERN GrowInt:NEAR
EXTERN SetBinaryBlock:NEAR
EXTERN CopyIntArray:NEAR
EXTERN CopyBoolArray:NEAR
EXTERN CopyTimeArray:NEAR
EXTERN MoveMemory:NEAR
EXTERN BinaryBlockCtor:NEAR
EXTERN __imp_g_pMemAlloc:DWORD
EXTERN DataModel:DWORD
.code
PUBLIC CopyLayerReverse_bool
CopyLayerReverse_bool PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 050h
    push     ebx
    xor      ebx, ebx
    push     esi
    push     edi
    mov      edi, dword ptr [ebp + 8]
    mov      esi, dword ptr [edi + 074h]
    push     esi
    mov      dword ptr [ebp - 4], ecx
    push     ebx
    lea      ecx, [ebp - 050h]
    mov      dword ptr [ebp - 03ch], ebx
    mov      dword ptr [ebp - 038h], ebx
    mov      dword ptr [ebp - 034h], ebx
    mov      dword ptr [ebp - 02ch], ebx
    mov      dword ptr [ebp - 050h], ebx
    mov      dword ptr [ebp - 04ch], ebx
    mov      dword ptr [ebp - 048h], ebx
    mov      dword ptr [ebp - 040h], ebx
    mov      dword ptr [ebp - 028h], ebx
    mov      dword ptr [ebp - 024h], ebx
    mov      dword ptr [ebp - 020h], ebx
    mov      dword ptr [ebp - 01ch], ebx
    mov      dword ptr [ebp - 018h], ebx
    mov      dword ptr [ebp - 044h], ebx
    call     InsertTimes
    mov      dword ptr [ebp - 030h], ebx
    cmp      esi, ebx
    je       SHORT L_57b81c
    jle      SHORT L_57b7fa
    push     esi
    lea      ecx, [ebp - 03ch]
    call     GrowBool
L_57b7fa:
    mov      eax, dword ptr [ebp - 030h]
    add      eax, esi
    mov      dword ptr [ebp - 030h], eax
    sub      eax, esi
    cmp      eax, ebx
    jle      SHORT L_57b81c
    cmp      esi, ebx
    jle      SHORT L_57b81c
    push     eax
    mov      eax, dword ptr [ebp - 03ch]
    push     eax
    add      eax, esi
    push     eax
    call     MoveMemory
    add      esp, 0ch
L_57b81c:
    mov      eax, dword ptr [edi]
    mov      edx, dword ptr [eax + 0d0h]
    mov      ecx, edi
    call     edx
    test     al, al
    je       SHORT L_57b857
    xor      eax, eax
    cmp      esi, ebx
    jle      NEAR PTR L_57b8d0
    mov      ecx, dword ptr [ebp - 050h]
    lea      ecx, [ecx + esi*4 - 4]
    db 08dh, 049h, 0 ; alignment
L_57b840:
    mov      edx, dword ptr [edi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4]
    inc      eax
    mov      dword ptr [ecx], ebx
    sub      ecx, 4
    cmp      eax, esi
    jl       SHORT L_57b840
    xor      ebx, ebx
    jmp      SHORT L_57b8d0
L_57b857:
    xor      eax, eax
    cmp      esi, ebx
    jle      SHORT L_57b898
    mov      ecx, dword ptr [ebp - 03ch]
    lea      edx, [esi + ecx - 1]
    mov      ecx, dword ptr [ebp - 050h]
    mov      dword ptr [ebp + 8], edx
    lea      ecx, [ecx + esi*4 - 4]
    mov      edi, edi
L_57b870:
    mov      edx, dword ptr [edi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4]
    inc      eax
    mov      dword ptr [ecx], ebx
    mov      edx, dword ptr [edi + 098h]
    mov      bl, byte ptr [edx + eax - 1]
    mov      edx, dword ptr [ebp + 8]
    mov      byte ptr [edx], bl
    dec      edx
    sub      ecx, 4
    mov      dword ptr [ebp + 8], edx
    cmp      eax, esi
    jl       SHORT L_57b870
    xor      ebx, ebx
L_57b898:
    push     ebx
    push     ebx
    lea      ecx, [ebp - 014h]
    call     BinaryBlockCtor
    mov      ecx, dword ptr [ebp - 4]
    mov      ecx, dword ptr [ecx + 0c0h]
    lea      eax, [ebp - 014h]
    push     eax
    call     SetBinaryBlock
    cmp      dword ptr [ebp - 0ch], ebx
    jl       SHORT L_57b8d0
    mov      eax, dword ptr [ebp - 014h]
    cmp      eax, ebx
    je       SHORT L_57b8d0
    mov      edx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [edx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57b8d0:
    mov      eax, dword ptr [edi + 05ch]
    cmp      eax, ebx
    je       NEAR PTR L_57b956
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 078h]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    test     eax, eax
    setne    al
    cmp      al, bl
    je       SHORT L_57b956
    cmp      dword ptr [edi + 08ch], esi
    jne      SHORT L_57b956
    mov      dword ptr [ebp - 01ch], ebx
    cmp      esi, ebx
    je       SHORT L_57b936
    jle      SHORT L_57b90f
    push     esi
    lea      ecx, [ebp - 028h]
    call     GrowInt
L_57b90f:
    mov      eax, dword ptr [ebp - 01ch]
    add      eax, esi
    mov      dword ptr [ebp - 01ch], eax
    sub      eax, esi
    cmp      eax, ebx
    jle      SHORT L_57b936
    cmp      esi, ebx
    jle      SHORT L_57b936
    add      eax, eax
    add      eax, eax
    push     eax
    mov      eax, dword ptr [ebp - 028h]
    push     eax
    lea      ecx, [eax + esi*4]
    push     ecx
    call     MoveMemory
    add      esp, 0ch
L_57b936:
    xor      eax, eax
    cmp      esi, ebx
    jle      SHORT L_57b956
    mov      edx, dword ptr [ebp - 028h]
    lea      ecx, [edx + esi*4 - 4]
L_57b943:
    mov      edx, dword ptr [edi + 080h]
    mov      edx, dword ptr [edx + eax*4]
    mov      dword ptr [ecx], edx
    inc      eax
    sub      ecx, 4
    cmp      eax, esi
    jl       SHORT L_57b943
L_57b956:
    mov      eax, dword ptr [ebp - 044h]
    mov      ecx, dword ptr [ebp - 050h]
    mov      esi, dword ptr [ebp - 4]
    push     eax
    push     ecx
    lea      ecx, [esi + 068h]
    call     CopyTimeArray
    mov      edx, dword ptr [ebp - 030h]
    mov      eax, dword ptr [ebp - 03ch]
    push     edx
    push     eax
    lea      ecx, [esi + 098h]
    call     CopyBoolArray
    mov      ecx, dword ptr [ebp - 01ch]
    mov      edx, dword ptr [ebp - 028h]
    push     ecx
    push     edx
    lea      ecx, [esi + 080h]
    call     CopyIntArray
    mov      eax, dword ptr [edi + 060h]
    mov      dword ptr [esi + 060h], eax
    mov      cl, byte ptr [edi + 064h]
    mov      byte ptr [esi + 064h], cl
    mov      dl, byte ptr [edi + 065h]
    mov      byte ptr [esi + 065h], dl
    mov      eax, dword ptr [edi]
    mov      edx, dword ptr [eax + 0d0h]
    mov      ecx, edi
    call     edx
    test     al, al
    je       SHORT L_57b9bd
    mov      eax, dword ptr [esi]
    mov      edx, dword ptr [eax + 0c8h]
    mov      ecx, esi
    call     edx
L_57b9bd:
    cmp      dword ptr [ebp - 020h], ebx
    jl       SHORT L_57b9d9
    mov      eax, dword ptr [ebp - 028h]
    cmp      eax, ebx
    je       SHORT L_57b9d9
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57b9d9:
    cmp      dword ptr [ebp - 048h], ebx
    jl       SHORT L_57b9f5
    mov      eax, dword ptr [ebp - 050h]
    cmp      eax, ebx
    je       SHORT L_57b9f5
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57b9f5:
    cmp      dword ptr [ebp - 034h], ebx
    jl       SHORT L_57ba11
    mov      eax, dword ptr [ebp - 03ch]
    cmp      eax, ebx
    je       SHORT L_57ba11
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57ba11:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
CopyLayerReverse_bool ENDP
END
