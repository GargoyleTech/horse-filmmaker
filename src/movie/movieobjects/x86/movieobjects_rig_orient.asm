; CDmeConstraintSlave base world transform and orientation constraint update.
.686p
.xmm
.model flat
option casemap:none

EXTERN SecurityCookie:DWORD
EXTERN GroupName:DWORD
EXTERN ScopeName:DWORD
EXTERN DataModel:DWORD
EXTERN __imp__g_VProfCurrentProfile:DWORD
EXTERN __imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z:DWORD
EXTERN __imp_?ExitScope@CVProfile@@QAEXXZ:DWORD
EXTERN QuaternionMatrix:PROC
EXTERN ComputeWorldTransform:PROC
EXTERN CheckCookie:PROC
EXTERN SetIdentityMatrix:PROC
EXTERN ComputeTargetOrientation:PROC
EXTERN MatrixAnglesWithScale:PROC
EXTERN QuaternionSlerp:PROC
EXTERN GetRotationParentTransform:PROC
EXTERN QuaternionInvert:PROC
EXTERN QuaternionMultiply:PROC
EXTERN GetTransform:PROC
EXTERN SetOrientation:PROC
EXTERN SlaveGetBaseWorldTransform:PROC

.code

PUBLIC GetBaseWorldTransform
GetBaseWorldTransform PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 50h
    mov      eax, dword ptr [SecurityCookie]
    xor      eax, ebp
    mov      dword ptr [ebp - 4], eax
    mov      eax, ecx
    movq     xmm0, qword ptr [eax + 68h]
    mov      ecx, dword ptr [eax + 70h]
    movq     qword ptr [ebp - 40h], xmm0
    movq     xmm0, qword ptr [eax + 78h]
    mov      dword ptr [ebp - 38h], ecx
    mov      ecx, dword ptr [DataModel]
    movq     qword ptr [ebp - 50h], xmm0
    movq     xmm0, qword ptr [eax + 80h]
    mov      eax, dword ptr [eax + 5ch]
    push     esi
    push     edi
    mov      edi, dword ptr [ebp + 8]
    movq     qword ptr [ebp - 48h], xmm0
    mov      edx, dword ptr [ecx]
    mov      edx, dword ptr [edx + 48h]
    push     eax
    call     edx
    mov      esi, eax
    test     esi, esi
    je       short use_identity
    lea      eax, [ebp - 34h]
    push     eax
    lea      ecx, [ebp - 40h]
    push     ecx
    lea      edx, [ebp - 50h]
    push     edx
    call     QuaternionMatrix
    add      esp, 0ch
    push     edi
    lea      eax, [ebp - 34h]
    push     eax
    mov      ecx, esi
    call     ComputeWorldTransform
    pop      edi
    pop      esi
    mov      ecx, dword ptr [ebp - 4]
    xor      ecx, ebp
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret      4
use_identity:
    push     edi
    call     SetIdentityMatrix
    mov      ecx, dword ptr [ebp - 4]
    add      esp, 4
    pop      edi
    xor      ecx, ebp
    pop      esi
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret      4
GetBaseWorldTransform ENDP

PUBLIC RigOrientOperate
RigOrientOperate PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 0d8h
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
    je       near ptr finish_profile
    lea      eax, [ebp - 7ch]
    push     eax
    mov      ecx, esi
    call     ComputeTargetOrientation
    fst      dword ptr [ebp - 6ch]
    fld1
    movq     xmm0, qword ptr [ebp - 7ch]
    movq     qword ptr [ebp - 8ch], xmm0
    movq     xmm0, qword ptr [ebp - 74h]
    fcomip   st, st(1)
    fstp     st(0)
    movq     qword ptr [ebp - 84h], xmm0
    jbe      short to_parent_space
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [esi + 80h]
    mov      edx, dword ptr [edx + 48h]
    push     eax
    call     edx
    lea      ecx, [ebp - 64h]
    push     ecx
    mov      ecx, eax
    call     SlaveGetBaseWorldTransform
    lea      edx, [ebp - 68h]
    push     edx
    lea      eax, [ebp - 98h]
    push     eax
    lea      ecx, [ebp - 0a8h]
    push     ecx
    lea      edx, [ebp - 64h]
    push     edx
    call     MatrixAnglesWithScale
    movss    xmm0, dword ptr [ebp - 6ch]
    add      esp, 10h
    lea      eax, [ebp - 8ch]
    push     eax
    push     ecx
    movss    dword ptr [esp], xmm0
    lea      ecx, [ebp - 7ch]
    push     ecx
    lea      edx, [ebp - 0a8h]
    push     edx
    call     QuaternionSlerp
    add      esp, 10h
to_parent_space:
    lea      eax, [ebp - 34h]
    push     eax
    mov      ecx, edi
    call     GetRotationParentTransform
    lea      ecx, [ebp - 68h]
    push     ecx
    lea      edx, [ebp - 98h]
    push     edx
    lea      eax, [ebp - 0b8h]
    push     eax
    lea      ecx, [ebp - 34h]
    push     ecx
    call     MatrixAnglesWithScale
    lea      edx, [ebp - 0d8h]
    push     edx
    lea      eax, [ebp - 0b8h]
    push     eax
    call     QuaternionInvert
    lea      ecx, [ebp - 0c8h]
    push     ecx
    lea      edx, [ebp - 8ch]
    push     edx
    lea      eax, [ebp - 0d8h]
    push     eax
    call     QuaternionMultiply
    add      esp, 24h
    lea      ecx, [ebp - 0c8h]
    push     ecx
    mov      ecx, edi
    call     GetTransform
    mov      ecx, eax
    call     SetOrientation
finish_profile:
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
RigOrientOperate ENDP

END
