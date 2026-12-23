; CDmeTypedLogLayer<bool>::Resample for an explicit interval and range.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
ResampleBool TEXTEQU <?Resample@?$CDmeTypedLogLayer@_N@@UAEXNN_NVDmeTime_t@@1PAH2@Z>
GrowBoolStorage TEXTEQU <?Grow@?$CUtlMemory@_NH@@QAEXH@Z>
GrowFourByteStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EnsureBoolCapacity TEXTEQU <?EnsureCapacity@?$CUtlVector@_NV?$CUtlMemory@_NH@@@@QAEXH@Z>
EnsureTimeCapacity TEXTEQU <?EnsureCapacity@?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAEXH@Z>
SwapCurveTypes TEXTEQU <?SwapArray@?$CDmaArrayBase@HV?$CDmaDataInternal@V?$CUtlVector@HV?$CUtlMemory@HH@@@@@@@@QAEXAAV?$CUtlVector@HV?$CUtlMemory@HH@@@@@Z>
InsertBoolSpace TEXTEQU <?InsertMultipleBefore@?$CDmaArrayBase@_NV?$CDmaDataInternal@V?$CUtlVector@_NV?$CUtlMemory@_NH@@@@@@@@QAEHHH@Z>
SetBoolValues TEXTEQU <?SetMultiple@?$CDmaArrayBase@_NV?$CDmaDataInternal@V?$CUtlVector@_NV?$CUtlMemory@_NH@@@@@@@@QAEXHHPB_N@Z>
SwapBoolValues TEXTEQU <?SwapArray@?$CDmaArrayBase@_NV?$CDmaDataInternal@V?$CUtlVector@_NV?$CUtlMemory@_NH@@@@@@@@QAEXAAV?$CUtlVector@_NV?$CUtlMemory@_NH@@@@@Z>
InsertTimeSpace TEXTEQU <?InsertMultipleBefore@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEHHH@Z>
SetTimeValues TEXTEQU <?SetMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHHPBVDmeTime_t@@@Z>
SwapTimeValues TEXTEQU <?SwapArray@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXAAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@Z>
RemoveBoolValues TEXTEQU <?RemoveMultiple@?$CDmaArrayBase@_NV?$CDmaDataInternal@V?$CUtlVector@_NV?$CUtlMemory@_NH@@@@@@@@QAEXHH@Z>
RemoveTimeValues TEXTEQU <?RemoveMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHH@Z>
ReplaceCurveTypeRange TEXTEQU <movieobjects_replace_curve_type_range>
FindKeyRange TEXTEQU <movieobjects_find_key_range>
ReadBoolValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@_N@@QBEAB_NVDmeTime_t@@@Z>
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
RoundSecondsToTicks TEXTEQU <?RoundSecondsToTMS@DmeTime_t@@CAHN@Z>
FloatToLong TEXTEQU <__ftol2_sse>
CeilSeconds TEXTEQU <_ceil>
DataModel TEXTEQU <?g_pDataModel@@3PAVIDataModel@@A>
One TEXTEQU <__real@3ff0000000000000>
SecondsPerTick TEXTEQU <__real@38d1b717>
FloorSignMask TEXTEQU <__real@8000000000000000>
FloorRoundingBias TEXTEQU <__real@4330000000000000>

EXTERN GrowBoolStorage:NEAR
EXTERN GrowFourByteStorage:NEAR
EXTERN EnsureBoolCapacity:NEAR
EXTERN EnsureTimeCapacity:NEAR
EXTERN SwapCurveTypes:NEAR
EXTERN InsertBoolSpace:NEAR
EXTERN SetBoolValues:NEAR
EXTERN SwapBoolValues:NEAR
EXTERN InsertTimeSpace:NEAR
EXTERN SetTimeValues:NEAR
EXTERN SwapTimeValues:NEAR
EXTERN RemoveBoolValues:NEAR
EXTERN RemoveTimeValues:NEAR
EXTERN ReplaceCurveTypeRange:NEAR
EXTERN FindKeyRange:NEAR
EXTERN ReadBoolValue:NEAR
EXTERN MoveBytes:NEAR
EXTERN RoundSecondsToTicks:NEAR
EXTERN FloatToLong:NEAR
EXTERN CeilSeconds:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN DataModel:DWORD

.rdata$bool_resample_One SEGMENT DWORD READONLY 'DATA'
__real@3ff0000000000000 REAL8 1.0
.rdata$bool_resample_One ENDS

.rdata$bool_resample_SecondsPerTick SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 REAL4 38d1b717r
.rdata$bool_resample_SecondsPerTick ENDS

.rdata$bool_resample_FloorSignMask SEGMENT DWORD READONLY 'DATA'
__real@8000000000000000 QWORD 8000000000000000h
.rdata$bool_resample_FloorSignMask ENDS

.rdata$bool_resample_FloorRoundingBias SEGMENT DWORD READONLY 'DATA'
__real@4330000000000000 REAL8 4330000000000000r
.rdata$bool_resample_FloorRoundingBias ENDS


.code
PUBLIC ResampleBool
ResampleBool PROC
    ; Decompress and resolve the requested time range.
    push ebp
    mov ebp, esp
    sub esp, 048h
    push ebx
    push esi
    mov esi, ecx
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0cch]
    mov dword ptr [ebp - 4], esi
    call edx
    mov dl, byte ptr [ebp + 018h]
    xor ebx, ebx
    test dl, dl
    jne short L554E17
    cmp dword ptr [esi + 074h], ebx
    jne short L554E17
    mov eax, dword ptr [ebp + 024h]
    cmp eax, ebx
    je short L554DFE
    mov dword ptr [eax], ebx
L554DFE:
    mov eax, dword ptr [ebp + 028h]
    cmp eax, ebx
    je near ptr L5553AD
    pop esi
    mov dword ptr [eax], 0ffffffffh
    pop ebx
    mov esp, ebp
    pop ebp
    ret 024h
L554E17:
    mov ecx, dword ptr [ebp + 01ch]
    cmp ecx, 080000000h
    je short L554E2A
    cmp ecx, 080000001h
    jne short L554E48
L554E2A:
    test dl, dl
    jne near ptr L5553AD
    cmp dword ptr [esi + 074h], ebx
    jne short L554E3E
    mov eax, 080000000h
    jmp short L554E43
L554E3E:
    mov eax, dword ptr [esi + 068h]
    mov eax, dword ptr [eax]
L554E43:
    mov ecx, eax
    mov dword ptr [ebp + 01ch], ecx
L554E48:
    mov eax, dword ptr [ebp + 020h]
    cmp eax, 080000000h
    je short L554E59
    cmp eax, 07fffffffh
    jne short L554E79
L554E59:
    test dl, dl
    jne near ptr L5553AD
    mov eax, dword ptr [esi + 074h]
    cmp eax, ebx
    jne short L554E6F
    mov eax, 080000000h
    jmp short L554E76
L554E6F:
    mov edx, dword ptr [esi + 068h]
    mov eax, dword ptr [edx + eax*4 - 4]
L554E76:
    mov dword ptr [ebp + 020h], eax
L554E79:
    movsd xmm3, qword ptr [One]
    divsd xmm3, qword ptr [ebp + 8]
    movsd xmm1, qword ptr [FloorSignMask]
    movsd xmm2, qword ptr [FloorRoundingBias]
    movsd xmm7, qword ptr [One]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mulss xmm0, dword ptr [SecondsPerTick]
    cvtps2pd xmm0, xmm0
    subsd xmm0, qword ptr [ebp + 010h]
    mulsd xmm0, xmm3
    andpd xmm1, xmm0
    movapd xmm4, xmm1
    movapd xmm1, xmm0
    xorpd xmm1, xmm4
    cmpltsd xmm1, xmm2
    andpd xmm2, xmm1
    movapd xmm1, xmm0
    orpd xmm2, xmm4
    addsd xmm1, xmm2
    subsd xmm1, xmm2
    movapd xmm2, xmm1
    subsd xmm2, xmm0
    xorps xmm0, xmm0
    cvtsi2ss xmm0, eax
    mulss xmm0, dword ptr [SecondsPerTick]
    push edi
    cvtps2pd xmm0, xmm0
    subsd xmm0, qword ptr [ebp + 010h]
    cmpnlesd xmm2, xmm4
    andpd xmm2, xmm7
    sub esp, 8
    subsd xmm1, xmm2
    mulsd xmm0, xmm3
    cvttsd2si edi, xmm1
    movsd qword ptr [esp], xmm0
    call CeilSeconds
    call FloatToLong
    xorps xmm0, xmm0
    lea esi, [edi + 1]
    cvtsi2sd xmm0, esi
    mulsd xmm0, qword ptr [ebp + 8]
    addsd xmm0, qword ptr [ebp + 010h]
    mov dword ptr [ebp + 018h], eax
    movsd qword ptr [esp], xmm0
    call RoundSecondsToTicks
    add esp, 8
    cmp eax, dword ptr [ebp + 01ch]
    xorps xmm0, xmm0
    cmovle edi, esi
    mov esi, dword ptr [ebp + 018h]
    dec esi
    cvtsi2sd xmm0, esi
    mulsd xmm0, qword ptr [ebp + 8]
    addsd xmm0, qword ptr [ebp + 010h]
    sub esp, 8
    movsd qword ptr [esp], xmm0
    call RoundSecondsToTicks
    add esp, 8
    cmp eax, dword ptr [ebp + 020h]
    jl short L554F80
    mov dword ptr [ebp + 018h], esi
L554F80:
    mov esi, dword ptr [ebp + 018h]
    sub esi, edi
    inc esi
    push esi
    lea ecx, [ebp - 020h]
    mov dword ptr [ebp - 048h], ebx
    mov dword ptr [ebp - 044h], ebx
    mov dword ptr [ebp - 040h], ebx
    mov dword ptr [ebp - 03ch], ebx
    mov dword ptr [ebp - 038h], ebx
    mov dword ptr [ebp - 020h], ebx
    mov dword ptr [ebp - 01ch], ebx
    mov dword ptr [ebp - 018h], ebx
    mov dword ptr [ebp - 014h], ebx
    mov dword ptr [ebp - 010h], ebx
    mov dword ptr [ebp - 034h], ebx
    mov dword ptr [ebp - 030h], ebx
    mov dword ptr [ebp - 02ch], ebx
    mov dword ptr [ebp - 028h], ebx
    mov dword ptr [ebp - 024h], ebx
    ; Allocate parallel Boolean and time sample buffers.
    call EnsureBoolCapacity
    push esi
    lea ecx, [ebp - 048h]
    call EnsureTimeCapacity
    mov dword ptr [ebp - 8], edi
    cmp edi, dword ptr [ebp + 018h]
    jg near ptr L555137
L554FD1:
    movd xmm0, dword ptr [ebp - 8]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [ebp + 8]
    addsd xmm0, qword ptr [ebp + 010h]
    sub esp, 8
    movsd qword ptr [esp], xmm0
    call RoundSecondsToTicks
    add esp, 8
    mov dword ptr [ebp - 0ch], eax
    cmp eax, dword ptr [ebp + 020h]
    jle short L555001
    lea eax, [ebp + 020h]
    jmp short L55500C
L555001:
    cmp eax, dword ptr [ebp + 01ch]
    lea eax, [ebp + 01ch]
    jl short L55500C
    lea eax, [ebp - 0ch]
L55500C:
    mov edi, dword ptr [eax]
    mov eax, dword ptr [ebp - 03ch]
    mov ecx, dword ptr [ebp - 044h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L55502C
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 048h]
    call GrowFourByteStorage
    mov eax, dword ptr [ebp - 03ch]
L55502C:
    mov ecx, dword ptr [ebp - 048h]
    inc eax
    mov dword ptr [ebp - 03ch], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 038h], ecx
    cmp eax, ebx
    jle short L555055
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    mov ecx, dword ptr [ebp - 048h]
    add esp, 0ch
L555055:
    lea esi, [ecx + esi*4]
    cmp esi, ebx
    je short L55505E
    mov dword ptr [esi], edi
L55505E:
    mov ecx, dword ptr [ebp - 4]
    push edi
    ; Read the sampled Boolean into the value buffer.
    call ReadBoolValue
    mov ecx, dword ptr [ebp - 01ch]
    mov edi, eax
    mov eax, dword ptr [ebp - 014h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L555087
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 020h]
    call GrowBoolStorage
    mov eax, dword ptr [ebp - 014h]
L555087:
    mov ecx, dword ptr [ebp - 020h]
    inc eax
    mov dword ptr [ebp - 014h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 010h], ecx
    cmp eax, ebx
    jle short L5550A9
    add ecx, esi
    push eax
    push ecx
    inc ecx
    push ecx
    call MoveBytes
    mov ecx, dword ptr [ebp - 020h]
    add esp, 0ch
L5550A9:
    add esi, ecx
    cmp esi, ebx
    je short L5550B3
    mov al, byte ptr [edi]
    mov byte ptr [esi], al
L5550B3:
    mov ecx, dword ptr [ebp - 4]
    mov eax, dword ptr [ecx + 05ch]
    cmp eax, ebx
    je short L555127
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L555127
    mov eax, dword ptr [ebp - 028h]
    mov ecx, dword ptr [ebp - 030h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L5550F5
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 034h]
    call GrowFourByteStorage
    mov eax, dword ptr [ebp - 028h]
L5550F5:
    mov ecx, dword ptr [ebp - 034h]
    inc eax
    mov dword ptr [ebp - 028h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 024h], ecx
    cmp eax, ebx
    jle short L55511E
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    mov ecx, dword ptr [ebp - 034h]
    add esp, 0ch
L55511E:
    lea esi, [ecx + esi*4]
    cmp esi, ebx
    je short L555127
    mov dword ptr [esi], ebx
L555127:
    mov eax, dword ptr [ebp - 8]
    inc eax
    mov dword ptr [ebp - 8], eax
    cmp eax, dword ptr [ebp + 018h]
    jle near ptr L554FD1
L555137:
    mov ecx, dword ptr [ebp - 4]
    mov esi, dword ptr [ecx + 074h]
    cmp esi, ebx
    je near ptr L55525D
    mov edx, dword ptr [ebp + 020h]
    mov ebx, ecx
    mov eax, dword ptr [ebx + 068h]
    mov ecx, dword ptr [ebp + 01ch]
    add ebx, 068h
    cmp ecx, dword ptr [eax]
    jg short L555161
    cmp edx, dword ptr [eax + esi*4 - 4]
    jge near ptr L55525D
L555161:
    lea eax, [ebp + 014h]
    push eax
    lea eax, [ebp + 018h]
    push eax
    push edx
    push ecx
    mov ecx, dword ptr [ebp - 4]
    ; Replace keys in range, or swap complete buffers into the layer.
    call FindKeyRange
    mov eax, dword ptr [ebp - 03ch]
    mov edi, dword ptr [ebp + 014h]
    mov ecx, dword ptr [ebp - 048h]
    mov esi, dword ptr [ebp + 018h]
    mov dword ptr [ebp + 0ch], eax
    mov dword ptr [ebp - 0ch], ecx
    cmp edi, eax
    jl short L5551A7
    push ecx
    push eax
    push esi
    mov ecx, ebx
    call SetTimeValues
    mov eax, dword ptr [ebp + 0ch]
    mov ecx, edi
    sub ecx, eax
    push ecx
    add eax, esi
    push eax
    mov ecx, ebx
    call RemoveTimeValues
    jmp short L5551C5
L5551A7:
    sub eax, edi
    push eax
    lea edx, [esi + edi]
    push edx
    mov ecx, ebx
    call InsertTimeSpace
    mov eax, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp + 0ch]
    push eax
    push ecx
    push esi
    mov ecx, ebx
    call SetTimeValues
L5551C5:
    mov eax, dword ptr [ebp - 014h]
    mov ebx, dword ptr [ebp - 4]
    mov ecx, dword ptr [ebp - 020h]
    add ebx, 098h
    mov dword ptr [ebp + 018h], eax
    mov dword ptr [ebp + 0ch], ecx
    cmp edi, eax
    jl short L5551FC
    push ecx
    push eax
    push esi
    mov ecx, ebx
    call SetBoolValues
    mov eax, dword ptr [ebp + 018h]
    mov edx, edi
    sub edx, eax
    push edx
    add eax, esi
    push eax
    mov ecx, ebx
    call RemoveBoolValues
    jmp short L55521A
L5551FC:
    sub eax, edi
    push eax
    lea eax, [esi + edi]
    push eax
    mov ecx, ebx
    call InsertBoolSpace
    mov ecx, dword ptr [ebp + 0ch]
    mov edx, dword ptr [ebp + 018h]
    push ecx
    push edx
    push esi
    mov ecx, ebx
    call SetBoolValues
L55521A:
    mov ebx, dword ptr [ebp - 4]
    mov eax, dword ptr [ebx + 05ch]
    test eax, eax
    je short L555254
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L555254
    mov eax, dword ptr [ebp - 028h]
    mov ecx, dword ptr [ebp - 034h]
    push eax
    push ecx
    push edi
    push esi
    sub ebx, -080h
    push ebx
    call ReplaceCurveTypeRange
    add esp, 014h
L555254:
    mov edx, dword ptr [ebp - 03ch]
    lea edi, [esi + edx - 1]
    jmp short L5552B1
L55525D:
    mov edi, dword ptr [ebp - 4]
    lea eax, [ebp - 048h]
    lea ecx, [edi + 068h]
    push eax
    call SwapTimeValues
    lea edx, [ebp - 020h]
    lea ecx, [edi + 098h]
    push edx
    call SwapBoolValues
    mov eax, dword ptr [edi + 05ch]
    test eax, eax
    je short L5552AB
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L5552AB
    lea eax, [ebp - 034h]
    push eax
    lea ecx, [edi + 080h]
    call SwapCurveTypes
L5552AB:
    mov edi, dword ptr [edi + 074h]
    xor esi, esi
    dec edi
L5552B1:
    mov eax, dword ptr [ebp + 024h]
    xor ecx, ecx
    cmp eax, ecx
    je short L5552BC
    mov dword ptr [eax], esi
L5552BC:
    mov eax, dword ptr [ebp + 028h]
    cmp eax, ecx
    je short L5552C5
    mov dword ptr [eax], edi
L5552C5:
    mov eax, dword ptr [ebp - 034h]
    mov dword ptr [ebp - 028h], ecx
    pop edi
    cmp dword ptr [ebp - 02ch], ecx
    jl short L5552EF
    cmp eax, ecx
    je short L5552EA
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    mov dword ptr [ebp - 034h], eax
L5552EA:
    xor ecx, ecx
    mov dword ptr [ebp - 030h], ecx
L5552EF:
    mov dword ptr [ebp - 024h], eax
    cmp dword ptr [ebp - 02ch], ecx
    jl short L555317
    cmp eax, ecx
    je short L555312
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 034h], 0
L555312:
    xor ecx, ecx
    mov dword ptr [ebp - 030h], ecx
L555317:
    mov eax, dword ptr [ebp - 020h]
    mov dword ptr [ebp - 014h], ecx
    cmp dword ptr [ebp - 018h], ecx
    jl short L555340
    cmp eax, ecx
    je short L55533B
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    mov dword ptr [ebp - 020h], eax
L55533B:
    xor ecx, ecx
    mov dword ptr [ebp - 01ch], ecx
L555340:
    mov dword ptr [ebp - 010h], eax
    cmp dword ptr [ebp - 018h], ecx
    jl short L555368
    cmp eax, ecx
    je short L555363
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 020h], 0
L555363:
    xor ecx, ecx
    mov dword ptr [ebp - 01ch], ecx
L555368:
    mov eax, dword ptr [ebp - 048h]
    mov dword ptr [ebp - 03ch], ecx
    cmp dword ptr [ebp - 040h], ecx
    jl short L555391
    cmp eax, ecx
    je short L55538C
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    mov dword ptr [ebp - 048h], eax
L55538C:
    xor ecx, ecx
    mov dword ptr [ebp - 044h], ecx
L555391:
    mov dword ptr [ebp - 038h], eax
    cmp dword ptr [ebp - 040h], ecx
    jl short L5553AD
    cmp eax, ecx
    je short L5553AD
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L5553AD:
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 024h
ResampleBool ENDP
END
