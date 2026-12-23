; CDmeRigPointConstraintOperator::Operate.
.686p
.xmm
.model flat
option casemap:none

EXTERN SecurityCookie:DWORD
EXTERN GroupName:DWORD
EXTERN ScopeName:DWORD
EXTERN DataModel:DWORD
EXTERN FloatOne:DWORD
EXTERN __imp__g_VProfCurrentProfile:DWORD
EXTERN __imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z:DWORD
EXTERN __imp_?ExitScope@CVProfile@@QAEXXZ:DWORD
EXTERN ComputeTargetPosition:PROC
EXTERN GetBaseWorldTransform:PROC
EXTERN MatrixAnglesWithScale:PROC
EXTERN SetAbsPosition:PROC
EXTERN CheckCookie:PROC

.code
PUBLIC RigPointOperate
RigPointOperate PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 70h
    mov      eax, dword ptr [SecurityCookie]
    xor      eax, ebp
    mov      dword ptr [ebp - 4], eax
    push     esi
    push     edi
    push     4
    push     0
    push     OFFSET GroupName
    push     0
    mov      esi, ecx
    mov      ecx, dword ptr [__imp__g_VProfCurrentProfile]
    push     OFFSET ScopeName
    call     dword ptr [__imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z]
    mov      ecx, dword ptr [DataModel]
    mov      eax, dword ptr [ecx]
    mov      edx, dword ptr [esi + 80h]
    mov      eax, dword ptr [eax + 48h]
    push     edx
    call     eax
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 5ch]
    mov      edx, dword ptr [edx + 48h]
    push     eax
    call     edx
    mov      edi, eax
    test     edi, edi
    je       near ptr branch_12d
    lea      eax, [ebp - 4ch]
    push     eax
    mov      ecx, esi
    call     ComputeTargetPosition
    fst      dword ptr [ebp - 50h]
    fld1
    mov      ecx, dword ptr [ebp - 44h]
    movq     xmm0, qword ptr [ebp - 4ch]
    fcomip   st, st(1)
    fstp     st(0)
    movq     qword ptr [ebp - 40h], xmm0
    mov      dword ptr [ebp - 38h], ecx
    jbe      near ptr branch_122
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [esi + 80h]
    mov      edx, dword ptr [edx + 48h]
    push     eax
    call     edx
    lea      ecx, [ebp - 34h]
    push     ecx
    mov      ecx, eax
    call     GetBaseWorldTransform
    lea      edx, [ebp - 60h]
    push     edx
    lea      eax, [ebp - 5ch]
    push     eax
    lea      ecx, [ebp - 70h]
    push     ecx
    lea      edx, [ebp - 34h]
    push     edx
    call     MatrixAnglesWithScale
    movss    xmm3, dword ptr [ebp - 50h]
    movss    xmm0, dword ptr [FloatOne]
    movss    xmm4, dword ptr [ebp - 5ch]
    movss    xmm5, dword ptr [ebp - 58h]
    movss    xmm6, dword ptr [ebp - 54h]
    movss    xmm1, dword ptr [ebp - 48h]
    movss    xmm2, dword ptr [ebp - 44h]
    subss    xmm0, xmm3
    mulss    xmm5, xmm0
    mulss    xmm6, xmm0
    mulss    xmm4, xmm0
    movss    xmm0, dword ptr [ebp - 4ch]
    mulss    xmm0, xmm3
    mulss    xmm1, xmm3
    mulss    xmm2, xmm3
    addss    xmm0, xmm4
    addss    xmm1, xmm5
    addss    xmm2, xmm6
    add      esp, 10h
    movss    dword ptr [ebp - 40h], xmm0
    movss    dword ptr [ebp - 3ch], xmm1
    movss    dword ptr [ebp - 38h], xmm2
branch_122:
    lea      eax, [ebp - 40h]
    push     eax
    mov      ecx, edi
    call     SetAbsPosition
branch_12d:
    mov      ecx, dword ptr [__imp__g_VProfCurrentProfile]
    call     dword ptr [__imp_?ExitScope@CVProfile@@QAEXXZ]
    mov      ecx, dword ptr [ebp - 4]
    pop      edi
    xor      ecx, ebp
    pop      esi
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret
RigPointOperate ENDP
END
