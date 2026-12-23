; CDmeRigAimConstraintOperator::CalculateOrientation
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN transform_get_position:NEAR
EXTERN matrix_uniform_scale:NEAR
EXTERN invert_scaled_transform:NEAR
EXTERN vector_normalize:NEAR
EXTERN vector_transform:NEAR
EXTERN vector_rotate:NEAR
EXTERN dag_get_transform:NEAR
EXTERN dag_get_abs_transform:NEAR
EXTERN dag_get_parent_world_matrix:NEAR
EXTERN aim_at:NEAR
EXTERN constraint_compute_target_position:NEAR
EXTERN security_check_cookie:NEAR
EXTERN data_model:BYTE
EXTERN security_cookie:BYTE
.code
PUBLIC ?CalculateOrientation@CDmeRigAimConstraintOperator@@AAEMAAVQuaternion@@@Z
?CalculateOrientation@CDmeRigAimConstraintOperator@@AAEMAAVQuaternion@@@Z PROC
    push ebp
    mov ebp, esp
    sub esp, 0e4h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push ebx
    mov ebx, dword ptr [ebp + 8]
    push esi
    mov esi, ecx
    mov ecx, dword ptr [data_model]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [esi + 080h]
    mov eax, dword ptr [eax + 048h]
    push edi
    push edx
    call eax
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 05ch]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    mov edi, eax
    test edi, edi
    jne short loc_5cfd3b
loc_5cfd26:
    fldz
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call security_check_cookie
    mov esp, ebp
    pop ebp
    ret 4
loc_5cfd3b:
    mov ecx, edi
    call dag_get_transform
    mov dword ptr [ebp - 0b4h], eax
    test eax, eax
    je short loc_5cfd26
    lea eax, [ebp - 0e4h]
    push eax
    mov ecx, esi
    call constraint_compute_target_position
    fstp dword ptr [ebp - 0b0h]
    lea ecx, [ebp - 094h]
    push ecx
    mov ecx, edi
    call dag_get_parent_world_matrix
    lea edx, [ebp - 034h]
    push edx
    lea eax, [ebp - 094h]
    push eax
    call invert_scaled_transform
    mov ecx, dword ptr [esi + 0b0h]
    movq xmm0, qword ptr [esi + 0a8h]
    mov eax, dword ptr [esi + 0b8h]
    lea edi, [esi + 0a8h]
    mov dword ptr [ebp - 098h], ecx
    mov ecx, dword ptr [data_model]
    movq qword ptr [ebp - 0a0h], xmm0
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 048h]
    add esp, 8
    push eax
    call edx
    test eax, eax
    je short loc_5cfe0f
    lea ecx, [ebp - 064h]
    push ecx
    mov ecx, eax
    call dag_get_abs_transform
    lea edx, [ebp - 0a0h]
    push edx
    lea eax, [ebp - 064h]
    push eax
    push edi
    call vector_rotate
    lea ecx, [ebp - 064h]
    push ecx
    call matrix_uniform_scale
    fld1
    fdivrp st(1), st(0)
    add esp, 010h
    fld dword ptr [ebp - 0a0h]
    fmul st(0), st(1)
    fstp dword ptr [ebp - 0a0h]
    fld dword ptr [ebp - 09ch]
    fmul st(0), st(1)
    fstp dword ptr [ebp - 09ch]
    fmul dword ptr [ebp - 098h]
    fstp dword ptr [ebp - 098h]
loc_5cfe0f:
    lea edx, [ebp - 0ach]
    push edx
    lea eax, [ebp - 034h]
    push eax
    lea ecx, [ebp - 0a0h]
    push ecx
    call vector_rotate
    lea edx, [ebp - 034h]
    push edx
    call matrix_uniform_scale
    fld1
    fdivrp st(1), st(0)
    lea eax, [ebp - 0d8h]
    push eax
    lea ecx, [ebp - 034h]
    push ecx
    lea edx, [ebp - 0e4h]
    push edx
    fld dword ptr [ebp - 0ach]
    fmul st(0), st(1)
    fstp dword ptr [ebp - 0ach]
    fld dword ptr [ebp - 0a8h]
    fmul st(0), st(1)
    fstp dword ptr [ebp - 0a8h]
    fmul dword ptr [ebp - 0a4h]
    fstp dword ptr [ebp - 0a4h]
    call vector_transform
    mov ecx, dword ptr [ebp - 0b4h]
    add esp, 01ch
    call transform_get_position
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    movq qword ptr [ebp - 0cch], xmm0
    movss xmm0, dword ptr [ebp - 0d8h]
    subss xmm0, dword ptr [ebp - 0cch]
    movss dword ptr [ebp - 0c0h], xmm0
    movss xmm0, dword ptr [ebp - 0d4h]
    subss xmm0, dword ptr [ebp - 0c8h]
    movss dword ptr [ebp - 0bch], xmm0
    movss xmm0, dword ptr [ebp - 0d0h]
    lea ecx, [ebp - 0c0h]
    mov dword ptr [ebp - 0c4h], eax
    subss xmm0, dword ptr [ebp - 0c4h]
    push ecx
    movss dword ptr [ebp - 0b8h], xmm0
    call vector_normalize
    fstp st(0)
    add esp, 4
    push ebx
    lea edx, [ebp - 0ach]
    push edx
    lea eax, [ebp - 0c0h]
    push eax
    mov ecx, esi
    call aim_at
    fld dword ptr [ebp - 0b0h]
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call security_check_cookie
    mov esp, ebp
    pop ebp
    ret 4
?CalculateOrientation@CDmeRigAimConstraintOperator@@AAEMAAVQuaternion@@@Z ENDP
END
