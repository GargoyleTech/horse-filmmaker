.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN security_cookie:DWORD

EXTERN quaternion_axis_angle:NEAR
EXTERN quaternion_matrix:NEAR
EXTERN get_local_matrix:NEAR
EXTERN vector_transform:NEAR
EXTERN vector_rotate:NEAR
EXTERN matrix_uniform_scale:NEAR
EXTERN concat_transforms:NEAR
EXTERN get_absolute_transform:NEAR
EXTERN get_parent:NEAR
EXTERN matrix_invert_with_scale:NEAR
EXTERN axis_angle_quaternion:NEAR
EXTERN matrix_angles_with_scale:NEAR
EXTERN quaternion_multiply:NEAR
EXTERN get_transform:NEAR
EXTERN set_transform_position:NEAR
EXTERN set_transform_orientation:NEAR
EXTERN get_transform_control:NEAR
EXTERN set_control_position:NEAR
EXTERN set_control_orientation:NEAR
EXTERN check_security_cookie:NEAR

.const
PUBLIC identity_quaternion
identity_quaternion REAL4 0.0, 0.0, 0.0, 1.0

.code
PUBLIC ?TransformDagNodes@CDmAnimUtils@@SAXABVVector@@ABVQuaternion@@ABV?$CUtlVector@PAVCDmeDag@@V?$CUtlMemory@PAVCDmeDag@@H@@@@_NW4TransformSpace_t@@PAVCDmeDag@@33@Z
?TransformDagNodes@CDmAnimUtils@@SAXABVVector@@ABVQuaternion@@ABV?$CUtlVector@PAVCDmeDag@@V?$CUtlMemory@PAVCDmeDag@@H@@@@_NW4TransformSpace_t@@PAVCDmeDag@@33@Z PROC
    push ebp
    mov ebp, esp
    sub esp, 1c0h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 1ch]
    push ebx
    mov ebx, dword ptr [ebp + 8]
    push esi
    mov esi, dword ptr [ebp + 0ch]
    push edi
    mov edi, dword ptr [ebp + 10h]
    lea ecx, [ebp - 188h]
    push ecx
    lea edx, [ebp - 164h]
    push edx
    push esi
    mov dword ptr [ebp - 18ch], edi
    mov dword ptr [ebp - 190h], eax
    call quaternion_axis_angle
    lea eax, [ebp - 34h]
    push eax
    push esi
    call quaternion_matrix
    mov ecx, dword ptr [edi + 0ch]
    xor eax, eax
    add esp, 14h
    mov dword ptr [ebp - 174h], ecx
    mov dword ptr [ebp - 14ch], eax
    test ecx, ecx
    jle near ptr block_62a
    jmp short block_076
    BYTE 08dh, 09bh, 4 DUP (0) ; stock six-byte alignment LEA
block_070:
    mov edi, dword ptr [ebp - 18ch]
block_076:
    mov ecx, dword ptr [edi]
    mov esi, dword ptr [ecx + eax*4]
    test esi, esi
    je near ptr block_611
    lea edx, [ebp - 0f4h]
    push edx
    mov ecx, esi
    call get_local_matrix
    mov eax, dword ptr [ebp + 18h]
    cmp eax, 1
    jne near ptr block_12f
    movss xmm0, dword ptr [ebx]
    movss dword ptr [ebp - 13ch], xmm0
    movss xmm0, dword ptr [ebx + 4]
    movss dword ptr [ebp - 138h], xmm0
    movss xmm0, dword ptr [ebx + 8]
    movss dword ptr [ebp - 134h], xmm0
    movss xmm0, dword ptr [ebp - 164h]
    movss dword ptr [ebp - 130h], xmm0
    movss xmm0, dword ptr [ebp - 160h]
    movss dword ptr [ebp - 12ch], xmm0
    movss xmm0, dword ptr [ebp - 15ch]
    movss dword ptr [ebp - 128h], xmm0
    movq xmm0, qword ptr [ebp - 34h]
    movq qword ptr [ebp - 64h], xmm0
    movq xmm0, qword ptr [ebp - 2ch]
    movq qword ptr [ebp - 5ch], xmm0
    movq xmm0, qword ptr [ebp - 24h]
    movq qword ptr [ebp - 54h], xmm0
    movq xmm0, qword ptr [ebp - 1ch]
    movq qword ptr [ebp - 4ch], xmm0
    movq xmm0, qword ptr [ebp - 14h]
    movq qword ptr [ebp - 44h], xmm0
    movq xmm0, qword ptr [ebp - 0ch]
    jmp near ptr block_491
block_12f:
    cmp eax, 2
    jne near ptr block_1ba
    lea eax, [ebp - 13ch]
    push eax
    lea ecx, [ebp - 0f4h]
    push ecx
    push ebx
    call vector_transform
    lea edx, [ebp - 130h]
    push edx
    lea eax, [ebp - 0f4h]
    push eax
    lea ecx, [ebp - 164h]
    push ecx
    call vector_rotate
    lea edx, [ebp - 0f4h]
    push edx
    call matrix_uniform_scale
    fld1
    fdivrp st(1), st
    lea eax, [ebp - 64h]
    push eax
    lea ecx, [ebp - 0f4h]
    push ecx
    lea edx, [ebp - 34h]
    push edx
    fld dword ptr [ebp - 130h]
    fmul st, st(1)
    fstp dword ptr [ebp - 130h]
    fld dword ptr [ebp - 12ch]
    fmul st, st(1)
    fstp dword ptr [ebp - 12ch]
    fmul dword ptr [ebp - 128h]
    fstp dword ptr [ebp - 128h]
    call concat_transforms
    add esp, 28h
    jmp near ptr block_496
block_1ba:
    movq xmm0, qword ptr [ebx]
    mov ecx, dword ptr [ebx + 8]
    mov edx, dword ptr [ebp - 15ch]
    movq qword ptr [ebp - 158h], xmm0
    movq xmm0, qword ptr [ebp - 164h]
    movq qword ptr [ebp - 148h], xmm0
    movq xmm0, qword ptr [ebp - 34h]
    movq qword ptr [ebp - 94h], xmm0
    movq xmm0, qword ptr [ebp - 2ch]
    movq qword ptr [ebp - 8ch], xmm0
    movq xmm0, qword ptr [ebp - 24h]
    movq qword ptr [ebp - 84h], xmm0
    movq xmm0, qword ptr [ebp - 1ch]
    movq qword ptr [ebp - 7ch], xmm0
    movq xmm0, qword ptr [ebp - 14h]
    mov dword ptr [ebp - 150h], ecx
    mov ecx, dword ptr [ebp - 190h]
    movq qword ptr [ebp - 74h], xmm0
    movq xmm0, qword ptr [ebp - 0ch]
    mov dword ptr [ebp - 140h], edx
    movq qword ptr [ebp - 6ch], xmm0
    test ecx, ecx
    je near ptr block_2d3
    cmp eax, 3
    jne near ptr block_2d3
    lea eax, [ebp - 0c4h]
    push eax
    call get_absolute_transform
    lea ecx, [ebp - 158h]
    push ecx
    lea edx, [ebp - 0c4h]
    push edx
    push ebx
    call vector_transform
    lea eax, [ebp - 148h]
    push eax
    lea ecx, [ebp - 0c4h]
    push ecx
    lea edx, [ebp - 164h]
    push edx
    call vector_rotate
    lea eax, [ebp - 0c4h]
    push eax
    call matrix_uniform_scale
    fld1
    fdivrp st(1), st
    lea ecx, [ebp - 94h]
    push ecx
    lea edx, [ebp - 0c4h]
    push edx
    lea eax, [ebp - 34h]
    push eax
    fld dword ptr [ebp - 148h]
    fmul st, st(1)
    fstp dword ptr [ebp - 148h]
    fld dword ptr [ebp - 144h]
    fmul st, st(1)
    fstp dword ptr [ebp - 144h]
    fmul dword ptr [ebp - 140h]
    fstp dword ptr [ebp - 140h]
    call concat_transforms
    add esp, 28h
block_2d3:
    mov ecx, esi
    call get_parent
    test eax, eax
    je near ptr block_3f1
    lea ecx, [ebp - 124h]
    push ecx
    mov ecx, eax
    call get_absolute_transform
    lea edx, [ebp - 0c4h]
    push edx
    lea eax, [ebp - 124h]
    push eax
    call matrix_invert_with_scale
    lea ecx, [ebp - 130h]
    push ecx
    lea edx, [ebp - 0c4h]
    push edx
    lea eax, [ebp - 148h]
    push eax
    call vector_rotate
    lea ecx, [ebp - 0c4h]
    push ecx
    call matrix_uniform_scale
    fld1
    fdivrp st(1), st
    lea edx, [ebp - 64h]
    push edx
    lea eax, [ebp - 0c4h]
    push eax
    lea ecx, [ebp - 94h]
    push ecx
    fld dword ptr [ebp - 130h]
    fmul st, st(1)
    fstp dword ptr [ebp - 130h]
    fld dword ptr [ebp - 12ch]
    fmul st, st(1)
    fstp dword ptr [ebp - 12ch]
    fmul dword ptr [ebp - 128h]
    fstp dword ptr [ebp - 128h]
    call concat_transforms
    add esp, 24h
    cmp byte ptr [ebp + 14h], 0
    je short block_3cf
    lea edx, [ebp - 13ch]
    push edx
    lea eax, [ebp - 0c4h]
    push eax
    lea ecx, [ebp - 158h]
    push ecx
    call vector_rotate
    lea edx, [ebp - 0c4h]
    push edx
    call matrix_uniform_scale
    fld1
    fdivrp st(1), st
    add esp, 10h
    fld dword ptr [ebp - 13ch]
    fmul st, st(1)
    fstp dword ptr [ebp - 13ch]
    fld dword ptr [ebp - 138h]
    fmul st, st(1)
    fstp dword ptr [ebp - 138h]
    fmul dword ptr [ebp - 134h]
    fstp dword ptr [ebp - 134h]
    jmp near ptr block_496
block_3cf:
    lea eax, [ebp - 13ch]
    push eax
    lea ecx, [ebp - 0c4h]
    push ecx
    lea edx, [ebp - 158h]
    push edx
    call vector_transform
    add esp, 0ch
    jmp near ptr block_496
block_3f1:
    movss xmm0, dword ptr [ebp - 158h]
    movss dword ptr [ebp - 13ch], xmm0
    movss xmm0, dword ptr [ebp - 154h]
    movss dword ptr [ebp - 138h], xmm0
    movss xmm0, dword ptr [ebp - 150h]
    movss dword ptr [ebp - 134h], xmm0
    movss xmm0, dword ptr [ebp - 148h]
    movss dword ptr [ebp - 130h], xmm0
    movss xmm0, dword ptr [ebp - 144h]
    movss dword ptr [ebp - 12ch], xmm0
    movss xmm0, dword ptr [ebp - 140h]
    movss dword ptr [ebp - 128h], xmm0
    movq xmm0, qword ptr [ebp - 94h]
    movq qword ptr [ebp - 64h], xmm0
    movq xmm0, qword ptr [ebp - 8ch]
    movq qword ptr [ebp - 5ch], xmm0
    movq xmm0, qword ptr [ebp - 84h]
    movq qword ptr [ebp - 54h], xmm0
    movq xmm0, qword ptr [ebp - 7ch]
    movq qword ptr [ebp - 4ch], xmm0
    movq xmm0, qword ptr [ebp - 74h]
    movq qword ptr [ebp - 44h], xmm0
    movq xmm0, qword ptr [ebp - 6ch]
block_491:
    movq qword ptr [ebp - 3ch], xmm0
block_496:
    movss xmm0, dword ptr [ebp - 188h]
    lea eax, [ebp - 1b4h]
    push eax
    push ecx
    lea ecx, [ebp - 130h]
    movss dword ptr [esp], xmm0
    push ecx
    call axis_angle_quaternion
    movq xmm0, qword ptr [ebp - 13ch]
    mov edx, dword ptr [ebp - 134h]
    movq qword ptr [ebp - 170h], xmm0
    movq xmm0, qword ptr [identity_quaternion]
    add esp, 0ch
    cmp byte ptr [ebp + 14h], 0
    movq qword ptr [ebp - 184h], xmm0
    movq xmm0, qword ptr [identity_quaternion + 8]
    mov dword ptr [ebp - 168h], edx
    movq qword ptr [ebp - 17ch], xmm0
    je near ptr block_584
    lea eax, [ebp - 1a4h]
    push eax
    lea ecx, [ebp - 19ch]
    push ecx
    lea edx, [ebp - 184h]
    push edx
    lea eax, [ebp - 0f4h]
    push eax
    call matrix_angles_with_scale
    lea ecx, [ebp - 184h]
    push ecx
    mov edx, ecx
    push edx
    lea eax, [ebp - 1b4h]
    push eax
    call quaternion_multiply
    movss xmm0, dword ptr [ebp - 19ch]
    movss xmm1, dword ptr [ebp - 198h]
    movss xmm2, dword ptr [ebp - 194h]
    addss xmm0, dword ptr [ebp - 13ch]
    addss xmm1, dword ptr [ebp - 138h]
    addss xmm2, dword ptr [ebp - 134h]
    add esp, 1ch
    movss dword ptr [ebp - 170h], xmm0
    movss dword ptr [ebp - 16ch], xmm1
    movss dword ptr [ebp - 168h], xmm2
    jmp short block_5a5
block_584:
    lea ecx, [ebp - 1a0h]
    push ecx
    lea edx, [ebp - 1c0h]
    push edx
    lea eax, [ebp - 184h]
    push eax
    lea ecx, [ebp - 64h]
    push ecx
    call matrix_angles_with_scale
    add esp, 10h
block_5a5:
    mov ecx, esi
    call get_transform
    mov edi, eax
    test edi, edi
    je short block_5da
    cmp byte ptr [ebp + 20h], 0
    je short block_5c6
    lea edx, [ebp - 170h]
    push edx
    mov ecx, edi
    call set_transform_position
block_5c6:
    cmp byte ptr [ebp + 24h], 0
    je short block_5da
    lea eax, [ebp - 184h]
    push eax
    mov ecx, edi
    call set_transform_orientation
block_5da:
    push esi
    call get_transform_control
    mov esi, eax
    add esp, 4
    test esi, esi
    je short block_611
    cmp byte ptr [ebp + 20h], 0
    je short block_5fd
    lea ecx, [ebp - 170h]
    push ecx
    mov ecx, esi
    call set_control_position
block_5fd:
    cmp byte ptr [ebp + 24h], 0
    je short block_611
    lea edx, [ebp - 184h]
    push edx
    mov ecx, esi
    call set_control_orientation
block_611:
    mov eax, dword ptr [ebp - 14ch]
    inc eax
    mov dword ptr [ebp - 14ch], eax
    cmp eax, dword ptr [ebp - 174h]
    jl near ptr block_070
block_62a:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call check_security_cookie
    mov esp, ebp
    pop ebp
    ret
?TransformDagNodes@CDmAnimUtils@@SAXABVVector@@ABVQuaternion@@ABV?$CUtlVector@PAVCDmeDag@@V?$CUtlMemory@PAVCDmeDag@@H@@@@_NW4TransformSpace_t@@PAVCDmeDag@@33@Z ENDP
END
