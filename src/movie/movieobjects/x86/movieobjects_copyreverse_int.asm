; Typed log layer reverse copy; see the companion verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN InsertTimes:NEAR
EXTERN GrowInt:NEAR
EXTERN SetBinaryBlock:NEAR
EXTERN CopyIntArray:NEAR
EXTERN CopyTimeArray:NEAR
EXTERN InsertInt:NEAR
EXTERN MoveMemory:NEAR
EXTERN BinaryBlockCtor:NEAR
EXTERN __imp_g_pMemAlloc:DWORD
EXTERN DataModel:DWORD
.code
PUBLIC CopyLayerReverse_int
CopyLayerReverse_int PROC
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
    lea      ecx, [ebp - 03ch]
    mov      dword ptr [ebp - 050h], ebx
    mov      dword ptr [ebp - 04ch], ebx
    mov      dword ptr [ebp - 048h], ebx
    mov      dword ptr [ebp - 040h], ebx
    mov      dword ptr [ebp - 03ch], ebx
    mov      dword ptr [ebp - 038h], ebx
    mov      dword ptr [ebp - 034h], ebx
    mov      dword ptr [ebp - 02ch], ebx
    mov      dword ptr [ebp - 028h], ebx
    mov      dword ptr [ebp - 024h], ebx
    mov      dword ptr [ebp - 020h], ebx
    mov      dword ptr [ebp - 01ch], ebx
    mov      dword ptr [ebp - 018h], ebx
    mov      dword ptr [ebp - 030h], ebx
    call     InsertTimes
    push     esi
    push     ebx
    lea      ecx, [ebp - 050h]
    mov      dword ptr [ebp - 044h], ebx
    call     InsertInt
    mov      eax, dword ptr [edi]
    mov      edx, dword ptr [eax + 0d0h]
    mov      ecx, edi
    call     edx
    test     al, al
    je       SHORT L_57c39b
    xor      eax, eax
    cmp      esi, ebx
    jle      NEAR PTR L_57c40c
    mov      ecx, dword ptr [ebp - 03ch]
    lea      edx, [ecx + esi*4 - 4]
    mov      dword ptr [ebp + 8], edx
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; alignment
L_57c380:
    mov      ecx, dword ptr [edi + 068h]
    mov      edx, dword ptr [ebp + 0ch]
    sub      edx, dword ptr [ecx + eax*4]
    mov      ecx, dword ptr [ebp + 8]
    mov      dword ptr [ecx], edx
    inc      eax
    sub      ecx, 4
    mov      dword ptr [ebp + 8], ecx
    cmp      eax, esi
    jl       SHORT L_57c380
    jmp      SHORT L_57c40c
L_57c39b:
    xor      eax, eax
    cmp      esi, ebx
    jle      SHORT L_57c3d4
    mov      ebx, dword ptr [ebp - 050h]
    mov      edx, dword ptr [ebp - 03ch]
    sub      edx, ebx
    lea      ecx, [ebx + esi*4 - 4]
    mov      dword ptr [ebp + 8], edx
L_57c3b0:
    mov      edx, dword ptr [edi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4]
    mov      edx, dword ptr [ebp + 8]
    mov      dword ptr [ecx + edx], ebx
    mov      edx, dword ptr [edi + 098h]
    mov      edx, dword ptr [edx + eax*4]
    mov      dword ptr [ecx], edx
    inc      eax
    sub      ecx, 4
    cmp      eax, esi
    jl       SHORT L_57c3b0
    xor      ebx, ebx
L_57c3d4:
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
    jl       SHORT L_57c40c
    mov      eax, dword ptr [ebp - 014h]
    cmp      eax, ebx
    je       SHORT L_57c40c
    mov      edx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [edx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57c40c:
    mov      eax, dword ptr [edi + 05ch]
    cmp      eax, ebx
    je       NEAR PTR L_57c493
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 078h]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    test     eax, eax
    setne    al
    cmp      al, bl
    je       SHORT L_57c493
    cmp      dword ptr [edi + 08ch], esi
    jne      SHORT L_57c493
    mov      dword ptr [ebp - 01ch], ebx
    cmp      esi, ebx
    je       SHORT L_57c472
    jle      SHORT L_57c44b
    push     esi
    lea      ecx, [ebp - 028h]
    call     GrowInt
L_57c44b:
    mov      eax, dword ptr [ebp - 01ch]
    add      eax, esi
    mov      dword ptr [ebp - 01ch], eax
    sub      eax, esi
    cmp      eax, ebx
    jle      SHORT L_57c472
    cmp      esi, ebx
    jle      SHORT L_57c472
    add      eax, eax
    add      eax, eax
    push     eax
    mov      eax, dword ptr [ebp - 028h]
    push     eax
    lea      ecx, [eax + esi*4]
    push     ecx
    call     MoveMemory
    add      esp, 0ch
L_57c472:
    xor      eax, eax
    cmp      esi, ebx
    jle      SHORT L_57c493
    mov      edx, dword ptr [ebp - 028h]
    lea      ecx, [edx + esi*4 - 4]
    nop      
L_57c480:
    mov      edx, dword ptr [edi + 080h]
    mov      edx, dword ptr [edx + eax*4]
    mov      dword ptr [ecx], edx
    inc      eax
    sub      ecx, 4
    cmp      eax, esi
    jl       SHORT L_57c480
L_57c493:
    mov      eax, dword ptr [ebp - 030h]
    mov      ecx, dword ptr [ebp - 03ch]
    mov      esi, dword ptr [ebp - 4]
    push     eax
    push     ecx
    lea      ecx, [esi + 068h]
    call     CopyTimeArray
    mov      edx, dword ptr [ebp - 044h]
    mov      eax, dword ptr [ebp - 050h]
    push     edx
    push     eax
    lea      ecx, [esi + 098h]
    call     CopyIntArray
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
    je       SHORT L_57c4fa
    mov      eax, dword ptr [esi]
    mov      edx, dword ptr [eax + 0c8h]
    mov      ecx, esi
    call     edx
L_57c4fa:
    cmp      dword ptr [ebp - 020h], ebx
    jl       SHORT L_57c516
    mov      eax, dword ptr [ebp - 028h]
    cmp      eax, ebx
    je       SHORT L_57c516
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57c516:
    cmp      dword ptr [ebp - 034h], ebx
    jl       SHORT L_57c532
    mov      eax, dword ptr [ebp - 03ch]
    cmp      eax, ebx
    je       SHORT L_57c532
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57c532:
    cmp      dword ptr [ebp - 048h], ebx
    jl       SHORT L_57c54e
    mov      eax, dword ptr [ebp - 050h]
    cmp      eax, ebx
    je       SHORT L_57c54e
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57c54e:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
CopyLayerReverse_int ENDP
END
