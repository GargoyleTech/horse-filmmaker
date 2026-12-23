; Typed log layer reverse copy; see the companion verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN InsertTimes:NEAR
EXTERN GrowInt:NEAR
EXTERN SetBinaryBlock:NEAR
EXTERN CopyIntArray:NEAR
EXTERN CopyFloatArray:NEAR
EXTERN CopyTimeArray:NEAR
EXTERN InsertInt:NEAR
EXTERN MoveMemory:NEAR
EXTERN BinaryBlockCtor:NEAR
EXTERN __imp_g_pMemAlloc:DWORD
EXTERN DataModel:DWORD
.code
PUBLIC CopyLayerReverse_float
CopyLayerReverse_float PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 054h
    push     ebx
    xor      ebx, ebx
    push     esi
    mov      esi, dword ptr [ebp + 8]
    push     edi
    mov      edi, dword ptr [esi + 074h]
    push     edi
    mov      dword ptr [ebp - 8], ecx
    push     ebx
    lea      ecx, [ebp - 040h]
    mov      dword ptr [ebp - 054h], ebx
    mov      dword ptr [ebp - 050h], ebx
    mov      dword ptr [ebp - 04ch], ebx
    mov      dword ptr [ebp - 044h], ebx
    mov      dword ptr [ebp - 040h], ebx
    mov      dword ptr [ebp - 03ch], ebx
    mov      dword ptr [ebp - 038h], ebx
    mov      dword ptr [ebp - 030h], ebx
    mov      dword ptr [ebp - 02ch], ebx
    mov      dword ptr [ebp - 028h], ebx
    mov      dword ptr [ebp - 024h], ebx
    mov      dword ptr [ebp - 020h], ebx
    mov      dword ptr [ebp - 01ch], ebx
    mov      dword ptr [ebp - 034h], ebx
    call     InsertTimes
    push     edi
    push     ebx
    lea      ecx, [ebp - 054h]
    mov      dword ptr [ebp - 048h], ebx
    call     InsertInt
    mov      eax, dword ptr [esi]
    mov      edx, dword ptr [eax + 0d0h]
    mov      ecx, esi
    call     edx
    test     al, al
    je       SHORT L_574ece
    xor      eax, eax
    cmp      edi, ebx
    jle      NEAR PTR L_574fec
    mov      ecx, dword ptr [ebp - 040h]
    lea      edx, [ecx + edi*4 - 4]
    mov      dword ptr [ebp + 8], edx
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; alignment
L_574eb0:
    mov      ecx, dword ptr [esi + 068h]
    mov      edx, dword ptr [ebp + 0ch]
    sub      edx, dword ptr [ecx + eax*4]
    mov      ecx, dword ptr [ebp + 8]
    mov      dword ptr [ecx], edx
    inc      eax
    sub      ecx, 4
    mov      dword ptr [ebp + 8], ecx
    cmp      eax, edi
    jl       SHORT L_574eb0
    jmp      NEAR PTR L_574fec
L_574ece:
    xor      eax, eax
    cmp      edi, 4
    jl       NEAR PTR L_574f79
    mov      edx, dword ptr [ebp - 040h]
    mov      ebx, dword ptr [ebp - 054h]
    lea      ecx, [edx + edi*4 - 0ch]
    sub      edx, ebx
    mov      dword ptr [ebp + 8], ecx
    lea      ecx, [ebx + edi*4 - 4]
    mov      dword ptr [ebp - 4], edx
    nop      
L_574ef0:
    mov      edx, dword ptr [esi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4]
    mov      edx, dword ptr [ebp - 4]
    mov      dword ptr [ecx + edx], ebx
    mov      edx, dword ptr [esi + 098h]
    fld      dword ptr [edx + eax*4]
    add      eax, 4
    fstp     dword ptr [ecx]
    mov      edx, dword ptr [esi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4 - 0ch]
    mov      edx, dword ptr [ebp + 8]
    mov      dword ptr [edx + 4], ebx
    mov      edx, dword ptr [esi + 098h]
    fld      dword ptr [edx + eax*4 - 0ch]
    sub      ecx, 010h
    fstp     dword ptr [ecx + 0ch]
    mov      edx, dword ptr [esi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4 - 8]
    mov      edx, dword ptr [ebp + 8]
    mov      dword ptr [edx], ebx
    mov      edx, dword ptr [esi + 098h]
    fld      dword ptr [edx + eax*4 - 8]
    fstp     dword ptr [ecx + 8]
    mov      edx, dword ptr [esi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4 - 4]
    mov      edx, dword ptr [ebp + 8]
    mov      dword ptr [edx - 4], ebx
    mov      ebx, dword ptr [esi + 098h]
    fld      dword ptr [ebx + eax*4 - 4]
    sub      edx, 010h
    mov      dword ptr [ebp + 8], edx
    fstp     dword ptr [ecx + 4]
    lea      edx, [edi - 3]
    cmp      eax, edx
    jl       NEAR PTR L_574ef0
    xor      ebx, ebx
L_574f79:
    cmp      eax, edi
    jge      SHORT L_574fb4
    mov      ebx, dword ptr [ebp - 054h]
    mov      edx, dword ptr [ebp - 040h]
    mov      ecx, edi
    sub      ecx, eax
    sub      edx, ebx
    lea      ecx, [ebx + ecx*4 - 4]
    mov      dword ptr [ebp - 4], edx
L_574f90:
    mov      edx, dword ptr [esi + 068h]
    mov      ebx, dword ptr [ebp + 0ch]
    sub      ebx, dword ptr [edx + eax*4]
    mov      edx, dword ptr [ebp - 4]
    mov      dword ptr [edx + ecx], ebx
    mov      edx, dword ptr [esi + 098h]
    fld      dword ptr [edx + eax*4]
    inc      eax
    fstp     dword ptr [ecx]
    sub      ecx, 4
    cmp      eax, edi
    jl       SHORT L_574f90
    xor      ebx, ebx
L_574fb4:
    push     ebx
    push     ebx
    lea      ecx, [ebp - 018h]
    call     BinaryBlockCtor
    mov      ecx, dword ptr [ebp - 8]
    mov      ecx, dword ptr [ecx + 0c0h]
    lea      eax, [ebp - 018h]
    push     eax
    call     SetBinaryBlock
    cmp      dword ptr [ebp - 010h], ebx
    jl       SHORT L_574fec
    mov      eax, dword ptr [ebp - 018h]
    cmp      eax, ebx
    je       SHORT L_574fec
    mov      edx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [edx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_574fec:
    mov      eax, dword ptr [esi + 05ch]
    cmp      eax, ebx
    je       NEAR PTR L_575073
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 078h]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    test     eax, eax
    setne    al
    cmp      al, bl
    je       SHORT L_575073
    cmp      dword ptr [esi + 08ch], edi
    jne      SHORT L_575073
    mov      dword ptr [ebp - 020h], ebx
    cmp      edi, ebx
    je       SHORT L_575052
    jle      SHORT L_57502b
    push     edi
    lea      ecx, [ebp - 02ch]
    call     GrowInt
L_57502b:
    mov      eax, dword ptr [ebp - 020h]
    add      eax, edi
    mov      dword ptr [ebp - 020h], eax
    sub      eax, edi
    cmp      eax, ebx
    jle      SHORT L_575052
    cmp      edi, ebx
    jle      SHORT L_575052
    add      eax, eax
    add      eax, eax
    push     eax
    mov      eax, dword ptr [ebp - 02ch]
    push     eax
    lea      ecx, [eax + edi*4]
    push     ecx
    call     MoveMemory
    add      esp, 0ch
L_575052:
    xor      eax, eax
    cmp      edi, ebx
    jle      SHORT L_575073
    mov      edx, dword ptr [ebp - 02ch]
    lea      ecx, [edx + edi*4 - 4]
    nop      
L_575060:
    mov      edx, dword ptr [esi + 080h]
    mov      edx, dword ptr [edx + eax*4]
    mov      dword ptr [ecx], edx
    inc      eax
    sub      ecx, 4
    cmp      eax, edi
    jl       SHORT L_575060
L_575073:
    mov      eax, dword ptr [ebp - 034h]
    mov      ecx, dword ptr [ebp - 040h]
    mov      edi, dword ptr [ebp - 8]
    push     eax
    push     ecx
    lea      ecx, [edi + 068h]
    call     CopyTimeArray
    mov      edx, dword ptr [ebp - 048h]
    mov      eax, dword ptr [ebp - 054h]
    push     edx
    push     eax
    lea      ecx, [edi + 098h]
    call     CopyFloatArray
    mov      ecx, dword ptr [ebp - 020h]
    mov      edx, dword ptr [ebp - 02ch]
    push     ecx
    push     edx
    lea      ecx, [edi + 080h]
    call     CopyIntArray
    mov      eax, dword ptr [esi + 060h]
    mov      dword ptr [edi + 060h], eax
    mov      cl, byte ptr [esi + 064h]
    mov      byte ptr [edi + 064h], cl
    mov      dl, byte ptr [esi + 065h]
    mov      byte ptr [edi + 065h], dl
    mov      eax, dword ptr [esi]
    mov      edx, dword ptr [eax + 0d0h]
    mov      ecx, esi
    call     edx
    test     al, al
    je       SHORT L_5750da
    mov      eax, dword ptr [edi]
    mov      edx, dword ptr [eax + 0c8h]
    mov      ecx, edi
    call     edx
L_5750da:
    cmp      dword ptr [ebp - 024h], ebx
    jl       SHORT L_5750f6
    mov      eax, dword ptr [ebp - 02ch]
    cmp      eax, ebx
    je       SHORT L_5750f6
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_5750f6:
    cmp      dword ptr [ebp - 038h], ebx
    jl       SHORT L_575112
    mov      eax, dword ptr [ebp - 040h]
    cmp      eax, ebx
    je       SHORT L_575112
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_575112:
    cmp      dword ptr [ebp - 04ch], ebx
    jl       SHORT L_57512e
    mov      eax, dword ptr [ebp - 054h]
    cmp      eax, ebx
    je       SHORT L_57512e
    mov      ecx, dword ptr [__imp_g_pMemAlloc]
    mov      ecx, dword ptr [ecx]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 014h]
    call     eax
L_57512e:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
CopyLayerReverse_float ENDP
END
