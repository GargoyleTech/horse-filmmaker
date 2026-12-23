; CDmeTypedLog<VMatrix>::FilterUsingTimeSelection with explicit layer arguments.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
MatrixFilter TEXTEQU <?FilterUsingTimeSelection@?$CDmeTypedLog@VVMatrix@@@@UAEXAAVIUniformRandomStream@@MABVDmeLog_TimeSelection_t@@H_N2PBVCDmeLogLayer@@PAV4@@Z>
AssignMatrix TEXTEQU <??4VMatrix@@QAEAAV0@ABV0@@Z>
SelectionAmount TEXTEQU <?GetAmountForTime@@YAMVDmeTime_t@@ABUTimeSelection_t@@QBH@Z>
UsingCurveTypes TEXTEQU <?IsUsingCurveTypes@CDmeLog@@QBE_NXZ>
DefaultCurveType TEXTEQU <?GetDefaultCurveType@CDmeLog@@QBEHXZ>
GetMatrixKeyValue TEXTEQU <?GetKeyValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@H@Z>
InsertMatrixKey TEXTEQU <?InsertKey@?$CDmeTypedLogLayer@VVMatrix@@@@QAEHVDmeTime_t@@ABVVMatrix@@H_N@Z>
GetMatrixValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z>
SetMatrixKey TEXTEQU <?SetKey@?$CDmeTypedLogLayer@VVMatrix@@@@QAEXVDmeTime_t@@ABVVMatrix@@H_N@Z>
ScaleTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
TimeFraction TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
CheckCookie TEXTEQU <@__security_check_cookie@4>
DataModel TEXTEQU <?g_pDataModel@@3PAVIDataModel@@A>
FullWeight TEXTEQU <__real@3f800000>
HalfInterval TEXTEQU <__real@3f000000>
SmoothIntervalScale TEXTEQU <__real@3f733333>

EXTERN AssignMatrix:NEAR
EXTERN SelectionAmount:NEAR
EXTERN UsingCurveTypes:NEAR
EXTERN DefaultCurveType:NEAR
EXTERN GetMatrixKeyValue:NEAR
EXTERN InsertMatrixKey:NEAR
EXTERN GetMatrixValue:NEAR
EXTERN SetMatrixKey:NEAR
EXTERN ScaleTime:NEAR
EXTERN TimeFraction:NEAR
EXTERN CheckCookie:NEAR
EXTERN DataModel:DWORD
EXTERN ___security_cookie:DWORD

.rdata$matrix_filter_FullWeight SEGMENT DWORD READONLY 'DATA'
__real@3f800000 REAL4 1.0
.rdata$matrix_filter_FullWeight ENDS

.rdata$matrix_filter_HalfInterval SEGMENT DWORD READONLY 'DATA'
__real@3f000000 REAL4 0.5
.rdata$matrix_filter_HalfInterval ENDS

.rdata$matrix_filter_SmoothIntervalScale SEGMENT DWORD READONLY 'DATA'
__real@3f733333 REAL4 3f733333r
.rdata$matrix_filter_SmoothIntervalScale ENDS

; thiscall stack arguments used by this specialization.
ARG_SCALE EQU 0ch
ARG_SELECTION EQU 10h
ARG_FILTER_TYPE EQU 14h
ARG_RESAMPLE EQU 18h
ARG_APPLY_FALLOFF EQU 1ch
ARG_BASE_LAYER EQU 20h
ARG_WRITE_LAYER EQU 24h

; Stable frame offsets.
LOCAL_SECURITY_COOKIE EQU -4
LOCAL_LOG_THIS EQU -214h
LOCAL_SELECTION EQU -210h
LOCAL_BASE_LAYER EQU -21ch
LOCAL_WRITE_LAYER EQU -218h

; Time-selection, layer and vtable fields corroborated by typed SDK code.
SELECTION_INTERVAL EQU 18h
SELECTION_THRESHOLD EQU 20h
LAYER_KEY_COUNT EQU 74h
LAYER_TIMES EQU 68h
LAYER_VALUES EQU 98h
LAYER_VALUE_COUNT EQU 0a4h
CLEAR_KEYS_SLOT EQU 90h
FILTER2_SLOT EQU 0b0h
REMOVE_REDUNDANT_KEYS_SLOT EQU 98h
LOG_CURVE_INFO_HANDLE EQU 78h
GET_ELEMENT_SLOT EQU 48h
CURVE_INFO_DEFAULT_TYPE EQU 5ch

.code
PUBLIC MatrixFilter
MatrixFilter PROC
    ; Validate the selection interval and both layers, then clear the write layer.
    push ebp
    mov ebp, esp
    sub esp, 228h
    mov eax, dword ptr [___security_cookie]
    xor eax, ebp
    mov dword ptr [ebp + LOCAL_SECURITY_COOKIE], eax
    movss xmm0, dword ptr [ebp + ARG_SCALE]
    push esi
    mov esi, dword ptr [ebp + ARG_SELECTION]
    cmp dword ptr [esi + SELECTION_INTERVAL], 0
    push edi
    mov edi, dword ptr [ebp + ARG_BASE_LAYER]
    mov dword ptr [ebp + LOCAL_LOG_THIS], ecx
    mov ecx, dword ptr [ebp + ARG_WRITE_LAYER]
    movss dword ptr [ebp - 220h], xmm0
    mov dword ptr [ebp + LOCAL_SELECTION], esi
    mov dword ptr [ebp + LOCAL_BASE_LAYER], edi
    mov dword ptr [ebp + LOCAL_WRITE_LAYER], ecx
    jle near ptr check_cookie_and_return
    test ecx, ecx
    je near ptr check_cookie_and_return
    test edi, edi
    je near ptr check_cookie_and_return
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + CLEAR_KEYS_SLOT]
    push ebx
    call edx
    movss xmm0, dword ptr [HalfInterval]
    mov eax, dword ptr [esi + SELECTION_INTERVAL]
    push ecx
    lea ecx, [ebp - 20ch]
    movss dword ptr [esp], xmm0
    push ecx
    lea ecx, [ebp - 224h]
    mov dword ptr [ebp - 224h], eax
    call ScaleTime
    mov eax, dword ptr [ebp + ARG_FILTER_TYPE]
    dec eax
    je near ptr begin_jitter_mode
    dec eax
    je near ptr begin_hold_interval_filter
    cmp byte ptr [ebp + ARG_RESAMPLE], 0
    je near ptr copy_existing_smooth_keys
    mov ebx, dword ptr [esi]
    mov eax, dword ptr [esi + 0ch]
    cmp ebx, eax
    jge near ptr run_smooth_filter
    ALIGN 16

sample_smooth_base_tick:
    ; Copy base values at the selected resample ticks, clipping the tick at the right edge.
    mov dword ptr [ebp - 208h], ebx
    cmp ebx, eax
    jle short read_smooth_base_sample
    mov dword ptr [ebp - 208h], eax

read_smooth_base_sample:
    mov edx, dword ptr [ebp - 208h]
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    push edx
    call GetMatrixValue
    mov edx, dword ptr [ebp + LOCAL_LOG_THIS]
    mov edx, dword ptr [edx + LOG_CURVE_INFO_HANDLE]
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 44h]
    rep movsd
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + GET_ELEMENT_SLOT]
    push edx
    call eax
    test eax, eax
    je short smooth_sampling_default_curve
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ebp + LOCAL_LOG_THIS]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + LOG_CURVE_INFO_HANDLE]
    mov edx, dword ptr [edx + GET_ELEMENT_SLOT]
    push eax
    call edx
    mov eax, dword ptr [eax + CURVE_INFO_DEFAULT_TYPE]
    jmp short write_smooth_base_sample

smooth_sampling_default_curve:
    xor eax, eax

write_smooth_base_sample:
    mov ecx, dword ptr [ebp - 208h]
    push 1
    push eax
    lea eax, [ebp - 44h]
    push eax
    push ecx
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    call SetMatrixKey
    mov edx, dword ptr [ebp + LOCAL_SELECTION]
    add ebx, dword ptr [ebp - 224h]
    mov eax, dword ptr [edx + 0ch]
    cmp ebx, eax
    jl near ptr sample_smooth_base_tick
    mov esi, edx
    jmp near ptr run_smooth_filter

copy_existing_smooth_keys:
    ; Without resampling, copy the existing base keys inside the selection.
    mov ecx, dword ptr [edi + LAYER_KEY_COUNT]
    xor ebx, ebx
    mov dword ptr [ebp - 208h], ecx
    test ecx, ecx
    jle short run_smooth_filter
    ALIGN 16

read_existing_smooth_key:
    mov eax, dword ptr [edi + LAYER_TIMES]
    mov eax, dword ptr [eax + ebx*4]
    mov dword ptr [ebp - 20ch], eax
    cmp eax, dword ptr [esi]
    jl short advance_existing_smooth_key
    cmp eax, dword ptr [esi + 0ch]
    jg short advance_existing_smooth_key
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    push ebx
    call GetMatrixKeyValue
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 44h]
    rep movsd
    mov esi, dword ptr [ebp + LOCAL_LOG_THIS]
    mov ecx, esi
    call UsingCurveTypes
    test al, al
    je short smooth_key_default_curve
    mov ecx, esi
    call DefaultCurveType
    jmp short write_existing_smooth_key

smooth_key_default_curve:
    xor eax, eax

write_existing_smooth_key:
    mov edx, dword ptr [ebp - 20ch]
    push 0
    push eax
    lea ecx, [ebp - 44h]
    push ecx
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push edx
    call InsertMatrixKey
    mov edi, dword ptr [ebp + LOCAL_BASE_LAYER]
    mov esi, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [ebp - 208h]

advance_existing_smooth_key:
    inc ebx
    cmp ebx, ecx
    jl short read_existing_smooth_key

run_smooth_filter:
    ; Scale the smoothing interval and dispatch Filter2 on the write layer.
    movss xmm0, dword ptr [SmoothIntervalScale]
    mov eax, dword ptr [esi + 18h]
    push ecx
    lea ecx, [ebp - 228h]
    movss dword ptr [esp], xmm0
    push ecx
    lea ecx, [ebp - 20ch]
    mov dword ptr [ebp - 20ch], eax
    call ScaleTime
    movss xmm0, dword ptr [ebp - 220h]
    mov edx, dword ptr [ebp - 20ch]
    push ecx
    lea eax, [ebp - 220h]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 208h]
    mov dword ptr [ebp - 208h], edx
    call ScaleTime
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 208h]
    mov edx, dword ptr [edx + FILTER2_SLOT]
    push eax
    call edx
    cmp byte ptr [ebp + ARG_APPLY_FALLOFF], 0
    je near ptr finish_smooth_resampling
    cmp byte ptr [ebp + ARG_RESAMPLE], 0
    je near ptr iterate_existing_smooth_falloff
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [eax + 0ch]
    mov dword ptr [ebp - 208h], ecx
    cmp ecx, eax
    jge near ptr finish_smooth_resampling

read_resampled_smooth_falloff:
    ; In the falloff, the VMatrix specialization preserves the original base matrix.
    mov ebx, dword ptr [ebp - 208h]
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    cmp ebx, eax
    cmovg ebx, eax
    push ebx
    call GetMatrixValue
    mov esi, eax
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, 10h
    lea edi, [ebp - 44h]
    rep movsd
    cmp ebx, dword ptr [eax + 4]
    jl short restore_resampled_falloff_value
    mov ecx, eax
    cmp ebx, dword ptr [ecx + 8]
    jle near ptr advance_resampled_falloff_tick

restore_resampled_falloff_value:
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call GetMatrixValue
    mov esi, eax
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    lea edx, [eax + 10h]
    push edx
    push eax
    mov ecx, 10h
    lea edi, [ebp - 84h]
    push ebx
    rep movsd
    call SelectionAmount
    add esp, 0ch
    mov ecx, 10h
    fstp st(0)
    lea esi, [ebp - 44h]
    lea edi, [ebp - 144h]
    lea eax, [ebp - 144h]
    rep movsd
    push eax
    lea ecx, [ebp - 84h]
    call AssignMatrix
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ebp + LOCAL_LOG_THIS]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + LOG_CURVE_INFO_HANDLE]
    mov edx, dword ptr [edx + GET_ELEMENT_SLOT]
    push eax
    call edx
    test eax, eax
    je short resampled_falloff_default_curve
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ebp + LOCAL_LOG_THIS]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [edx + LOG_CURVE_INFO_HANDLE]
    mov eax, dword ptr [eax + GET_ELEMENT_SLOT]
    push edx
    call eax
    mov eax, dword ptr [eax + CURVE_INFO_DEFAULT_TYPE]
    jmp short write_resampled_falloff_value

resampled_falloff_default_curve:
    xor eax, eax

write_resampled_falloff_value:
    push 0
    push eax
    lea ecx, [ebp - 84h]
    push ecx
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call InsertMatrixKey

advance_resampled_falloff_tick:
    mov ecx, dword ptr [ebp - 208h]
    add ecx, dword ptr [ebp - 224h]
    mov edx, dword ptr [ebp + LOCAL_SELECTION]
    mov eax, dword ptr [edx + 0ch]
    mov dword ptr [ebp - 208h], ecx
    cmp ecx, eax
    jl near ptr read_resampled_smooth_falloff

finish_smooth_resampling:
    ; Remove redundant keys when resampling was requested.
    cmp byte ptr [ebp + ARG_RESAMPLE], 0
    je near ptr restore_saved_ebx
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    movss xmm0, dword ptr [eax + SELECTION_THRESHOLD]
    mov edx, dword ptr [edx + REMOVE_REDUNDANT_KEYS_SLOT]
    push 0
    push ecx
    movss dword ptr [esp], xmm0
    call edx
    pop ebx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp + LOCAL_SECURITY_COOKIE]
    xor ecx, ebp
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 20h

iterate_existing_smooth_falloff:
    ; Apply the same falloff behavior to the existing write-layer keys.
    mov eax, dword ptr [ebp + LOCAL_WRITE_LAYER]
    mov eax, dword ptr [eax + 74h]
    mov dword ptr [ebp - 20ch], eax
    mov dword ptr [ebp - 208h], 0
    test eax, eax
    jle near ptr restore_saved_ebx
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [ebp - 208h]
    ALIGN 16

read_existing_smooth_falloff_tick:
    mov edx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    mov edx, dword ptr [edx + 68h]
    mov ebx, dword ptr [edx + ecx*4]
    cmp ebx, dword ptr [eax]
    jl near ptr advance_existing_falloff_key
    cmp ebx, dword ptr [eax + 0ch]
    jg near ptr advance_existing_falloff_key
    cmp ebx, dword ptr [eax + 4]
    jl short restore_existing_falloff_value
    cmp ebx, dword ptr [eax + 8]
    jle near ptr advance_existing_falloff_key

restore_existing_falloff_value:
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    push ebx
    call GetMatrixValue
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 44h]
    rep movsd
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call GetMatrixValue
    mov esi, eax
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, 10h
    lea edi, [ebp - 84h]
    rep movsd
    lea ecx, [eax + 10h]
    push ecx
    push eax
    push ebx
    call SelectionAmount
    add esp, 0ch
    mov ecx, 10h
    fstp st(0)
    lea esi, [ebp - 44h]
    lea edi, [ebp - 1c4h]
    lea edx, [ebp - 1c4h]
    rep movsd
    push edx
    lea ecx, [ebp - 84h]
    call AssignMatrix
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ebp + LOCAL_LOG_THIS]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [edx + 78h]
    mov eax, dword ptr [eax + GET_ELEMENT_SLOT]
    push edx
    call eax
    test eax, eax
    je short existing_falloff_default_curve
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    call DefaultCurveType
    jmp short write_existing_falloff_value

existing_falloff_default_curve:
    xor eax, eax

write_existing_falloff_value:
    push 0
    push eax
    lea ecx, [ebp - 84h]
    push ecx
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call InsertMatrixKey
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [ebp - 208h]

advance_existing_falloff_key:
    inc ecx
    mov dword ptr [ebp - 208h], ecx
    cmp ecx, dword ptr [ebp - 20ch]
    jl near ptr read_existing_smooth_falloff_tick
    pop ebx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp + LOCAL_SECURITY_COOKIE]
    xor ecx, ebp
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 20h

begin_hold_interval_filter:
    ; Filter mode 2 uses the two hold endpoints. Keep the base matrix outside
    ; the hold interval and preserve the left hold matrix on its interior.
    mov eax, dword ptr [esi + 4]
    mov ebx, dword ptr [esi + 8]
    mov dword ptr [ebp - 208h], eax
    mov dword ptr [ebp - 220h], ebx
    cmp eax, ebx
    je near ptr restore_saved_ebx
    push eax
    mov ecx, edi
    call GetMatrixValue
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 84h]
    rep movsd
    mov esi, dword ptr [ebp + LOCAL_BASE_LAYER]
    push ebx
    mov ecx, esi
    call GetMatrixValue
    cmp byte ptr [ebp + ARG_RESAMPLE], 0
    je near ptr iterate_existing_hold_keys
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [eax + 0ch]
    mov dword ptr [ebp - 20ch], ecx
    cmp ecx, eax
    jge near ptr restore_saved_ebx
    ALIGN 16

read_resampled_hold_tick:
    mov ebx, dword ptr [ebp - 20ch]
    cmp ebx, eax
    cmovg ebx, eax
    cmp ebx, dword ptr [ebp - 208h]
    jl short read_resampled_hold_falloff
    cmp ebx, dword ptr [ebp - 220h]
    jg short read_resampled_hold_falloff
    mov eax, dword ptr [ebp - 220h]
    mov ecx, dword ptr [ebp - 208h]
    push 1
    push eax
    push ecx
    push ebx
    call TimeFraction
    fstp st(0)
    mov ecx, 10h
    lea esi, [ebp - 84h]
    lea edi, [ebp - 44h]
    rep movsd
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    add esp, 10h
    call UsingCurveTypes
    test al, al
    je short hold_value_default_curve
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    call DefaultCurveType
    push 0
    push eax
    lea edx, [ebp - 44h]
    push edx
    jmp short submit_resampled_hold_value

hold_value_default_curve:
    xor eax, eax
    push eax
    push eax
    lea edx, [ebp - 44h]
    push edx
    jmp short submit_resampled_hold_value

read_resampled_hold_falloff:
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    push ebx
    call GetMatrixValue
    mov edx, dword ptr [ebp + LOCAL_LOG_THIS]
    mov edx, dword ptr [edx + 78h]
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 44h]
    rep movsd
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + GET_ELEMENT_SLOT]
    push edx
    call eax
    test eax, eax
    je short hold_falloff_default_curve
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    call DefaultCurveType
    jmp short write_resampled_hold_value

hold_falloff_default_curve:
    xor eax, eax

write_resampled_hold_value:
    push 0
    push eax
    lea ecx, [ebp - 44h]
    push ecx

submit_resampled_hold_value:
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call InsertMatrixKey
    mov ecx, dword ptr [ebp - 20ch]
    add ecx, dword ptr [ebp - 224h]
    mov edx, dword ptr [ebp + LOCAL_SELECTION]
    mov eax, dword ptr [edx + 0ch]
    mov dword ptr [ebp - 20ch], ecx
    cmp ecx, eax
    jl near ptr read_resampled_hold_tick
    pop ebx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp + LOCAL_SECURITY_COOKIE]
    xor ecx, ebp
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 20h

iterate_existing_hold_keys:
    ; Without resampling, preserve the existing base key times for mode 2.
    mov esi, dword ptr [esi + 74h]
    mov dword ptr [ebp - 224h], esi
    mov dword ptr [ebp - 20ch], 0
    test esi, esi
    jle near ptr restore_saved_ebx
    ALIGN 16

read_existing_hold_tick:
    mov eax, dword ptr [ebp + LOCAL_BASE_LAYER]
    mov ecx, dword ptr [eax + 68h]
    mov edx, dword ptr [ebp - 20ch]
    mov ebx, dword ptr [ecx + edx*4]
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    cmp ebx, dword ptr [eax]
    jl near ptr advance_existing_hold_key
    cmp ebx, dword ptr [eax + 0ch]
    jg near ptr advance_existing_hold_key
    cmp ebx, dword ptr [ebp - 208h]
    jl short read_existing_hold_falloff
    cmp ebx, dword ptr [ebp - 220h]
    jg short read_existing_hold_falloff
    mov eax, dword ptr [ebp - 220h]
    mov ecx, dword ptr [ebp - 208h]
    push 1
    push eax
    push ecx
    push ebx
    call TimeFraction
    fstp st(0)
    mov ecx, 10h
    lea esi, [ebp - 84h]
    lea edi, [ebp - 44h]
    rep movsd
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    add esp, 10h
    call UsingCurveTypes
    test al, al
    je short held_key_default_curve
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    call DefaultCurveType
    push 0
    push eax
    lea edx, [ebp - 44h]
    push edx
    jmp short submit_existing_hold_value

held_key_default_curve:
    xor eax, eax
    push eax
    push eax
    lea edx, [ebp - 44h]
    push edx
    jmp short submit_existing_hold_value

read_existing_hold_falloff:
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    push ebx
    call GetMatrixValue
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 44h]
    rep movsd
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    call UsingCurveTypes
    test al, al
    je short existing_hold_falloff_default_curve
    mov ecx, dword ptr [ebp + LOCAL_LOG_THIS]
    call DefaultCurveType
    jmp short write_existing_hold_value

existing_hold_falloff_default_curve:
    xor eax, eax

write_existing_hold_value:
    push 0
    push eax
    lea eax, [ebp - 44h]
    push eax

submit_existing_hold_value:
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call InsertMatrixKey

advance_existing_hold_key:
    mov eax, dword ptr [ebp - 20ch]
    inc eax
    mov dword ptr [ebp - 20ch], eax
    cmp eax, dword ptr [ebp - 224h]
    jl near ptr read_existing_hold_tick
    pop ebx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp + LOCAL_SECURITY_COOKIE]
    xor ecx, ebp
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 20h

begin_jitter_mode:
    ; Filter mode 1 follows the jitter branch. The matrix operations copy the
    ; source matrices directly and make no calls through the random stream.
    mov eax, dword ptr [edi + LAYER_VALUE_COUNT]
    mov esi, dword ptr [edi + LAYER_VALUES]
    test eax, eax
    jle short prepare_matrix_jitter
    mov ecx, 10h
    lea edi, [ebp - 84h]
    rep movsd

prepare_matrix_jitter:
    mov ecx, 10h
    lea esi, [ebp - 84h]
    lea edi, [ebp - 204h]
    rep movsd
    lea ecx, [ebp - 204h]
    push ecx
    lea ecx, [ebp - 84h]
    call AssignMatrix
    cmp byte ptr [ebp + ARG_RESAMPLE], 0
    je near ptr iterate_existing_jitter_keys
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [eax]
    mov eax, dword ptr [eax + 0ch]
    mov dword ptr [ebp - 20ch], ecx
    cmp ecx, eax
    jge near ptr restore_saved_ebx
    jmp short read_resampled_jitter_tick
    ALIGN 16

read_resampled_jitter_tick:
    mov ebx, dword ptr [ebp - 20ch]
    cmp ebx, eax
    cmovg ebx, eax
    cmp byte ptr [ebp + ARG_APPLY_FALLOFF], 0
    je short use_full_jitter_weight
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    lea edx, [eax + 10h]
    push edx
    push eax
    push ebx
    call SelectionAmount
    fstp dword ptr [ebp - 208h]
    add esp, 0ch
    jmp short read_resampled_jitter_value

use_full_jitter_weight:
    movss xmm0, dword ptr [FullWeight]
    movss dword ptr [ebp - 208h], xmm0

read_resampled_jitter_value:
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    push ebx
    call GetMatrixValue
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 0c4h]
    lea eax, [ebp - 0c4h]
    rep movsd
    push eax
    lea ecx, [ebp - 44h]
    call AssignMatrix
    movss xmm0, dword ptr [ebp - 208h]
    ucomiss xmm0, dword ptr [FullWeight]
    lahf
    test ah, 44h
    jnp short resolve_resampled_jitter_curve
    mov ecx, 10h
    lea esi, [ebp - 0c4h]
    lea edi, [ebp - 184h]
    rep movsd
    lea ecx, [ebp - 184h]
    push ecx
    lea ecx, [ebp - 44h]
    call AssignMatrix

resolve_resampled_jitter_curve:
    ; Resolve the curve info through the data model before writing a sampled key.
    mov ecx, dword ptr [DataModel]
    mov esi, dword ptr [ebp + LOCAL_LOG_THIS]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + 78h]
    mov edx, dword ptr [edx + GET_ELEMENT_SLOT]
    push eax
    call edx
    test eax, eax
    je short jitter_sample_default_curve
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [esi + LOG_CURVE_INFO_HANDLE]
    mov eax, dword ptr [eax + GET_ELEMENT_SLOT]
    push edx
    call eax
    mov eax, dword ptr [eax + CURVE_INFO_DEFAULT_TYPE]
    jmp short write_resampled_jitter_value

jitter_sample_default_curve:
    xor eax, eax

write_resampled_jitter_value:
    push 1
    push eax
    lea ecx, [ebp - 44h]
    push ecx
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call SetMatrixKey
    mov ecx, dword ptr [ebp - 20ch]
    add ecx, dword ptr [ebp - 224h]
    mov edx, dword ptr [ebp + LOCAL_SELECTION]
    mov eax, dword ptr [edx + 0ch]
    mov dword ptr [ebp - 20ch], ecx
    cmp ecx, eax
    jl near ptr read_resampled_jitter_tick
    pop ebx
    pop edi
    pop esi
    mov ecx, dword ptr [ebp + LOCAL_SECURITY_COOKIE]
    xor ecx, ebp
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 20h

iterate_existing_jitter_keys:
    ; Write the selected original key times when jitter resampling is disabled.
    mov eax, dword ptr [ebp + LOCAL_BASE_LAYER]
    mov eax, dword ptr [eax + 74h]
    mov dword ptr [ebp - 220h], eax
    mov dword ptr [ebp - 20ch], 0
    test eax, eax
    jle near ptr restore_saved_ebx
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [ebp - 20ch]
    jmp short read_existing_jitter_tick
    ALIGN 16

read_existing_jitter_tick:
    mov edx, dword ptr [ebp + LOCAL_BASE_LAYER]
    mov edx, dword ptr [edx + 68h]
    mov ebx, dword ptr [edx + ecx*4]
    cmp ebx, dword ptr [eax]
    jl near ptr advance_existing_jitter_key
    cmp ebx, dword ptr [eax + 0ch]
    jg near ptr advance_existing_jitter_key
    cmp byte ptr [ebp + ARG_APPLY_FALLOFF], 0
    je short use_full_existing_jitter_weight
    lea ecx, [eax + 10h]
    push ecx
    push eax
    push ebx
    call SelectionAmount
    fstp dword ptr [ebp - 208h]
    add esp, 0ch
    jmp short read_existing_jitter_value

use_full_existing_jitter_weight:
    movss xmm0, dword ptr [FullWeight]
    movss dword ptr [ebp - 208h], xmm0

read_existing_jitter_value:
    mov ecx, dword ptr [ebp + LOCAL_BASE_LAYER]
    push ebx
    call GetMatrixValue
    mov esi, eax
    mov ecx, 10h
    lea edi, [ebp - 44h]
    lea edx, [ebp - 44h]
    rep movsd
    push edx
    lea ecx, [ebp - 0c4h]
    call AssignMatrix
    movss xmm0, dword ptr [ebp - 208h]
    ucomiss xmm0, dword ptr [FullWeight]
    lahf
    test ah, 44h
    jnp short resolve_existing_jitter_curve
    mov ecx, 10h
    lea esi, [ebp - 44h]
    lea edi, [ebp - 104h]
    lea eax, [ebp - 104h]
    rep movsd
    push eax
    lea ecx, [ebp - 0c4h]
    call AssignMatrix

resolve_existing_jitter_curve:
    mov esi, dword ptr [ebp + LOCAL_LOG_THIS]
    mov ecx, esi
    call UsingCurveTypes
    test al, al
    je short jitter_key_default_curve
    mov ecx, esi
    call DefaultCurveType
    jmp short write_existing_jitter_value

jitter_key_default_curve:
    xor eax, eax

write_existing_jitter_value:
    push 0
    push eax
    lea ecx, [ebp - 0c4h]
    push ecx
    mov ecx, dword ptr [ebp + LOCAL_WRITE_LAYER]
    push ebx
    call InsertMatrixKey
    mov eax, dword ptr [ebp + LOCAL_SELECTION]
    mov ecx, dword ptr [ebp - 20ch]

advance_existing_jitter_key:
    inc ecx
    mov dword ptr [ebp - 20ch], ecx
    cmp ecx, dword ptr [ebp - 220h]
    jl near ptr read_existing_jitter_tick

restore_saved_ebx:
    pop ebx

check_cookie_and_return:
    mov ecx, dword ptr [ebp + LOCAL_SECURITY_COOKIE]
    pop edi
    xor ecx, ebp
    pop esi
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 20h
MatrixFilter ENDP
END
