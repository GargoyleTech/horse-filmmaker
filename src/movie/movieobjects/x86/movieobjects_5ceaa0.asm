; Rig constraint reconstruction, RVA 5ceaa0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN CheckCookie:NEAR
EXTERN DataModel:DWORD
EXTERN GetAbsTransform:NEAR
EXTERN MatrixAnglesWithScale:NEAR
EXTERN QuaternionIdentity:DWORD
EXTERN QuaternionInvert:NEAR
EXTERN QuaternionMult:NEAR
EXTERN SecurityCookie:DWORD
EXTERN VectorOrigin:DWORD
.code
PUBLIC RigBaseComputeOffset
RigBaseComputeOffset PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 0b0h
    mov      eax, dword ptr [SecurityCookie]
    xor      eax, ebp
    mov      dword ptr [ebp - 4], eax
    cmp      byte ptr [ebp + 014h], 0
    movss    xmm0, dword ptr [VectorOrigin]
    mov      eax, dword ptr [ebp + 010h]
    push     ebx
    push     esi
    mov      esi, dword ptr [ebp + 8]
    movss    dword ptr [esi], xmm0
    movss    xmm0, dword ptr [VectorOrigin + 4]
    movss    dword ptr [esi + 4], xmm0
    movss    xmm0, dword ptr [VectorOrigin + 8]
    movss    dword ptr [esi + 8], xmm0
    movq     xmm0, qword ptr [QuaternionIdentity]
    push     edi
    mov      edi, dword ptr [ebp + 0ch]
    movq     qword ptr [edi], xmm0
    movq     xmm0, qword ptr [QuaternionIdentity + 8]
    mov      ebx, ecx
    mov      dword ptr [ebp - 068h], eax
    movq     qword ptr [edi + 8], xmm0
    je       NEAR PTR L_5cec2b
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [ebx + 080h]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    test     eax, eax
    je       NEAR PTR L_5cec2b
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ebp - 068h]
    mov      eax, dword ptr [ecx]
    mov      edx, dword ptr [edx + 05ch]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    call     eax
    test     eax, eax
    je       NEAR PTR L_5cec2b
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [ebx + 080h]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    lea      ecx, [ebp - 064h]
    push     ecx
    mov      ecx, eax
    call     GetAbsTransform
    mov      ecx, dword ptr [DataModel]
    mov      eax, dword ptr [ebp - 068h]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    lea      ecx, [ebp - 034h]
    push     ecx
    mov      ecx, eax
    call     GetAbsTransform
    lea      edx, [ebp - 068h]
    push     edx
    lea      eax, [ebp - 080h]
    push     eax
    lea      ecx, [ebp - 0a0h]
    push     ecx
    lea      edx, [ebp - 064h]
    push     edx
    call     MatrixAnglesWithScale
    lea      eax, [ebp - 068h]
    push     eax
    lea      ecx, [ebp - 074h]
    push     ecx
    lea      edx, [ebp - 090h]
    push     edx
    lea      eax, [ebp - 034h]
    push     eax
    call     MatrixAnglesWithScale
    movss    xmm0, dword ptr [ebp - 080h]
    movss    xmm1, dword ptr [ebp - 07ch]
    movss    xmm2, dword ptr [ebp - 078h]
    subss    xmm0, dword ptr [ebp - 074h]
    subss    xmm1, dword ptr [ebp - 070h]
    subss    xmm2, dword ptr [ebp - 06ch]
    lea      ecx, [ebp - 0b0h]
    push     ecx
    lea      edx, [ebp - 090h]
    push     edx
    movss    dword ptr [esi], xmm0
    movss    dword ptr [esi + 4], xmm1
    movss    dword ptr [esi + 8], xmm2
    call     QuaternionInvert
    push     edi
    lea      eax, [ebp - 0a0h]
    push     eax
    lea      ecx, [ebp - 0b0h]
    push     ecx
    call     QuaternionMult
    add      esp, 034h
L_5cec2b:
    mov      ecx, dword ptr [ebp - 4]
    pop      edi
    pop      esi
    xor      ecx, ebp
    pop      ebx
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret      010h
RigBaseComputeOffset ENDP
END
