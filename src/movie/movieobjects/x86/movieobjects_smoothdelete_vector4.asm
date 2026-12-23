; CDmeTypedLog<Vector4D>::SmoothDeleteUsingTimeSelection.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
SmoothDeleteVector4 TEXTEQU <?SmoothDeleteUsingTimeSelection@?$CDmeTypedLog@VVector4D@@@@UAEXABVDmeLog_TimeSelection_t@@VDmeTime_t@@PBVCDmeLogLayer@@PAV4@31_N@Z>
CheckCookie TEXTEQU <@__security_check_cookie@4>
ReadLayerValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@VDmeTime_t@@@Z>
ScaleTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
InsertVector4Range TEXTEQU <?InsertMultipleBefore@?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@QAEHHHPBVVector4D@@@Z>
InsertVector4 TEXTEQU <?InsertBefore@?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@QAEHHABVVector4D@@@Z>
GrowTimeStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
InsertVector4Space TEXTEQU <?InsertMultipleBefore@?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@QAEHHH@Z>
TimeFraction TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
ReadLayerKey TEXTEQU <?GetKeyValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@H@Z>
SwapLayerValues TEXTEQU <?SwapArray@?$CDmaArrayBase@VVector4D@@V?$CDmaDataInternal@V?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@@@@@QAEXAAV?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@@Z>
DestroyValues TEXTEQU <??1?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@QAE@XZ>
SetAllLayerKeys TEXTEQU <?SetAllKeys@?$CDmeTypedLogLayer@VVector4D@@@@QAEXABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@@Z>
DestroyTimes TEXTEQU <??1?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAE@XZ>
EdgeWidthMultiplier TEXTEQU <__real@40400000>
TimeThird TEXTEQU <__real@3fd5555560000000>
TimeTwoThirdsLower TEXTEQU <__real@3fe5555550000000>
TimeTwoThirds TEXTEQU <__real@3fe5555560000000>
TimeThirdLower TEXTEQU <__real@3fd5555540000000>
TimeHalf TEXTEQU <__real@3fe0000000000000>

EXTERN CheckCookie:NEAR
EXTERN ReadLayerValue:NEAR
EXTERN ScaleTime:NEAR
EXTERN vector4_boundary_step:NEAR
EXTERN vector4_bezier_sample:NEAR
EXTERN InsertVector4Range:NEAR
EXTERN InsertVector4:NEAR
EXTERN GrowTimeStorage:NEAR
EXTERN MoveBytes:NEAR
EXTERN InsertVector4Space:NEAR
EXTERN TimeFraction:NEAR
EXTERN ReadLayerKey:NEAR
EXTERN SwapLayerValues:NEAR
EXTERN DestroyValues:NEAR
EXTERN SetAllLayerKeys:NEAR
EXTERN DestroyTimes:NEAR
EXTERN ___security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD

.rdata$vector4_delete_EdgeWidthMultiplier SEGMENT DWORD READONLY 'DATA'
__real@40400000 REAL4 3.0
.rdata$vector4_delete_EdgeWidthMultiplier ENDS

.rdata$vector4_delete_TimeThird SEGMENT DWORD READONLY 'DATA'
__real@3fd5555560000000 REAL8 3fd5555560000000r
.rdata$vector4_delete_TimeThird ENDS

.rdata$vector4_delete_TimeTwoThirdsLower SEGMENT DWORD READONLY 'DATA'
__real@3fe5555550000000 REAL8 3fe5555550000000r
.rdata$vector4_delete_TimeTwoThirdsLower ENDS

.rdata$vector4_delete_TimeTwoThirds SEGMENT DWORD READONLY 'DATA'
__real@3fe5555560000000 REAL8 3fe5555560000000r
.rdata$vector4_delete_TimeTwoThirds ENDS

.rdata$vector4_delete_TimeThirdLower SEGMENT DWORD READONLY 'DATA'
__real@3fd5555540000000 REAL8 3fd5555540000000r
.rdata$vector4_delete_TimeThirdLower ENDS

.rdata$vector4_delete_TimeHalf SEGMENT DWORD READONLY 'DATA'
__real@3fe0000000000000 REAL8 0.5
.rdata$vector4_delete_TimeHalf ENDS

; thiscall arguments.
ARG_SELECTION EQU 8
ARG_EDGE_WIDTH EQU 0ch
ARG_BASE_LAYER EQU 10h
ARG_OUTPUT_LAYER EQU 14h
ARG_RESAMPLE_LAYER EQU 18h
ARG_BASE_TIME_OFFSET EQU 1ch
ARG_ONLY_HANDLES EQU 20h

; Stable frame slots and SDK field offsets.
SECURITY_COOKIE EQU -4
OUTPUT_LAYER EQU -0b4h
RESAMPLE_LAYER EQU -0b0h
OUTPUT_VALUES EQU -0c8h
OUTPUT_VALUE_CAPACITY EQU -0c4h
OUTPUT_VALUE_GROW_SIZE EQU -0c0h
OUTPUT_VALUE_COUNT EQU -0bch
OUTPUT_VALUE_ELEMENTS EQU -0b8h
OUTPUT_TIMES EQU -84h
OUTPUT_TIME_CAPACITY EQU -80h
OUTPUT_TIME_GROW_SIZE EQU -7ch
OUTPUT_TIME_COUNT EQU -78h
OUTPUT_TIME_ELEMENTS EQU -74h
RIGHT_FALLOFF_TICK EQU -70h
VALUE_CONTROLS EQU -54h
TIME_CONTROLS EQU -14h
LEFT_INFINITE EQU 44h
RIGHT_INFINITE EQU 45h
LAYER_TIME_COUNT EQU 74h
LAYER_TIME_STORAGE EQU 68h
LAYER_VALUES EQU 98h
COPY_LAYER_SLOT EQU 38h
MEMALLOC_ALLOC_SLOT EQU 4

.code
PUBLIC SmoothDeleteVector4
SmoothDeleteVector4 PROC
    ; Validate the base and output layers and the base time-key count.
    push ebp
    mov ebp, esp
    sub esp, 0f8h
    mov eax, dword ptr [___security_cookie]
    xor eax, ebp
    mov dword ptr [ebp + SECURITY_COOKIE], eax
    mov ecx, dword ptr [ebp + ARG_OUTPUT_LAYER]
    mov eax, dword ptr [ebp + ARG_RESAMPLE_LAYER]
    push ebx
    push esi
    mov esi, dword ptr [ebp + ARG_BASE_LAYER]
    push edi
    mov edi, dword ptr [ebp + ARG_SELECTION]
    mov dword ptr [ebp + OUTPUT_LAYER], ecx
    mov dword ptr [ebp + RESAMPLE_LAYER], eax
    test esi, esi
    je near ptr check_cookie_and_return
    test ecx, ecx
    je near ptr check_cookie_and_return
    cmp dword ptr [esi + LAYER_TIME_COUNT], 2
    jl near ptr check_cookie_and_return

    ; When both sides are infinite, copy the resample layer when supplied,
    ; otherwise copy the base layer.
    cmp byte ptr [edi + LEFT_INFINITE], 0
    je short read_selection_values
    cmp byte ptr [edi + RIGHT_INFINITE], 0
    je short read_selection_values
    test eax, eax
    je short copy_infinite_selection_layer
    mov esi, eax

copy_infinite_selection_layer:
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + COPY_LAYER_SLOT]
    push esi
    call edx
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp + SECURITY_COOKIE]
    xor ecx, ebp
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 1ch

read_selection_values:
    ; Read the four selection values from the base layer with the base time offset.
    mov eax, dword ptr [edi + 0ch]
    mov ecx, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ebx, dword ptr [edi]
    mov dword ptr [ebp + RIGHT_FALLOFF_TICK], eax
    lea eax, [ebx + ecx*1]
    push eax
    mov ecx, esi
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 0ach], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 0a8h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0a4h], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov eax, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    add eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 0a0h], xmm0
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 0e8h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 0e4h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0e0h], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    lea eax, [edi + 4]
    mov dword ptr [ebp - 60h], eax
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 0dch], xmm0
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 0d8h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 0d4h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0d0h], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov eax, dword ptr [edi + 8]
    add eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 0cch], xmm0
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 0f8h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 0f4h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0f0h], xmm0
    movss xmm0, dword ptr [eax + 0ch]

    ; Allocate the two temporary vectors with eight entries of initial capacity.
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + MEMALLOC_ALLOC_SLOT]
    push 20h
    movss dword ptr [ebp - 0ech], xmm0
    mov dword ptr [ebp + OUTPUT_TIME_CAPACITY], 8
    mov dword ptr [ebp + OUTPUT_TIME_GROW_SIZE], 0
    call eax
    xor ecx, ecx
    mov dword ptr [ebp + OUTPUT_TIME_COUNT], ecx
    mov dword ptr [ebp + OUTPUT_VALUE_GROW_SIZE], ecx
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov dword ptr [ebp + OUTPUT_TIMES], eax
    mov dword ptr [ebp + OUTPUT_TIME_ELEMENTS], eax
    mov eax, dword ptr [edx + MEMALLOC_ALLOC_SLOT]
    push 80h
    mov dword ptr [ebp + OUTPUT_VALUE_CAPACITY], 8
    call eax
    mov ecx, dword ptr [ebp + ARG_EDGE_WIDTH]
    mov dword ptr [ebp + OUTPUT_VALUES], eax
    mov dword ptr [ebp + OUTPUT_VALUE_COUNT], 0
    mov dword ptr [ebp + OUTPUT_VALUE_ELEMENTS], eax

    ; Form the maximum transition span from three times the requested edge width.
    movss xmm0, dword ptr [EdgeWidthMultiplier]
    push ecx
    lea edx, [ebp - 64h]
    mov dword ptr [ebp - 9ch], ecx
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 9ch]
    call ScaleTime
    mov eax, dword ptr [ebp - 60h]
    mov ecx, dword ptr [eax]
    cmp ecx, dword ptr [edi]
    jle near ptr append_left_outer_tick
    cmp byte ptr [edi + LEFT_INFINITE], 0
    jne near ptr append_left_outer_tick
    mov edx, dword ptr [ebp + ARG_EDGE_WIDTH]
    lea eax, [ebx + 2]
    lea ecx, [ebx + edx*1 - 1]
    cmp ecx, eax
    jle short use_minimum_left_handle_tick
    lea edx, [ebx + edx*1 - 1]
    mov dword ptr [ebp - 5ch], edx
    jmp short build_left_controls

use_minimum_left_handle_tick:
    mov dword ptr [ebp - 5ch], eax

build_left_controls:
    ; Construct left-edge controls. Query nearby base samples and extrapolate
    ; the boundary with the shared Vector4D helper.
    mov ecx, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    lea eax, [ebp - 5ch]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 68h], eax
    lea eax, [ebx + ecx*1 + 1]
    push eax
    mov ecx, esi
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp + TIME_CONTROLS], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 10h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov eax, dword ptr [ebp - 68h]
    add eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ecx, esi
    push eax
    movss dword ptr [ebp - 8], xmm0
    call ReadLayerValue
    mov ecx, dword ptr [ebp - 60h]
    movss xmm2, dword ptr [eax]
    movss xmm3, dword ptr [eax + 4]
    movss xmm4, dword ptr [eax + 8]
    movss xmm5, dword ptr [eax + 0ch]
    movd xmm0, dword ptr [ecx]
    movd xmm1, dword ptr [edi]
    mov eax, dword ptr [ebp - 9ch]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TimeThird]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [TimeTwoThirdsLower]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    add eax, ebx
    mov dword ptr [ebp - 6ch], ecx
    cmp ecx, eax
    jge short cache_left_control_tick
    lea eax, [ebp - 6ch]
    jmp short read_left_extrapolation_tick

cache_left_control_tick:
    mov dword ptr [ebp - 5ch], eax
    lea eax, [ebp - 5ch]

read_left_extrapolation_tick:
    mov eax, dword ptr [eax]
    movss xmm0, dword ptr [ebp + TIME_CONTROLS]
    push eax
    mov dword ptr [ebp - 58h], eax
    mov eax, dword ptr [ebp - 68h]
    push eax
    lea eax, [ebx + 1]
    push eax
    push ebx
    sub esp, 10h
    mov eax, esp
    movss dword ptr [eax], xmm2
    movss dword ptr [eax + 4], xmm3
    movss dword ptr [eax + 8], xmm4
    movss dword ptr [eax + 0ch], xmm5
    sub esp, 10h
    mov eax, esp
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp - 10h]
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [ebp - 0ch]
    movss dword ptr [eax + 8], xmm0
    movss xmm0, dword ptr [ebp - 8]
    movss dword ptr [eax + 0ch], xmm0
    movss xmm0, dword ptr [ebp - 0ach]
    sub esp, 10h
    mov eax, esp
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp - 0a8h]
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [ebp - 0a4h]
    lea ecx, [ebp - 94h]
    movss dword ptr [eax + 8], xmm0
    movss xmm0, dword ptr [ebp - 0a0h]
    push ecx
    movss dword ptr [eax + 0ch], xmm0
    call vector4_boundary_step
    mov edx, dword ptr [ebp - 6ch]
    add esp, 44h
    cmp dword ptr [ebp - 58h], edx
    jge short adjust_left_control_times
    mov eax, dword ptr [edi + 18h]
    mov edx, dword ptr [ebp - 58h]
    lea ecx, [eax + edx*1]
    cmp dword ptr [ebp - 6ch], ecx
    jge short use_left_reference_tick
    lea eax, [ebp - 6ch]
    jmp short read_left_reference_tick

use_left_reference_tick:
    add eax, edx
    mov dword ptr [ebp - 5ch], eax
    lea eax, [ebp - 5ch]

read_left_reference_tick:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ecx, esi
    push eax
    call ReadLayerValue

adjust_left_control_times:
    ; Clip and adjust the time controls for the left transition.
    mov edx, dword ptr [ebp - 58h]
    mov eax, dword ptr [ebp - 60h]
    mov dword ptr [ebp - 10h], edx
    mov dl, byte ptr [edi + RIGHT_INFINITE]
    mov dword ptr [ebp + TIME_CONTROLS], ebx
    test dl, dl
    je short use_left_outer_control
    movd xmm1, dword ptr [edi]
    movd xmm0, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TimeTwoThirds]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [TimeThirdLower]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 5ch], ecx
    lea ecx, [ebp - 5ch]
    jmp short read_left_adjusted_tick

use_left_outer_control:
    mov ecx, eax

read_left_adjusted_tick:
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp - 0ch], ecx
    test dl, dl
    jne short prepare_left_sampler_controls
    movd xmm0, dword ptr [eax]
    movd xmm1, dword ptr [edi + 8]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [TimeHalf]
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 5ch], eax
    lea eax, [ebp - 5ch]

prepare_left_sampler_controls:
    ; Prepare four left transition controls. The handles-only path appends
    ; all four controls directly and skips Bezier sampling.
    cmp byte ptr [ebp + ARG_ONLY_HANDLES], 0
    movss xmm0, dword ptr [ebp - 0ach]
    mov ecx, dword ptr [eax]
    movss xmm1, dword ptr [ebp - 0d4h]
    movss xmm2, dword ptr [ebp - 0d0h]
    movss xmm3, dword ptr [ebp - 0cch]
    movss dword ptr [ebp + VALUE_CONTROLS], xmm0
    movss xmm0, dword ptr [ebp - 0a8h]
    movss dword ptr [ebp - 50h], xmm0
    movss xmm0, dword ptr [ebp - 0a4h]
    movss dword ptr [ebp - 4ch], xmm0
    movss xmm0, dword ptr [ebp - 0a0h]
    movss dword ptr [ebp - 48h], xmm0
    movss xmm0, dword ptr [ebp - 94h]
    movss dword ptr [ebp - 44h], xmm0
    movss xmm0, dword ptr [ebp - 90h]
    movss dword ptr [ebp - 40h], xmm0
    movss xmm0, dword ptr [ebp - 8ch]
    movss dword ptr [ebp - 3ch], xmm0
    movss xmm0, dword ptr [ebp - 88h]
    movss dword ptr [ebp - 38h], xmm0
    movss xmm0, dword ptr [ebp - 0d8h]
    lea eax, [ebp - 94h]
    movss dword ptr [ebp - 34h], xmm0
    movss dword ptr [ebp - 94h], xmm0
    movss dword ptr [ebp - 90h], xmm1
    movss dword ptr [ebp - 8ch], xmm2
    movss dword ptr [ebp - 88h], xmm3
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 24h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 20h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 1ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov dword ptr [ebp - 8], ecx
    movss dword ptr [ebp - 30h], xmm1
    movss dword ptr [ebp - 2ch], xmm2
    movss dword ptr [ebp - 28h], xmm3
    movss dword ptr [ebp - 18h], xmm0
    jne short write_left_handle_times
    lea ecx, [ebp + OUTPUT_VALUES]
    push ecx
    lea edx, [ebp + OUTPUT_TIMES]
    push edx
    mov edx, dword ptr [ebp + ARG_EDGE_WIDTH]
    lea eax, [ebp + VALUE_CONTROLS]
    push eax
    lea ecx, [ebp + TIME_CONTROLS]
    push ecx
    push edx
    call vector4_bezier_sample
    add esp, 14h
    jmp near ptr check_right_span

write_left_handle_times:
    mov eax, dword ptr [ebp + OUTPUT_TIMES]
    mov dword ptr [ebp + OUTPUT_TIME_COUNT], 4
    mov dword ptr [ebp + OUTPUT_TIME_ELEMENTS], eax
    test eax, eax
    je short write_left_handle1
    mov dword ptr [eax], ebx

write_left_handle1:
    lea edx, [eax + 4]
    test edx, edx
    je short write_left_handle2
    mov ebx, dword ptr [ebp - 58h]
    mov dword ptr [edx], ebx

write_left_handle2:
    lea edx, [eax + 8]
    test edx, edx
    je short write_left_handle3
    mov ebx, dword ptr [ebp - 0ch]
    mov dword ptr [edx], ebx

write_left_handle3:
    add eax, 0ch
    je short insert_left_handle_values
    mov dword ptr [eax], ecx

insert_left_handle_values:
    lea eax, [ebp + VALUE_CONTROLS]
    push eax
    push 4
    push 0
    lea ecx, [ebp + OUTPUT_VALUES]
    call InsertVector4Range
    jmp short check_right_span

append_left_outer_tick:
    ; Without a finite left transition, append the left endpoint time and value.
    mov eax, dword ptr [ebp + OUTPUT_TIMES]
    mov dword ptr [ebp + OUTPUT_TIME_COUNT], 1
    mov dword ptr [ebp + OUTPUT_TIME_ELEMENTS], eax
    test eax, eax
    je short select_left_outer_value
    mov dword ptr [eax], ebx

select_left_outer_value:
    cmp byte ptr [edi + LEFT_INFINITE], 0
    lea eax, [ebp - 0f8h]
    jne short insert_left_outer_value
    lea eax, [ebp - 0ach]

insert_left_outer_value:
    push eax
    push 0
    lea ecx, [ebp + OUTPUT_VALUES]
    call InsertVector4

check_right_span:
    ; Prepare the right edge, including its clipped time controls and extrapolated value.
    mov ecx, dword ptr [edi + 0ch]
    lea eax, [edi + 0ch]
    mov dword ptr [ebp - 5ch], eax
    lea eax, [edi + 8]
    mov dword ptr [ebp - 6ch], eax
    cmp ecx, dword ptr [eax]
    jle near ptr append_right_outer_tick
    cmp byte ptr [edi + RIGHT_INFINITE], 0
    jne near ptr append_right_outer_tick
    mov eax, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    lea ecx, [eax - 2]
    sub eax, dword ptr [ebp + ARG_EDGE_WIDTH]
    lea edx, [eax + 1]
    cmp edx, ecx
    jge short use_maximum_right_handle_tick
    inc eax
    mov dword ptr [ebp - 68h], eax
    jmp short build_right_controls

use_maximum_right_handle_tick:
    mov dword ptr [ebp - 68h], ecx

build_right_controls:
    lea eax, [ebp - 68h]
    mov ebx, dword ptr [eax]
    mov eax, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    dec eax
    add eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ecx, esi
    push eax
    mov dword ptr [ebp - 64h], ebx
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp + TIME_CONTROLS], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 10h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    add eax, ebx
    push eax
    mov ecx, esi
    movss dword ptr [ebp - 8], xmm0
    call ReadLayerValue
    movss xmm2, dword ptr [eax]
    movss xmm3, dword ptr [eax + 4]
    movss xmm4, dword ptr [eax + 8]
    movss xmm5, dword ptr [eax + 0ch]
    mov ecx, dword ptr [ebp - 5ch]
    mov edx, dword ptr [ebp - 6ch]
    movd xmm1, dword ptr [ecx]
    movd xmm0, dword ptr [edx]
    mov eax, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    sub eax, dword ptr [ebp - 9ch]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TimeThird]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [TimeTwoThirdsLower]
    addsd xmm0, xmm1
    cvttsd2si ebx, xmm0
    mov dword ptr [ebp - 68h], ebx
    cmp ebx, eax
    jle short cache_right_control_tick
    lea eax, [ebp - 68h]
    jmp short read_right_extrapolation_tick

cache_right_control_tick:
    mov dword ptr [ebp - 9ch], eax
    lea eax, [ebp - 9ch]

read_right_extrapolation_tick:
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    movss xmm0, dword ptr [ebp + TIME_CONTROLS]
    push eax
    mov dword ptr [ebp - 58h], eax
    mov eax, dword ptr [ebp - 64h]
    push eax
    lea eax, [ecx - 1]
    push eax
    push ecx
    sub esp, 10h
    mov eax, esp
    movss dword ptr [eax], xmm2
    movss dword ptr [eax + 4], xmm3
    movss dword ptr [eax + 8], xmm4
    movss dword ptr [eax + 0ch], xmm5
    sub esp, 10h
    mov eax, esp
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp - 10h]
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [ebp - 0ch]
    movss dword ptr [eax + 8], xmm0
    movss xmm0, dword ptr [ebp - 8]
    movss dword ptr [eax + 0ch], xmm0
    movss xmm0, dword ptr [ebp - 0e8h]
    sub esp, 10h
    mov eax, esp
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp - 0e4h]
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [ebp - 0e0h]
    lea ecx, [ebp - 0ach]
    movss dword ptr [eax + 8], xmm0
    movss xmm0, dword ptr [ebp - 0dch]
    push ecx
    movss dword ptr [eax + 0ch], xmm0
    call vector4_boundary_step
    add esp, 44h
    cmp dword ptr [ebp - 58h], ebx
    jle short adjust_right_control_times
    mov eax, dword ptr [ebp - 58h]
    sub eax, dword ptr [edi + 18h]
    cmp ebx, eax
    jle short use_right_reference_tick
    lea eax, [ebp - 68h]
    jmp short read_right_reference_tick

use_right_reference_tick:
    mov dword ptr [ebp - 64h], eax
    lea eax, [ebp - 64h]

read_right_reference_tick:
    mov eax, dword ptr [eax]
    add eax, dword ptr [ebp + ARG_BASE_TIME_OFFSET]
    mov ecx, esi
    push eax
    call ReadLayerValue

adjust_right_control_times:
    mov cl, byte ptr [edi + LEFT_INFINITE]
    test cl, cl
    je short compute_right_adjusted_tick
    mov eax, dword ptr [ebp - 6ch]
    mov edx, eax
    jmp short read_right_adjusted_tick

compute_right_adjusted_tick:
    mov eax, dword ptr [ebp - 60h]
    movd xmm0, dword ptr [eax]
    mov eax, dword ptr [ebp - 6ch]
    movd xmm1, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [TimeHalf]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 64h], edx
    lea edx, [ebp - 64h]

read_right_adjusted_tick:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp + TIME_CONTROLS], edx
    test cl, cl
    je short use_right_outer_control
    mov edx, dword ptr [ebp - 5ch]
    movd xmm1, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TimeThird]
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [TimeTwoThirdsLower]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 64h], eax
    lea eax, [ebp - 64h]

use_right_outer_control:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 58h]
    mov dword ptr [ebp - 10h], edx
    mov edx, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    mov dword ptr [ebp - 0ch], eax
    mov dword ptr [ebp - 8], edx
    lea eax, [ebp - 94h]
    test cl, cl
    je short copy_right_outer_value
    movss xmm0, dword ptr [ebp - 0f8h]
    movss dword ptr [ebp - 94h], xmm0
    movss xmm0, dword ptr [ebp - 0f4h]
    movss dword ptr [ebp - 90h], xmm0
    movss xmm0, dword ptr [ebp - 0f0h]
    movss dword ptr [ebp - 8ch], xmm0
    movss xmm0, dword ptr [ebp - 0ech]
    jmp short prepare_right_sampler_controls

copy_right_outer_value:
    movss xmm0, dword ptr [ebp - 0d8h]
    movss dword ptr [ebp - 94h], xmm0
    movss xmm0, dword ptr [ebp - 0d4h]
    movss dword ptr [ebp - 90h], xmm0
    movss xmm0, dword ptr [ebp - 0d0h]
    movss dword ptr [ebp - 8ch], xmm0
    movss xmm0, dword ptr [ebp - 0cch]

prepare_right_sampler_controls:
    ; Prepare the right control arrays. Sample the cubic or append the handles.
    cmp byte ptr [ebp + ARG_ONLY_HANDLES], 0
    movss dword ptr [ebp - 88h], xmm0
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp + VALUE_CONTROLS], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 50h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 4ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    movss dword ptr [ebp - 48h], xmm0
    movss xmm0, dword ptr [ebp - 0f8h]
    movss dword ptr [ebp - 44h], xmm0
    movss xmm0, dword ptr [ebp - 0f4h]
    movss dword ptr [ebp - 40h], xmm0
    movss xmm0, dword ptr [ebp - 0f0h]
    movss dword ptr [ebp - 3ch], xmm0
    movss xmm0, dword ptr [ebp - 0ech]
    movss dword ptr [ebp - 38h], xmm0
    movss xmm0, dword ptr [ebp - 0ach]
    movss dword ptr [ebp - 34h], xmm0
    movss xmm0, dword ptr [ebp - 0a8h]
    movss dword ptr [ebp - 30h], xmm0
    movss xmm0, dword ptr [ebp - 0a4h]
    movss dword ptr [ebp - 2ch], xmm0
    movss xmm0, dword ptr [ebp - 0a0h]
    movss dword ptr [ebp - 28h], xmm0
    movss xmm0, dword ptr [ebp - 0e8h]
    movss dword ptr [ebp - 24h], xmm0
    movss xmm0, dword ptr [ebp - 0e4h]
    movss dword ptr [ebp - 20h], xmm0
    movss xmm0, dword ptr [ebp - 0e0h]
    movss dword ptr [ebp - 1ch], xmm0
    movss xmm0, dword ptr [ebp - 0dch]
    movss dword ptr [ebp - 18h], xmm0
    jne short append_right_handle_times
    lea eax, [ebp + OUTPUT_VALUES]
    push eax
    lea ecx, [ebp + OUTPUT_TIMES]
    push ecx
    mov ecx, dword ptr [ebp + ARG_EDGE_WIDTH]
    lea edx, [ebp + VALUE_CONTROLS]
    push edx
    lea eax, [ebp + TIME_CONTROLS]
    push eax
    push ecx
    call vector4_bezier_sample
    mov ebx, dword ptr [ebp + OUTPUT_TIMES]
    add esp, 14h
    jmp near ptr choose_resampling_or_replacement

append_right_handle_times:
    mov esi, dword ptr [ebp + OUTPUT_TIME_COUNT]
    mov eax, dword ptr [ebp + OUTPUT_TIME_CAPACITY]
    lea edi, [esi + 4]
    cmp edi, eax
    jle short grow_right_handle_count
    mov edx, esi
    sub edx, eax
    add edx, 4
    push edx
    lea ecx, [ebp + OUTPUT_TIMES]
    call GrowTimeStorage

grow_right_handle_count:
    mov eax, dword ptr [ebp + OUTPUT_TIME_COUNT]
    mov ebx, dword ptr [ebp + OUTPUT_TIMES]
    add eax, 4
    mov dword ptr [ebp + OUTPUT_TIME_COUNT], eax
    sub eax, esi
    sub eax, 4
    mov dword ptr [ebp + OUTPUT_TIME_ELEMENTS], ebx
    test eax, eax
    jle short write_right_first_handle
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [ebx + esi*4]
    push ecx
    lea edx, [ebx + edi*4]
    push edx
    call MoveBytes
    add esp, 0ch

write_right_first_handle:
    lea eax, [ebx + esi*4]
    test eax, eax
    je short write_right_second_handle
    mov ecx, dword ptr [ebp + TIME_CONTROLS]
    mov dword ptr [eax], ecx

write_right_second_handle:
    add eax, 4
    je short write_right_third_handle
    mov edx, dword ptr [ebp - 10h]
    mov dword ptr [eax], edx

write_right_third_handle:
    lea eax, [ebx + esi*4 + 8]
    test eax, eax
    je short write_right_final_handle
    mov ecx, dword ptr [ebp - 58h]
    mov dword ptr [eax], ecx

write_right_final_handle:
    lea eax, [ebx + esi*4 + 0ch]
    test eax, eax
    je short insert_right_handle_values
    mov edx, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    mov dword ptr [eax], edx

insert_right_handle_values:
    mov ecx, dword ptr [ebp + OUTPUT_VALUE_COUNT]
    lea eax, [ebp + VALUE_CONTROLS]
    push eax
    push 4
    push ecx
    lea ecx, [ebp + OUTPUT_VALUES]
    call InsertVector4Range
    jmp short choose_resampling_or_replacement

append_right_outer_tick:
    ; Append the right endpoint when there is no finite transition.
    mov esi, dword ptr [ebp + OUTPUT_TIME_COUNT]
    mov eax, dword ptr [ebp + OUTPUT_TIME_CAPACITY]
    lea edx, [esi + 1]
    cmp edx, eax
    jle short grow_right_outer_count
    mov ecx, esi
    sub ecx, eax
    inc ecx
    push ecx
    lea ecx, [ebp + OUTPUT_TIMES]
    call GrowTimeStorage

grow_right_outer_count:
    mov eax, dword ptr [ebp + OUTPUT_TIME_COUNT]
    mov ebx, dword ptr [ebp + OUTPUT_TIMES]
    inc eax
    mov dword ptr [ebp + OUTPUT_TIME_COUNT], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp + OUTPUT_TIME_ELEMENTS], ebx
    test eax, eax
    jle short write_right_outer_tick
    lea edx, [eax*4]
    push edx
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    add esp, 0ch

write_right_outer_tick:
    lea esi, [ebx + esi*4]
    test esi, esi
    je short select_right_outer_value
    mov eax, dword ptr [ebp + RIGHT_FALLOFF_TICK]
    mov dword ptr [esi], eax

select_right_outer_value:
    cmp byte ptr [edi + RIGHT_INFINITE], 0
    lea eax, [ebp - 0d8h]
    jne short insert_right_outer_value
    lea eax, [ebp - 0e8h]

insert_right_outer_value:
    mov ecx, dword ptr [ebp + OUTPUT_VALUE_COUNT]
    push eax
    push ecx
    lea ecx, [ebp + OUTPUT_VALUES]
    call InsertVector4

choose_resampling_or_replacement:
    ; Replace the output with generated keys, or copy the resample layer
    ; and replace only the values at its existing key times.
    mov eax, dword ptr [ebp + RESAMPLE_LAYER]
    test eax, eax
    je near ptr replace_layer_keys
    cmp byte ptr [ebp + ARG_ONLY_HANDLES], 0
    jne near ptr replace_layer_keys
    mov ecx, dword ptr [ebp + OUTPUT_LAYER]
    mov edi, dword ptr [eax + LAYER_TIME_COUNT]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + COPY_LAYER_SLOT]
    mov dword ptr [ebp - 64h], edi
    xor esi, esi
    call eax
    cmp dword ptr [ebp + OUTPUT_TIME_COUNT], esi
    jle near ptr destroy_temporaries
    xor eax, eax
    push edi
    push eax
    lea ecx, [ebp - 98h]
    mov dword ptr [ebp - 98h], eax
    mov dword ptr [ebp - 94h], eax
    mov dword ptr [ebp - 90h], eax
    mov dword ptr [ebp - 88h], eax
    mov dword ptr [ebp - 8ch], eax
    call InsertVector4Space
    mov dword ptr [ebp - 58h], esi
    test edi, edi
    jle near ptr swap_resampled_layer_values
    mov edi, dword ptr [ebp + OUTPUT_VALUES]
    mov edx, dword ptr [ebp + OUTPUT_TIME_COUNT]
    mov dword ptr [ebp - 60h], esi
    mov edi, edi

begin_resample_key:
    mov ecx, dword ptr [ebp + RESAMPLE_LAYER]
    mov eax, dword ptr [ecx + LAYER_TIME_STORAGE]
    mov ecx, dword ptr [ebp - 58h]
    mov eax, dword ptr [eax + ecx*4]
    mov ecx, dword ptr [ebx]
    cmp eax, ecx
    jle short choose_resample_value
    cmp esi, edx
    jge short choose_resample_value
    ALIGN 16

find_resample_tick_interval:
    cmp eax, dword ptr [ebx + esi*4]
    jle short choose_resample_value
    inc esi
    cmp esi, edx
    jl short find_resample_tick_interval

choose_resample_value:
    test esi, esi
    jle short check_first_resample_tick
    cmp esi, edx
    jge short check_resample_endpoint

    ; Use the preceding generated Vector4D for a time inside the sampled range.
    ; The stock implementation calls the fraction helper and discards its result.
    mov edx, dword ptr [ebx + esi*4]
    mov ecx, dword ptr [ebx + esi*4 - 4]
    push 1
    push edx
    push ecx
    push eax
    call TimeFraction
    fstp st(0)
    mov edx, esi
    add edx, edx
    movss xmm0, dword ptr [edi + edx*8 - 10h]
    movss xmm1, dword ptr [edi + edx*8 - 0ch]
    movss xmm2, dword ptr [edi + edx*8 - 8]
    movss xmm3, dword ptr [edi + edx*8 - 4]
    lea eax, [edi + edx*8 - 10h]
    mov eax, dword ptr [ebp - 98h]
    add esp, 10h
    add eax, dword ptr [ebp - 60h]
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 4], xmm1
    movss dword ptr [eax + 8], xmm2
    movss dword ptr [eax + 0ch], xmm3
    jmp short reload_sample_count

check_resample_endpoint:
    test esi, esi

check_first_resample_tick:
    jne short copy_original_resample_key
    cmp eax, ecx
    jne short copy_original_resample_key
    mov eax, dword ptr [ebp - 98h]
    fld dword ptr [edi]
    add eax, dword ptr [ebp - 60h]
    fstp dword ptr [eax]
    fld dword ptr [edi + 4]
    fstp dword ptr [eax + 4]
    fld dword ptr [edi + 8]
    fstp dword ptr [eax + 8]
    fld dword ptr [edi + 0ch]
    fstp dword ptr [eax + 0ch]
    jmp short advance_resample_key

copy_original_resample_key:
    ; Keep the existing resample-layer value outside the generated interval.
    mov ecx, dword ptr [ebp - 58h]
    mov edi, dword ptr [ebp - 98h]
    add edi, dword ptr [ebp - 60h]
    push ecx
    mov ecx, dword ptr [ebp + RESAMPLE_LAYER]
    call ReadLayerKey
    fld dword ptr [eax]
    fstp dword ptr [edi]
    fld dword ptr [eax + 4]
    fstp dword ptr [edi + 4]
    fld dword ptr [eax + 8]
    fstp dword ptr [edi + 8]
    fld dword ptr [eax + 0ch]
    fstp dword ptr [edi + 0ch]
    mov edi, dword ptr [ebp + OUTPUT_VALUES]

reload_sample_count:
    mov edx, dword ptr [ebp + OUTPUT_TIME_COUNT]

advance_resample_key:
    mov eax, dword ptr [ebp - 58h]
    add dword ptr [ebp - 60h], 10h
    inc eax
    mov dword ptr [ebp - 58h], eax
    cmp eax, dword ptr [ebp - 64h]
    jl near ptr begin_resample_key

swap_resampled_layer_values:
    ; Move the rebuilt value array into the output layer.
    mov ecx, dword ptr [ebp + OUTPUT_LAYER]
    lea edx, [ebp - 98h]
    push edx
    add ecx, LAYER_VALUES
    call SwapLayerValues
    lea ecx, [ebp - 98h]
    call DestroyValues
    jmp short destroy_temporaries

replace_layer_keys:
    lea eax, [ebp + OUTPUT_VALUES]
    push eax
    lea ecx, [ebp + OUTPUT_TIMES]
    push ecx
    mov ecx, dword ptr [ebp + OUTPUT_LAYER]
    call SetAllLayerKeys

destroy_temporaries:
    lea ecx, [ebp + OUTPUT_VALUES]
    call DestroyValues
    lea ecx, [ebp + OUTPUT_TIMES]
    call DestroyTimes

check_cookie_and_return:
    mov ecx, dword ptr [ebp + SECURITY_COOKIE]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 1ch
SmoothDeleteVector4 ENDP
END
