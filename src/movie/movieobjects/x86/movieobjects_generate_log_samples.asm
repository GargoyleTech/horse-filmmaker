; CDmAnimUtils::GenerateLogSamples. Rebased calls and data use COFF symbols.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN ___security_cookie:DWORD
EXTERN ?FindShotAndMovieForDag@CDmAnimUtils@@CAXPBVCDmeDag@@AAPAVCDmeClip@@1@Z:PROC
EXTERN ?FindRelevantOperators@CDmeDag@@QBEXAAV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@@Z:PROC
EXTERN ?CompileKeyTimeList@CDmAnimUtils@@CAXABV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@AAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@PBVDmeLog_TimeSelection_t@@VDmeTime_t@@PAVCDmeClip@@4@Z:PROC
EXTERN ?GenerateDagWorldTransformList@CDmAnimUtils@@CAXPAVCDmeDag@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@AAV?$CUtlVector@Umatrix3x4_t@@V?$CUtlMemory@Umatrix3x4_t@@H@@@@PAVCDmeClip@@3@Z:PROC
EXTERN transform_position_name:DWORD
EXTERN transform_orientation_name:DWORD
EXTERN ?FindDagTransformChannel@CDmAnimUtils@@CAPAVCDmeChannel@@PAVCDmeDag@@PBD@Z:PROC
EXTERN ??$FindReferringElement@VCDmeChannelsClip@@@@YAPAVCDmeChannelsClip@@PBVCDmElement@@VCUtlSymbolLarge@@_NW4TraversalDepth_t@@@Z:PROC
EXTERN ?CreateTransformChannelsForDag@CDmAnimUtils@@CAXPAVCDmeDag@@PAVCDmeChannelsClip@@_N2AAPAVCDmeChannel@@3@Z:PROC
EXTERN ?GetLog@CDmeChannel@@QAEPAVCDmeLog@@XZ:PROC
EXTERN ?m_classType@?$CDmeTypedLogLayer@VVector@@@@0VCUtlSymbolLarge@@A:DWORD
EXTERN ?m_classType@?$CDmeTypedLogLayer@VQuaternion@@@@0VCUtlSymbolLarge@@A:DWORD
EXTERN ?BuildClipStack@CDmeClip@@QAE_NPAUDmeClipStack_t@@PBV1@PAV1@@Z:PROC
EXTERN ?AddClipToTail@DmeClipStack_t@@QAEHPBVCDmeClip@@@Z:PROC
EXTERN ?g_pDataModel@@3PAVIDataModel@@A:DWORD
EXTERN ?vec3_origin@@3VVector@@B:DWORD
EXTERN ?quat_identity@@3VQuaternion@@B:DWORD
EXTERN ?ToChildMediaTime@DmeClipStack_t@@QBE?AVDmeTime_t@@V2@_N@Z:PROC
EXTERN ?MatrixCopy@@YAXABUmatrix3x4_t@@AAU1@@Z:PROC
EXTERN ?MatrixUniformScale@@YAMABUmatrix3x4_t@@@Z:PROC
EXTERN __real@3f800000:DWORD
EXTERN ?MatrixInvert@@YAXABUmatrix3x4_t@@AAU1@@Z:PROC
EXTERN ?ConcatTransforms@@YAXABUmatrix3x4_t@@0AAU1@@Z:PROC
EXTERN ?MatrixAnglesWithScale@@YAXABUmatrix3x4_t@@AAVQuaternion@@AAVVector@@AAM@Z:PROC
EXTERN ?SetKey@?$CDmeTypedLogLayer@VVector@@@@QAEXVDmeTime_t@@ABVVector@@H_N@Z:PROC
EXTERN ?SetKey@?$CDmeTypedLogLayer@VQuaternion@@@@QAEXVDmeTime_t@@ABVQuaternion@@H_N@Z:PROC
EXTERN clip_stack_convert_selection_times:PROC
EXTERN ?GetLayer@CDmeLog@@QAEPAVCDmeLogLayer@@H@Z:PROC
EXTERN ?GetNumLayers@CDmeLog@@QBEHXZ:PROC
EXTERN ?Release@CChangeUndoScopeGuard@@QAEXXZ:PROC
EXTERN ?Purge@?$CUtlVector@V?$CDmeHandle@VCDmeClip@@$0A@@@V?$CUtlMemory@V?$CDmeHandle@VCDmeClip@@$0A@@@H@@@@QAEXXZ:PROC
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN @__security_check_cookie@4:PROC

.code
PUBLIC ?GenerateLogSamples@CDmAnimUtils@@SAXPAVCDmeDag@@0_N1PBVDmeLog_TimeSelection_t@@@Z
?GenerateLogSamples@CDmAnimUtils@@SAXPAVCDmeDag@@0_N1PBVDmeLog_TimeSelection_t@@@Z PROC
    push ebp
    mov ebp, esp
    sub esp, 018ch
    mov eax, dword ptr [___security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 018h]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, dword ptr [ebp + 0ch]
    xor ebx, ebx
    mov dword ptr [ebp - 0108h], edi
    mov dword ptr [ebp - 0d8h], eax
    cmp esi, ebx
    je NEAR PTR return_from_generate_log_samples
    lea ecx, [ebp - 0c0h]
    push ecx
    lea edx, [ebp - 0b8h]
    push edx
    push esi
    mov dword ptr [ebp - 0b8h], ebx
    mov dword ptr [ebp - 0c0h], ebx
    call ?FindShotAndMovieForDag@CDmAnimUtils@@CAXPBVCDmeDag@@AAPAVCDmeClip@@1@Z
    add esp, 0ch
    cmp byte ptr [ebp + 010h], bl
    jne SHORT collect_key_times
    cmp byte ptr [ebp + 014h], bl
    je NEAR PTR return_from_generate_log_samples

    ; Collect operator key times and sample world transforms.
collect_key_times:
    lea eax, [ebp - 0f0h]
    push eax
    mov ecx, esi
    mov dword ptr [ebp - 0104h], ebx
    mov dword ptr [ebp - 0100h], ebx
    mov dword ptr [ebp - 0fch], ebx
    mov dword ptr [ebp - 0f8h], ebx
    mov dword ptr [ebp - 0f4h], ebx
    mov dword ptr [ebp - 0f0h], ebx
    mov dword ptr [ebp - 0ech], ebx
    mov dword ptr [ebp - 0e8h], ebx
    mov dword ptr [ebp - 0e4h], ebx
    mov dword ptr [ebp - 0e0h], ebx
    call ?FindRelevantOperators@CDmeDag@@QBEXAAV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@@Z
    cmp edi, ebx
    je SHORT compile_key_times
    lea ecx, [ebp - 0f0h]
    push ecx
    mov ecx, edi
    call ?FindRelevantOperators@CDmeDag@@QBEXAAV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@@Z
compile_key_times:
    mov edx, dword ptr [ebp - 0c0h]
    mov ecx, dword ptr [ebp - 0b8h]
    push edx
    mov edx, dword ptr [ebp - 0d8h]
    push ecx
    mov eax, 080000000h
    push eax
    push edx
    lea eax, [ebp - 0104h]
    push eax
    lea ecx, [ebp - 0f0h]
    push ecx
    call ?CompileKeyTimeList@CDmAnimUtils@@CAXABV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@AAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@PBVDmeLog_TimeSelection_t@@VDmeTime_t@@PAVCDmeClip@@4@Z
    mov edx, dword ptr [ebp - 0c0h]
    mov eax, dword ptr [ebp - 0b8h]
    push edx
    push eax
    lea ecx, [ebp - 011ch]
    push ecx
    lea edx, [ebp - 0104h]
    push edx
    push esi
    mov dword ptr [ebp - 0130h], ebx
    mov dword ptr [ebp - 012ch], ebx
    mov dword ptr [ebp - 0128h], ebx
    mov dword ptr [ebp - 0124h], ebx
    mov dword ptr [ebp - 0120h], ebx
    mov dword ptr [ebp - 011ch], ebx
    mov dword ptr [ebp - 0118h], ebx
    mov dword ptr [ebp - 0114h], ebx
    mov dword ptr [ebp - 0110h], ebx
    mov dword ptr [ebp - 010ch], ebx
    call ?GenerateDagWorldTransformList@CDmAnimUtils@@CAXPAVCDmeDag@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@AAV?$CUtlVector@Umatrix3x4_t@@V?$CUtlMemory@Umatrix3x4_t@@H@@@@PAVCDmeClip@@3@Z
    add esp, 02ch
    cmp edi, ebx
    je SHORT find_transform_channels
    mov eax, dword ptr [ebp - 0c0h]
    mov ecx, dword ptr [ebp - 0b8h]
    push eax
    push ecx
    lea edx, [ebp - 0130h]
    push edx
    lea eax, [ebp - 0104h]
    push eax
    push edi
    call ?GenerateDagWorldTransformList@CDmAnimUtils@@CAXPAVCDmeDag@@ABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@AAV?$CUtlVector@Umatrix3x4_t@@V?$CUtlMemory@Umatrix3x4_t@@H@@@@PAVCDmeClip@@3@Z
    add esp, 014h

    ; Find or create position and orientation channels and their log layers.
find_transform_channels:
    push OFFSET transform_position_name
    push esi
    call ?FindDagTransformChannel@CDmAnimUtils@@CAPAVCDmeChannel@@PAVCDmeDag@@PBD@Z
    mov edi, eax
    push OFFSET transform_orientation_name
    push esi
    mov dword ptr [ebp - 0c4h], edi
    call ?FindDagTransformChannel@CDmAnimUtils@@CAPAVCDmeChannel@@PAVCDmeDag@@PBD@Z
    add esp, 010h
    mov dword ptr [ebp - 0b4h], eax
    cmp edi, ebx
    je SHORT loc_1aa
    lea ecx, [edi + 4]
    jmp SHORT loc_1ac
loc_1aa:
    xor ecx, ecx
loc_1ac:
    push ebx
    push ebx
    push ecx
    mov eax, esp
    push ecx
    mov dword ptr [eax], 0ffffffffh
    call ??$FindReferringElement@VCDmeChannelsClip@@@@YAPAVCDmeChannelsClip@@PBVCDmElement@@VCUtlSymbolLarge@@_NW4TraversalDepth_t@@@Z
    mov ecx, dword ptr [ebp - 0b4h]
    add esp, 010h
    mov edi, eax
    cmp ecx, ebx
    je SHORT loc_1d1
    add ecx, 4
    jmp SHORT loc_1d3
loc_1d1:
    xor ecx, ecx
loc_1d3:
    push ebx
    push ebx
    push ecx
    mov eax, esp
    push ecx
    mov dword ptr [eax], 0ffffffffh
    call ??$FindReferringElement@VCDmeChannelsClip@@@@YAPAVCDmeChannelsClip@@PBVCDmElement@@VCUtlSymbolLarge@@_NW4TraversalDepth_t@@@Z
    mov ecx, dword ptr [ebp + 010h]
    add esp, 010h
    cmp cl, bl
    jne SHORT loc_1f2
    cmp eax, ebx
    jne SHORT loc_1fc
loc_1f2:
    mov dword ptr [ebp - 0bch], edi
    cmp edi, ebx
    jne SHORT loc_202
loc_1fc:
    mov dword ptr [ebp - 0bch], eax
loc_202:
    lea edx, [ebp - 0b4h]
    push edx
    mov edx, dword ptr [ebp + 014h]
    lea eax, [ebp - 0c4h]
    push eax
    mov eax, dword ptr [ebp - 0bch]
    push edx
    push ecx
    push eax
    push esi
    call ?CreateTransformChannelsForDag@CDmAnimUtils@@CAXPAVCDmeDag@@PAVCDmeChannelsClip@@_N2AAPAVCDmeChannel@@3@Z
    mov ecx, dword ptr [ebp - 0c4h]
    add esp, 018h
    cmp ecx, ebx
    je SHORT loc_243
    cmp byte ptr [ebp + 010h], bl
    je SHORT loc_243
    call ?GetLog@CDmeChannel@@QAEPAVCDmeLog@@XZ
    mov esi, eax
    mov dword ptr [ebp - 0cch], eax
    jmp SHORT loc_24b
loc_243:
    xor esi, esi
    mov dword ptr [ebp - 0cch], esi
loc_24b:
    mov ecx, dword ptr [ebp - 0b4h]
    cmp ecx, ebx
    je SHORT loc_269
    cmp byte ptr [ebp + 014h], bl
    je SHORT loc_269
    call ?GetLog@CDmeChannel@@QAEPAVCDmeLog@@XZ
    mov edi, eax
    mov dword ptr [ebp - 0c4h], eax
    jmp SHORT loc_271
loc_269:
    xor edi, edi
    mov dword ptr [ebp - 0c4h], edi
loc_271:
    cmp esi, ebx
    je SHORT loc_2a6
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0d8h]
    push ebx
    mov ecx, esi
    call eax
    mov esi, eax
    cmp esi, ebx
    je SHORT loc_2a6
    push ecx
    mov ecx, dword ptr [?m_classType@?$CDmeTypedLogLayer@VVector@@@@0VCUtlSymbolLarge@@A]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    mov dword ptr [ebp - 0c8h], esi
    cmp al, bl
    jne SHORT loc_2ac
loc_2a6:
    mov dword ptr [ebp - 0c8h], ebx
loc_2ac:
    cmp edi, ebx
    je SHORT loc_2e1
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 0d8h]
    push ebx
    mov ecx, edi
    call eax
    mov esi, eax
    cmp esi, ebx
    je SHORT loc_2e1
    push ecx
    mov ecx, dword ptr [?m_classType@?$CDmeTypedLogLayer@VQuaternion@@@@0VCUtlSymbolLarge@@A]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    mov dword ptr [ebp - 0b4h], esi
    cmp al, bl
    jne SHORT loc_2e7
loc_2e1:
    mov dword ptr [ebp - 0b4h], ebx
loc_2e7:
    mov ecx, dword ptr [ebp - 0bch]
    mov eax, 080000000h
    mov dword ptr [ebp - 0158h], eax
    mov dword ptr [ebp - 0154h], eax
    mov dword ptr [ebp - 0150h], eax
    mov eax, dword ptr [ebp - 0c0h]
    mov dword ptr [ebp - 016ch], ebx
    mov dword ptr [ebp - 0168h], ebx
    mov dword ptr [ebp - 0164h], ebx
    mov dword ptr [ebp - 0160h], ebx
    mov dword ptr [ebp - 015ch], ebx
    mov word ptr [ebp - 0144h], 0100h
    cmp ecx, ebx
    je SHORT loc_34b
    mov edx, dword ptr [ebp - 0b8h]
    push edx
    push eax
    lea edx, [ebp - 016ch]
    push edx
    call ?BuildClipStack@CDmeClip@@QAE_NPAUDmeClipStack_t@@PBV1@PAV1@@Z
    jmp SHORT disable_undo
loc_34b:
    cmp eax, ebx
    je SHORT disable_undo
    mov esi, dword ptr [ebp - 0b8h]
    cmp esi, ebx
    je SHORT disable_undo
    push eax
    lea ecx, [ebp - 016ch]
    call ?AddClipToTail@DmeClipStack_t@@QAEHPBVCDmeClip@@@Z
    push esi
    lea ecx, [ebp - 016ch]
    call ?AddClipToTail@DmeClipStack_t@@QAEHPBVCDmeClip@@@Z
disable_undo:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f4h]
    call edx
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov byte ptr [ebp - 0188h], al
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f0h]
    push ebx
    call edx
    movq xmm0, qword ptr [?vec3_origin@@3VVector@@B]
    mov eax, dword ptr [?vec3_origin@@3VVector@@B + 8]
    mov ecx, dword ptr [ebp - 0f8h]
    movq qword ptr [ebp - 013ch], xmm0
    movq xmm0, qword ptr [?quat_identity@@3VQuaternion@@B]
    movq qword ptr [ebp - 017ch], xmm0
    movq xmm0, qword ptr [?quat_identity@@3VQuaternion@@B + 8]
    mov dword ptr [ebp - 0134h], eax
    mov eax, dword ptr [ebp - 011ch]
    movq qword ptr [ebp - 0174h], xmm0
    cmp ecx, ebx
    jle NEAR PTR finish_layers
    mov edx, dword ptr [ebp - 0130h]
    mov esi, dword ptr [ebp - 0104h]
    sub edx, eax
    mov edi, eax
    mov dword ptr [ebp - 0c0h], edx
    mov dword ptr [ebp - 0b8h], ecx

    ; Sample each transform and add typed keys.
sample_transform:
    mov ecx, dword ptr [esi]
    push ebx
    push ecx
    lea edx, [ebp - 0184h]
    push edx
    lea ecx, [ebp - 016ch]
    call ?ToChildMediaTime@DmeClipStack_t@@QBE?AVDmeTime_t@@V2@_N@Z
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 0bch], eax
    cmp dword ptr [ebp - 0108h], ebx
    je NEAR PTR sample_world_transform

    ; Normalize the parent basis before calculating the local transform.
    mov edx, dword ptr [ebp - 0c0h]
    lea ecx, [ebp - 034h]
    push ecx
    add edx, edi
    push edx
    call ?MatrixCopy@@YAXABUmatrix3x4_t@@AAU1@@Z
    lea eax, [ebp - 034h]
    push eax
    call ?MatrixUniformScale@@YAMABUmatrix3x4_t@@@Z
    fstp dword ptr [ebp - 0dch]
    movss xmm0, dword ptr [ebp - 0dch]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 0dch], xmm0
    movss xmm0, dword ptr [__real@3f800000]
    divss xmm0, dword ptr [ebp - 0dch]
    add esp, 0ch
    ucomiss xmm0, dword ptr [__real@3f800000]
    lahf
    test ah, 044h
    jnp SHORT invert_parent_transform
    movss xmm1, dword ptr [ebp - 034h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 034h], xmm1
    movss xmm1, dword ptr [ebp - 030h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 030h], xmm1
    movss xmm1, dword ptr [ebp - 02ch]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 02ch], xmm1
    movss xmm1, dword ptr [ebp - 024h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 024h], xmm1
    movss xmm1, dword ptr [ebp - 020h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 020h], xmm1
    movss xmm1, dword ptr [ebp - 01ch]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 01ch], xmm1
    movss xmm1, dword ptr [ebp - 014h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 014h], xmm1
    movss xmm1, dword ptr [ebp - 010h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 010h], xmm1
    movss xmm1, dword ptr [ebp - 0ch]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 0ch], xmm1
invert_parent_transform:
    lea ecx, [ebp - 0b0h]
    push ecx
    lea edx, [ebp - 034h]
    push edx
    call ?MatrixInvert@@YAXABUmatrix3x4_t@@AAU1@@Z
    lea eax, [ebp - 064h]
    push eax
    lea ecx, [ebp - 0b0h]
    push edi
    push ecx
    call ?ConcatTransforms@@YAXABUmatrix3x4_t@@0AAU1@@Z
    lea edx, [ebp - 0180h]
    push edx
    lea eax, [ebp - 013ch]
    push eax
    lea ecx, [ebp - 017ch]
    push ecx
    lea edx, [ebp - 064h]
    push edx
    call ?MatrixAnglesWithScale@@YAXABUmatrix3x4_t@@AAVQuaternion@@AAVVector@@AAM@Z
    add esp, 024h
    jmp SHORT write_transform_keys
sample_world_transform:
    lea eax, [ebp - 0d0h]
    push eax
    lea ecx, [ebp - 013ch]
    push ecx
    lea edx, [ebp - 017ch]
    push edx
    push edi
    call ?MatrixAnglesWithScale@@YAXABUmatrix3x4_t@@AAVQuaternion@@AAVVector@@AAM@Z
    add esp, 010h
write_transform_keys:
    cmp dword ptr [ebp - 0c8h], ebx
    je SHORT write_orientation_key
    mov ecx, dword ptr [ebp - 0bch]
    push ebx
    push ebx
    lea eax, [ebp - 013ch]
    push eax
    push ecx
    mov ecx, dword ptr [ebp - 0c8h]
    call ?SetKey@?$CDmeTypedLogLayer@VVector@@@@QAEXVDmeTime_t@@ABVVector@@H_N@Z
write_orientation_key:
    cmp dword ptr [ebp - 0b4h], ebx
    je SHORT advance_sample
    mov eax, dword ptr [ebp - 0bch]
    mov ecx, dword ptr [ebp - 0b4h]
    push ebx
    push ebx
    lea edx, [ebp - 017ch]
    push edx
    push eax
    call ?SetKey@?$CDmeTypedLogLayer@VQuaternion@@@@QAEXVDmeTime_t@@ABVQuaternion@@H_N@Z
advance_sample:
    add esi, 4
    add edi, 030h
    dec dword ptr [ebp - 0b8h]
    jne NEAR PTR sample_transform
finish_layers:
    cmp dword ptr [ebp - 0d8h], ebx
    je NEAR PTR loc_6a8
    mov esi, dword ptr [ebp - 0d8h]
    mov ecx, 013h
    lea edi, [ebp - 080h]
    rep movsd dword ptr es:[edi], dword ptr [esi]
    push 1
    lea ecx, [ebp - 080h]
    push ecx
    lea ecx, [ebp - 016ch]

    ; Convert selection times before blending and flattening.
    call clip_stack_convert_selection_times
    mov edx, dword ptr [ebp - 0d8h]
    mov esi, dword ptr [ebp - 0cch]
    movss xmm0, dword ptr [edx + 020h]
    movss dword ptr [ebp - 0bch], xmm0
    cmp esi, ebx
    je SHORT loc_612
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 064h]
    push ebx
    lea ecx, [ebp - 080h]
    push ecx
    mov ecx, esi
    call edx
loc_612:
    mov edi, dword ptr [ebp - 0c4h]
    cmp edi, ebx
    je SHORT loc_62a
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 064h]
    push ebx
    lea ecx, [ebp - 080h]
    push ecx
    mov ecx, edi
    call edx
loc_62a:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f4h]
    mov word ptr [ebp - 0cfh], bx
    mov dword ptr [ebp - 0d4h], ebx
    call edx
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov byte ptr [ebp - 0d0h], al
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f0h]
    push 1
    call edx
    cmp esi, ebx
    je SHORT loc_67f
    mov eax, dword ptr [esi]
    movss xmm0, dword ptr [ebp - 0bch]
    mov edx, dword ptr [eax + 0e4h]
    push ebx
    push ebx
    push ecx
    mov ecx, esi
    movss dword ptr [esp], xmm0
    call edx
loc_67f:
    cmp edi, ebx
    je NEAR PTR loc_780
    mov eax, dword ptr [edi]
    movss xmm0, dword ptr [ebp - 0bch]
    mov edx, dword ptr [eax + 0e4h]
    push ebx
    push ebx
    push ecx
    mov ecx, edi
    movss dword ptr [esp], xmm0
    call edx
    jmp NEAR PTR loc_780
loc_6a8:
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f4h]
    mov word ptr [ebp - 0cfh], bx
    mov dword ptr [ebp - 0d4h], ebx
    call edx
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov byte ptr [ebp - 0d0h], al
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f0h]
    push 1
    call edx
    mov esi, dword ptr [ebp - 0cch]
    cmp esi, ebx
    je SHORT loc_735
    push ebx
    mov ecx, esi
    call ?GetLayer@CDmeLog@@QAEPAVCDmeLogLayer@@H@Z
    mov ecx, dword ptr [ebp - 0c8h]
    cmp eax, ecx
    je SHORT loc_735
    mov edx, dword ptr [eax]
    push ecx
    mov ecx, eax
    mov eax, dword ptr [edx + 038h]
    call eax
    mov ecx, esi
    call ?GetNumLayers@CDmeLog@@QBEHXZ
    cmp eax, 1
    jle SHORT loc_735
    nop
loc_710:
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0e0h]
    mov ecx, esi
    call eax
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0c4h]
    push ebx
    mov ecx, esi
    call eax
    mov ecx, esi
    call ?GetNumLayers@CDmeLog@@QBEHXZ
    cmp eax, 1
    jg SHORT loc_710
loc_735:
    mov esi, dword ptr [ebp - 0c4h]
    cmp esi, ebx
    je SHORT loc_780
    push ebx
    mov ecx, esi
    call ?GetLayer@CDmeLog@@QAEPAVCDmeLogLayer@@H@Z
    mov ecx, dword ptr [ebp - 0b4h]
    cmp eax, ecx
    je SHORT loc_780
    mov edx, dword ptr [eax]
    push ecx
    mov ecx, eax
    mov eax, dword ptr [edx + 038h]
    call eax
    mov ecx, esi
    call ?GetNumLayers@CDmeLog@@QBEHXZ
    cmp eax, 1
    jle SHORT loc_780
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0e0h]
    mov ecx, esi
    call eax
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0c4h]
    push ebx
    mov ecx, esi
    call eax
loc_780:
    lea ecx, [ebp - 0d4h]

    ; Restore undo state and destroy the temporary vectors.
    call ?Release@CChangeUndoScopeGuard@@QAEXXZ
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 0188h]
    mov edx, dword ptr [edx + 0f0h]
    push eax
    call edx
    lea ecx, [ebp - 016ch]
    call ?Purge@?$CUtlVector@V?$CDmeHandle@VCDmeClip@@$0A@@@V?$CUtlMemory@V?$CDmeHandle@VCDmeClip@@$0A@@@H@@@@QAEXXZ
    cmp dword ptr [ebp - 0164h], ebx
    jl SHORT loc_7db
    mov eax, dword ptr [ebp - 016ch]
    cmp eax, ebx
    je SHORT loc_7d5
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 016ch], ebx
loc_7d5:
    mov dword ptr [ebp - 0168h], ebx
loc_7db:
    cmp dword ptr [ebp - 0114h], ebx
    jl SHORT loc_7fd
    mov eax, dword ptr [ebp - 011ch]
    cmp eax, ebx
    je SHORT loc_7fd
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_7fd:
    cmp dword ptr [ebp - 0128h], ebx
    jl SHORT loc_81f
    mov eax, dword ptr [ebp - 0130h]
    cmp eax, ebx
    je SHORT loc_81f
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
loc_81f:
    mov eax, dword ptr [ebp - 0f0h]
    mov dword ptr [ebp - 0e4h], ebx
    cmp dword ptr [ebp - 0e8h], ebx
    jl SHORT loc_855
    cmp eax, ebx
    je SHORT loc_84f
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    mov dword ptr [ebp - 0f0h], eax
loc_84f:
    mov dword ptr [ebp - 0ech], ebx
loc_855:
    mov dword ptr [ebp - 0e0h], eax
    cmp dword ptr [ebp - 0e8h], ebx
    jl SHORT loc_883
    cmp eax, ebx
    je SHORT loc_87d
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    mov dword ptr [ebp - 0f0h], ebx
loc_87d:
    mov dword ptr [ebp - 0ech], ebx
loc_883:
    cmp dword ptr [ebp - 0fch], ebx
    jl SHORT return_from_generate_log_samples
    mov eax, dword ptr [ebp - 0104h]
    cmp eax, ebx
    je SHORT return_from_generate_log_samples
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
return_from_generate_log_samples:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call @__security_check_cookie@4
    mov esp, ebp
    pop ebp
    ret
?GenerateLogSamples@CDmAnimUtils@@SAXPAVCDmeDag@@0_N1PBVDmeLog_TimeSelection_t@@@Z ENDP
END
