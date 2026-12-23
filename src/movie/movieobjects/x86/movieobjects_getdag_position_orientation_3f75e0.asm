; CDmAnimUtils::GetDagPositionOrienation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN MatrixUniformScale:NEAR
EXTERN MatrixAnglesWithScale:NEAR
EXTERN EnsureQuaternionCapacity:NEAR
EXTERN InsertQuaternion:NEAR
EXTERN VectorTransform:NEAR
EXTERN VectorRotate:NEAR
EXTERN MatrixCopy:NEAR
EXTERN QuaternionAverage:NEAR
EXTERN QuaternionAxisAngle:NEAR
EXTERN AxisAngleQuaternion:NEAR
EXTERN MatrixInvert:NEAR
EXTERN GetParent:NEAR
EXTERN GetAbsTransform:NEAR
EXTERN CheckCookie:NEAR
EXTERN DestroyQuaternionVector:NEAR
EXTERN FloatOne:BYTE
EXTERN QuaternionIdentity:BYTE
EXTERN SecurityCookie:BYTE
EXTERN VectorOrigin:BYTE
.code
PUBLIC _MovieObjectsGetDagPositionOrientation
_MovieObjectsGetDagPositionOrientation PROC
    push ebp
    mov ebp, esp
    sub esp, 0114h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    movss xmm0, dword ptr [VectorOrigin]
    mov eax, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0Ch]
    mov edx, dword ptr [ebp + 018h]
    push ebx
    push esi
    mov esi, dword ptr [ebp + 010h]
    mov ebx, dword ptr [esi + 0Ch]
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [VectorOrigin+4]
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [VectorOrigin+8]
    movss dword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [QuaternionIdentity]
    movq qword ptr [ecx], xmm0
    movq xmm0, qword ptr [QuaternionIdentity+8]
    mov dword ptr [ebp - 0B4h], eax
    mov dword ptr [ebp - 0B8h], ecx
    mov dword ptr [ebp - 0ACh], esi
    mov dword ptr [ebp - 0A4h], edx
    movq qword ptr [ecx + 8], xmm0
    cmp ebx, 1
    jl NEAR PTR L_0446
    push edi
    xor edi, edi
    push ebx
    lea ecx, [ebp - 0CCh]
    mov dword ptr [ebp - 0CCh], edi
    mov dword ptr [ebp - 0C8h], edi
    mov dword ptr [ebp - 0C4h], edi
    mov dword ptr [ebp - 0C0h], edi
    mov dword ptr [ebp - 0BCh], edi
    call EnsureQuaternionCapacity
    mov eax, dword ptr [VectorOrigin+8]
    xorps xmm1, xmm1
    movq xmm0, qword ptr [VectorOrigin]
    movss dword ptr [ebp - 0B0h], xmm1
    mov dword ptr [ebp - 0A8h], edi
    movq qword ptr [ebp - 0A0h], xmm0
    mov dword ptr [ebp - 098h], eax
    cmp ebx, edi
    jle NEAR PTR L_043a
    movss xmm0, dword ptr [FloatOne]
    jmp SHORT L_00f6
    nop 
L_00f0:
    mov esi, dword ptr [ebp - 0ACh]
L_00f6:
    mov ecx, dword ptr [esi]
    mov esi, dword ptr [ecx + edi*4]
    test esi, esi
    je NEAR PTR L_01b2
    lea edx, [ebp - 034h]
    push edx
    mov ecx, esi
    call GetAbsTransform
    lea eax, [ebp - 0E8h]
    push eax
    lea ecx, [ebp - 0E4h]
    push ecx
    lea edx, [ebp - 0114h]
    push edx
    lea eax, [ebp - 034h]
    push eax
    call MatrixAnglesWithScale
    movss xmm0, dword ptr [ebp - 0E4h]
    addss xmm0, dword ptr [ebp - 0A0h]
    mov edx, dword ptr [ebp - 0C0h]
    movss dword ptr [ebp - 0A0h], xmm0
    movss xmm0, dword ptr [ebp - 0E0h]
    addss xmm0, dword ptr [ebp - 09Ch]
    add esp, 010h
    lea ecx, [ebp - 0114h]
    movss dword ptr [ebp - 09Ch], xmm0
    movss xmm0, dword ptr [ebp - 0DCh]
    addss xmm0, dword ptr [ebp - 098h]
    push ecx
    push edx
    lea ecx, [ebp - 0CCh]
    movss dword ptr [ebp - 098h], xmm0
    call InsertQuaternion
    movss xmm1, dword ptr [ebp - 0B0h]
    movss xmm0, dword ptr [FloatOne]
    addss xmm1, xmm0
    movss dword ptr [ebp - 0B0h], xmm1
    mov dword ptr [ebp - 0A8h], esi
L_01b2:
    inc edi
    cmp edi, ebx
    jl NEAR PTR L_00f0
    cmp dword ptr [ebp - 0A8h], 0
    je NEAR PTR L_043a
    mov eax, dword ptr [ebp - 0CCh]
    mov ecx, dword ptr [ebp - 0C0h]
    divss xmm0, xmm1
    movaps xmm1, xmm0
    mulss xmm1, dword ptr [ebp - 0A0h]
    movss dword ptr [ebp - 0D8h], xmm1
    movss xmm1, dword ptr [ebp - 09Ch]
    push 0
    mulss xmm1, xmm0
    push eax
    movss dword ptr [ebp - 0D4h], xmm1
    movss xmm1, dword ptr [ebp - 098h]
    push ecx
    lea edx, [ebp - 0F8h]
    mulss xmm1, xmm0
    push edx
    movss dword ptr [ebp - 0D0h], xmm1
    call QuaternionAverage
    mov eax, dword ptr [ebp + 014h]
    add esp, 010h
    dec eax
    je SHORT L_0246
    dec eax
    je SHORT L_023e
    dec eax
    jne NEAR PTR L_03ef
    mov eax, dword ptr [ebp - 0A4h]
    jmp SHORT L_0251
L_023e:
    mov eax, dword ptr [ebp - 0A8h]
    jmp SHORT L_0251
L_0246:
    mov ecx, dword ptr [ebp - 0A8h]
    call GetParent
L_0251:
    test eax, eax
    je NEAR PTR L_03ef
    lea ecx, [ebp - 094h]
    push ecx
    mov ecx, eax
    call GetAbsTransform
    lea edx, [ebp - 034h]
    push edx
    lea eax, [ebp - 094h]
    push eax
    call MatrixCopy
    lea ecx, [ebp - 034h]
    push ecx
    call MatrixUniformScale
    fstp dword ptr [ebp - 0A4h]
    movss xmm0, dword ptr [ebp - 0A4h]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 0A4h], xmm0
    movss xmm0, dword ptr [FloatOne]
    divss xmm0, dword ptr [ebp - 0A4h]
    add esp, 0Ch
    ucomiss xmm0, dword ptr [FloatOne]
    lahf 
    test ah, 044h
    jnp NEAR PTR L_033c
    movss xmm1, dword ptr [ebp - 034h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 034h], xmm1
    movss xmm1, dword ptr [ebp - 030h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 030h], xmm1
    movss xmm1, dword ptr [ebp - 02Ch]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 02Ch], xmm1
    movss xmm1, dword ptr [ebp - 024h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 024h], xmm1
    movss xmm1, dword ptr [ebp - 020h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 020h], xmm1
    movss xmm1, dword ptr [ebp - 01Ch]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 01Ch], xmm1
    movss xmm1, dword ptr [ebp - 014h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 014h], xmm1
    movss xmm1, dword ptr [ebp - 010h]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 010h], xmm1
    movss xmm1, dword ptr [ebp - 0Ch]
    mulss xmm1, xmm0
    movss dword ptr [ebp - 0Ch], xmm1
L_033c:
    lea edx, [ebp - 064h]
    push edx
    lea eax, [ebp - 034h]
    push eax
    call MatrixInvert
    mov ecx, dword ptr [ebp - 0B4h]
    push ecx
    lea edx, [ebp - 064h]
    push edx
    lea eax, [ebp - 0D8h]
    push eax
    call VectorTransform
    lea ecx, [ebp - 0ACh]
    push ecx
    lea edx, [ebp - 0104h]
    push edx
    lea eax, [ebp - 0F8h]
    push eax
    call QuaternionAxisAngle
    lea ecx, [ebp - 0A0h]
    push ecx
    lea edx, [ebp - 064h]
    push edx
    lea eax, [ebp - 0104h]
    push eax
    call VectorRotate
    lea ecx, [ebp - 064h]
    push ecx
    call MatrixUniformScale
    fld1 
    fdivrp st(1), st
    mov edx, dword ptr [ebp - 0B8h]
    movss xmm0, dword ptr [ebp - 0ACh]
    add esp, 030h
    push edx
    push ecx
    lea eax, [ebp - 0A0h]
    movss dword ptr [esp], xmm0
    push eax
    fld dword ptr [ebp - 0A0h]
    fmul st, st(1)
    fstp dword ptr [ebp - 0A0h]
    fld dword ptr [ebp - 09Ch]
    fmul st, st(1)
    fstp dword ptr [ebp - 09Ch]
    fmul dword ptr [ebp - 098h]
    fstp dword ptr [ebp - 098h]
    call AxisAngleQuaternion
    add esp, 0Ch
    jmp SHORT L_043a
L_03ef:
    mov eax, dword ptr [ebp - 0B4h]
    movss xmm0, dword ptr [ebp - 0D8h]
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp - 0D4h]
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [ebp - 0D0h]
    movss dword ptr [eax + 8], xmm0
    mov eax, dword ptr [ebp - 0B8h]
    movq xmm0, qword ptr [ebp - 0F8h]
    movq qword ptr [eax], xmm0
    movq xmm0, qword ptr [ebp - 0F0h]
    movq qword ptr [eax + 8], xmm0
L_043a:
    lea ecx, [ebp - 0CCh]
    call DestroyQuaternionVector
    pop edi
L_0446:
    mov ecx, dword ptr [ebp - 4]
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 
_MovieObjectsGetDagPositionOrientation ENDP
END
