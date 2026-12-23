; RotateOrientationLog: concatenate a matrix with each quaternion log key.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ExtractAnimValue:NEAR
EXTERN SetQuaternion:NEAR
EXTERN MatrixCopy:NEAR
EXTERN MatrixGetColumn:NEAR
EXTERN ConcatTransforms:NEAR
EXTERN QuaternionMatrix:NEAR
EXTERN AngleQuaternion:NEAR
EXTERN MatrixAngles:NEAR
EXTERN CheckCookie:NEAR
EXTERN Sse2Power:NEAR
EXTERN FloatOne:BYTE
EXTERN AbsMask:BYTE
EXTERN OneThird:BYTE
EXTERN NegativeEpsilon:BYTE
EXTERN PositiveEpsilon:BYTE
EXTERN SecurityCookie:BYTE
EXTERN QuaternionScratch:BYTE
EXTERN QuaternionGuard:BYTE
.code
PUBLIC _RotateOrientationLog
_RotateOrientationLog PROC
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0FFFFFFF0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 0138h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebx + 0Ch]
    push esi
    mov esi, dword ptr [ebx + 8]
    push edi
    mov dword ptr [ebp - 0B0h], eax
    mov eax, dword ptr [esi + 074h]
    xor edi, edi
    mov dword ptr [ebp - 0B8h], esi
    mov dword ptr [ebp - 0B4h], eax
    cmp eax, edi
    jle NEAR PTR L_043c
    mov dword ptr [ebp - 0A0h], edi
L_0053:
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0D0h]
    mov ecx, esi
    call eax
    test al, al
    jne SHORT L_0074
    mov eax, dword ptr [esi + 098h]
    add eax, dword ptr [ebp - 0A0h]
    jmp NEAR PTR L_0148
L_0074:
    mov eax, 1
    test byte ptr [QuaternionGuard], al
    jne SHORT L_0087
    or dword ptr [QuaternionGuard], eax
L_0087:
    mov esi, dword ptr [esi + 0B0h]
    movss xmm0, dword ptr [esi]
    lea ecx, [ebp - 0ACh]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [esi + 020h]
    push edx
    push edi
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 4]
    add esp, 010h
    lea eax, [ebp - 0A8h]
    push eax
    push ecx
    mov ecx, dword ptr [esi + 018h]
    movss dword ptr [esp], xmm0
    add ecx, esi
    push ecx
    push edi
    call ExtractAnimValue
    mov eax, dword ptr [esi + 01Ch]
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    lea edx, [ebp - 0A4h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    add eax, esi
    push eax
    push edi
    call ExtractAnimValue
    movss xmm0, dword ptr [esi + 0Ch]
    addss xmm0, dword ptr [ebp - 0ACh]
    movss dword ptr [ebp - 0ACh], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [ebp - 0A8h]
    movss dword ptr [ebp - 0A8h], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [ebp - 0A4h]
    lea ecx, [ebp - 0ACh]
    push OFFSET QuaternionScratch
    push ecx
    movss dword ptr [ebp - 0A4h], xmm0
    call AngleQuaternion
    mov esi, dword ptr [ebp - 0B8h]
    add esp, 018h
    mov eax, OFFSET QuaternionScratch
L_0148:
    lea edx, [ebp - 094h]
    push edx
    push eax
    call QuaternionMatrix
    add esp, 8
    cmp byte ptr [ebx + 010h], 0
    lea eax, [ebp - 064h]
    push eax
    je SHORT L_0170
    mov edx, dword ptr [ebp - 0B0h]
    lea ecx, [ebp - 094h]
    jmp SHORT L_017c
L_0170:
    mov ecx, dword ptr [ebp - 0B0h]
    lea edx, [ebp - 094h]
L_017c:
    push ecx
    push edx
    call ConcatTransforms
    add esp, 0Ch
    lea eax, [ebp - 0DCh]
    push eax
    lea ecx, [ebp - 064h]
    push 0
    push ecx
    call MatrixGetColumn
    lea edx, [ebp - 0C4h]
    push edx
    lea eax, [ebp - 064h]
    push 1
    push eax
    call MatrixGetColumn
    lea ecx, [ebp - 0D0h]
    push ecx
    lea edx, [ebp - 064h]
    push 2
    push edx
    call MatrixGetColumn
    movss xmm0, dword ptr [ebp - 0DCh]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 098h], xmm0
    movss xmm1, dword ptr [ebp - 098h]
    movss xmm0, dword ptr [ebp - 0D8h]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    movss xmm0, dword ptr [ebp - 0D4h]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    sqrtss xmm0, xmm0
    movaps xmmword ptr [ebp - 0130h], xmm0
    movss xmm0, dword ptr [ebp - 0C4h]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 098h], xmm0
    movss xmm1, dword ptr [ebp - 098h]
    movss xmm0, dword ptr [ebp - 0C0h]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    movss xmm0, dword ptr [ebp - 0BCh]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    sqrtss xmm0, xmm0
    movaps xmmword ptr [ebp - 0120h], xmm0
    movss xmm0, dword ptr [ebp - 0D0h]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 098h], xmm0
    movss xmm0, dword ptr [ebp - 0CCh]
    movss xmm1, dword ptr [ebp - 098h]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    movss xmm0, dword ptr [ebp - 0C8h]
    mulss xmm0, xmm0
    addss xmm1, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    movsd xmm1, qword ptr [OneThird]
    sqrtss xmm0, xmm0
    movaps xmmword ptr [ebp - 0110h], xmm0
    movss xmm0, dword ptr [ebp - 0120h]
    mulss xmm0, dword ptr [ebp - 0130h]
    mulss xmm0, dword ptr [ebp - 0110h]
    add esp, 024h
    cvtps2pd xmm0, xmm0
    call Sse2Power
    movss xmm2, dword ptr [AbsMask]
    movss xmm1, dword ptr [PositiveEpsilon]
    cvtsd2ss xmm0, xmm0
    movaps xmm3, xmm0
    subss xmm3, dword ptr [FloatOne]
    andps xmm3, xmm2
    comiss xmm1, xmm3
    movss dword ptr [ebp - 09Ch], xmm0
    jbe SHORT L_0317
    lea eax, [ebp - 0F8h]
    push eax
    lea ecx, [ebp - 0ECh]
    push ecx
    lea edx, [ebp - 064h]
    push edx
    jmp NEAR PTR L_0401
L_0317:
    movaps xmm3, xmm0
    andps xmm3, xmm2
    comiss xmm1, xmm3
    jbe SHORT L_0344
    xorps xmm2, xmm2
    comiss xmm2, xmm0
    jbe SHORT L_033c
    movss xmm0, dword ptr [NegativeEpsilon]
    movss dword ptr [ebp - 09Ch], xmm0
    jmp SHORT L_0344
L_033c:
    movss dword ptr [ebp - 09Ch], xmm1
L_0344:
    lea eax, [ebp - 034h]
    push eax
    lea ecx, [ebp - 064h]
    push ecx
    call MatrixCopy
    movss xmm0, dword ptr [FloatOne]
    divss xmm0, dword ptr [ebp - 09Ch]
    add esp, 8
    ucomiss xmm0, dword ptr [FloatOne]
    lahf 
    test ah, 044h
    jnp SHORT L_03ef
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
L_03ef:
    lea edx, [ebp - 0F8h]
    push edx
    lea eax, [ebp - 0ECh]
    push eax
    lea ecx, [ebp - 034h]
    push ecx
L_0401:
    call MatrixAngles
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0CCh]
    add esp, 0Ch
    mov ecx, esi
    call eax
    lea ecx, [ebp - 0ECh]
    push ecx
    push edi
    lea ecx, [esi + 098h]
    call SetQuaternion
    add dword ptr [ebp - 0A0h], 010h
    inc edi
    cmp edi, dword ptr [ebp - 0B4h]
    jl NEAR PTR L_0053
L_043c:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call CheckCookie
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 
_RotateOrientationLog ENDP
END
