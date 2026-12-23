; Quaternion log operation; see the paired verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN quat_normalize:NEAR
EXTERN quat_angle_diff:NEAR
.code
PUBLIC quaternion_is_wide
quaternion_is_wide PROC
    push ebp
    mov ebp, esp
    lea eax, [ebp + 8]
    push eax
    call quat_normalize
    fstp st(0)
    lea ecx, [ebp + 018h]
    push ecx
    call quat_normalize
    fstp st(0)
    lea edx, [ebp + 018h]
    push edx
    lea eax, [ebp + 8]
    push eax
    call quat_angle_diff
    fld1 
    add esp, 010h
    fcomip st, st(1)
    fstp st(0)
    jbe short L0035
L0031:
    mov al, 1
    pop ebp
    ret 
L0035:
    lea ecx, [ebp + 028h]
    push ecx
    call quat_normalize
    fstp st(0)
    lea edx, [ebp + 028h]
    push edx
    lea eax, [ebp + 8]
    push eax
    call quat_angle_diff
    fld1 
    add esp, 0ch
    fcomip st, st(1)
    fstp st(0)
    ja short L0031
    xor al, al
    pop ebp
    ret 
quaternion_is_wide ENDP
END
