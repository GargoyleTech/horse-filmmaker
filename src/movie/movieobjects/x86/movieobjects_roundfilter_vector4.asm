; CDmeTypedLogLayer<Vector4D>::BlendTowardsRoundFilter.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
RoundFilterVector4 TEXTEQU <?BlendTowardsRoundFilter@?$CDmeTypedLogLayer@VVector4D@@@@UAEXHHVDmeTime_t@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z>
InsertVector4 TEXTEQU <?InsertBefore@?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@QAEHHABVVector4D@@@Z>
GrowTimeStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
SetLayerValue TEXTEQU <?Set@?$CDmaArrayBase@VVector4D@@V?$CDmaDataInternal@V?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@@@@@QAEXHABVVector4D@@@Z>
ReadLayerValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVector4D@@@@QBEABVVector4D@@VDmeTime_t@@@Z>
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
ScaleTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
TimeFraction TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
CheckCookie TEXTEQU <@__security_check_cookie@4>
One TEXTEQU <__real@3f800000>
EdgeWidthMultiplier TEXTEQU <__real@40400000>
SecondsPerTick TEXTEQU <__real@38d1b717>
TimeThird TEXTEQU <__real@3fd5555560000000>
TimeTwoThirdsLower TEXTEQU <__real@3fe5555550000000>
TimeTwoThirds TEXTEQU <__real@3fe5555560000000>
TimeThirdLower TEXTEQU <__real@3fd5555540000000>
TimeHalf TEXTEQU <__real@3fe0000000000000>

EXTERN InsertVector4:NEAR
EXTERN GrowTimeStorage:NEAR
EXTERN SetLayerValue:NEAR
EXTERN ReadLayerValue:NEAR
EXTERN vector4_bezier_sample:NEAR
EXTERN MoveBytes:NEAR
EXTERN ScaleTime:NEAR
EXTERN TimeFraction:NEAR
EXTERN CheckCookie:NEAR
EXTERN ___security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD

.rdata$vector4_round_One SEGMENT DWORD READONLY 'DATA'
__real@3f800000 REAL4 1.0
.rdata$vector4_round_One ENDS

.rdata$vector4_round_EdgeWidthMultiplier SEGMENT DWORD READONLY 'DATA'
__real@40400000 REAL4 3.0
.rdata$vector4_round_EdgeWidthMultiplier ENDS

.rdata$vector4_round_SecondsPerTick SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 REAL4 38d1b717r
.rdata$vector4_round_SecondsPerTick ENDS

.rdata$vector4_round_TimeThird SEGMENT DWORD READONLY 'DATA'
__real@3fd5555560000000 REAL8 3fd5555560000000r
.rdata$vector4_round_TimeThird ENDS

.rdata$vector4_round_TimeTwoThirdsLower SEGMENT DWORD READONLY 'DATA'
__real@3fe5555550000000 REAL8 3fe5555550000000r
.rdata$vector4_round_TimeTwoThirdsLower ENDS

.rdata$vector4_round_TimeTwoThirds SEGMENT DWORD READONLY 'DATA'
__real@3fe5555560000000 REAL8 3fe5555560000000r
.rdata$vector4_round_TimeTwoThirds ENDS

.rdata$vector4_round_TimeThirdLower SEGMENT DWORD READONLY 'DATA'
__real@3fd5555540000000 REAL8 3fd5555540000000r
.rdata$vector4_round_TimeThirdLower ENDS

.rdata$vector4_round_TimeHalf SEGMENT DWORD READONLY 'DATA'
__real@3fe0000000000000 REAL8 0.5
.rdata$vector4_round_TimeHalf ENDS

; thiscall stack arguments used by the Vector4D specialization.
ARG_FIRST_KEY EQU 8
ARG_LAST_KEY EQU 0ch
ARG_FRAME_TIME EQU 10h
ARG_SELECTION EQU 14h
ARG_COMPONENT_FLAGS EQU 1ch

; Stable frame slots.
SECURITY_COOKIE EQU -4
KEY_COUNT EQU -104h
SAMPLE_VALUES EQU -100h
SAMPLE_VALUE_CAPACITY EQU -0fch
SAMPLE_VALUE_GROW_SIZE EQU -0f8h
SAMPLE_VALUE_COUNT EQU -0f4h
SAMPLE_VALUE_ELEMENTS EQU -0f0h
SAMPLE_TIMES EQU -0ech
SAMPLE_TIME_CAPACITY EQU -0e8h
SAMPLE_TIME_GROW_SIZE EQU -0e4h
SAMPLE_TIME_COUNT EQU -0e0h
SAMPLE_TIME_ELEMENTS EQU -0dch
LEFT_INFINITE EQU -0adh
RIGHT_INFINITE EQU -0aeh
SCRATCH_BUFFER EQU -0c8h
RIGHT_FALLOFF_PTR EQU -0d4h
KEY_INDEX EQU -0b4h
VALUE_BYTE_OFFSET EQU -0ach
LAYER_TIME_STORAGE EQU 68h
LAYER_VALUES EQU 98h
MEMALLOC_ALLOC_SLOT EQU 4
MEMALLOC_FREE_SLOT EQU 14h
DMETIME_MINTIME EQU 80000001h
DMETIME_MAXTIME EQU 7fffffffh

.code
PUBLIC RoundFilterVector4
RoundFilterVector4 PROC
    ; Require at least three keys and a finite edge before preparing the round filter.
    push ebp
    mov ebp, esp
    sub esp, 104h
    mov eax, dword ptr [___security_cookie]
    xor eax, ebp
    mov dword ptr [ebp + SECURITY_COOKIE], eax
    mov eax, dword ptr [ebp + ARG_LAST_KEY]
    sub eax, dword ptr [ebp + ARG_FIRST_KEY]
    push ebx
    push esi
    mov esi, dword ptr [ebp + ARG_SELECTION]
    inc eax
    push edi
    mov edi, ecx
    mov dword ptr [ebp + KEY_COUNT], eax
    cmp eax, 2
    jle near ptr check_cookie_and_return
    cmp dword ptr [esi], DMETIME_MINTIME
    lea ebx, [esi + 0ch]
    sete al
    cmp dword ptr [ebx], DMETIME_MAXTIME
    mov byte ptr [ebp + LEFT_INFINITE], al
    sete cl
    mov dword ptr [ebp + RIGHT_FALLOFF_PTR], ebx
    mov byte ptr [ebp + RIGHT_INFINITE], cl
    test al, al
    je short read_selection_values
    test cl, cl
    jne near ptr check_cookie_and_return

read_selection_values:
    ; Read the four selection values that anchor the two transition edges.
    mov eax, dword ptr [esi]
    push eax
    mov ecx, edi
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [esi + 4]
    movss dword ptr [ebp - 54h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 50h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 4ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    lea eax, [esi + 4]
    push ecx
    mov ecx, edi
    movss dword ptr [ebp - 48h], xmm0
    mov dword ptr [ebp - 0b4h], eax
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    mov edx, dword ptr [esi + 8]
    movss dword ptr [ebp - 44h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 40h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 3ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    lea eax, [esi + 8]
    push edx
    mov ecx, edi
    movss dword ptr [ebp - 38h], xmm0
    mov dword ptr [ebp - 0d0h], eax
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 34h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 30h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 2ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov eax, dword ptr [ebx]
    push eax
    mov ecx, edi
    movss dword ptr [ebp - 28h], xmm0
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    movss dword ptr [ebp - 24h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 20h], xmm0
    movss xmm0, dword ptr [eax + 8]

    ; Allocate output vectors with eight entries of initial capacity.
    movss dword ptr [ebp - 1ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov eax, dword ptr [edx + MEMALLOC_ALLOC_SLOT]
    push 20h
    movss dword ptr [ebp - 18h], xmm0
    mov dword ptr [ebp + SAMPLE_TIME_CAPACITY], 8
    mov dword ptr [ebp + SAMPLE_TIME_GROW_SIZE], 0
    call eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov ebx, eax
    xor eax, eax
    mov dword ptr [ebp + SAMPLE_TIME_COUNT], eax
    mov dword ptr [ebp + SAMPLE_VALUE_GROW_SIZE], eax
    mov eax, dword ptr [edx + 4]
    push 80h
    mov dword ptr [ebp + SAMPLE_TIMES], ebx
    mov dword ptr [ebp + SAMPLE_TIME_ELEMENTS], ebx
    mov dword ptr [ebp + SAMPLE_VALUE_CAPACITY], 8
    call eax

    ; Use three frame times as the outer transition extent.
    mov ecx, dword ptr [ebp + ARG_FRAME_TIME]
    movss xmm0, dword ptr [EdgeWidthMultiplier]
    push ecx
    mov dword ptr [ebp + SAMPLE_VALUES], eax
    mov dword ptr [ebp + SAMPLE_VALUE_COUNT], 0
    mov dword ptr [ebp + SAMPLE_VALUE_ELEMENTS], eax
    mov dword ptr [ebp - 0cch], ecx
    movss dword ptr [esp], xmm0
    lea edx, [ebp - 0a8h]
    push edx
    lea ecx, [ebp - 0cch]
    call ScaleTime
    mov eax, dword ptr [esi]
    mov ecx, dword ptr [ebp - 0b4h]
    cmp dword ptr [ecx], eax
    jle near ptr initialize_left_endpoint
    mov edx, dword ptr [ebp + ARG_FRAME_TIME]
    lea ecx, [eax + 1]
    lea eax, [eax + edx*1 - 1]
    lea edx, [ecx + 1]
    mov dword ptr [ebp - 0a8h], ecx
    mov dword ptr [ebp - 0ach], eax
    cmp eax, edx
    jg short use_minimum_left_tick
    mov dword ptr [ebp - 0ach], edx

use_minimum_left_tick:
    ; Read nearby values and form the left time controls. The Vector4D
    ; boundary slope is evaluated inline from separate float seconds conversions.
    lea eax, [ebp - 0ach]
    mov ebx, dword ptr [eax]
    push ecx
    mov ecx, edi
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 0c4h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 0c0h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0bch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    push ebx
    mov ecx, edi
    movss dword ptr [ebp - 0b8h], xmm0
    call ReadLayerValue
    movss xmm2, dword ptr [eax]
    movss xmm3, dword ptr [eax + 4]
    movss xmm4, dword ptr [eax + 8]
    movss xmm5, dword ptr [eax + 0ch]
    mov eax, dword ptr [esi]
    mov edx, dword ptr [ebp - 0b4h]
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TimeThird]
    cvtsi2sd xmm1, eax
    mulsd xmm1, qword ptr [TimeTwoThirdsLower]
    addsd xmm0, xmm1
    cvttsd2si ecx, xmm0
    mov dword ptr [ebp - 0ach], ecx
    mov ecx, dword ptr [ebp - 0cch]
    add ecx, eax
    cmp dword ptr [ebp - 0ach], ecx
    jge short cache_left_control_tick
    lea ecx, [ebp - 0ach]
    jmp short calculate_left_extrapolation

cache_left_control_tick:
    mov dword ptr [ebp - 0d8h], ecx
    lea ecx, [ebp - 0d8h]

calculate_left_extrapolation:
    sub ebx, dword ptr [ebp - 0a8h]
    mov ecx, dword ptr [ecx]
    subss xmm2, dword ptr [ebp - 0c4h]
    subss xmm3, dword ptr [ebp - 0c0h]
    subss xmm4, dword ptr [ebp - 0bch]
    subss xmm5, dword ptr [ebp - 0b8h]
    movss xmm0, dword ptr [One]
    xorps xmm1, xmm1
    cvtsi2ss xmm1, ebx
    mulss xmm1, dword ptr [SecondsPerTick]
    divss xmm0, xmm1
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    mulss xmm4, xmm0
    mulss xmm5, xmm0
    mov ebx, ecx
    sub ebx, eax
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ebx
    mulss xmm0, dword ptr [SecondsPerTick]
    mov ebx, dword ptr [ebp - 0ach]
    mulss xmm2, xmm0
    addss xmm2, dword ptr [ebp - 54h]
    mulss xmm3, xmm0
    addss xmm3, dword ptr [ebp - 50h]
    mulss xmm4, xmm0
    addss xmm4, dword ptr [ebp - 4ch]
    mulss xmm5, xmm0
    addss xmm5, dword ptr [ebp - 48h]
    mov dword ptr [ebp - 0d8h], ecx
    movss dword ptr [ebp - 0c4h], xmm2
    movss dword ptr [ebp - 0c0h], xmm3
    movss dword ptr [ebp - 0bch], xmm4
    movss dword ptr [ebp - 0b8h], xmm5
    cmp ecx, ebx
    jge short use_left_boundary_value
    mov edx, dword ptr [ebp + ARG_FRAME_TIME]
    lea eax, [ecx + edx*1]
    cmp ebx, eax
    jge short save_left_extrapolation_tick
    lea eax, [ebp - 0ach]
    jmp short read_left_extrapolation_tick

save_left_extrapolation_tick:
    mov dword ptr [ebp - 0a8h], eax
    lea eax, [ebp - 0a8h]

read_left_extrapolation_tick:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, edi
    call ReadLayerValue
    mov edx, dword ptr [ebp - 0b4h]
    mov ecx, dword ptr [ebp - 0d8h]

use_left_boundary_value:
    ; Adjust the left transition endpoints for the opposite infinite edge.
    mov esi, dword ptr [esi]
    mov dword ptr [ebp - 10h], ecx
    mov cl, byte ptr [ebp + RIGHT_INFINITE]
    mov dword ptr [ebp - 14h], esi
    test cl, cl
    je short use_left_outer_tick
    movd xmm0, dword ptr [edx]
    xorps xmm1, xmm1
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TimeTwoThirds]
    cvtsi2sd xmm1, esi
    mulsd xmm1, qword ptr [TimeThirdLower]
    addsd xmm0, xmm1
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 0a8h], eax
    lea eax, [ebp - 0a8h]
    jmp short read_left_outer_tick

use_left_outer_tick:
    mov eax, edx

read_left_outer_tick:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 0ch], eax
    test cl, cl
    jne short prepare_left_sampler_controls
    mov eax, dword ptr [ebp - 0d0h]
    movd xmm1, dword ptr [edx]
    movd xmm0, dword ptr [eax]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm1, xmm1
    addsd xmm0, xmm1
    mulsd xmm0, qword ptr [TimeHalf]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 0a8h], edx
    lea edx, [ebp - 0a8h]

prepare_left_sampler_controls:
    ; Assemble the four control values for the left-side sampler.
    movss xmm0, dword ptr [ebp - 54h]
    mov eax, dword ptr [edx]
    movss xmm1, dword ptr [ebp - 40h]
    movss xmm2, dword ptr [ebp - 3ch]
    movss xmm3, dword ptr [ebp - 38h]
    movss dword ptr [ebp - 0a4h], xmm0
    movss xmm0, dword ptr [ebp - 50h]
    movss dword ptr [ebp - 0a0h], xmm0
    movss xmm0, dword ptr [ebp - 4ch]
    movss dword ptr [ebp - 9ch], xmm0
    movss xmm0, dword ptr [ebp - 48h]
    movss dword ptr [ebp - 98h], xmm0
    movss xmm0, dword ptr [ebp - 0c4h]
    movss dword ptr [ebp - 94h], xmm0
    movss xmm0, dword ptr [ebp - 0c0h]
    movss dword ptr [ebp - 90h], xmm0
    movss xmm0, dword ptr [ebp - 0bch]
    movss dword ptr [ebp - 8ch], xmm0
    movss xmm0, dword ptr [ebp - 0b8h]
    movss dword ptr [ebp - 88h], xmm0
    movss xmm0, dword ptr [ebp - 44h]
    mov dword ptr [ebp - 8], eax
    lea eax, [ebp - 0c4h]
    movss dword ptr [ebp - 84h], xmm0
    movss dword ptr [ebp - 0c4h], xmm0
    movss dword ptr [ebp - 0c0h], xmm1
    movss dword ptr [ebp - 0bch], xmm2
    movss dword ptr [ebp - 0b8h], xmm3
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 74h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 70h], xmm0
    movss xmm0, dword ptr [eax + 8]
    lea ecx, [ebp + SAMPLE_VALUES]
    push ecx
    movss dword ptr [ebp - 6ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    lea edx, [ebp + SAMPLE_TIMES]
    push edx
    mov edx, dword ptr [ebp + ARG_FRAME_TIME]
    lea eax, [ebp - 0a4h]
    push eax
    lea ecx, [ebp - 14h]
    push ecx
    push edx
    movss dword ptr [ebp - 80h], xmm1
    movss dword ptr [ebp - 7ch], xmm2
    movss dword ptr [ebp - 78h], xmm3
    movss dword ptr [ebp - 68h], xmm0
    call vector4_bezier_sample
    mov ebx, dword ptr [ebp + SAMPLE_TIMES]
    mov esi, dword ptr [ebp + SAMPLE_TIME_COUNT]
    add esp, 14h
    jmp short check_right_edge

initialize_left_endpoint:
    ; Without a left transition, keep the first endpoint and conditionally add its value.
    mov esi, 1
    mov dword ptr [ebp + SAMPLE_TIME_COUNT], esi
    mov dword ptr [ebp + SAMPLE_TIME_ELEMENTS], ebx
    test ebx, ebx
    je short check_left_infinite
    mov dword ptr [ebx], eax

check_left_infinite:
    cmp byte ptr [ebp + LEFT_INFINITE], 0
    lea eax, [ebp - 34h]
    jne short append_left_endpoint_value
    lea eax, [ebp - 54h]

append_left_endpoint_value:
    push eax
    push 0
    lea ecx, [ebp + SAMPLE_VALUES]
    call InsertVector4

check_right_edge:
    mov eax, dword ptr [ebp + RIGHT_FALLOFF_PTR]
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 0d0h]
    cmp eax, dword ptr [ecx]
    jle near ptr append_right_endpoint_time
    lea esi, [eax - 1]
    sub eax, dword ptr [ebp + ARG_FRAME_TIME]
    lea ecx, [esi - 1]
    inc eax
    mov dword ptr [ebp - 0a8h], eax
    cmp eax, ecx
    jl short choose_right_handle_tick
    mov dword ptr [ebp - 0a8h], ecx

choose_right_handle_tick:
    ; Construct the matching transition and extrapolated value on the right edge.
    lea eax, [ebp - 0a8h]
    mov ebx, dword ptr [eax]
    push esi
    mov ecx, edi
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 0c4h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 0c0h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0bch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    push ebx
    mov ecx, edi
    movss dword ptr [ebp - 0b8h], xmm0
    call ReadLayerValue
    mov edx, dword ptr [ebp + RIGHT_FALLOFF_PTR]
    mov ecx, dword ptr [ebp - 0d0h]
    movss xmm2, dword ptr [eax]
    movss xmm0, dword ptr [eax + 4]
    movss xmm3, dword ptr [eax + 8]
    movss xmm4, dword ptr [eax + 0ch]
    mov eax, dword ptr [edx]
    movd xmm1, dword ptr [ecx]
    xorps xmm5, xmm5
    cvtdq2pd xmm1, xmm1
    mulsd xmm1, qword ptr [TimeThird]
    mov ecx, eax
    sub ecx, dword ptr [ebp - 0cch]
    cvtsi2sd xmm5, eax
    mulsd xmm5, qword ptr [TimeTwoThirdsLower]
    addsd xmm1, xmm5
    cvttsd2si edx, xmm1
    mov dword ptr [ebp - 0ach], edx
    cmp edx, ecx
    jle short cache_right_control_tick
    lea ecx, [ebp - 0ach]
    jmp short calculate_right_extrapolation

cache_right_control_tick:
    mov dword ptr [ebp - 0a8h], ecx
    lea ecx, [ebp - 0a8h]

calculate_right_extrapolation:
    subss xmm0, dword ptr [ebp - 0c0h]
    subss xmm3, dword ptr [ebp - 0bch]
    subss xmm2, dword ptr [ebp - 0c4h]
    mov ecx, dword ptr [ecx]
    subss xmm4, dword ptr [ebp - 0b8h]
    xorps xmm1, xmm1
    movaps xmm5, xmm0
    movss xmm0, dword ptr [One]
    sub ebx, esi
    cvtsi2ss xmm1, ebx
    mulss xmm1, dword ptr [SecondsPerTick]
    divss xmm0, xmm1
    mulss xmm2, xmm0
    movaps xmm1, xmm0
    movaps xmm6, xmm3
    movaps xmm3, xmm0
    mulss xmm0, xmm4
    mulss xmm1, xmm5
    movaps xmm5, xmm0
    mov esi, ecx
    sub esi, eax
    xorps xmm0, xmm0
    cvtsi2ss xmm0, esi
    mulss xmm0, dword ptr [SecondsPerTick]
    movaps xmm4, xmm0
    mulss xmm4, xmm1
    mulss xmm3, xmm6
    mulss xmm2, xmm0
    addss xmm2, dword ptr [ebp - 24h]
    movaps xmm1, xmm0
    mulss xmm1, xmm3
    movss xmm3, dword ptr [ebp - 1ch]
    addss xmm3, xmm1
    movss xmm1, dword ptr [ebp - 18h]
    movss dword ptr [ebp - 0c4h], xmm2
    movss xmm2, dword ptr [ebp - 20h]
    mulss xmm0, xmm5
    addss xmm2, xmm4
    addss xmm1, xmm0
    mov dword ptr [ebp - 0d8h], ecx
    movss dword ptr [ebp - 0c0h], xmm2
    movss dword ptr [ebp - 0bch], xmm3
    movss dword ptr [ebp - 0b8h], xmm1
    cmp ecx, edx
    jle short choose_right_inner_tick
    sub ecx, dword ptr [ebp + ARG_FRAME_TIME]
    cmp edx, ecx
    jle short save_right_extrapolation_tick
    lea eax, [ebp - 0ach]
    jmp short read_right_extrapolation_tick

save_right_extrapolation_tick:
    mov dword ptr [ebp - 0a8h], ecx
    lea eax, [ebp - 0a8h]

read_right_extrapolation_tick:
    mov eax, dword ptr [eax]
    push eax
    mov ecx, edi
    call ReadLayerValue
    movss xmm2, dword ptr [ebp - 0c0h]
    movss xmm3, dword ptr [ebp - 0bch]
    movss xmm1, dword ptr [ebp - 0b8h]
    mov ecx, dword ptr [ebp - 0d8h]

choose_right_inner_tick:
    ; Adjust the right-side time controls for the opposite infinite edge.
    mov bl, byte ptr [ebp + LEFT_INFINITE]
    test bl, bl
    je short adjust_right_inner_tick
    mov eax, dword ptr [ebp - 0d0h]
    mov edx, eax
    jmp short read_right_inner_tick

adjust_right_inner_tick:
    mov edx, dword ptr [ebp - 0d0h]
    mov eax, dword ptr [ebp - 0b4h]
    movd xmm0, dword ptr [edx]
    movd xmm4, dword ptr [eax]
    mov eax, dword ptr [ebp - 0d0h]
    cvtdq2pd xmm0, xmm0
    cvtdq2pd xmm4, xmm4
    addsd xmm0, xmm4
    mulsd xmm0, qword ptr [TimeHalf]
    cvttsd2si edx, xmm0
    mov dword ptr [ebp - 0a8h], edx
    lea edx, [ebp - 0a8h]

read_right_inner_tick:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 64h], edx
    test bl, bl
    je short use_right_extrapolated_value
    mov edx, dword ptr [ebp + RIGHT_FALLOFF_PTR]
    movd xmm4, dword ptr [eax]
    movd xmm0, dword ptr [edx]
    cvtdq2pd xmm0, xmm0
    mulsd xmm0, qword ptr [TimeThird]
    cvtdq2pd xmm4, xmm4
    mulsd xmm4, qword ptr [TimeTwoThirdsLower]
    addsd xmm0, xmm4
    cvttsd2si eax, xmm0
    mov dword ptr [ebp - 0a8h], eax
    lea eax, [ebp - 0a8h]

use_right_extrapolated_value:
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp + RIGHT_FALLOFF_PTR]
    mov dword ptr [ebp - 5ch], ecx
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp - 60h], edx
    mov dword ptr [ebp - 58h], ecx
    lea eax, [ebp - 14h]
    test bl, bl
    je short copy_right_edge_value
    movss xmm0, dword ptr [ebp - 34h]
    movss dword ptr [ebp - 14h], xmm0
    movss xmm0, dword ptr [ebp - 30h]
    movss dword ptr [ebp - 10h], xmm0
    movss xmm0, dword ptr [ebp - 2ch]
    movss dword ptr [ebp - 0ch], xmm0
    movss xmm0, dword ptr [ebp - 28h]
    jmp short prepare_right_sampler_controls

copy_right_edge_value:
    movss xmm0, dword ptr [ebp - 44h]
    movss dword ptr [ebp - 14h], xmm0
    movss xmm0, dword ptr [ebp - 40h]
    movss dword ptr [ebp - 10h], xmm0
    movss xmm0, dword ptr [ebp - 3ch]
    movss dword ptr [ebp - 0ch], xmm0
    movss xmm0, dword ptr [ebp - 38h]

prepare_right_sampler_controls:
    ; Assemble the right-side controls and sample the transition.
    movss dword ptr [ebp - 8], xmm0
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 0a4h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 0a0h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 9ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    movss dword ptr [ebp - 98h], xmm0
    movss xmm0, dword ptr [ebp - 34h]
    movss dword ptr [ebp - 94h], xmm0
    movss xmm0, dword ptr [ebp - 30h]
    movss dword ptr [ebp - 90h], xmm0
    movss xmm0, dword ptr [ebp - 2ch]
    movss dword ptr [ebp - 8ch], xmm0
    movss xmm0, dword ptr [ebp - 28h]
    movss dword ptr [ebp - 88h], xmm0
    movss xmm0, dword ptr [ebp - 0c4h]
    movss dword ptr [ebp - 84h], xmm0
    movss xmm0, dword ptr [ebp - 24h]
    lea edx, [ebp + SAMPLE_VALUES]
    push edx
    lea eax, [ebp + SAMPLE_TIMES]
    push eax
    mov eax, dword ptr [ebp + ARG_FRAME_TIME]
    movss dword ptr [ebp - 74h], xmm0
    movss xmm0, dword ptr [ebp - 20h]
    lea ecx, [ebp - 0a4h]
    push ecx
    movss dword ptr [ebp - 70h], xmm0
    movss xmm0, dword ptr [ebp - 1ch]
    lea edx, [ebp - 64h]
    push edx
    movss dword ptr [ebp - 6ch], xmm0
    movss xmm0, dword ptr [ebp - 18h]
    push eax
    movss dword ptr [ebp - 80h], xmm2
    movss dword ptr [ebp - 7ch], xmm3
    movss dword ptr [ebp - 78h], xmm1
    movss dword ptr [ebp - 68h], xmm0
    call vector4_bezier_sample
    mov ebx, dword ptr [ebp + SAMPLE_TIMES]
    add esp, 14h
    jmp near ptr prepare_key_update

append_right_endpoint_time:
    ; Without a right transition, append the final time and its endpoint value.
    mov eax, dword ptr [ebp + SAMPLE_TIME_CAPACITY]
    lea edx, [esi + 1]
    mov ecx, esi
    mov dword ptr [ebp - 0cch], ecx
    cmp edx, eax
    jle short increment_time_count
    sub esi, eax
    inc esi
    push esi
    lea ecx, [ebp + SAMPLE_TIMES]
    call GrowTimeStorage
    mov esi, dword ptr [ebp + SAMPLE_TIME_COUNT]
    mov ebx, dword ptr [ebp + SAMPLE_TIMES]
    mov ecx, dword ptr [ebp - 0cch]

increment_time_count:
    inc esi
    mov eax, esi
    sub eax, ecx
    dec eax
    mov dword ptr [ebp + SAMPLE_TIME_COUNT], esi
    test eax, eax
    jle short store_right_endpoint_time
    add eax, eax
    add eax, eax
    lea ecx, [ebx + ecx*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    mov ecx, dword ptr [ebp - 0cch]
    add esp, 0ch

store_right_endpoint_time:
    lea ecx, [ebx + ecx*4]
    test ecx, ecx
    je short check_right_infinite
    mov edx, dword ptr [ebp + RIGHT_FALLOFF_PTR]
    mov eax, dword ptr [edx]
    mov dword ptr [ecx], eax

check_right_infinite:
    cmp byte ptr [ebp + RIGHT_INFINITE], 0
    lea eax, [ebp - 44h]
    jne short append_right_endpoint_value
    lea eax, [ebp - 24h]

append_right_endpoint_value:
    mov ecx, dword ptr [ebp + SAMPLE_VALUE_COUNT]
    push eax
    push ecx
    lea ecx, [ebp + SAMPLE_VALUES]
    call InsertVector4

prepare_key_update:
    ; Prepare to update existing keys in the original inclusive index range.
    mov eax, dword ptr [ebp + KEY_COUNT]
    xor esi, esi
    mov dword ptr [ebp + SCRATCH_BUFFER], esi
    test eax, eax
    je short begin_key_update
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov edx, dword ptr [ecx]
    shl eax, 4
    push eax
    mov eax, dword ptr [edx + MEMALLOC_ALLOC_SLOT]
    call eax
    mov dword ptr [ebp + SCRATCH_BUFFER], eax

begin_key_update:
    mov eax, dword ptr [ebp + ARG_FIRST_KEY]
    mov ecx, eax
    mov dword ptr [ebp + KEY_INDEX], ecx
    cmp eax, dword ptr [ebp + ARG_LAST_KEY]
    jg near ptr release_scratch_buffer
    shl eax, 4
    mov dword ptr [ebp + VALUE_BYTE_OFFSET], eax

read_original_key_time:
    ; Walk the original key times in order and find the generated sample interval.
    mov edx, dword ptr [edi + LAYER_TIME_STORAGE]
    mov eax, dword ptr [edx + ecx*4]
    mov edx, dword ptr [ebp + SAMPLE_TIME_COUNT]
    cmp eax, dword ptr [ebx]
    jle short choose_key_sample
    cmp esi, edx
    jge short choose_key_sample

find_key_sample_interval:
    cmp eax, dword ptr [ebx + esi*4]
    jle short choose_key_sample
    inc esi
    cmp esi, edx
    jl short find_key_sample_interval

choose_key_sample:
    test esi, esi
    jle short match_first_sample
    cmp esi, edx
    jge short check_exact_first_sample

    ; Inside the generated interval the stock path calls the time fraction helper
    ; and discards its result. Preserve the existing Vector4D through the attribute setter.
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [ebx + esi*4 - 4]
    push 1
    push ecx
    push edx
    push eax
    call TimeFraction
    fstp st(0)
    mov eax, dword ptr [edi + LAYER_VALUES]
    mov edx, dword ptr [ebp + KEY_INDEX]
    lea ecx, [edi + LAYER_VALUES]
    add esp, 10h
    add eax, dword ptr [ebp + VALUE_BYTE_OFFSET]
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 64h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 60h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 5ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    lea eax, [ebp - 64h]
    push eax
    movss dword ptr [ebp - 58h], xmm0
    push edx
    jmp short set_layer_value

check_exact_first_sample:
    ; At the first exact sample, select the original or generated value using the component flags.
    test esi, esi

match_first_sample:
    jne short advance_key_update
    cmp eax, dword ptr [ebx]
    jne short advance_key_update
    cmp dword ptr [ebp + ARG_COMPONENT_FLAGS], 0
    jne short use_first_generated_value
    mov eax, dword ptr [edi + LAYER_VALUES]
    add eax, dword ptr [ebp + VALUE_BYTE_OFFSET]
    jmp short copy_first_value_to_attribute

use_first_generated_value:
    mov eax, dword ptr [ebp + SAMPLE_VALUES]

copy_first_value_to_attribute:
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 14h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 10h], xmm0
    movss xmm0, dword ptr [eax + 8]
    movss dword ptr [ebp - 0ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    lea eax, [ebp - 14h]
    push eax
    push ecx
    movss dword ptr [ebp - 8], xmm0
    lea ecx, [edi + LAYER_VALUES]

set_layer_value:
    call SetLayerValue
    mov ecx, dword ptr [ebp + KEY_INDEX]

advance_key_update:
    add dword ptr [ebp + VALUE_BYTE_OFFSET], 10h
    inc ecx
    mov dword ptr [ebp + KEY_INDEX], ecx
    cmp ecx, dword ptr [ebp + ARG_LAST_KEY]
    jle near ptr read_original_key_time

release_scratch_buffer:
    ; Release allocated scratch, value and time storage through the tier0 allocator.
    mov eax, dword ptr [ebp + SCRATCH_BUFFER]
    test eax, eax
    je short release_sample_values
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + MEMALLOC_FREE_SLOT]
    call eax

release_sample_values:
    cmp dword ptr [ebp + SAMPLE_VALUE_GROW_SIZE], 0
    jl short release_sample_times
    mov eax, dword ptr [ebp + SAMPLE_VALUES]
    test eax, eax
    je short release_sample_times
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + MEMALLOC_FREE_SLOT]
    call eax

release_sample_times:
    cmp dword ptr [ebp + SAMPLE_TIME_GROW_SIZE], 0
    jl short check_cookie_and_return
    test ebx, ebx
    je short check_cookie_and_return
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + MEMALLOC_FREE_SLOT]
    push ebx
    call eax

check_cookie_and_return:
    mov ecx, dword ptr [ebp + SECURITY_COOKIE]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 18h
RoundFilterVector4 ENDP
END
