; CDmeTypedLogLayer<Vector4D>::CopyLayerReverse.
.686p
.xmm
.model flat
option casemap:none

EXTERN ConstructBinaryBlock:NEAR
EXTERN CopyIndexArray:NEAR
EXTERN CopyTimeArray:NEAR
EXTERN CopyTypedArray:NEAR
EXTERN GrowIndexMemory:NEAR
EXTERN InsertTimeValues:NEAR
EXTERN InsertTypedValues:NEAR
EXTERN MoveBytes:NEAR
EXTERN SetBinaryBlock:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN DataModel:DWORD

.code
PUBLIC CopyVector4DLayerReverse
CopyVector4DLayerReverse PROC
    push ebp
    mov ebp, esp
    sub esp, 058h
    push ebx
    xor ebx, ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, dword ptr [esi + 074h]
    push edi
    mov dword ptr [ebp - 8], ecx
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
    mov dword ptr [ebp - 0ch], edi
    mov dword ptr [ebp - 038h], ebx
    call InsertTimeValues
    push edi
    push ebx
    lea ecx, [ebp - 058h]
    mov dword ptr [ebp - 04ch], ebx
    call InsertTypedValues
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    je short loc_09a
    xor eax, eax
    cmp edi, ebx
    jle near ptr loc_24d
    mov ecx, dword ptr [ebp - 044h]
    lea ecx, [ecx + edi*4 - 4]
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h ; alignment LEA
loc_080:
    mov edx, dword ptr [esi + 068h]
    mov ebx, dword ptr [ebp + 0ch]
    sub ebx, dword ptr [edx + eax*4]
    inc eax
    mov dword ptr [ecx], ebx
    sub ecx, 4
    cmp eax, edi
    jl short loc_080
    xor ebx, ebx
    jmp near ptr loc_24d
loc_09a:
    xor ecx, ecx
    cmp edi, 4
    jl near ptr loc_1ad
    mov eax, dword ptr [ebp - 044h]
    lea edx, [eax + edi*4 - 8]
    mov eax, dword ptr [ebp - 058h]
    add edi, edi
    mov dword ptr [ebp - 4], ebx
    mov dword ptr [ebp + 8], edx
    lea eax, [eax + edi*8 - 8]
    jmp short loc_0c0
    db 08dh, 049h, 000h ; alignment LEA
loc_0c0:
    mov edx, dword ptr [esi + 068h]
    mov edi, dword ptr [ebp + 0ch]
    sub edi, dword ptr [edx + ecx*4]
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [edx + 4], edi
    mov edx, dword ptr [esi + 098h]
    fld dword ptr [ebx + edx]
    add edx, ebx
    fstp dword ptr [eax - 8]
    add ecx, 4
    fld dword ptr [edx + 4]
    sub eax, 040h
    fstp dword ptr [eax + 03ch]
    fld dword ptr [edx + 8]
    fstp dword ptr [eax + 040h]
    fld dword ptr [edx + 0ch]
    fstp dword ptr [eax + 044h]
    mov edx, dword ptr [esi + 068h]
    mov edi, dword ptr [ebp + 0ch]
    sub edi, dword ptr [edx + ecx*4 - 0ch]
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [edx], edi
    mov edx, dword ptr [esi + 098h]
    fld dword ptr [ebx + edx + 010h]
    lea edx, [ebx + edx + 010h]
    fstp dword ptr [eax + 028h]
    mov ebx, dword ptr [ebp - 4]
    fld dword ptr [edx + 4]
    fstp dword ptr [eax + 02ch]
    fld dword ptr [edx + 8]
    fstp dword ptr [eax + 030h]
    fld dword ptr [edx + 0ch]
    fstp dword ptr [eax + 034h]
    mov edx, dword ptr [esi + 068h]
    mov edi, dword ptr [ebp + 0ch]
    sub edi, dword ptr [edx + ecx*4 - 8]
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [edx - 4], edi
    mov edi, dword ptr [esi + 098h]
    mov edx, dword ptr [ebp - 4]
    fld dword ptr [edx + edi + 020h]
    lea edx, [edx + edi + 020h]
    fstp dword ptr [eax + 018h]
    fld dword ptr [edx + 4]
    fstp dword ptr [eax + 01ch]
    fld dword ptr [edx + 8]
    fstp dword ptr [eax + 020h]
    fld dword ptr [edx + 0ch]
    fstp dword ptr [eax + 024h]
    mov edx, dword ptr [esi + 068h]
    mov edi, dword ptr [ebp + 0ch]
    sub edi, dword ptr [edx + ecx*4 - 4]
    mov edx, dword ptr [ebp + 8]
    sub dword ptr [ebp + 8], 010h
    mov dword ptr [edx - 8], edi
    mov edx, dword ptr [esi + 098h]
    lea edi, [ebx + 030h]
    fld dword ptr [edi + edx]
    add edx, edi
    mov edi, dword ptr [ebp - 0ch]
    fstp dword ptr [eax + 8]
    fld dword ptr [edx + 4]
    add ebx, 040h
    fstp dword ptr [eax + 0ch]
    mov dword ptr [ebp - 4], ebx
    fld dword ptr [edx + 8]
    fstp dword ptr [eax + 010h]
    fld dword ptr [edx + 0ch]
    lea edx, [edi - 3]
    fstp dword ptr [eax + 014h]
    cmp ecx, edx
    jl near ptr loc_0c0
    xor ebx, ebx
loc_1ad:
    cmp ecx, edi
    jge short loc_215
    mov eax, ecx
    shl eax, 4
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp - 044h]
    mov edx, edi
    sub edx, ecx
    lea eax, [eax + edx*4 - 4]
    mov dword ptr [ebp + 8], eax
    mov eax, dword ptr [ebp - 058h]
    add edx, edx
    lea edx, [eax + edx*8 - 8]
loc_1d0:
    mov eax, dword ptr [esi + 068h]
    mov ebx, dword ptr [ebp + 0ch]
    sub ebx, dword ptr [eax + ecx*4]
    mov eax, dword ptr [ebp + 8]
    sub dword ptr [ebp + 8], 4
    mov dword ptr [eax], ebx
    mov eax, dword ptr [esi + 098h]
    mov ebx, dword ptr [ebp - 4]
    fld dword ptr [ebx + eax]
    add eax, ebx
    fstp dword ptr [edx - 8]
    inc ecx
    fld dword ptr [eax + 4]
    add ebx, 010h
    fstp dword ptr [edx - 4]
    sub edx, 010h
    fld dword ptr [eax + 8]
    mov dword ptr [ebp - 4], ebx
    fstp dword ptr [edx + 010h]
    fld dword ptr [eax + 0ch]
    fstp dword ptr [edx + 014h]
    cmp ecx, edi
    jl short loc_1d0
    xor ebx, ebx
loc_215:
    push ebx
    push ebx
    lea ecx, [ebp - 01ch]
    call ConstructBinaryBlock
    mov edx, dword ptr [ebp - 8]
    lea ecx, [ebp - 01ch]
    push ecx
    mov ecx, dword ptr [edx + 0c0h]
    call SetBinaryBlock
    cmp dword ptr [ebp - 014h], ebx
    jl short loc_24d
    mov eax, dword ptr [ebp - 01ch]
    cmp eax, ebx
    je short loc_24d
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_24d:
    mov eax, dword ptr [esi + 05ch]
    cmp eax, ebx
    je short loc_2d3
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    cmp al, bl
    je short loc_2d3
    cmp dword ptr [esi + 08ch], edi
    jne short loc_2d3
    mov dword ptr [ebp - 024h], ebx
    cmp edi, ebx
    je short loc_2af
    jle short loc_288
    push edi
    lea ecx, [ebp - 030h]
    call GrowIndexMemory
loc_288:
    mov eax, dword ptr [ebp - 024h]
    add eax, edi
    mov dword ptr [ebp - 024h], eax
    sub eax, edi
    cmp eax, ebx
    jle short loc_2af
    cmp edi, ebx
    jle short loc_2af
    add eax, eax
    add eax, eax
    push eax
    mov eax, dword ptr [ebp - 030h]
    push eax
    lea ecx, [eax + edi*4]
    push ecx
    call MoveBytes
    add esp, 0ch
loc_2af:
    xor eax, eax
    cmp edi, ebx
    jle short loc_2d3
    mov edx, dword ptr [ebp - 030h]
    lea ecx, [edx + edi*4 - 4]
    db 08dh, 064h, 024h, 000h ; alignment LEA
loc_2c0:
    mov edx, dword ptr [esi + 080h]
    mov edx, dword ptr [edx + eax*4]
    mov dword ptr [ecx], edx
    inc eax
    sub ecx, 4
    cmp eax, edi
    jl short loc_2c0
loc_2d3:
    mov eax, dword ptr [ebp - 038h]
    mov ecx, dword ptr [ebp - 044h]
    mov edi, dword ptr [ebp - 8]
    push eax
    push ecx
    lea ecx, [edi + 068h]
    call CopyTimeArray
    mov edx, dword ptr [ebp - 04ch]
    mov eax, dword ptr [ebp - 058h]
    push edx
    push eax
    lea ecx, [edi + 098h]
    call CopyTypedArray
    mov ecx, dword ptr [ebp - 024h]
    mov edx, dword ptr [ebp - 030h]
    push ecx
    push edx
    lea ecx, [edi + 080h]
    call CopyIndexArray
    mov eax, dword ptr [esi + 060h]
    mov dword ptr [edi + 060h], eax
    mov cl, byte ptr [esi + 064h]
    mov byte ptr [edi + 064h], cl
    mov dl, byte ptr [esi + 065h]
    mov byte ptr [edi + 065h], dl
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    je short loc_33a
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 0c8h]
    mov ecx, edi
    call edx
loc_33a:
    cmp dword ptr [ebp - 028h], ebx
    jl short loc_356
    mov eax, dword ptr [ebp - 030h]
    cmp eax, ebx
    je short loc_356
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_356:
    cmp dword ptr [ebp - 03ch], ebx
    jl short loc_372
    mov eax, dword ptr [ebp - 044h]
    cmp eax, ebx
    je short loc_372
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_372:
    cmp dword ptr [ebp - 050h], ebx
    jl short loc_38e
    mov eax, dword ptr [ebp - 058h]
    cmp eax, ebx
    je short loc_38e
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_38e:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 8
CopyVector4DLayerReverse ENDP
END
