; CDmeTypedLogLayer<Vector>::CopyLayerReverse.
.686p
.xmm
.model flat
option casemap:none

EXTERN ConstructBinaryBlock:NEAR
EXTERN CopyIndexArray:NEAR
EXTERN CopyTimeArray:NEAR
EXTERN CopyTypedArray:NEAR
EXTERN ExtractCompressedAnimValue:NEAR
EXTERN GrowIndexMemory:NEAR
EXTERN InsertTimeValues:NEAR
EXTERN InsertTypedValues:NEAR
EXTERN MoveBytes:NEAR
EXTERN SetBinaryBlock:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN DataModel:DWORD

.code
PUBLIC CopyVectorLayerReverse
CopyVectorLayerReverse PROC
    push ebp
    mov ebp, esp
    sub esp, 058h
    push ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    mov ebx, dword ptr [esi + 074h]
    push edi
    xor edi, edi
    push ebx
    mov dword ptr [ebp - 0ch], ecx
    push edi
    lea ecx, [ebp - 044h]
    mov dword ptr [ebp - 058h], edi
    mov dword ptr [ebp - 054h], edi
    mov dword ptr [ebp - 050h], edi
    mov dword ptr [ebp - 048h], edi
    mov dword ptr [ebp - 044h], edi
    mov dword ptr [ebp - 040h], edi
    mov dword ptr [ebp - 03ch], edi
    mov dword ptr [ebp - 034h], edi
    mov dword ptr [ebp - 030h], edi
    mov dword ptr [ebp - 02ch], edi
    mov dword ptr [ebp - 028h], edi
    mov dword ptr [ebp - 024h], edi
    mov dword ptr [ebp - 020h], edi
    mov dword ptr [ebp - 4], ebx
    mov dword ptr [ebp - 038h], edi
    call InsertTimeValues
    push ebx
    push edi
    lea ecx, [ebp - 058h]
    mov dword ptr [ebp - 04ch], edi
    call InsertTypedValues
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    je near ptr loc_15a
    xor eax, eax
    mov dword ptr [ebp - 4], eax
    cmp ebx, edi
    jle near ptr loc_2f7
    mov ecx, dword ptr [ebp - 044h]
    lea edx, [ecx + ebx*4 - 4]
    mov dword ptr [ebp - 8], edx
    mov edx, dword ptr [ebp - 058h]
    lea ecx, [ebx + ebx*2]
    lea ecx, [edx + ecx*4 - 4]
    mov dword ptr [ebp + 8], ecx
    jmp short loc_095
loc_092:
    mov eax, dword ptr [ebp - 4]
loc_095:
    mov edx, dword ptr [esi + 068h]
    mov ecx, dword ptr [ebp + 0ch]
    sub ecx, dword ptr [edx + eax*4]
    mov edx, dword ptr [ebp - 8]
    mov dword ptr [edx], ecx
    mov ecx, dword ptr [ebp + 8]
    mov edi, dword ptr [esi + 0b0h]
    movss xmm0, dword ptr [edi]
    add ecx, -8
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [edi + 020h]
    push ecx
    push eax
    call ExtractCompressedAnimValue
    mov eax, dword ptr [ebp + 8]
    mov edx, dword ptr [edi + 018h]
    movss xmm0, dword ptr [edi + 4]
    add esp, 010h
    add eax, -4
    push eax
    mov eax, dword ptr [ebp - 4]
    push ecx
    movss dword ptr [esp], xmm0
    add edx, edi
    push edx
    push eax
    call ExtractCompressedAnimValue
    mov ecx, dword ptr [ebp + 8]
    mov edx, dword ptr [edi + 01ch]
    movss xmm0, dword ptr [edi + 8]
    mov eax, dword ptr [ebp - 4]
    add esp, 010h
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    add edx, edi
    push edx
    push eax
    call ExtractCompressedAnimValue
    mov eax, dword ptr [ebp + 8]
    movss xmm0, dword ptr [edi + 0ch]
    addss xmm0, dword ptr [eax - 8]
    mov ecx, dword ptr [ebp - 4]
    sub dword ptr [ebp - 8], 4
    movss dword ptr [eax - 8], xmm0
    movss xmm0, dword ptr [edi + 010h]
    addss xmm0, dword ptr [eax - 4]
    movss dword ptr [eax - 4], xmm0
    movss xmm0, dword ptr [edi + 014h]
    addss xmm0, dword ptr [eax]
    inc ecx
    movss dword ptr [eax], xmm0
    sub eax, 0ch
    add esp, 010h
    mov dword ptr [ebp - 4], ecx
    mov dword ptr [ebp + 8], eax
    cmp ecx, ebx
    jl near ptr loc_092
    xor edi, edi
    jmp near ptr loc_2f7
loc_15a:
    xor ecx, ecx
    cmp ebx, 4
    jl near ptr loc_253
    mov edx, dword ptr [ebp - 044h]
    lea eax, [edx + ebx*4 - 8]
    mov dword ptr [ebp + 8], eax
    mov eax, dword ptr [ebp - 058h]
    lea edx, [ebx + ebx*2]
    mov dword ptr [ebp - 8], edi
    lea eax, [eax + edx*4 - 4]
    db 08dh, 064h, 024h, 000h ; alignment LEA
loc_180:
    mov edx, dword ptr [esi + 068h]
    mov ebx, dword ptr [ebp + 0ch]
    sub ebx, dword ptr [edx + ecx*4]
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [edx + 4], ebx
    mov edx, dword ptr [esi + 098h]
    fld dword ptr [edi + edx]
    add ecx, 4
    fstp dword ptr [eax - 8]
    sub eax, 030h
    fld dword ptr [edi + edx + 4]
    fstp dword ptr [eax + 02ch]
    fld dword ptr [edi + edx + 8]
    fstp dword ptr [eax + 030h]
    mov edx, dword ptr [esi + 068h]
    mov ebx, dword ptr [ebp + 0ch]
    sub ebx, dword ptr [edx + ecx*4 - 0ch]
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [edx], ebx
    mov edx, dword ptr [esi + 098h]
    fld dword ptr [edx + edi + 0ch]
    lea edi, [edx + edi + 0ch]
    fstp dword ptr [eax + 01ch]
    mov ebx, dword ptr [ebp - 4]
    fld dword ptr [edi + 4]
    fstp dword ptr [eax + 020h]
    fld dword ptr [edi + 8]
    fstp dword ptr [eax + 024h]
    mov edx, dword ptr [esi + 068h]
    mov edi, dword ptr [ebp + 0ch]
    sub edi, dword ptr [edx + ecx*4 - 8]
    mov edx, dword ptr [ebp + 8]
    mov dword ptr [edx - 4], edi
    mov edi, dword ptr [esi + 098h]
    mov edx, dword ptr [ebp - 8]
    fld dword ptr [edi + edx + 018h]
    lea edx, [edi + edx + 018h]
    fstp dword ptr [eax + 010h]
    fld dword ptr [edx + 4]
    fstp dword ptr [eax + 014h]
    fld dword ptr [edx + 8]
    fstp dword ptr [eax + 018h]
    mov edx, dword ptr [esi + 068h]
    mov edi, dword ptr [ebp + 0ch]
    sub edi, dword ptr [edx + ecx*4 - 4]
    mov edx, dword ptr [ebp + 8]
    sub dword ptr [ebp + 8], 010h
    mov dword ptr [edx - 8], edi
    mov edx, dword ptr [esi + 098h]
    mov edi, dword ptr [ebp - 8]
    fld dword ptr [edi + edx + 024h]
    add edi, 030h
    fstp dword ptr [eax + 4]
    mov dword ptr [ebp - 8], edi
    fld dword ptr [edi + edx - 8]
    fstp dword ptr [eax + 8]
    fld dword ptr [edi + edx - 4]
    lea edx, [ebx - 3]
    fstp dword ptr [eax + 0ch]
    cmp ecx, edx
    jl near ptr loc_180
    xor edi, edi
loc_253:
    cmp ecx, ebx
    jge short loc_2bf
    mov edx, dword ptr [ebp - 044h]
    lea eax, [ecx + ecx*2]
    add eax, eax
    add eax, eax
    mov dword ptr [ebp - 8], eax
    mov eax, ebx
    sub eax, ecx
    lea edx, [edx + eax*4 - 4]
    mov dword ptr [ebp + 8], edx
    mov edx, dword ptr [ebp - 058h]
    lea eax, [eax + eax*2]
    lea edx, [edx + eax*4 - 4]
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h ; alignment LEA
loc_280:
    mov eax, dword ptr [esi + 068h]
    mov edi, dword ptr [ebp + 0ch]
    sub edi, dword ptr [eax + ecx*4]
    mov eax, dword ptr [ebp + 8]
    sub dword ptr [ebp + 8], 4
    mov dword ptr [eax], edi
    mov eax, dword ptr [esi + 098h]
    mov edi, dword ptr [ebp - 8]
    fld dword ptr [edi + eax]
    inc ecx
    fstp dword ptr [edx - 8]
    add edi, 0ch
    fld dword ptr [edi + eax - 8]
    sub edx, 0ch
    fstp dword ptr [edx + 8]
    mov dword ptr [ebp - 8], edi
    fld dword ptr [edi + eax - 4]
    fstp dword ptr [edx + 0ch]
    cmp ecx, ebx
    jl short loc_280
    xor edi, edi
loc_2bf:
    push edi
    push edi
    lea ecx, [ebp - 01ch]
    call ConstructBinaryBlock
    mov edx, dword ptr [ebp - 0ch]
    lea ecx, [ebp - 01ch]
    push ecx
    mov ecx, dword ptr [edx + 0c0h]
    call SetBinaryBlock
    cmp dword ptr [ebp - 014h], edi
    jl short loc_2f7
    mov eax, dword ptr [ebp - 01ch]
    cmp eax, edi
    je short loc_2f7
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_2f7:
    mov eax, dword ptr [esi + 05ch]
    cmp eax, edi
    je near ptr loc_383
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short loc_383
    cmp dword ptr [esi + 08ch], ebx
    jne short loc_383
    mov dword ptr [ebp - 024h], edi
    cmp ebx, edi
    je short loc_35d
    jle short loc_336
    push ebx
    lea ecx, [ebp - 030h]
    call GrowIndexMemory
loc_336:
    mov eax, dword ptr [ebp - 024h]
    add eax, ebx
    mov dword ptr [ebp - 024h], eax
    sub eax, ebx
    cmp eax, edi
    jle short loc_35d
    cmp ebx, edi
    jle short loc_35d
    add eax, eax
    add eax, eax
    push eax
    mov eax, dword ptr [ebp - 030h]
    push eax
    lea ecx, [eax + ebx*4]
    push ecx
    call MoveBytes
    add esp, 0ch
loc_35d:
    xor eax, eax
    cmp ebx, edi
    jle short loc_383
    mov edx, dword ptr [ebp - 030h]
    lea ecx, [edx + ebx*4 - 4]
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; alignment LEA
loc_370:
    mov edx, dword ptr [esi + 080h]
    mov edx, dword ptr [edx + eax*4]
    mov dword ptr [ecx], edx
    inc eax
    sub ecx, 4
    cmp eax, ebx
    jl short loc_370
loc_383:
    mov eax, dword ptr [ebp - 038h]
    mov ecx, dword ptr [ebp - 044h]
    mov ebx, dword ptr [ebp - 0ch]
    push eax
    push ecx
    lea ecx, [ebx + 068h]
    call CopyTimeArray
    mov edx, dword ptr [ebp - 04ch]
    mov eax, dword ptr [ebp - 058h]
    push edx
    push eax
    lea ecx, [ebx + 098h]
    call CopyTypedArray
    mov ecx, dword ptr [ebp - 024h]
    mov edx, dword ptr [ebp - 030h]
    push ecx
    push edx
    lea ecx, [ebx + 080h]
    call CopyIndexArray
    mov eax, dword ptr [esi + 060h]
    mov dword ptr [ebx + 060h], eax
    mov cl, byte ptr [esi + 064h]
    mov byte ptr [ebx + 064h], cl
    mov dl, byte ptr [esi + 065h]
    mov byte ptr [ebx + 065h], dl
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    je short loc_3ea
    mov eax, dword ptr [ebx]
    mov edx, dword ptr [eax + 0c8h]
    mov ecx, ebx
    call edx
loc_3ea:
    cmp dword ptr [ebp - 028h], edi
    jl short loc_406
    mov eax, dword ptr [ebp - 030h]
    cmp eax, edi
    je short loc_406
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_406:
    cmp dword ptr [ebp - 03ch], edi
    jl short loc_422
    mov eax, dword ptr [ebp - 044h]
    cmp eax, edi
    je short loc_422
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_422:
    cmp dword ptr [ebp - 050h], edi
    jl short loc_43e
    mov eax, dword ptr [ebp - 058h]
    cmp eax, edi
    je short loc_43e
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_43e:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 8
CopyVectorLayerReverse ENDP
END
