; CDmeRigParentConstraintOperator target position and orientation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN MatrixAnglesWithScale:NEAR
EXTERN ConcatTransforms:NEAR
EXTERN QuaternionAverage:NEAR
EXTERN QuaternionMatrix:NEAR
EXTERN GetAbsTransform:NEAR
EXTERN CheckCookie:NEAR
EXTERN AllocaProbe16:NEAR
EXTERN ConstraintTargetClass:DWORD
EXTERN DataModel:DWORD
EXTERN FloatOne:DWORD
EXTERN FloatZero:DWORD
EXTERN QuaternionIdentity:DWORD
EXTERN SecurityCookie:DWORD
EXTERN StaticGuard:DWORD
EXTERN StaticQuaternions:DWORD
EXTERN StaticWeights:DWORD
EXTERN VectorOrigin:DWORD
.code
PUBLIC RigParent_ComputeTarget
RigParent_ComputeTarget PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 0f4h
    mov      eax, dword ptr [SecurityCookie]
    xor      eax, ebp
    mov      dword ptr [ebp - 4], eax
    test     byte ptr [StaticGuard], 1
    push     ebx
    push     esi
    mov      esi, dword ptr [ebp + 8]
    push     edi
    mov      edi, dword ptr [ebp + 0ch]
    mov      dword ptr [ebp - 0b4h], ecx
    mov      dword ptr [ebp - 0ach], edi
    jne      SHORT L_5d0258
    or       dword ptr [StaticGuard], 1
L_5d0258:
    mov      ebx, dword ptr [ecx + 070h]
    mov      dword ptr [ebp - 0a8h], OFFSET StaticQuaternions
    mov      dword ptr [ebp - 0a4h], OFFSET StaticWeights
    mov      dword ptr [ebp - 0b0h], ebx
    cmp      ebx, 4
    jle      SHORT L_5d02a5
    mov      eax, ebx
    shl      eax, 4
    add      eax, 0fh
    and      eax, 0fffffff0h
    call     AllocaProbe16
    lea      eax, [ebx*4 + 0fh]
    and      eax, 0fffffff0h
    mov      dword ptr [ebp - 0a8h], esp
    call     AllocaProbe16
    mov      dword ptr [ebp - 0a4h], esp
L_5d02a5:
    xorps    xmm0, xmm0
    movss    dword ptr [ebp - 09ch], xmm0
    movss    xmm0, dword ptr [VectorOrigin]
    movss    dword ptr [esi], xmm0
    movss    xmm0, dword ptr [VectorOrigin + 4]
    movss    dword ptr [esi + 4], xmm0
    movss    xmm0, dword ptr [VectorOrigin + 8]
    movss    dword ptr [esi + 8], xmm0
    movq     xmm0, qword ptr [QuaternionIdentity]
    xor      eax, eax
    movq     qword ptr [edi], xmm0
    movq     xmm0, qword ptr [QuaternionIdentity + 8]
    movq     qword ptr [edi + 8], xmm0
    mov      dword ptr [ebp - 098h], eax
    mov      dword ptr [ebp - 0a0h], eax
    cmp      ebx, eax
    jle      NEAR PTR L_5d04fd
    mov      ebx, dword ptr [ebp - 0a8h]
L_5d030b:
    mov      eax, dword ptr [ebp - 0b4h]
    mov      ecx, dword ptr [eax + 064h]
    mov      edx, dword ptr [ebp - 0a0h]
    mov      eax, dword ptr [ecx + edx*4]
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    push     eax
    mov      eax, dword ptr [edx + 048h]
    call     eax
    mov      edi, eax
    test     edi, edi
    je       SHORT L_5d0349
    push     ecx
    mov      ecx, dword ptr [ConstraintTargetClass]
    mov      eax, esp
    mov      dword ptr [eax], ecx
    mov      edx, dword ptr [edi]
    mov      eax, dword ptr [edx + 010h]
    mov      ecx, edi
    call     eax
    test     al, al
    jne      SHORT L_5d034b
L_5d0349:
    xor      edi, edi
L_5d034b:
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [edi + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    test     eax, eax
    je       NEAR PTR L_5d0499
    movss    xmm0, dword ptr [edi + 068h]
    lea      ecx, [ebp - 064h]
    push     ecx
    mov      ecx, eax
    movss    dword ptr [ebp - 0b8h], xmm0
    call     GetAbsTransform
    movq     xmm0, qword ptr [edi + 070h]
    movq     qword ptr [ebp - 0d0h], xmm0
    mov      edx, dword ptr [edi + 078h]
    lea      eax, [ebp - 094h]
    mov      dword ptr [ebp - 0c8h], edx
    movq     xmm0, qword ptr [edi + 080h]
    push     eax
    lea      ecx, [ebp - 0d0h]
    push     ecx
    lea      edx, [ebp - 0f4h]
    movq     qword ptr [ebp - 0f4h], xmm0
    movq     xmm0, qword ptr [edi + 088h]
    push     edx
    movq     qword ptr [ebp - 0ech], xmm0
    call     QuaternionMatrix
    lea      eax, [ebp - 034h]
    push     eax
    lea      ecx, [ebp - 094h]
    push     ecx
    lea      edx, [ebp - 064h]
    push     edx
    call     ConcatTransforms
    lea      eax, [ebp - 0d4h]
    push     eax
    lea      ecx, [ebp - 0c4h]
    push     ecx
    lea      edx, [ebp - 0e4h]
    push     edx
    lea      eax, [ebp - 034h]
    push     eax
    call     MatrixAnglesWithScale
    movss    xmm0, dword ptr [ebp - 0b8h]
    movss    xmm4, dword ptr [esi]
    movss    xmm1, dword ptr [ebp - 0c4h]
    movss    xmm2, dword ptr [ebp - 0c0h]
    movss    xmm3, dword ptr [ebp - 0bch]
    mov      eax, dword ptr [ebp - 098h]
    mov      ecx, dword ptr [ebp - 0a4h]
    mulss    xmm1, xmm0
    addss    xmm4, xmm1
    movss    xmm1, dword ptr [esi + 4]
    mulss    xmm2, xmm0
    addss    xmm1, xmm2
    movss    dword ptr [esi + 4], xmm1
    movss    xmm1, dword ptr [esi + 8]
    mulss    xmm3, xmm0
    addss    xmm1, xmm3
    movss    dword ptr [esi + 8], xmm1
    movq     xmm1, qword ptr [ebp - 0e4h]
    movss    dword ptr [esi], xmm4
    movq     qword ptr [ebx], xmm1
    movq     xmm1, qword ptr [ebp - 0dch]
    movq     qword ptr [ebx + 8], xmm1
    movss    dword ptr [ecx + eax*4], xmm0
    addss    xmm0, dword ptr [ebp - 09ch]
    inc      eax
    add      esp, 028h
    mov      dword ptr [ebp - 098h], eax
    add      ebx, 010h
    movss    dword ptr [ebp - 09ch], xmm0
L_5d0499:
    mov      eax, dword ptr [ebp - 0a0h]
    inc      eax
    mov      dword ptr [ebp - 0a0h], eax
    cmp      eax, dword ptr [ebp - 0b0h]
    jl       NEAR PTR L_5d030b
    movss    xmm1, dword ptr [ebp - 09ch]
    comiss   xmm1, dword ptr [FloatZero]
    mov      edi, dword ptr [ebp - 0ach]
    jbe      SHORT L_5d04fd
    movss    xmm0, dword ptr [FloatOne]
    divss    xmm0, xmm1
    movss    xmm1, dword ptr [esi]
    mulss    xmm1, xmm0
    movss    dword ptr [esi], xmm1
    movss    xmm1, dword ptr [esi + 4]
    mulss    xmm1, xmm0
    movss    dword ptr [esi + 4], xmm1
    movss    xmm1, dword ptr [esi + 8]
    mulss    xmm1, xmm0
    movss    dword ptr [esi + 8], xmm1
L_5d04fd:
    mov      edx, dword ptr [ebp - 0a4h]
    mov      eax, dword ptr [ebp - 0a8h]
    mov      ecx, dword ptr [ebp - 098h]
    push     edx
    push     eax
    push     ecx
    push     edi
    call     QuaternionAverage
    movss    xmm0, dword ptr [ebp - 09ch]
    movss    xmm1, dword ptr [FloatOne]
    add      esp, 010h
    comiss   xmm0, xmm1
    jbe      SHORT L_5d053a
    movss    dword ptr [ebp - 098h], xmm1
    jmp      SHORT L_5d0542
L_5d053a:
    movss    dword ptr [ebp - 098h], xmm0
L_5d0542:
    fld      dword ptr [ebp - 098h]
    lea      esp, [ebp - 0100h]
    pop      edi
    pop      esi
    pop      ebx
    mov      ecx, dword ptr [ebp - 4]
    xor      ecx, ebp
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret      8
RigParent_ComputeTarget ENDP
END
