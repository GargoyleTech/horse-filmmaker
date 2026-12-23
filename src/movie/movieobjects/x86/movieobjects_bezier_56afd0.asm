; MovieObjects Vector cubic Bezier sampling for log layer edits.
; Entry ABI recovered from BlendTowardsRoundFilter and SmoothDeleteUsingTimeSelection.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME

InsertTimeBefore TEXTEQU <?InsertBefore@?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAEHHABVDmeTime_t@@@Z>
InsertVectorBefore TEXTEQU <?InsertBefore@?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAEHHABVVector@@@Z>
GrowTimeStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN InsertTimeBefore:NEAR
EXTERN InsertVectorBefore:NEAR
EXTERN GrowTimeStorage:NEAR
EXTERN MoveBytes:NEAR
EXTERN __imp__g_pMemAlloc:DWORD

; Separate four-byte sections let the binder verify each literal.
.rdata$bezier_one SEGMENT DWORD READONLY 'DATA'
__real@3f800000 REAL4 1.0
.rdata$bezier_one ENDS
.rdata$bezier_four SEGMENT DWORD READONLY 'DATA'
__real@40800000 REAL4 4.0
.rdata$bezier_four ENDS

; CUtlVector begins with its CUtlMemory member.
ALLOCATION_COUNT EQU 4
GROW_SIZE EQU 8
ELEMENT_COUNT EQU 0ch
ELEMENTS EQU 10h

; Release overloads as laid out by the x86 MSVC IMemAlloc ABI.
ALLOC_SLOT EQU 4
REALLOC_SLOT EQU 0ch
DMETIME_MINTIME EQU 80000001h

; The output-time argument is held in esi. Its stack slot is reused for ticks.
ARG_STEP_TICKS EQU 8
ARG_TIME_CONTROLS EQU 0ch
ARG_VECTOR_CONTROLS EQU 10h
ARG_TIMES_OR_SAMPLE EQU 14h
ARG_VECTORS EQU 18h
FINAL_TIME_PTR EQU -4
SAMPLE_LIMIT EQU -8
LAST_TIME EQU -0ch
SAMPLE_INDEX EQU -10h
PAIR23_Z EQU -14h
PAIR23_Y EQU -18h
PAIR23_X EQU -1ch
PAIR01_Z EQU -20h
PAIR01_Y EQU -24h
PAIR01_X EQU -28h
CONTROL1_Z EQU -2ch
PARAMETER_STEP EQU -30h
CONTROL2_Z EQU -34h
WEIGHTED_PAIR12_Z EQU -38h
WEIGHTED_PAIR12_Y EQU -3ch
WEIGHTED_PAIR12_X EQU -40h
WEIGHTED_CONTROL0_Z EQU -44h
WEIGHTED_CONTROL0_Y EQU -48h
WEIGHTED_PAIR01_Z EQU -50h
WEIGHTED_PAIR01_Y EQU -54h
RESULT_Z EQU -5ch
RESULT_Y EQU -60h
RESULT_X EQU -64h
WEIGHTED_CONTROL2_Z EQU -68h
WEIGHTED_CONTROL2_Y EQU -6ch
WEIGHTED_CONTROL1_Z EQU -74h
WEIGHTED_CONTROL1_Y EQU -78h
PAIR12_Z EQU -80h
PAIR23_Z_TIMES_U EQU -8ch

.code
PUBLIC _MovieObjectsSampleVectorBezier
_MovieObjectsSampleVectorBezier PROC
    ; Set up a cdecl frame. Arguments are the sampling step in ticks, the four
    ; time controls, the four Vector controls, and the two output vectors.
    push ebp
    mov ebp, esp
    sub esp, 94h
    movd xmm1, dword ptr [ebp + ARG_STEP_TICKS]
    push ebx
    push esi
    mov esi, dword ptr [ebp + ARG_TIMES_OR_SAMPLE]
    push edi
    mov edi, dword ptr [ebp + ARG_TIME_CONTROLS]

    ; n = int(float(double(t3 - t0) / double(stepTicks)) * 4.0f).
    lea eax, [edi + 0ch]
    mov dword ptr [ebp + FINAL_TIME_PTR], eax
    mov eax, dword ptr [eax]
    sub eax, dword ptr [edi]
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    mov eax, dword ptr [esi + ELEMENT_COUNT]
    cvtdq2pd xmm1, xmm1
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    mulss xmm0, dword ptr [__real@40800000]
    cvttss2si edx, xmm0

    ; Inline EnsureCapacity for output times. Negative grow size means external storage.
    lea eax, [eax + edx*1 + 2]
    mov dword ptr [ebp + SAMPLE_LIMIT], edx
    cmp dword ptr [esi + ALLOCATION_COUNT], eax
    jge short refresh_time_storage
    cmp dword ptr [esi + GROW_SIZE], 0
    jl short refresh_time_storage
    mov edx, dword ptr [esi]
    mov dword ptr [esi + ALLOCATION_COUNT], eax

    ; Load the tier0 IAT cell, then the exported variable containing the IMemAlloc object.
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    add eax, eax
    add eax, eax
    push eax
    test edx, edx
    je short allocate_times
    mov ebx, dword ptr [ecx]
    push edx
    mov edx, dword ptr [ebx + REALLOC_SLOT]
    call edx
    jmp short store_time_storage

allocate_times:
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + ALLOC_SLOT]
    call eax

store_time_storage:
    mov edx, dword ptr [ebp + SAMPLE_LIMIT]
    mov dword ptr [esi], eax

refresh_time_storage:
    mov ecx, dword ptr [esi]
    mov ebx, dword ptr [ebp + ARG_VECTORS]
    mov dword ptr [esi + ELEMENTS], ecx

    ; Inline EnsureCapacity for output vectors. Each Vector is 12 bytes.
    mov eax, dword ptr [ebx + ELEMENT_COUNT]
    lea eax, [edx + eax*1 + 2]
    cmp dword ptr [ebx + ALLOCATION_COUNT], eax
    jge short refresh_value_storage
    cmp dword ptr [ebx + GROW_SIZE], 0
    jl short refresh_value_storage
    mov dword ptr [ebx + ALLOCATION_COUNT], eax
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    lea eax, [eax + eax*2]
    add eax, eax
    add eax, eax
    cmp dword ptr [ebx], 0
    push eax
    je short allocate_values
    mov eax, dword ptr [ebx]
    mov edx, dword ptr [edx + REALLOC_SLOT]
    push eax
    call edx
    jmp short store_value_storage

allocate_values:
    mov eax, dword ptr [edx + ALLOC_SLOT]
    call eax

store_value_storage:
    mov edx, dword ptr [ebp + SAMPLE_LIMIT]
    mov dword ptr [ebx], eax

refresh_value_storage:
    mov ecx, dword ptr [ebx]
    mov dword ptr [ebx + ELEMENTS], ecx

    ; Take the current last output time, or DMETIME_MINTIME when the output is empty.
    mov ecx, dword ptr [esi + ELEMENT_COUNT]
    test ecx, ecx
    jle short empty_times
    mov eax, dword ptr [esi]
    lea eax, [eax + ecx*4 - 4]
    jmp short load_last_time

empty_times:
    mov dword ptr [ebp + ARG_TIMES_OR_SAMPLE], DMETIME_MINTIME
    lea eax, [ebp + ARG_TIMES_OR_SAMPLE]

load_last_time:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp + ARG_TIMES_OR_SAMPLE], eax

    ; For n < 2 the two time controls and the two position controls have independent
    ; append conditions, both using the original last time.
    cmp edx, 2
    jge short begin_sampling
    cmp dword ptr [edi], eax
    jle short check_endpoint_values
    push edi
    push ecx
    mov ecx, esi
    call InsertTimeBefore
    mov ecx, dword ptr [ebp + FINAL_TIME_PTR]
    mov edx, dword ptr [esi + ELEMENT_COUNT]
    push ecx
    push edx
    mov ecx, esi
    call InsertTimeBefore
    mov eax, dword ptr [ebp + ARG_TIMES_OR_SAMPLE]

check_endpoint_values:
    mov ecx, dword ptr [ebp + FINAL_TIME_PTR]
    cmp dword ptr [ecx], eax
    jle near ptr return_to_caller
    mov esi, dword ptr [ebp + ARG_VECTOR_CONTROLS]
    mov edx, dword ptr [ebx + ELEMENT_COUNT]
    push esi
    push edx
    mov ecx, ebx
    call InsertVectorBefore
    lea eax, [esi + 24h]
    push eax
    mov eax, dword ptr [ebx + ELEMENT_COUNT]
    mov ecx, ebx
    push eax
    call InsertVectorBefore
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

begin_sampling:
    ; Start at index 1 with a parameter step of 1.0f / float(n - 1).
    movss xmm1, dword ptr [__real@3f800000]
    mov ebx, dword ptr [ebp + ARG_VECTOR_CONTROLS]
    lea ecx, [edx - 1]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mov ecx, 1
    divss xmm1, xmm0
    movss dword ptr [ebp + PARAMETER_STEP], xmm1
    mov dword ptr [ebp + LAST_TIME], eax
    mov dword ptr [ebp + SAMPLE_INDEX], ecx
    cmp edx, ecx
    jle near ptr check_endpoint
    jmp short interpolate_time

    ; The VC2010 loop alignment starts with an unreachable jump over the padding.
    jmp short next_sample
    ALIGN 16

next_sample:
    movss xmm1, dword ptr [ebp + PARAMETER_STEP]

interpolate_time:
    ; Evaluate the time cubic by De Casteljau interpolation. xmm0 is u and
    ; xmm1 is 1-u, computed in float and widened for the tick products.
    movd xmm2, dword ptr [edi + 4]
    movd xmm3, dword ptr [edi + 8]
    cvtdq2pd xmm3, xmm3
    cvtdq2pd xmm2, xmm2
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mulss xmm0, xmm1
    movss xmm1, dword ptr [__real@3f800000]
    cvtps2pd xmm5, xmm0
    mulsd xmm5, xmm3
    subss xmm1, xmm0
    cvtps2pd xmm4, xmm1
    mulsd xmm4, xmm2
    addsd xmm4, xmm5

    ; Evaluate the first pair. eax holds the middle pair in ticks.
    movd xmm5, dword ptr [edi]
    cvtdq2pd xmm5, xmm5
    cvttsd2si eax, xmm4
    cvtps2pd xmm6, xmm0
    cvtps2pd xmm4, xmm1
    mulsd xmm4, xmm5
    cvtps2pd xmm5, xmm0
    mulsd xmm2, xmm5
    addsd xmm4, xmm2
    cvttsd2si edx, xmm4

    ; Evaluate the left quadratic from the first and middle pairs, yielding integer ticks.
    xorps xmm2, xmm2
    cvtsi2sd xmm2, edx
    mov edx, dword ptr [ebp + FINAL_TIME_PTR]
    cvtps2pd xmm5, xmm1
    mulsd xmm5, xmm2
    xorps xmm4, xmm4
    cvtsi2sd xmm4, eax
    movapd xmm2, xmm4
    mulsd xmm2, xmm6
    addsd xmm5, xmm2
    cvttsd2si eax, xmm5

    ; Weight the left quadratic and evaluate the last pair, then the right quadratic.
    xorps xmm5, xmm5
    cvtsi2sd xmm5, eax
    cvtps2pd xmm6, xmm0
    cvtps2pd xmm2, xmm1
    mulsd xmm2, xmm5
    movd xmm5, dword ptr [edx]
    cvtdq2pd xmm5, xmm5
    mulsd xmm5, xmm6
    cvtps2pd xmm6, xmm1
    mulsd xmm6, xmm3
    addsd xmm5, xmm6
    cvttsd2si eax, xmm5
    xorps xmm3, xmm3
    cvtsi2sd xmm3, eax
    cvtps2pd xmm5, xmm0
    mulsd xmm3, xmm5
    cvtps2pd xmm5, xmm1
    mulsd xmm5, xmm4
    addsd xmm5, xmm3

    ; Truncate the right quadratic and then the final time. Skip duplicate or older times.
    xorps xmm3, xmm3
    cvttsd2si edx, xmm5
    cvtsi2sd xmm3, edx
    cvtps2pd xmm4, xmm0
    mulsd xmm3, xmm4
    addsd xmm3, xmm2
    cvttsd2si eax, xmm3
    mov dword ptr [ebp + ARG_TIMES_OR_SAMPLE], eax
    mov eax, dword ptr [ebp + LAST_TIME]
    cmp dword ptr [ebp + ARG_TIMES_OR_SAMPLE], eax
    jle near ptr advance_sample

    ; Interpolate the Vector cubic in float. Preserve the interleaving,
    ; operand order and intermediate rounding of the three components.
    movss xmm2, dword ptr [ebx + 4]
    movss xmm6, dword ptr [ebx + 10h]
    movss xmm5, dword ptr [ebx + 0ch]
    movss xmm4, dword ptr [ebx + 14h]
    movss xmm7, dword ptr [ebx]
    mulss xmm2, xmm1
    movss dword ptr [ebp + WEIGHTED_CONTROL0_Y], xmm2
    movss xmm2, dword ptr [ebx + 8]
    movss dword ptr [ebp + CONTROL1_Z], xmm4
    mulss xmm2, xmm1
    movss dword ptr [ebp + WEIGHTED_CONTROL0_Z], xmm2
    movaps xmm2, xmm5
    movaps xmm3, xmm6
    mulss xmm3, xmm0
    addss xmm3, dword ptr [ebp + WEIGHTED_CONTROL0_Y]
    movss dword ptr [ebp + PAIR01_Y], xmm3
    movss xmm3, dword ptr [ebp + CONTROL1_Z]
    mulss xmm3, xmm1
    movss dword ptr [ebp + WEIGHTED_CONTROL1_Z], xmm3
    movss xmm3, dword ptr [ebx + 18h]
    mulss xmm7, xmm1
    mulss xmm5, xmm1
    mulss xmm2, xmm0
    addss xmm2, xmm7
    movss xmm7, dword ptr [ebx + 20h]
    movss dword ptr [ebp + CONTROL2_Z], xmm7
    movss dword ptr [ebp + PAIR01_X], xmm2
    movaps xmm2, xmm5
    movaps xmm5, xmm3
    mulss xmm3, xmm1
    mulss xmm7, xmm0
    addss xmm7, dword ptr [ebp + WEIGHTED_CONTROL1_Z]
    movss dword ptr [ebp + PAIR12_Z], xmm7
    movaps xmm7, xmm3
    movss xmm3, dword ptr [ebp + CONTROL2_Z]
    mulss xmm3, xmm1
    movss dword ptr [ebp + WEIGHTED_CONTROL2_Z], xmm3
    movss xmm3, dword ptr [ebx + 24h]
    mulss xmm3, xmm0
    addss xmm3, xmm7
    mulss xmm4, xmm0
    addss xmm4, dword ptr [ebp + WEIGHTED_CONTROL0_Z]
    movss dword ptr [ebp + PAIR23_X], xmm3
    movss xmm3, dword ptr [ebp + PAIR01_X]
    movss dword ptr [ebp + PAIR01_Z], xmm4

    ; Finish the pairwise lerps while preparing the weighted left quadratic.
    movss xmm4, dword ptr [ebx + 1ch]
    mulss xmm3, xmm1
    movaps xmm7, xmm3
    movss xmm3, dword ptr [ebp + PAIR01_Y]
    mulss xmm6, xmm1
    mulss xmm5, xmm0
    addss xmm2, xmm5
    movss xmm5, dword ptr [ebx + 2ch]
    movss dword ptr [ebp + WEIGHTED_CONTROL1_Y], xmm6
    movaps xmm6, xmm4
    mulss xmm4, xmm1
    movss dword ptr [ebp + WEIGHTED_CONTROL2_Y], xmm4
    movss xmm4, dword ptr [ebx + 28h]
    mulss xmm3, xmm1
    movss dword ptr [ebp + WEIGHTED_PAIR01_Y], xmm3
    movss xmm3, dword ptr [ebp + PAIR01_Z]
    mulss xmm4, xmm0
    addss xmm4, dword ptr [ebp + WEIGHTED_CONTROL2_Y]
    mulss xmm5, xmm0
    addss xmm5, dword ptr [ebp + WEIGHTED_CONTROL2_Z]
    mulss xmm3, xmm1
    movss dword ptr [ebp + WEIGHTED_PAIR01_Z], xmm3
    movss dword ptr [ebp + PAIR23_Y], xmm4
    movss dword ptr [ebp + PAIR23_Z], xmm5
    movss xmm5, dword ptr [ebp + PAIR12_Z]
    mulss xmm6, xmm0
    addss xmm6, dword ptr [ebp + WEIGHTED_CONTROL1_Y]

    ; Complete the second level of De Casteljau interpolation for all three coordinates.
    movaps xmm3, xmm2
    movaps xmm4, xmm6
    mulss xmm3, xmm0
    mulss xmm4, xmm0
    addss xmm4, dword ptr [ebp + WEIGHTED_PAIR01_Y]
    mulss xmm5, xmm0
    addss xmm5, dword ptr [ebp + WEIGHTED_PAIR01_Z]
    addss xmm3, xmm7
    mulss xmm2, xmm1
    movss xmm7, dword ptr [ebp + PAIR23_X]
    mov edi, dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ALLOCATION_COUNT]
    movss dword ptr [ebp + WEIGHTED_PAIR12_X], xmm2
    movss xmm2, dword ptr [ebp + PAIR12_Z]
    mulss xmm2, xmm1
    mulss xmm6, xmm1
    movss dword ptr [ebp + WEIGHTED_PAIR12_Z], xmm2
    movss xmm2, dword ptr [ebp + PAIR23_Z]
    movss dword ptr [ebp + WEIGHTED_PAIR12_Y], xmm6
    movss xmm6, dword ptr [ebp + PAIR23_Y]
    mulss xmm2, xmm0
    mulss xmm7, xmm0
    addss xmm7, dword ptr [ebp + WEIGHTED_PAIR12_X]
    mulss xmm6, xmm0
    addss xmm6, dword ptr [ebp + WEIGHTED_PAIR12_Y]
    movss dword ptr [ebp + PAIR23_Z_TIMES_U], xmm2
    addss xmm2, dword ptr [ebp + WEIGHTED_PAIR12_Z]
    lea ecx, [edi + 1]

    ; Combine the quadratic points to form the result Vector.
    mulss xmm3, xmm1
    mulss xmm4, xmm1
    mulss xmm5, xmm1
    mulss xmm7, xmm0
    mulss xmm6, xmm0
    mulss xmm2, xmm0
    addss xmm7, xmm3
    addss xmm6, xmm4
    addss xmm2, xmm5
    movss dword ptr [ebp + RESULT_X], xmm7
    movss dword ptr [ebp + RESULT_Y], xmm6
    movss dword ptr [ebp + RESULT_Z], xmm2

    ; Inline outputTimes.AddToTail with the SDK vector growth and shift logic.
    cmp ecx, eax
    jle short grow_time_count
    mov edx, edi
    sub edx, eax
    inc edx
    push edx
    mov ecx, esi
    call GrowTimeStorage

grow_time_count:
    inc dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ELEMENT_COUNT]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + ELEMENTS], ecx
    test eax, eax
    jle short store_sample_time
    add eax, eax
    add eax, eax
    lea ecx, [ecx + edi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    add esp, 0ch

store_sample_time:
    mov ecx, dword ptr [esi]
    lea edi, [ecx + edi*4]
    test edi, edi
    je short append_sample_value
    mov edx, dword ptr [ebp + ARG_TIMES_OR_SAMPLE]
    mov dword ptr [edi], edx

append_sample_value:
    ; Append the matching output Vector and save the accepted time.
    mov ecx, dword ptr [ebp + ARG_VECTORS]
    mov edx, dword ptr [ecx + ELEMENT_COUNT]
    lea eax, [ebp + RESULT_X]
    push eax
    push edx
    call InsertVectorBefore
    mov eax, dword ptr [ebp + ARG_TIMES_OR_SAMPLE]
    mov ecx, dword ptr [ebp + SAMPLE_INDEX]
    mov edi, dword ptr [ebp + ARG_TIME_CONTROLS]
    mov dword ptr [ebp + LAST_TIME], eax

advance_sample:
    ; Advance by two so the time cubic and Vector cubic use the same parameter sequence.
    add ecx, 2
    mov dword ptr [ebp + SAMPLE_INDEX], ecx
    cmp ecx, dword ptr [ebp + SAMPLE_LIMIT]
    jl near ptr next_sample

check_endpoint:
    ; Append the final control point when its time exceeds the latest accepted time.
    mov ecx, dword ptr [ebp + FINAL_TIME_PTR]
    cmp dword ptr [ecx], eax
    jle short return_to_caller
    mov edi, dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ALLOCATION_COUNT]
    lea edx, [edi + 1]
    cmp edx, eax
    jle short grow_endpoint_time_count
    mov ecx, edi
    sub ecx, eax
    inc ecx
    push ecx
    mov ecx, esi
    call GrowTimeStorage

grow_endpoint_time_count:
    inc dword ptr [esi + ELEMENT_COUNT]
    mov eax, dword ptr [esi + ELEMENT_COUNT]
    mov ecx, dword ptr [esi]
    sub eax, edi
    dec eax
    mov dword ptr [esi + ELEMENTS], ecx
    test eax, eax
    jle short store_endpoint_time
    lea edx, [eax*4]
    lea ecx, [ecx + edi*4]
    push edx
    push ecx
    add ecx, 4
    push ecx
    call MoveBytes
    add esp, 0ch

store_endpoint_time:
    mov eax, dword ptr [esi]
    lea edi, [eax + edi*4]
    test edi, edi
    je short append_endpoint_value
    mov ecx, dword ptr [ebp + FINAL_TIME_PTR]
    mov edx, dword ptr [ecx]
    mov dword ptr [edi], edx

append_endpoint_value:
    mov ecx, dword ptr [ebp + ARG_VECTORS]
    mov eax, dword ptr [ecx + ELEMENT_COUNT]
    add ebx, 24h
    push ebx
    push eax
    call InsertVectorBefore

return_to_caller:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
_MovieObjectsSampleVectorBezier ENDP
END
