; CDmeRigIKConstraintOperator::Operate.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN QuaternionSlerp:NEAR
EXTERN GetTransform:NEAR
EXTERN FindTransformControl:NEAR
EXTERN GetDefaultPosition:NEAR
EXTERN SetPosition:NEAR
EXTERN SetOrientation:NEAR
EXTERN CalculateOrientations:NEAR
EXTERN DataModel:DWORD
EXTERN GroupName:DWORD
EXTERN QuaternionIdentity:DWORD
EXTERN ScopeName:DWORD
EXTERN VectorOrigin:DWORD
EXTERN __imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z:DWORD
EXTERN __imp_?ExitScope@CVProfile@@QAEXXZ:DWORD
EXTERN __imp__g_VProfCurrentProfile:DWORD
.code
PUBLIC RigIK_Operate
RigIK_Operate PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 07ch
    push     ebx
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
    mov      edx, dword ptr [esi + 0d8h]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    call     eax
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [esi + 0e4h]
    mov      edi, eax
    mov      eax, dword ptr [ecx]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    call     eax
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [esi + 0f0h]
    mov      ebx, eax
    mov      eax, dword ptr [ecx]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    mov      dword ptr [ebp - 0ch], ebx
    call     eax
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      dword ptr [ebp - 010h], eax
    test     edi, edi
    je       NEAR PTR L_5d1315
    test     ebx, ebx
    je       NEAR PTR L_5d1315
    test     eax, eax
    je       NEAR PTR L_5d1315
    movq     xmm0, qword ptr [QuaternionIdentity]
    movq     xmm1, qword ptr [QuaternionIdentity + 8]
    lea      eax, [esi + 0a8h]
    push     eax
    lea      ecx, [esi + 094h]
    push     ecx
    lea      edx, [ebp - 03ch]
    push     edx
    lea      eax, [ebp - 02ch]
    push     eax
    mov      ecx, esi
    movq     qword ptr [ebp - 02ch], xmm0
    movq     qword ptr [ebp - 024h], xmm1
    movq     qword ptr [ebp - 03ch], xmm0
    movq     qword ptr [ebp - 034h], xmm1
    call     CalculateOrientations
    fstp     dword ptr [ebp - 4]
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [esi + 0d8h]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      ecx, eax
    call     GetTransform
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [esi + 0e4h]
    mov      ebx, eax
    mov      eax, dword ptr [ecx]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    call     eax
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [eax + 05ch]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    mov      ecx, eax
    call     GetTransform
    mov      ecx, dword ptr [DataModel]
    mov      edx, dword ptr [esi + 0d8h]
    mov      dword ptr [ebp - 8], eax
    mov      eax, dword ptr [ecx]
    mov      eax, dword ptr [eax + 048h]
    push     edx
    call     eax
    movq     xmm0, qword ptr [eax + 078h]
    mov      ecx, dword ptr [DataModel]
    movq     qword ptr [ebp - 04ch], xmm0
    movq     xmm0, qword ptr [eax + 080h]
    mov      eax, dword ptr [esi + 0e4h]
    movq     qword ptr [ebp - 044h], xmm0
    mov      edx, dword ptr [ecx]
    mov      edx, dword ptr [edx + 048h]
    push     eax
    call     edx
    movq     xmm0, qword ptr [eax + 078h]
    movq     qword ptr [ebp - 05ch], xmm0
    movq     xmm0, qword ptr [eax + 080h]
    lea      eax, [ebp - 06ch]
    push     eax
    push     ecx
    movq     qword ptr [ebp - 054h], xmm0
    movss    xmm0, dword ptr [ebp - 4]
    movss    dword ptr [esp], xmm0
    lea      ecx, [ebp - 02ch]
    push     ecx
    lea      edx, [ebp - 04ch]
    push     edx
    call     QuaternionSlerp
    add      esp, 010h
    lea      eax, [ebp - 07ch]
    push     eax
    push     ecx
    movss    xmm0, dword ptr [ebp - 4]
    movss    dword ptr [esp], xmm0
    lea      ecx, [ebp - 03ch]
    push     ecx
    lea      edx, [ebp - 05ch]
    push     edx
    call     QuaternionSlerp
    add      esp, 010h
    lea      eax, [ebp - 06ch]
    push     eax
    mov      ecx, ebx
    call     SetOrientation
    lea      ecx, [ebp - 07ch]
    push     ecx
    mov      ecx, dword ptr [ebp - 8]
    call     SetOrientation
    mov      ecx, edi
    call     FindTransformControl
    test     eax, eax
    je       SHORT L_5d123d
    mov      ecx, eax
    call     GetDefaultPosition
    movq     xmm0, qword ptr [eax]
    movq     qword ptr [ebp - 01ch], xmm0
    mov      edx, dword ptr [eax + 8]
    movss    xmm0, dword ptr [VectorOrigin]
    ucomiss  xmm0, dword ptr [ebp - 01ch]
    lahf     
    mov      dword ptr [ebp - 014h], edx
    test     ah, 044h
    jp       SHORT L_5d122b
    movss    xmm0, dword ptr [VectorOrigin + 4]
    ucomiss  xmm0, dword ptr [ebp - 018h]
    lahf     
    test     ah, 044h
    jp       SHORT L_5d122b
    movss    xmm0, dword ptr [VectorOrigin + 8]
    ucomiss  xmm0, dword ptr [ebp - 014h]
    lahf     
    test     ah, 044h
    jnp      SHORT L_5d123d
L_5d122b:
    lea      eax, [ebp - 01ch]
    push     eax
    mov      ecx, edi
    call     GetTransform
    mov      ecx, eax
    call     SetPosition
L_5d123d:
    mov      esi, dword ptr [ebp - 0ch]
    mov      ecx, esi
    call     FindTransformControl
    test     eax, eax
    je       SHORT L_5d12a9
    mov      ecx, eax
    call     GetDefaultPosition
    movq     xmm0, qword ptr [eax]
    movq     qword ptr [ebp - 01ch], xmm0
    mov      ecx, dword ptr [eax + 8]
    movss    xmm0, dword ptr [VectorOrigin]
    ucomiss  xmm0, dword ptr [ebp - 01ch]
    lahf     
    mov      dword ptr [ebp - 014h], ecx
    test     ah, 044h
    jp       SHORT L_5d1297
    movss    xmm0, dword ptr [VectorOrigin + 4]
    ucomiss  xmm0, dword ptr [ebp - 018h]
    lahf     
    test     ah, 044h
    jp       SHORT L_5d1297
    movss    xmm0, dword ptr [VectorOrigin + 8]
    ucomiss  xmm0, dword ptr [ebp - 014h]
    lahf     
    test     ah, 044h
    jnp      SHORT L_5d12a9
L_5d1297:
    lea      edx, [ebp - 01ch]
    push     edx
    mov      ecx, esi
    call     GetTransform
    mov      ecx, eax
    call     SetPosition
L_5d12a9:
    mov      esi, dword ptr [ebp - 010h]
    mov      ecx, esi
    call     FindTransformControl
    test     eax, eax
    je       SHORT L_5d1315
    mov      ecx, eax
    call     GetDefaultPosition
    movq     xmm0, qword ptr [eax]
    movq     qword ptr [ebp - 01ch], xmm0
    mov      eax, dword ptr [eax + 8]
    movss    xmm0, dword ptr [VectorOrigin]
    ucomiss  xmm0, dword ptr [ebp - 01ch]
    mov      dword ptr [ebp - 014h], eax
    lahf     
    test     ah, 044h
    jp       SHORT L_5d1303
    movss    xmm0, dword ptr [VectorOrigin + 4]
    ucomiss  xmm0, dword ptr [ebp - 018h]
    lahf     
    test     ah, 044h
    jp       SHORT L_5d1303
    movss    xmm0, dword ptr [VectorOrigin + 8]
    ucomiss  xmm0, dword ptr [ebp - 014h]
    lahf     
    test     ah, 044h
    jnp      SHORT L_5d1315
L_5d1303:
    lea      ecx, [ebp - 01ch]
    push     ecx
    mov      ecx, esi
    call     GetTransform
    mov      ecx, eax
    call     SetPosition
L_5d1315:
    mov      ecx, dword ptr [__imp__g_VProfCurrentProfile]
    call     dword ptr [__imp_?ExitScope@CVProfile@@QAEXXZ]
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      
RigIK_Operate ENDP
END
