; CDmeRigParentConstraintOperator::ComputeOffset.
.686p
.xmm
.model flat
option casemap:none

EXTERN SecurityCookie:DWORD
EXTERN DataModel:DWORD
EXTERN VectorOrigin:DWORD
EXTERN QuaternionIdentity:DWORD
EXTERN GetBaseWorldTransform:PROC
EXTERN GetAbsTransform:PROC
EXTERN MatrixInvertWithScale:PROC
EXTERN ConcatTransforms:PROC
EXTERN MatrixAnglesWithScale:PROC
EXTERN CheckCookie:PROC

.code
PUBLIC RigParentComputeOffset
RigParentComputeOffset PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 0cch
    mov      eax, dword ptr [SecurityCookie]
    xor      eax, ebp
    mov      dword ptr [ebp - 4], eax
    mov      eax, dword ptr [ebp + 0ch]
    push     ebx
    mov      ebx, dword ptr [ebp + 8]
    push     esi
    mov      esi, ecx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      edx, dword ptr [edx + 48h]
    push     edi
    mov      edi, dword ptr [ebp + 10h]
    mov      dword ptr [ebp - 0cch], eax
    mov      eax, dword ptr [esi + 80h]
    push     eax
    call     edx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 5ch]
    mov      edx, dword ptr [edx + 48h]
    push     eax
    call     edx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [edi + 5ch]
    mov      dword ptr [ebp - 0c8h], eax
    mov      eax, dword ptr [ecx]
    mov      eax, dword ptr [eax + 48h]
    push     edx
    call     eax
    cmp      byte ptr [ebp + 14h], 0
    mov      edi, eax
    je       near ptr offset_branch_106
    cmp      dword ptr [ebp - 0c8h], 0
    je       near ptr offset_branch_106
    test     edi, edi
    je       near ptr offset_branch_106
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [esi + 80h]
    mov      edx, dword ptr [edx + 48h]
    push     eax
    call     edx
    lea      ecx, [ebp - 64h]
    push     ecx
    mov      ecx, eax
    call     GetBaseWorldTransform
    lea      edx, [ebp - 34h]
    push     edx
    mov      ecx, edi
    call     GetAbsTransform
    lea      eax, [ebp - 0c4h]
    push     eax
    lea      ecx, [ebp - 34h]
    push     ecx
    call     MatrixInvertWithScale
    lea      edx, [ebp - 94h]
    push     edx
    lea      eax, [ebp - 64h]
    push     eax
    lea      ecx, [ebp - 0c4h]
    push     ecx
    call     ConcatTransforms
    mov      eax, dword ptr [ebp - 0cch]
    lea      edx, [ebp - 0c8h]
    push     edx
    push     ebx
    push     eax
    lea      ecx, [ebp - 94h]
    push     ecx
    call     MatrixAnglesWithScale
    add      esp, 24h
    pop      edi
    pop      esi
    pop      ebx
    mov      ecx, dword ptr [ebp - 4]
    xor      ecx, ebp
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret      10h
offset_branch_106:
    movss    xmm0, dword ptr [VectorOrigin]
    mov      eax, dword ptr [ebp - 0cch]
    mov      ecx, dword ptr [ebp - 4]
    movss    dword ptr [ebx], xmm0
    movss    xmm0, dword ptr [VectorOrigin + 4]
    movss    dword ptr [ebx + 4], xmm0
    movss    xmm0, dword ptr [VectorOrigin + 8]
    movss    dword ptr [ebx + 8], xmm0
    movq     xmm0, qword ptr [QuaternionIdentity]
    pop      edi
    movq     qword ptr [eax], xmm0
    movq     xmm0, qword ptr [QuaternionIdentity + 8]
    pop      esi
    xor      ecx, ebp
    movq     qword ptr [eax + 8], xmm0
    pop      ebx
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret      10h
RigParentComputeOffset ENDP
END
