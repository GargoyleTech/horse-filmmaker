; CDmeTypedLogLayer<VMatrix>::Resample for an explicit interval and range.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
ResampleMatrix TEXTEQU <?Resample@?$CDmeTypedLogLayer@VVMatrix@@@@UAEXNN_NVDmeTime_t@@1PAH2@Z>
GrowMatrixStorage TEXTEQU <?Grow@?$CUtlMemory@VVMatrix@@H@@QAEXH@Z>
GrowFourByteStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EnsureMatrixCapacity TEXTEQU <?EnsureCapacity@?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@QAEXH@Z>
EnsureTimeCapacity TEXTEQU <?EnsureCapacity@?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAEXH@Z>
SwapCurveTypes TEXTEQU <?SwapArray@?$CDmaArrayBase@HV?$CDmaDataInternal@V?$CUtlVector@HV?$CUtlMemory@HH@@@@@@@@QAEXAAV?$CUtlVector@HV?$CUtlMemory@HH@@@@@Z>
InsertMatrixSpace TEXTEQU <?InsertMultipleBefore@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEHHH@Z>
SetMatrixValues TEXTEQU <?SetMultiple@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHHPBVVMatrix@@@Z>
SwapMatrixValues TEXTEQU <?SwapArray@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXAAV?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@Z>
InsertTimeSpace TEXTEQU <?InsertMultipleBefore@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEHHH@Z>
SetTimeValues TEXTEQU <?SetMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHHPBVDmeTime_t@@@Z>
SwapTimeValues TEXTEQU <?SwapArray@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXAAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@Z>
RemoveMatrixValues TEXTEQU <?RemoveMultiple@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHH@Z>
RemoveTimeValues TEXTEQU <?RemoveMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHH@Z>
ReplaceCurveTypeRange TEXTEQU <movieobjects_replace_curve_type_range>
FindKeyRange TEXTEQU <movieobjects_find_key_range>
ReadMatrixValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z>
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
RoundSecondsToTicks TEXTEQU <?RoundSecondsToTMS@DmeTime_t@@CAHN@Z>
FloatToLong TEXTEQU <__ftol2_sse>
CeilSeconds TEXTEQU <_ceil>
DataModel TEXTEQU <?g_pDataModel@@3PAVIDataModel@@A>
One TEXTEQU <__real@3ff0000000000000>
SecondsPerTick TEXTEQU <__real@38d1b717>
FloorSignMask TEXTEQU <__real@8000000000000000>
FloorRoundingBias TEXTEQU <__real@4330000000000000>

EXTERN GrowMatrixStorage:NEAR
EXTERN GrowFourByteStorage:NEAR
EXTERN EnsureMatrixCapacity:NEAR
EXTERN EnsureTimeCapacity:NEAR
EXTERN SwapCurveTypes:NEAR
EXTERN InsertMatrixSpace:NEAR
EXTERN SetMatrixValues:NEAR
EXTERN SwapMatrixValues:NEAR
EXTERN InsertTimeSpace:NEAR
EXTERN SetTimeValues:NEAR
EXTERN SwapTimeValues:NEAR
EXTERN RemoveMatrixValues:NEAR
EXTERN RemoveTimeValues:NEAR
EXTERN ReplaceCurveTypeRange:NEAR
EXTERN FindKeyRange:NEAR
EXTERN ReadMatrixValue:NEAR
EXTERN MoveBytes:NEAR
EXTERN RoundSecondsToTicks:NEAR
EXTERN FloatToLong:NEAR
EXTERN CeilSeconds:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN DataModel:DWORD

.rdata$matrix_resample_One SEGMENT DWORD READONLY 'DATA'
__real@3ff0000000000000 REAL8 1.0
.rdata$matrix_resample_One ENDS

.rdata$matrix_resample_SecondsPerTick SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 REAL4 38d1b717r
.rdata$matrix_resample_SecondsPerTick ENDS

.rdata$matrix_resample_FloorSignMask SEGMENT DWORD READONLY 'DATA'
__real@8000000000000000 QWORD 8000000000000000h
.rdata$matrix_resample_FloorSignMask ENDS

.rdata$matrix_resample_FloorRoundingBias SEGMENT DWORD READONLY 'DATA'
__real@4330000000000000 REAL8 4330000000000000r
.rdata$matrix_resample_FloorRoundingBias ENDS

; Stack arguments and local vector fields. The compiler reuses argument slots.
ARG_SAMPLE_INTERVAL EQU 8
ARG_GRID_ORIGIN EQU 10h
ARG_START_TICK EQU 1ch
ARG_END_TICK EQU 20h
ARG_FIRST_KEY_OUT EQU 24h
ARG_LAST_KEY_OUT EQU 28h
LAYER_THIS EQU -4
SAMPLE_INDEX EQU -8
REUSED_TIME_SLOT EQU -0ch
MATRIX_ELEMENTS EQU -10h
MATRIX_COUNT EQU -14h
MATRIX_GROW_SIZE EQU -18h
MATRIX_CAPACITY EQU -1ch
MATRIX_STORAGE EQU -20h
CURVE_ELEMENTS EQU -24h
CURVE_COUNT EQU -28h
CURVE_GROW_SIZE EQU -2ch
CURVE_CAPACITY EQU -30h
CURVE_STORAGE EQU -34h
TIME_ELEMENTS EQU -38h
TIME_COUNT EQU -3ch
TIME_GROW_SIZE EQU -40h
TIME_CAPACITY EQU -44h
TIME_STORAGE EQU -48h
ARG_SENTINEL_MODE EQU 18h
LAST_SAMPLE_INDEX EQU ARG_SENTINEL_MODE
FIRST_REPLACED_KEY EQU ARG_SENTINEL_MODE
NEW_MATRIX_COUNT EQU ARG_SENTINEL_MODE
REPLACED_KEY_COUNT EQU 14h
NEW_TIME_COUNT EQU 0ch
NEW_MATRIX_DATA EQU NEW_TIME_COUNT
SAMPLE_TICK EQU REUSED_TIME_SLOT
NEW_TIME_DATA EQU REUSED_TIME_SLOT
LAYER_OWNER_LOG EQU 5ch
LAYER_TIMES EQU 68h
LAYER_KEY_COUNT EQU 74h
OWNER_CURVE_INFO_HANDLE EQU 78h
LAYER_CURVE_TYPES EQU 80h
LAYER_VALUES EQU 98h
DECOMPRESS_SLOT EQU 0cch
GET_ELEMENT_SLOT EQU 48h
ALLOCATOR_FREE_SLOT EQU 14h
INVALID_TIME EQU 80000000h
MINIMUM_TIME EQU 80000001h
MAXIMUM_TIME EQU 7fffffffh
MATRIX_FLOAT_COUNT EQU 10h
MATRIX_SIZE EQU 40h
MATRIX_SIZE_SHIFT EQU 6

.code
PUBLIC ResampleMatrix
ResampleMatrix PROC
    ; Decompress existing matrix keys and handle an empty nonsentinel request.
    push ebp
    mov ebp, esp
    sub esp, 48h
    push ebx
    push esi
    mov esi, ecx
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + DECOMPRESS_SLOT]
    mov dword ptr [ebp + LAYER_THIS], esi
    call edx
    mov dl, byte ptr [ebp + ARG_SENTINEL_MODE]
    xor ebx, ebx
    test dl, dl
    jne short resolve_start_time
    cmp dword ptr [esi + LAYER_KEY_COUNT], ebx
    jne short resolve_start_time
    mov eax, dword ptr [ebp + ARG_FIRST_KEY_OUT]
    cmp eax, ebx
    je short write_empty_last_key
    mov dword ptr [eax], ebx

write_empty_last_key:
    mov eax, dword ptr [ebp + ARG_LAST_KEY_OUT]
    cmp eax, ebx
    je near ptr return_from_resample
    pop esi
    mov dword ptr [eax], 0ffffffffh
    pop ebx
    mov esp, ebp
    pop ebp
    ret 24h

resolve_start_time:
    ; Resolve sentinels to the first and last key times when allowed.
    mov ecx, dword ptr [ebp + ARG_START_TICK]
    cmp ecx, INVALID_TIME
    je short check_start_sentinel
    cmp ecx, MINIMUM_TIME
    jne short resolve_end_time

check_start_sentinel:
    test dl, dl
    jne near ptr return_from_resample
    cmp dword ptr [esi + LAYER_KEY_COUNT], ebx
    jne short read_first_layer_time
    mov eax, INVALID_TIME
    jmp short save_start_time

read_first_layer_time:
    mov eax, dword ptr [esi + LAYER_TIMES]
    mov eax, dword ptr [eax]

save_start_time:
    mov ecx, eax
    mov dword ptr [ebp + ARG_START_TICK], ecx

resolve_end_time:
    mov eax, dword ptr [ebp + ARG_END_TICK]
    cmp eax, INVALID_TIME
    je short check_end_sentinel
    cmp eax, MAXIMUM_TIME
    jne short compute_sample_indices

check_end_sentinel:
    test dl, dl
    jne near ptr return_from_resample
    mov eax, dword ptr [esi + LAYER_KEY_COUNT]
    cmp eax, ebx
    jne short read_last_layer_time
    mov eax, INVALID_TIME
    jmp short save_end_time

read_last_layer_time:
    mov edx, dword ptr [esi + LAYER_TIMES]
    mov eax, dword ptr [edx + eax*4 - 4]

save_end_time:
    mov dword ptr [ebp + ARG_END_TICK], eax

compute_sample_indices:
    ; Convert the endpoints to grid indices. Floor the start inline and ceil the end.
    movsd xmm3, qword ptr [One]
    divsd xmm3, qword ptr [ebp + ARG_SAMPLE_INTERVAL]
    movsd xmm1, qword ptr [FloorSignMask]
    movsd xmm2, qword ptr [FloorRoundingBias]
    movsd xmm7, qword ptr [One]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mulss xmm0, dword ptr [SecondsPerTick]
    cvtps2pd xmm0, xmm0
    subsd xmm0, qword ptr [ebp + ARG_GRID_ORIGIN]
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
    subsd xmm0, qword ptr [ebp + ARG_GRID_ORIGIN]
    cmpnlesd xmm2, xmm4
    andpd xmm2, xmm7
    sub esp, 8
    subsd xmm1, xmm2
    mulsd xmm0, xmm3
    cvttsd2si edi, xmm1
    movsd qword ptr [esp], xmm0
    call CeilSeconds
    call FloatToLong

    ; Move an adjacent grid index inward when its rounded tick falls inside the request.
    xorps xmm0, xmm0
    lea esi, [edi + 1]
    cvtsi2sd xmm0, esi
    mulsd xmm0, qword ptr [ebp + ARG_SAMPLE_INTERVAL]
    addsd xmm0, qword ptr [ebp + ARG_GRID_ORIGIN]
    mov dword ptr [ebp + LAST_SAMPLE_INDEX], eax
    movsd qword ptr [esp], xmm0
    call RoundSecondsToTicks
    add esp, 8
    cmp eax, dword ptr [ebp + ARG_START_TICK]
    xorps xmm0, xmm0
    cmovle edi, esi
    mov esi, dword ptr [ebp + LAST_SAMPLE_INDEX]
    dec esi
    cvtsi2sd xmm0, esi
    mulsd xmm0, qword ptr [ebp + ARG_SAMPLE_INTERVAL]
    addsd xmm0, qword ptr [ebp + ARG_GRID_ORIGIN]
    sub esp, 8
    movsd qword ptr [esp], xmm0
    call RoundSecondsToTicks
    add esp, 8
    cmp eax, dword ptr [ebp + ARG_END_TICK]
    jl short prepare_sample_vectors
    mov dword ptr [ebp + LAST_SAMPLE_INDEX], esi

prepare_sample_vectors:
    ; Reserve parallel sample time and matrix vectors.
    mov esi, dword ptr [ebp + LAST_SAMPLE_INDEX]
    sub esi, edi
    inc esi
    push esi
    lea ecx, [ebp + MATRIX_STORAGE]
    mov dword ptr [ebp + TIME_STORAGE], ebx
    mov dword ptr [ebp + TIME_CAPACITY], ebx
    mov dword ptr [ebp + TIME_GROW_SIZE], ebx
    mov dword ptr [ebp + TIME_COUNT], ebx
    mov dword ptr [ebp + TIME_ELEMENTS], ebx
    mov dword ptr [ebp + MATRIX_STORAGE], ebx
    mov dword ptr [ebp + MATRIX_CAPACITY], ebx
    mov dword ptr [ebp + MATRIX_GROW_SIZE], ebx
    mov dword ptr [ebp + MATRIX_COUNT], ebx
    mov dword ptr [ebp + MATRIX_ELEMENTS], ebx
    mov dword ptr [ebp + CURVE_STORAGE], ebx
    mov dword ptr [ebp + CURVE_CAPACITY], ebx
    mov dword ptr [ebp + CURVE_GROW_SIZE], ebx
    mov dword ptr [ebp + CURVE_COUNT], ebx
    mov dword ptr [ebp + CURVE_ELEMENTS], ebx
    call EnsureMatrixCapacity
    push esi
    lea ecx, [ebp + TIME_STORAGE]
    call EnsureTimeCapacity
    mov dword ptr [ebp + SAMPLE_INDEX], edi
    cmp edi, dword ptr [ebp + LAST_SAMPLE_INDEX]
    jg near ptr update_layer

sample_key:
    ; Round and clamp the sample time before appending it to the temporary time vector.
    movd xmm0, dword ptr [ebp + SAMPLE_INDEX]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [ebp + ARG_SAMPLE_INTERVAL]
    addsd xmm0, qword ptr [ebp + ARG_GRID_ORIGIN]
    sub esp, 8
    movsd qword ptr [esp], xmm0
    call RoundSecondsToTicks
    add esp, 8
    mov dword ptr [ebp + SAMPLE_TICK], eax
    cmp eax, dword ptr [ebp + ARG_END_TICK]
    jle short clamp_to_start
    lea eax, [ebp + ARG_END_TICK]
    jmp short use_sample_time

clamp_to_start:
    cmp eax, dword ptr [ebp + ARG_START_TICK]
    lea eax, [ebp + ARG_START_TICK]
    jl short use_sample_time
    lea eax, [ebp + SAMPLE_TICK]

use_sample_time:
    mov edi, dword ptr [eax]
    mov eax, dword ptr [ebp + TIME_COUNT]
    mov ecx, dword ptr [ebp + TIME_CAPACITY]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short increment_time_count
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp + TIME_STORAGE]
    call GrowFourByteStorage
    mov eax, dword ptr [ebp + TIME_COUNT]

increment_time_count:
    mov ecx, dword ptr [ebp + TIME_STORAGE]
    inc eax
    mov dword ptr [ebp + TIME_COUNT], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp + TIME_ELEMENTS], ecx
    cmp eax, ebx
    jle short store_sample_time
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    mov ecx, dword ptr [ebp + TIME_STORAGE]
    add esp, 0ch

store_sample_time:
    lea esi, [ecx + esi*4]
    cmp esi, ebx
    je short read_sample_value
    mov dword ptr [esi], edi

read_sample_value:
    ; Copy a sampled VMatrix into the temporary value vector.
    mov ecx, dword ptr [ebp + LAYER_THIS]
    push edi
    call ReadMatrixValue
    mov ecx, dword ptr [ebp + MATRIX_CAPACITY]
    mov esi, eax
    mov eax, dword ptr [ebp + MATRIX_COUNT]
    lea edx, [eax + 1]
    mov edi, eax
    cmp edx, ecx
    jle short increment_matrix_count
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp + MATRIX_STORAGE]
    call GrowMatrixStorage
    mov eax, dword ptr [ebp + MATRIX_COUNT]

increment_matrix_count:
    mov ecx, dword ptr [ebp + MATRIX_STORAGE]
    inc eax
    mov dword ptr [ebp + MATRIX_COUNT], eax
    sub eax, edi
    dec eax
    mov dword ptr [ebp + MATRIX_ELEMENTS], ecx
    cmp eax, ebx
    jle short store_sample_matrix
    mov edx, edi
    shl edx, MATRIX_SIZE_SHIFT
    shl eax, MATRIX_SIZE_SHIFT
    add ecx, edx
    push eax
    push ecx
    add ecx, MATRIX_SIZE
    push ecx
    call MoveBytes
    mov ecx, dword ptr [ebp + MATRIX_STORAGE]
    add esp, 0ch

store_sample_matrix:
    shl edi, MATRIX_SIZE_SHIFT
    add edi, ecx
    je short check_curve_info
    mov ecx, MATRIX_FLOAT_COUNT
    rep movsd

check_curve_info:
    ; Append a zero curve type if the owner resolves to a curve-info element.
    mov eax, dword ptr [ebp + LAYER_THIS]
    mov eax, dword ptr [eax + LAYER_OWNER_LOG]
    cmp eax, ebx
    je short advance_sample
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + OWNER_CURVE_INFO_HANDLE]
    mov edx, dword ptr [edx + GET_ELEMENT_SLOT]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short advance_sample
    mov eax, dword ptr [ebp + CURVE_COUNT]
    mov ecx, dword ptr [ebp + CURVE_CAPACITY]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short increment_curve_count
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp + CURVE_STORAGE]
    call GrowFourByteStorage
    mov eax, dword ptr [ebp + CURVE_COUNT]

increment_curve_count:
    mov ecx, dword ptr [ebp + CURVE_STORAGE]
    inc eax
    mov dword ptr [ebp + CURVE_COUNT], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp + CURVE_ELEMENTS], ecx
    cmp eax, ebx
    jle short store_default_curve_type
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    mov ecx, dword ptr [ebp + CURVE_STORAGE]
    add esp, 0ch

store_default_curve_type:
    lea esi, [ecx + esi*4]
    cmp esi, ebx
    je short advance_sample
    mov dword ptr [esi], ebx

advance_sample:
    mov eax, dword ptr [ebp + SAMPLE_INDEX]
    inc eax
    mov dword ptr [ebp + SAMPLE_INDEX], eax
    cmp eax, dword ptr [ebp + LAST_SAMPLE_INDEX]
    jle near ptr sample_key

update_layer:
    ; Keep keys outside the requested interval when only part of the layer is covered.
    mov ecx, dword ptr [ebp + LAYER_THIS]
    mov esi, dword ptr [ecx + LAYER_KEY_COUNT]
    cmp esi, ebx
    je near ptr swap_full_layer_arrays
    mov edx, dword ptr [ebp + ARG_END_TICK]
    mov ebx, ecx
    mov eax, dword ptr [ebx + LAYER_TIMES]
    mov ecx, dword ptr [ebp + ARG_START_TICK]
    add ebx, LAYER_TIMES
    cmp ecx, dword ptr [eax]
    jg short find_replaced_key_range
    cmp edx, dword ptr [eax + esi*4 - 4]
    jge near ptr swap_full_layer_arrays

find_replaced_key_range:
    lea eax, [ebp + REPLACED_KEY_COUNT]
    push eax
    lea eax, [ebp + FIRST_REPLACED_KEY]
    push eax
    push edx
    push ecx
    mov ecx, dword ptr [ebp + LAYER_THIS]
    call FindKeyRange

    ; Replace the existing times, inserting or removing slots as needed.
    mov eax, dword ptr [ebp + TIME_COUNT]
    mov edi, dword ptr [ebp + REPLACED_KEY_COUNT]
    mov ecx, dword ptr [ebp + TIME_STORAGE]
    mov esi, dword ptr [ebp + FIRST_REPLACED_KEY]
    mov dword ptr [ebp + NEW_TIME_COUNT], eax
    mov dword ptr [ebp + NEW_TIME_DATA], ecx
    cmp edi, eax
    jl short expand_time_range
    push ecx
    push eax
    push esi
    mov ecx, ebx
    call SetTimeValues
    mov eax, dword ptr [ebp + NEW_TIME_COUNT]
    mov ecx, edi
    sub ecx, eax
    push ecx
    add eax, esi
    push eax
    mov ecx, ebx
    call RemoveTimeValues
    jmp short update_matrix_range

expand_time_range:
    sub eax, edi
    push eax
    lea edx, [edi + esi*1]
    push edx
    mov ecx, ebx
    call InsertTimeSpace
    mov eax, dword ptr [ebp + NEW_TIME_DATA]
    mov ecx, dword ptr [ebp + NEW_TIME_COUNT]
    push eax
    push ecx
    push esi
    mov ecx, ebx
    call SetTimeValues

update_matrix_range:
    ; Apply the same change to the parallel matrix array.
    mov eax, dword ptr [ebp + MATRIX_COUNT]
    mov ebx, dword ptr [ebp + LAYER_THIS]
    mov ecx, dword ptr [ebp + MATRIX_STORAGE]
    add ebx, LAYER_VALUES
    mov dword ptr [ebp + NEW_MATRIX_COUNT], eax
    mov dword ptr [ebp + NEW_MATRIX_DATA], ecx
    cmp edi, eax
    jl short expand_matrix_range
    push ecx
    push eax
    push esi
    mov ecx, ebx
    call SetMatrixValues
    mov eax, dword ptr [ebp + NEW_MATRIX_COUNT]
    mov edx, edi
    sub edx, eax
    push edx
    add eax, esi
    push eax
    mov ecx, ebx
    call RemoveMatrixValues
    jmp short update_curve_types

expand_matrix_range:
    sub eax, edi
    push eax
    lea eax, [edi + esi*1]
    push eax
    mov ecx, ebx
    call InsertMatrixSpace
    mov ecx, dword ptr [ebp + NEW_MATRIX_DATA]
    mov edx, dword ptr [ebp + NEW_MATRIX_COUNT]
    push ecx
    push edx
    push esi
    mov ecx, ebx
    call SetMatrixValues

update_curve_types:
    ; Update parallel curve types if the layer uses curve info.
    mov ebx, dword ptr [ebp + LAYER_THIS]
    mov eax, dword ptr [ebx + LAYER_OWNER_LOG]
    test eax, eax
    je short finish_range_update
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + OWNER_CURVE_INFO_HANDLE]
    mov edx, dword ptr [edx + GET_ELEMENT_SLOT]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short finish_range_update
    mov eax, dword ptr [ebp + CURVE_COUNT]
    mov ecx, dword ptr [ebp + CURVE_STORAGE]
    push eax
    push ecx
    push edi
    push esi
    sub ebx, -LAYER_CURVE_TYPES
    push ebx
    call ReplaceCurveTypeRange
    add esp, 14h

finish_range_update:
    mov edx, dword ptr [ebp + TIME_COUNT]
    lea edi, [edx + esi*1 - 1]
    jmp short write_first_output

swap_full_layer_arrays:
    ; Swap the temporary vectors into the layer when replacing all keys.
    mov edi, dword ptr [ebp + LAYER_THIS]
    lea eax, [ebp + TIME_STORAGE]
    lea ecx, [edi + LAYER_TIMES]
    push eax
    call SwapTimeValues
    lea edx, [ebp + MATRIX_STORAGE]
    lea ecx, [edi + LAYER_VALUES]
    push edx
    call SwapMatrixValues
    mov eax, dword ptr [edi + LAYER_OWNER_LOG]
    test eax, eax
    je short save_full_layer_range
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + OWNER_CURVE_INFO_HANDLE]
    mov edx, dword ptr [edx + GET_ELEMENT_SLOT]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short save_full_layer_range
    lea eax, [ebp + CURVE_STORAGE]
    push eax
    lea ecx, [edi + LAYER_CURVE_TYPES]
    call SwapCurveTypes

save_full_layer_range:
    mov edi, dword ptr [edi + LAYER_KEY_COUNT]
    xor esi, esi
    dec edi

write_first_output:
    ; Return the inclusive key-index range through the optional outputs.
    mov eax, dword ptr [ebp + ARG_FIRST_KEY_OUT]
    xor ecx, ecx
    cmp eax, ecx
    je short write_last_output
    mov dword ptr [eax], esi

write_last_output:
    mov eax, dword ptr [ebp + ARG_LAST_KEY_OUT]
    cmp eax, ecx
    je short destroy_sample_vectors
    mov dword ptr [eax], edi

destroy_sample_vectors:
    ; Destroy temporary vectors using the allocator interface.
    mov eax, dword ptr [ebp + CURVE_STORAGE]
    mov dword ptr [ebp + CURVE_COUNT], ecx
    pop edi
    cmp dword ptr [ebp + CURVE_GROW_SIZE], ecx
    jl short store_curve_elements
    cmp eax, ecx
    je short clear_curve_capacity
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + ALLOCATOR_FREE_SLOT]
    call eax
    xor eax, eax
    mov dword ptr [ebp + CURVE_STORAGE], eax

clear_curve_capacity:
    xor ecx, ecx
    mov dword ptr [ebp + CURVE_CAPACITY], ecx

store_curve_elements:
    mov dword ptr [ebp + CURVE_ELEMENTS], eax
    cmp dword ptr [ebp + CURVE_GROW_SIZE], ecx
    jl short destroy_matrix_values
    cmp eax, ecx
    je short finish_curve_storage
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + ALLOCATOR_FREE_SLOT]
    call eax
    mov dword ptr [ebp + CURVE_STORAGE], 0

finish_curve_storage:
    xor ecx, ecx
    mov dword ptr [ebp + CURVE_CAPACITY], ecx

destroy_matrix_values:
    mov eax, dword ptr [ebp + MATRIX_STORAGE]
    mov dword ptr [ebp + MATRIX_COUNT], ecx
    cmp dword ptr [ebp + MATRIX_GROW_SIZE], ecx
    jl short store_matrix_elements
    cmp eax, ecx
    je short clear_matrix_capacity
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + ALLOCATOR_FREE_SLOT]
    call eax
    xor eax, eax
    mov dword ptr [ebp + MATRIX_STORAGE], eax

clear_matrix_capacity:
    xor ecx, ecx
    mov dword ptr [ebp + MATRIX_CAPACITY], ecx

store_matrix_elements:
    mov dword ptr [ebp + MATRIX_ELEMENTS], eax
    cmp dword ptr [ebp + MATRIX_GROW_SIZE], ecx
    jl short destroy_sample_times
    cmp eax, ecx
    je short finish_matrix_storage
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + ALLOCATOR_FREE_SLOT]
    call eax
    mov dword ptr [ebp + MATRIX_STORAGE], 0

finish_matrix_storage:
    xor ecx, ecx
    mov dword ptr [ebp + MATRIX_CAPACITY], ecx

destroy_sample_times:
    mov eax, dword ptr [ebp + TIME_STORAGE]
    mov dword ptr [ebp + TIME_COUNT], ecx
    cmp dword ptr [ebp + TIME_GROW_SIZE], ecx
    jl short store_time_elements
    cmp eax, ecx
    je short clear_time_capacity
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + ALLOCATOR_FREE_SLOT]
    call eax
    xor eax, eax
    mov dword ptr [ebp + TIME_STORAGE], eax

clear_time_capacity:
    xor ecx, ecx
    mov dword ptr [ebp + TIME_CAPACITY], ecx

store_time_elements:
    mov dword ptr [ebp + TIME_ELEMENTS], eax
    cmp dword ptr [ebp + TIME_GROW_SIZE], ecx
    jl short return_from_resample
    cmp eax, ecx
    je short return_from_resample
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + ALLOCATOR_FREE_SLOT]
    call eax

return_from_resample:
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 24h
ResampleMatrix ENDP
END
