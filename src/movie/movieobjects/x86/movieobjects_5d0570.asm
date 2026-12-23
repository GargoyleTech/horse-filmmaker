; Rig constraint reconstruction, RVA 5d0570.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN CheckCookie:NEAR
EXTERN ComputeTarget:NEAR
EXTERN DataModel:DWORD
EXTERN __imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z:DWORD
EXTERN __imp_?ExitScope@CVProfile@@QAEXXZ:DWORD
EXTERN GetBaseWorldTransform:NEAR
EXTERN GroupName:DWORD
EXTERN MatrixAnglesWithScale:NEAR
EXTERN __imp__g_VProfCurrentProfile:DWORD
EXTERN QuaternionMatrix:NEAR
EXTERN QuaternionSlerp:NEAR
EXTERN ScopeName:DWORD
EXTERN SecurityCookie:DWORD
EXTERN SetAbsTransform:NEAR
.code
PUBLIC RigParentOperate
RigParentOperate PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 0c0h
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
    mov      edx, dword ptr [esi + 080h]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    call     eax
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      edi, eax
    test     edi, edi
    je       NEAR PTR L_5d0707
    lea      eax, [ebp - 0ach]
    push     eax
    lea      ecx, [ebp - 080h]
    push     ecx
    mov      ecx, esi
    call     ComputeTarget
    fst      dword ptr [ebp - 074h]
    movq     xmm0, qword ptr [ebp - 080h]
    fld1     
    mov      edx, dword ptr [ebp - 078h]
    movq     qword ptr [ebp - 070h], xmm0
    movq     xmm0, qword ptr [ebp - 0ach]
    movq     qword ptr [ebp - 09ch], xmm0
    movq     xmm0, qword ptr [ebp - 0a4h]
    fcomip st, st(1)
    fstp     st(0)
    mov      dword ptr [ebp - 068h], edx
    movq     qword ptr [ebp - 094h], xmm0
    jbe      NEAR PTR L_5d06e5
    mov      ecx, dword ptr [DataModel]
    mov      eax, dword ptr [ecx]
    mov      edx, dword ptr [esi + 080h]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    call     eax
    lea      ecx, [ebp - 034h]
    push     ecx
    mov      ecx, eax
    call     GetBaseWorldTransform
    lea      edx, [ebp - 0b0h]
    push     edx
    lea      eax, [ebp - 08ch]
    push     eax
    lea      ecx, [ebp - 0c0h]
    push     ecx
    lea      edx, [ebp - 034h]
    push     edx
    call     MatrixAnglesWithScale
    movss    xmm0, dword ptr [ebp - 074h]
    movss    xmm2, dword ptr [ebp - 080h]
    subss    xmm2, dword ptr [ebp - 08ch]
    mulss    xmm2, xmm0
    addss    xmm2, dword ptr [ebp - 08ch]
    movss    dword ptr [ebp - 070h], xmm2
    movss    xmm2, dword ptr [ebp - 07ch]
    subss    xmm2, dword ptr [ebp - 088h]
    add      esp, 010h
    mulss    xmm2, xmm0
    addss    xmm2, dword ptr [ebp - 088h]
    lea      eax, [ebp - 09ch]
    push     eax
    push     ecx
    movss    dword ptr [ebp - 06ch], xmm2
    movss    xmm2, dword ptr [ebp - 078h]
    subss    xmm2, dword ptr [ebp - 084h]
    movss    dword ptr [esp], xmm0
    lea      ecx, [ebp - 0ach]
    push     ecx
    lea      edx, [ebp - 0c0h]
    mulss    xmm2, xmm0
    addss    xmm2, dword ptr [ebp - 084h]
    push     edx
    movss    dword ptr [ebp - 068h], xmm2
    call     QuaternionSlerp
    add      esp, 010h
L_5d06e5:
    lea      eax, [ebp - 064h]
    push     eax
    lea      ecx, [ebp - 070h]
    push     ecx
    lea      edx, [ebp - 09ch]
    push     edx
    call     QuaternionMatrix
    add      esp, 0ch
    lea      eax, [ebp - 064h]
    push     eax
    mov      ecx, edi
    call     SetAbsTransform
L_5d0707:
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
RigParentOperate ENDP
END
