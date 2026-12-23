; Vector4D time-selection sampling and boundary extrapolation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME

InsertTimeBefore TEXTEQU <?InsertBefore@?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAEHHABVDmeTime_t@@@Z>
InsertVector4Before TEXTEQU <?InsertBefore@?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@QAEHHABVVector4D@@@Z>
GrowTimeStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN InsertTimeBefore:NEAR
EXTERN InsertVector4Before:NEAR
EXTERN GrowTimeStorage:NEAR
EXTERN MoveBytes:NEAR
EXTERN __imp__g_pMemAlloc:DWORD

.rdata$vector4_one SEGMENT DWORD READONLY 'DATA'
__real@3f800000 REAL4 1.0
.rdata$vector4_one ENDS
.rdata$vector4_four SEGMENT DWORD READONLY 'DATA'
__real@40800000 REAL4 4.0
.rdata$vector4_four ENDS
.rdata$vector4_seconds_per_tick SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 REAL4 38d1b717r ; DmeTime_t::GetSeconds multiplier
.rdata$vector4_seconds_per_tick ENDS

; CUtlVector starts with its CUtlMemory member.
ALLOCATION_COUNT EQU 4
GROW_SIZE EQU 8
ELEMENT_COUNT EQU 0ch
ELEMENTS EQU 10h
ALLOC_SLOT EQU 4
REALLOC_SLOT EQU 0ch
DMETIME_MINTIME EQU 80000001h

; The output-time vector is held in esi. Its original stack slot is reused.
ARG_STEP_TICKS EQU 8
ARG_TIME_CONTROLS EQU 0ch
ARG_VALUE_CONTROLS EQU 10h
ARG_TIMES_OR_INDEX EQU 14h
ARG_VALUES EQU 18h
LAST_CONTROL_PTR EQU -4
SAMPLE_LIMIT EQU -8
PARAMETER_STEP EQU -0ch
SAMPLE_VALUE EQU -1ch

; Boundary-helper stack arguments.
BOUNDARY_RESULT EQU 8
BOUNDARY_INITIAL EQU 0ch
BOUNDARY_REFERENCE_START EQU 1ch
BOUNDARY_REFERENCE_END EQU 2ch
BOUNDARY_INITIAL_TIME EQU 3ch
BOUNDARY_REFERENCE_START_TIME EQU 40h
BOUNDARY_REFERENCE_END_TIME EQU 44h
BOUNDARY_TARGET_TIME EQU 48h

.text$vector4_sampler SEGMENT PARA PUBLIC 'CODE'
PUBLIC vector4_bezier_sample
vector4_bezier_sample PROC
    ; Five cdecl arguments. Output vectors use the x86 CUtlVector layout.
    push ebp
    mov ebp, esp
    sub esp, 1ch
    movd xmm1, dword ptr [ebp + ARG_STEP_TICKS]
    push ebx
    push esi
    mov esi, dword ptr [ebp + ARG_TIMES_OR_INDEX]
    mov ecx, dword ptr [esi + ELEMENT_COUNT]
    push edi
    mov edi, dword ptr [ebp + ARG_TIME_CONTROLS]

    ; Count the samples from the duration in ticks, scaled by four.
    lea eax, [edi + 0ch]
    mov dword ptr [ebp + LAST_CONTROL_PTR], eax
    mov eax, dword ptr [eax]
    sub eax, dword ptr [edi]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [__real@40800000]
    cvttss2si eax, xmm0
    mov dword ptr [ebp + SAMPLE_LIMIT], eax

    ; Ensure room for the output times. Keep external buffers intact.
    lea eax, [ecx + eax*1 + 2]
    cmp dword ptr [esi + ALLOCATION_COUNT], eax
    jge short refresh_time_elements
    cmp dword ptr [esi + GROW_SIZE], 0
    jl short refresh_time_elements
    mov edx, dword ptr [esi]
    mov dword ptr [esi + ALLOCATION_COUNT], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    push eax
    test edx, edx
    je short allocate_time_storage
    mov ebx, dword ptr [ecx]
    push edx
    mov edx, dword ptr [ebx + REALLOC_SLOT]
    call edx
    jmp short store_time_storage

allocate_time_storage:
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + ALLOC_SLOT]
    call eax

store_time_storage:
    mov dword ptr [esi], eax

refresh_time_elements:
    mov ecx, dword ptr [esi]
    mov ebx, dword ptr [ebp + ARG_VALUES]
    mov eax, dword ptr [ebp + SAMPLE_LIMIT]
    mov dword ptr [esi + ELEMENTS], ecx

    ; Ensure room for the output Vector4D values, 16 bytes per value.
    mov edx, dword ptr [ebx + ELEMENT_COUNT]
    lea eax, [eax + edx*1 + 2]
    cmp dword ptr [ebx + ALLOCATION_COUNT], eax
    jge short refresh_value_elements
    cmp dword ptr [ebx + GROW_SIZE], 0
    jl short refresh_value_elements
    mov dword ptr [ebx + ALLOCATION_COUNT], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    shl eax, 4
    cmp dword ptr [ebx], 0
    push eax
    je short allocate_value_storage
    mov eax, dword ptr [ebx]
    push eax
    mov eax, dword ptr [edx + REALLOC_SLOT]
    call eax
    jmp short store_value_storage

allocate_value_storage:
    mov eax, dword ptr [edx + ALLOC_SLOT]
    call eax

store_value_storage:
    mov dword ptr [ebx], eax

refresh_value_elements:
    mov ecx, dword ptr [ebx]
    mov dword ptr [ebx + ELEMENTS], ecx

    ; Read the last output tick or use DMETIME_MINTIME for an empty output.
    mov eax, dword ptr [esi + ELEMENT_COUNT]
    test eax, eax
    jle short empty_time_output
    mov edx, dword ptr [esi]
    lea ecx, [edx + eax*4 - 4]
    jmp short read_last_time

empty_time_output:
    mov dword ptr [ebp + ARG_TIMES_OR_INDEX], DMETIME_MINTIME
    lea ecx, [ebp + ARG_TIMES_OR_INDEX]

read_last_time:
    mov edx, dword ptr [ebp + SAMPLE_LIMIT]
    mov ecx, dword ptr [ecx]
    mov dword ptr [ebp + ARG_TIMES_OR_INDEX], ecx

    ; For a short span, check the time and value endpoint appends separately.
    cmp edx, 2
    jge short begin_sampling
    cmp dword ptr [edi], ecx
    jle short check_short_values
    push edi
    push eax
    mov ecx, esi
    call InsertTimeBefore
    mov eax, dword ptr [ebp + LAST_CONTROL_PTR]
    mov ecx, dword ptr [esi + ELEMENT_COUNT]
    push eax
    push ecx
    mov ecx, esi
    call InsertTimeBefore
    mov ecx, dword ptr [ebp + ARG_TIMES_OR_INDEX]

check_short_values:
    mov edx, dword ptr [ebp + LAST_CONTROL_PTR]
    cmp dword ptr [edx], ecx
    jle near ptr return_to_caller
    mov esi, dword ptr [ebp + ARG_VALUE_CONTROLS]
    mov eax, dword ptr [ebx + ELEMENT_COUNT]
    push esi
    push eax
    mov ecx, ebx
    call InsertVector4Before
    mov ecx, dword ptr [ebx + ELEMENT_COUNT]
    add esi, 30h
    push esi
    push ecx
    mov ecx, ebx
    call InsertVector4Before
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

begin_sampling:
    ; Visit odd sample indices, with a parameter step of 1 / (sampleCount - 1).
    movss xmm5, dword ptr [__real@3f800000]
    dec edx
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    mov edx, 1
    divss xmm5, xmm0
    movss dword ptr [ebp + PARAMETER_STEP], xmm5
    mov dword ptr [ebp + ARG_TIMES_OR_INDEX], edx
    cmp dword ptr [ebp + SAMPLE_LIMIT], edx
    jle near ptr check_final_endpoint

interpolate_ticks:
    ; De Casteljau interpolation for the four time controls. Compute u and
    ; 1-u in float, then use double products and truncate each lerp to ticks.
    movss xmm1, dword ptr [__real@3f800000]
    movd xmm2, dword ptr [edi + 4]
    movd xmm3, dword ptr [edi + 8]
    xorps xmm0, xmm0
    cvtdq2pd xmm3, xmm3
    cvtsi2ss xmm0, edx
    mulss xmm0, xmm5
    subss xmm1, xmm0
    cvtps2pd xmm6, xmm1
    cvtps2pd xmm4, xmm0
    mulsd xmm4, xmm3
    cvtps2pd xmm7, xmm0
    cvtdq2pd xmm2, xmm2
    mulsd xmm6, xmm2
    addsd xmm4, xmm6
    cvttsd2si eax, xmm4

    ; Finish the two quadratic time points and combine them, preserving truncation.
    xorps xmm4, xmm4
    cvtsi2sd xmm4, eax
    mov eax, dword ptr [ebp + LAST_CONTROL_PTR]
    movd xmm6, dword ptr [eax]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm1
    mulsd xmm7, xmm3
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    cvtps2pd xmm7, xmm1
    cvtps2pd xmm6, xmm0
    mulsd xmm3, xmm6
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm4
    addsd xmm3, xmm6
    cvttsd2si eax, xmm3
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    cvtps2pd xmm6, xmm0
    mulsd xmm3, xmm6
    movd xmm6, dword ptr [edi]
    cvtdq2pd xmm6, xmm6
    mulsd xmm6, xmm7
    cvtps2pd xmm7, xmm0
    mulsd xmm7, xmm2
    addsd xmm6, xmm7
    cvttsd2si eax, xmm6
    xorps xmm2, xmm2
    cvtps2pd xmm0, xmm0
    cvtsi2sd xmm2, eax
    mulsd xmm0, xmm4
    cvtps2pd xmm6, xmm1
    mulsd xmm2, xmm6
    addsd xmm2, xmm0
    xorps xmm0, xmm0
    cvttsd2si eax, xmm2
    cvtsi2sd xmm0, eax
    cvtps2pd xmm1, xmm1
    mulsd xmm0, xmm1
    addsd xmm3, xmm0
    cvttsd2si ebx, xmm3

    ; Only append ticks after the last output tick. The Vector4D specialization
    ; supplies the first value control for every interior sample.
    cmp ebx, ecx
    jle near ptr advance_sample
    mov eax, dword ptr [ebp + ARG_VALUE_CONTROLS]
    movss xmm0, dword ptr [eax]
    movss xmm1, dword ptr [eax + 4]
    movss xmm2, dword ptr [eax + 8]
    movss xmm3, dword ptr [eax + 0ch]
    mov edi, dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ALLOCATION_COUNT]
    lea ecx, [edi + 1]
    movss dword ptr [ebp + SAMPLE_VALUE], xmm0
    movss dword ptr [ebp + SAMPLE_VALUE + 4], xmm1
    movss dword ptr [ebp + SAMPLE_VALUE + 8], xmm2
    movss dword ptr [ebp + SAMPLE_VALUE + 0ch], xmm3

    ; Inline AddToTail for the sampled tick before adding its value.
    cmp ecx, eax
    jle short grow_sample_time_count
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call GrowTimeStorage

grow_sample_time_count:
    inc dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ELEMENT_COUNT]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + ELEMENTS], ecx
    test eax, eax
    jle short store_sample_tick
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    add esp, 0ch

store_sample_tick:
    mov ecx, dword ptr [esi]
    lea eax, [ecx + edi*4]
    test eax, eax
    je short append_sample_value
    mov dword ptr [eax], ebx

append_sample_value:
    mov ecx, dword ptr [ebp + ARG_VALUES]
    mov eax, dword ptr [ecx + ELEMENT_COUNT]
    lea edx, [ebp + SAMPLE_VALUE]
    push edx
    push eax
    call InsertVector4Before
    movss xmm5, dword ptr [ebp + PARAMETER_STEP]
    mov edx, dword ptr [ebp + ARG_TIMES_OR_INDEX]
    mov edi, dword ptr [ebp + ARG_TIME_CONTROLS]
    mov ecx, ebx

advance_sample:
    ; Advance by two and keep the original tick when no sample was appended.
    add edx, 2
    mov dword ptr [ebp + ARG_TIMES_OR_INDEX], edx
    cmp edx, dword ptr [ebp + SAMPLE_LIMIT]
    jl near ptr interpolate_ticks
    mov ebx, dword ptr [ebp + ARG_VALUES]

check_final_endpoint:
    ; If it follows the last output tick, append the final control tick and value.
    mov edx, dword ptr [ebp + LAST_CONTROL_PTR]
    cmp dword ptr [edx], ecx
    jle short return_to_caller
    mov edi, dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ALLOCATION_COUNT]
    lea ecx, [edi + 1]
    cmp ecx, eax
    jle short grow_final_time_count
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call GrowTimeStorage

grow_final_time_count:
    inc dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ELEMENT_COUNT]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + ELEMENTS], ecx
    test eax, eax
    jle short store_final_time
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    add esp, 0ch

store_final_time:
    mov ecx, dword ptr [esi]
    lea edi, [ecx + edi*4]
    test edi, edi
    je short append_final_value
    mov edx, dword ptr [ebp + LAST_CONTROL_PTR]
    mov eax, dword ptr [edx]
    mov dword ptr [edi], eax

append_final_value:
    mov ecx, dword ptr [ebp + ARG_VALUE_CONTROLS]
    mov edx, dword ptr [ebx + ELEMENT_COUNT]
    add ecx, 30h
    push ecx
    push edx
    mov ecx, ebx
    call InsertVector4Before

return_to_caller:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
vector4_bezier_sample ENDP
.text$vector4_sampler ENDS

.text$vector4_boundary SEGMENT PARA PUBLIC 'CODE'
PUBLIC vector4_boundary_step
vector4_boundary_step PROC
    ; The hidden result pointer is followed by three Vector4D values and four ticks.
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + BOUNDARY_REFERENCE_END_TIME]
    sub eax, dword ptr [ebp + BOUNDARY_REFERENCE_START_TIME]
    movss xmm0, dword ptr [__real@3f800000]
    mov ecx, dword ptr [ebp + BOUNDARY_TARGET_TIME]

    ; Subtract the two reference values component by component.
    movss xmm1, dword ptr [ebp + BOUNDARY_REFERENCE_END]
    subss xmm1, dword ptr [ebp + BOUNDARY_REFERENCE_START]
    movss xmm2, dword ptr [ebp + BOUNDARY_REFERENCE_END + 4]
    subss xmm2, dword ptr [ebp + BOUNDARY_REFERENCE_START + 4]
    movss xmm3, dword ptr [ebp + BOUNDARY_REFERENCE_END + 8]
    subss xmm3, dword ptr [ebp + BOUNDARY_REFERENCE_START + 8]
    movss xmm4, dword ptr [ebp + BOUNDARY_REFERENCE_END + 0ch]
    subss xmm4, dword ptr [ebp + BOUNDARY_REFERENCE_START + 0ch]

    ; Calculate the single-precision reference duration in seconds and its reciprocal.
    sub ecx, dword ptr [ebp + BOUNDARY_INITIAL_TIME]
    xorps xmm5, xmm5
    cvtsi2ss xmm5, eax
    mulss xmm5, dword ptr [__real@38d1b717]
    mov eax, dword ptr [ebp + BOUNDARY_RESULT]
    divss xmm0, xmm5
    mulss xmm1, xmm0
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    mulss xmm4, xmm0

    ; Scale the per-second slope by the time from the initial tick to the target.
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mulss xmm0, dword ptr [__real@38d1b717]
    mulss xmm1, xmm0
    mulss xmm2, xmm0
    mulss xmm3, xmm0
    mulss xmm4, xmm0

    ; Add the scaled offset to the initial value and return it through the result pointer.
    movss xmm0, dword ptr [ebp + BOUNDARY_INITIAL]
    addss xmm0, xmm1
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp + BOUNDARY_INITIAL + 4]
    addss xmm0, xmm2
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [ebp + BOUNDARY_INITIAL + 8]
    addss xmm0, xmm3
    movss dword ptr [eax + 8], xmm0
    movss xmm0, dword ptr [ebp + BOUNDARY_INITIAL + 0ch]
    addss xmm0, xmm4
    movss dword ptr [eax + 0ch], xmm0
    pop ebp
    ret
vector4_boundary_step ENDP
.text$vector4_boundary ENDS
END
