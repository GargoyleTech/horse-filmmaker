; Float BlendTowardsPasted.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN GrowFloatStorage:NEAR
EXTERN SpliceTimeArray:NEAR
EXTERN SpliceFloatArray:NEAR
EXTERN SamplePastedFloat:NEAR
EXTERN FindKey:NEAR
EXTERN GetFloatValue:NEAR
EXTERN MoveBytes:NEAR
EXTERN TimeFraction:NEAR
EXTERN DestroyFloatVector:NEAR
EXTERN __imp__g_pMemAlloc:BYTE
EXTERN FloatOne:BYTE
.code
PUBLIC _FloatBlendPasted
_FloatBlendPasted PROC
    push ebp
    mov ebp, esp
    sub esp, 060h
    push edi
    mov edi, ecx
    mov eax, dword ptr [edi + 074h]
    mov dword ptr [ebp - 8], edi
    mov dword ptr [ebp - 02Ch], eax
    test eax, eax
    je NEAR PTR L_02f4
    mov eax, dword ptr [ebp + 0Ch]
    push ebx
    mov ebx, dword ptr [eax + 0Ch]
    mov dword ptr [ebp - 024h], ebx
    test ebx, ebx
    je NEAR PTR L_02f3
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push esi
    lea esi, [ebx*4]
    push esi
    mov dword ptr [ebp - 048h], ebx
    mov dword ptr [ebp - 044h], 0
    call eax
    xor ecx, ecx
    mov dword ptr [ebp - 040h], ecx
    mov dword ptr [ebp - 058h], ecx
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov dword ptr [ebp - 04Ch], eax
    mov dword ptr [ebp - 03Ch], eax
    mov eax, dword ptr [edx + 4]
    push esi
    mov dword ptr [ebp - 05Ch], ebx
    call eax
    mov esi, dword ptr [ebp + 8]
    mov ecx, dword ptr [esi]
    mov ebx, eax
    push ecx
    mov ecx, edi
    mov dword ptr [ebp - 060h], ebx
    mov dword ptr [ebp - 054h], 0
    mov dword ptr [ebp - 050h], ebx
    call FindKey
    mov edi, eax
    mov dword ptr [ebp - 018h], eax
    test edi, edi
    js SHORT L_00a0
    mov edx, ecx
    mov eax, dword ptr [edx + 068h]
    mov ecx, dword ptr [eax + edi*4]
    cmp ecx, dword ptr [esi]
    jge SHORT L_00a4
L_00a0:
    inc edi
    mov dword ptr [ebp - 018h], edi
L_00a4:
    xor ecx, ecx
    mov dword ptr [ebp - 0Ch], edi
    mov dword ptr [ebp - 4], ecx
    jmp SHORT L_00b3
    mov edi, edi
L_00b0:
    mov edi, dword ptr [ebp - 018h]
L_00b3:
    mov eax, dword ptr [ebp - 0Ch]
    cmp eax, dword ptr [ebp - 02Ch]
    jl SHORT L_00e2
    cmp ecx, dword ptr [ebp - 024h]
    jge NEAR PTR L_02a1
    mov dword ptr [ebp - 030h], 07FFFFFFFh
    lea eax, [ebp - 030h]
L_00ce:
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 014h], edx
    cmp ecx, dword ptr [ebp - 024h]
    jge SHORT L_00ed
    mov eax, dword ptr [ebp + 0Ch]
    mov eax, dword ptr [eax]
    lea eax, [eax + ecx*4]
    jmp SHORT L_00f7
L_00e2:
    mov edx, dword ptr [ebp - 8]
    mov edx, dword ptr [edx + 068h]
    lea eax, [edx + eax*4]
    jmp SHORT L_00ce
L_00ed:
    mov dword ptr [ebp - 034h], 07FFFFFFFh
    lea eax, [ebp - 034h]
L_00f7:
    mov esi, dword ptr [eax]
    mov dword ptr [ebp - 020h], esi
    lea eax, [ebp - 014h]
    cmp edx, esi
    jl SHORT L_0106
    lea eax, [ebp - 020h]
L_0106:
    mov edi, dword ptr [eax]
    mov eax, dword ptr [ebp + 8]
    cmp edi, dword ptr [eax]
    jl NEAR PTR L_0283
    cmp edi, dword ptr [eax + 0Ch]
    jg NEAR PTR L_029e
    movss xmm0, dword ptr [ebp + 014h]
    movss dword ptr [ebp - 01Ch], xmm0
    cmp edi, dword ptr [eax + 4]
    jge SHORT L_0132
    mov ecx, dword ptr [eax + 4]
    mov edx, dword ptr [eax]
    jmp SHORT L_013d
L_0132:
    cmp edi, dword ptr [eax + 8]
    jle SHORT L_0153
    mov ecx, dword ptr [eax + 8]
    mov edx, dword ptr [eax + 0Ch]
L_013d:
    push 0
    push ecx
    push edx
    push edi
    call TimeFraction
    fmul dword ptr [ebp + 014h]
    mov ecx, dword ptr [ebp - 4]
    add esp, 010h
    fstp dword ptr [ebp - 01Ch]
L_0153:
    cmp dword ptr [ebp - 014h], esi
    jg SHORT L_016b
    mov eax, dword ptr [ebp - 8]
    mov edx, dword ptr [eax + 098h]
    mov eax, dword ptr [ebp - 0Ch]
    movss xmm0, dword ptr [edx + eax*4]
    jmp SHORT L_017b
L_016b:
    mov ecx, dword ptr [ebp - 8]
    push edi
    call GetFloatValue
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [ebp - 4]
L_017b:
    mov edx, dword ptr [ebp + 010h]
    movss dword ptr [ebp - 028h], xmm0
    cmp esi, dword ptr [ebp - 014h]
    jg SHORT L_0191
    mov eax, dword ptr [edx]
    movss xmm1, dword ptr [eax + ecx*4]
    jmp SHORT L_01aa
L_0191:
    mov eax, dword ptr [ebp + 0Ch]
    push edx
    push eax
    push ecx
    dec ecx
    push ecx
    push edi
    call SamplePastedFloat
    fstp dword ptr [ebp - 038h]
    movss xmm1, dword ptr [ebp - 038h]
    add esp, 014h
L_01aa:
    mov eax, dword ptr [ebp - 040h]
    movss xmm0, dword ptr [FloatOne]
    subss xmm0, dword ptr [ebp - 01Ch]
    mov ecx, dword ptr [ebp - 048h]
    mulss xmm0, dword ptr [ebp - 028h]
    mulss xmm1, dword ptr [ebp - 01Ch]
    lea edx, [eax + 1]
    addss xmm0, xmm1
    movss dword ptr [ebp - 010h], xmm0
    mov esi, eax
    cmp edx, ecx
    jle SHORT L_01ed
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 04Ch]
    call GrowFloatStorage
    movss xmm0, dword ptr [ebp - 010h]
    mov eax, dword ptr [ebp - 040h]
L_01ed:
    mov ecx, dword ptr [ebp - 04Ch]
    inc eax
    mov dword ptr [ebp - 040h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 03Ch], ecx
    test eax, eax
    jle SHORT L_021b
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    movss xmm0, dword ptr [ebp - 010h]
    mov ecx, dword ptr [ebp - 04Ch]
    add esp, 0Ch
L_021b:
    lea eax, [ecx + esi*4]
    test eax, eax
    je SHORT L_0224
    mov dword ptr [eax], edi
L_0224:
    mov eax, dword ptr [ebp - 054h]
    mov ecx, dword ptr [ebp - 05Ch]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle SHORT L_024a
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 060h]
    call GrowFloatStorage
    mov eax, dword ptr [ebp - 054h]
    mov ebx, dword ptr [ebp - 060h]
    movss xmm0, dword ptr [ebp - 010h]
L_024a:
    inc eax
    mov dword ptr [ebp - 054h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 050h], ebx
    test eax, eax
    jle SHORT L_0272
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    movss xmm0, dword ptr [ebp - 010h]
    add esp, 0Ch
L_0272:
    mov ecx, dword ptr [ebp - 4]
    lea eax, [ebx + esi*4]
    mov esi, dword ptr [ebp - 020h]
    test eax, eax
    je SHORT L_0283
    movss dword ptr [eax], xmm0
L_0283:
    mov eax, dword ptr [ebp - 014h]
    cmp esi, eax
    jl SHORT L_0295
    inc dword ptr [ebp - 0Ch]
    cmp esi, eax
    jg NEAR PTR L_00b0
L_0295:
    inc ecx
    mov dword ptr [ebp - 4], ecx
    jmp NEAR PTR L_00b0
L_029e:
    mov edi, dword ptr [ebp - 018h]
L_02a1:
    mov eax, dword ptr [ebp - 0Ch]
    mov edx, dword ptr [ebp - 040h]
    xor ecx, ecx
    dec eax
    test eax, eax
    setle cl
    push edx
    lea esi, [ecx - 1]
    mov ecx, dword ptr [ebp - 8]
    and esi, eax
    mov eax, dword ptr [ebp - 04Ch]
    push eax
    sub esi, edi
    inc esi
    push esi
    add ecx, 068h
    push edi
    push ecx
    call SpliceTimeArray
    mov edx, dword ptr [ebp - 054h]
    mov eax, dword ptr [ebp - 8]
    push edx
    push ebx
    push esi
    add eax, 098h
    push edi
    push eax
    call SpliceFloatArray
    add esp, 028h
    lea ecx, [ebp - 060h]
    call DestroyFloatVector
    lea ecx, [ebp - 04Ch]
    call DestroyFloatVector
    pop esi
L_02f3:
    pop ebx
L_02f4:
    pop edi
    mov esp, ebp
    pop ebp
    ret 014h
_FloatBlendPasted ENDP
END
