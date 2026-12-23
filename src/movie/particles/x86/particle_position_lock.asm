.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN ControlPointTransform:NEAR
EXTERN InvertParticleMatrix:NEAR
EXTERN ConcatParticleTransforms:NEAR
EXTERN GetSimdRandomContext:NEAR
EXTERN TransformFourVectors:NEAR
EXTERN RandomSimd:NEAR
EXTERN PowFixedPointSimd:NEAR
EXTERN ReleaseSimdRandomContext:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN SecurityCookie:DWORD

.const
PUBLIC FloatOne
FloatOne REAL4 1.0
PUBLIC DoubleOne
DoubleOne REAL8 1.0
PUBLIC FloatFour
FloatFour REAL4 4.0
PUBLIC RangeBias
RangeBias REAL4 0.2
    ALIGN 16
PUBLIC FourZeros
FourZeros REAL4 4 DUP (0.0)
    ALIGN 16
PUBLIC FourOnes
FourOnes REAL4 4 DUP (1.0)
    ALIGN 16
PUBLIC FourTwos
FourTwos REAL4 4 DUP (2.0)

.code
PUBLIC _IfmPositionLockOperate

_IfmPositionLockOperate PROC

; Read the control point and prepare the original lock context and particle iterators.
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 298h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push esi
    mov esi, dword ptr [ebx + 10h]
    mov edx, ecx
    mov eax, dword ptr [edx + 6ch]
    push edi
    mov edi, dword ptr [ebx + 8]
    mov ecx, dword ptr [edi + 7ch]
    dec ecx
    mov dword ptr [ebp - 0a8h], edx
    mov dword ptr [ebp - 0ech], esi
    cmp eax, ecx
    jl short block_049
    mov eax, ecx
block_049:
    lea ecx, [eax + eax*4]
    mov eax, dword ptr [edi + 80h]
    shl ecx, 5
    movq xmm0, qword ptr [eax + ecx*1]
    mov eax, dword ptr [eax + ecx*1 + 8]
    movq qword ptr [ebp - 0c0h], xmm0
    xorps xmm0, xmm0
    ucomiss xmm0, dword ptr [esi]
    mov dword ptr [ebp - 0b8h], eax
    lahf
    test ah, 44h
    jp short block_0d2
    ucomiss xmm0, dword ptr [esi + 4]
    lahf
    test ah, 44h
    jp short block_0d2
    ucomiss xmm0, dword ptr [esi + 8]
    lahf
    test ah, 44h
    jp short block_0d2
    movss xmm0, dword ptr [ebp - 0c0h]
    movss dword ptr [esi], xmm0
    movss xmm0, dword ptr [ebp - 0bch]
    lea ecx, [esi + 0ch]
    movss dword ptr [esi + 4], xmm0
    movss xmm0, dword ptr [ebp - 0b8h]
    push ecx
    push ecx
    movss dword ptr [esi + 8], xmm0
    movss xmm0, dword ptr [edi + 34h]
    mov edx, dword ptr [edx + 6ch]
    movss dword ptr [esp], xmm0
    push edx
    mov ecx, edi
    call ControlPointTransform
    mov edx, dword ptr [ebp - 0a8h]
block_0d2:
    cmp byte ptr [edx + 9ch], 0
    je short prepare_lock_context
    movss xmm0, dword ptr [edi + 34h]
    lea eax, [ebp - 70h]
    push eax
    push ecx
    mov ecx, dword ptr [edx + 6ch]
    movss dword ptr [esp], xmm0
    push ecx
    mov ecx, edi
    call ControlPointTransform
    lea edx, [ebp - 40h]
    push edx
    lea eax, [esi + 0ch]
    push eax
    call InvertParticleMatrix
    lea ecx, [ebp - 0a0h]
    push ecx
    lea edx, [ebp - 40h]
    push edx
    lea eax, [ebp - 70h]
    push eax
    call ConcatParticleTransforms
    add esp, 14h

; Acquire the SIMD random context and calculate the control-point translation delta.
prepare_lock_context:
    call GetSimdRandomContext
    mov ecx, dword ptr [ebp - 0a8h]
    movss xmm3, dword ptr [ecx + 98h]
    xorps xmm4, xmm4
    movss xmm5, dword ptr [ebp - 0b8h]
    movss xmm0, dword ptr [ebp - 0c0h]
    movss xmm1, dword ptr [ebp - 0bch]
    subss xmm0, dword ptr [esi]
    subss xmm1, dword ptr [esi + 4]
    ucomiss xmm3, xmm4
    mov dword ptr [ebp - 0cch], eax
    lahf
    movaps xmm2, xmm5
    subss xmm2, dword ptr [esi + 8]
    mov byte ptr [ebp - 0a2h], 0
    test ah, 44h
    jnp short block_1b2
    movaps xmm3, xmm1
    mulss xmm3, xmm1
    movaps xmm6, xmm0
    mulss xmm6, xmm0
    addss xmm6, xmm3
    movaps xmm3, xmm2
    mulss xmm3, xmm3
    addss xmm6, xmm3
    xorps xmm3, xmm3
    movss xmm3, xmm6
    sqrtss xmm3, xmm3
    movaps xmmword ptr [ebp - 150h], xmm3
    movss xmm6, dword ptr [ebp - 150h]
    movss xmm3, dword ptr [ecx + 98h]
    comiss xmm6, xmm3
    ja short block_1f2
block_1b2:
    mov eax, dword ptr [edi + 60h]
    movss xmm6, dword ptr [edi + 54h]
    movss xmm3, dword ptr [eax + 3c8h]
    movss xmm7, dword ptr [eax + 3bch]
    addss xmm3, xmm6
    comiss xmm7, xmm3
    jbe short block_1d8
    movaps xmm3, xmm7
    jmp short block_1e4
block_1d8:
    movss xmm3, dword ptr [eax + 3c8h]
    addss xmm3, xmm6
block_1e4:
    movss xmm6, dword ptr [edi + 48h]
    ucomiss xmm6, xmm3
    lahf
    test ah, 44h
    jp short block_1f9
block_1f2:
    mov byte ptr [ebp - 0a2h], 1
block_1f9:
    movss xmm3, dword ptr [ebx + 0ch]
    mulss xmm0, xmm3
    mov eax, 0aaaaaaabh
    mul dword ptr [edi + 158h]
    xorps xmm6, xmm6
    movss xmm6, xmm0
    mov esi, dword ptr [edi + 0f8h]
    movaps xmm0, xmm6
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 1e0h], xmm0
    xorps xmm0, xmm0
    mulss xmm1, xmm3
    movss xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 1d0h], xmm0
    xorps xmm0, xmm0
    shr edx, 3
    mulss xmm2, xmm3
    movss xmm0, xmm2
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 1c0h], xmm0
    movss xmm0, dword ptr [ebp - 0c0h]
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 210h], xmm0
    movss xmm0, dword ptr [ebp - 0bch]
    shufps xmm0, xmm0, 0
    mov dword ptr [ebp - 0d8h], edx
    mov eax, 0aaaaaaabh
    mul dword ptr [edi + 160h]
    mov eax, dword ptr [edi + 30h]
    movaps xmmword ptr [ebp - 200h], xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm5
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 1f0h], xmm0
    movss xmm0, dword ptr [edi + 48h]
    shr edx, 3
    shufps xmm0, xmm0, 0
    movaps xmm7, xmm0
    movss xmm0, dword ptr [ecx + 94h]
    ucomiss xmm0, xmm4
    mov dword ptr [ebp - 0b4h], eax
    lahf
    mov dword ptr [ebp - 0ach], edx
    mov edx, dword ptr [edi + 100h]
    mov dword ptr [ebp - 0b0h], edx
    movaps xmmword ptr [ebp - 190h], xmm7
    test ah, 44h
    jnp near ptr block_5b7
    movsd xmm1, qword ptr [DoubleOne]
    cvtps2pd xmm0, xmm0
    divsd xmm1, xmm0
    mov byte ptr [ebp - 0a1h], 1
    cvtpd2ps xmm0, xmm1
    xorps xmm1, xmm1
    movss xmm1, xmm0
    movaps xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 1b0h], xmm0
block_315:
    movss xmm0, dword ptr [RangeBias]
    mov eax, dword ptr [edi + 178h]
    shufps xmm0, xmm0, 0
    rcpps xmm1, xmm0
    movaps xmm2, xmm1
    mulps xmm2, xmm1
    mulps xmm2, xmm0
    movaps xmm0, xmm1
    addps xmm0, xmm1
    movaps xmm1, xmmword ptr [FourTwos]
    subps xmm0, xmm2
    subps xmm0, xmm1
    movss xmm1, dword ptr [ecx + 7ch]
    mov ecx, dword ptr [edi + 118h]
    shr eax, 2
    comiss xmm1, dword ptr [FloatOne]
    movaps xmmword ptr [ebp - 150h], xmm0
    jb near ptr block_62d
    shl eax, 4
    mov dword ptr [ebp - 0c4h], eax
    mov eax, dword ptr [ebp - 0d8h]
    lea eax, [eax + eax*2]
    shl eax, 4
    mov dword ptr [ebp - 0c8h], eax
    mov eax, dword ptr [ebp - 0ach]
    xorps xmm0, xmm0
    lea eax, [eax + eax*2]
    movss xmm0, xmm3
    shl eax, 4
    shufps xmm0, xmm0, 0
    mov dword ptr [ebp - 0d4h], ecx
    movaps xmmword ptr [ebp - 100h], xmm0
    mov dword ptr [ebp - 0d8h], eax
block_3ad:
    cmp byte ptr [ebp - 0a1h], 0
    movaps xmm1, xmmword ptr [edi + 20h]
    subps xmm1, xmmword ptr [ecx]
    movaps xmm0, xmmword ptr [FourOnes]
    movaps xmm6, xmmword ptr [ebp - 1e0h]
    movaps xmm3, xmmword ptr [ebp - 1d0h]
    movaps xmm4, xmmword ptr [ebp - 1c0h]
    movaps xmm5, xmmword ptr [ebp - 100h]
    movaps xmm2, xmm0
    minps xmm1, xmm7
    divps xmm2, xmm7
    mulps xmm1, xmm2
    mulps xmm6, xmm1
    movaps xmmword ptr [ebp - 110h], xmm1
    movaps xmmword ptr [ebp - 40h], xmm6
    mulps xmm3, xmm1
    mulps xmm4, xmm1
    je near ptr block_48f
    movaps xmm2, xmmword ptr [esi + 10h]
    movaps xmm1, xmmword ptr [esi]
    movaps xmm7, xmmword ptr [esi + 20h]
    addps xmm1, xmm6
    subps xmm1, xmmword ptr [ebp - 210h]
    addps xmm2, xmm3
    subps xmm2, xmmword ptr [ebp - 200h]
    movaps xmm6, xmm2
    mulps xmm1, xmm1
    addps xmm7, xmm4
    subps xmm7, xmmword ptr [ebp - 1f0h]
    mulps xmm6, xmm6
    addps xmm6, xmm1
    movaps xmm2, xmm7
    movaps xmm7, xmmword ptr [ebp - 190h]
    mulps xmm2, xmm2
    addps xmm6, xmm2
    sqrtps xmm2, xmm6
    mulps xmm2, xmmword ptr [ebp - 1b0h]
    movaps xmm6, xmmword ptr [ebp - 40h]
    movaps xmm1, xmm0
    minps xmm1, xmm2
    movaps xmm2, xmm0
    subps xmm2, xmm1
    mulps xmm2, xmmword ptr [ebp - 150h]
    addps xmm2, xmm0
    divps xmm1, xmm2
    movaps xmm2, xmm0
    subps xmm2, xmm1
    mulps xmm1, xmm5
    subps xmm0, xmm1
    movaps xmm1, xmmword ptr [ebp - 110h]
    mulps xmm6, xmm2
    mulps xmm3, xmm2
    mulps xmm4, xmm2
    movaps xmm5, xmm0
block_48f:
    mov ecx, dword ptr [ebp - 0a8h]
    cmp byte ptr [ecx + 9ch], 0
    movaps xmm0, xmmword ptr [esi]
    je near ptr block_5c3
    movaps xmmword ptr [ebp - 140h], xmm0
    movaps xmm0, xmmword ptr [esi + 10h]
    movaps xmmword ptr [ebp - 130h], xmm0
    movaps xmm0, xmmword ptr [esi + 20h]
    movaps xmmword ptr [ebp - 120h], xmm0
    movaps xmm0, xmmword ptr [edx]
    movaps xmmword ptr [ebp - 180h], xmm0
    movaps xmm0, xmmword ptr [edx + 10h]
    movaps xmmword ptr [ebp - 170h], xmm0
    movaps xmm0, xmmword ptr [edx + 20h]
    lea edx, [ebp - 0a0h]
    mulps xmm5, xmm1
    push edx
    lea ecx, [ebp - 140h]
    movaps xmmword ptr [ebp - 110h], xmm5
    movaps xmmword ptr [ebp - 160h], xmm0

; Transform the current and previous position groups when rotation locking is enabled.
    call TransformFourVectors
    lea eax, [ebp - 0a0h]
    push eax
    lea ecx, [ebp - 180h]
    call TransformFourVectors
    mov eax, dword ptr [ebp - 0b0h]
    movaps xmm7, xmmword ptr [esi]
    movaps xmm0, xmmword ptr [ebp - 110h]
    movaps xmm1, xmmword ptr [ebp - 140h]
    movaps xmm2, xmmword ptr [ebp - 130h]
    subps xmm2, xmmword ptr [esi + 10h]
    movaps xmm3, xmmword ptr [ebp - 120h]
    subps xmm3, xmmword ptr [esi + 20h]
    movaps xmm4, xmmword ptr [ebp - 180h]
    subps xmm4, xmmword ptr [eax]
    movaps xmm5, xmmword ptr [ebp - 170h]
    subps xmm5, xmmword ptr [eax + 10h]
    movaps xmm6, xmmword ptr [ebp - 160h]
    subps xmm6, xmmword ptr [eax + 20h]
    subps xmm1, xmm7
    mulps xmm1, xmm0
    mulps xmm2, xmm0
    addps xmm2, xmmword ptr [esi + 10h]
    movaps xmmword ptr [esi + 10h], xmm2
    mulps xmm3, xmm0
    addps xmm3, xmmword ptr [esi + 20h]
    movaps xmmword ptr [esi + 20h], xmm3
    movaps xmmword ptr [ebp - 140h], xmm1
    addps xmm7, xmmword ptr [ebp - 140h]
    movaps xmmword ptr [esi], xmm7
    movaps xmm7, xmmword ptr [ebp - 190h]
    mulps xmm5, xmm0
    addps xmm5, xmmword ptr [eax + 10h]
    mulps xmm6, xmm0
    addps xmm6, xmmword ptr [eax + 20h]
    mulps xmm4, xmm0
    movaps xmm0, xmmword ptr [eax]
    addps xmm0, xmm4
    movaps xmmword ptr [eax], xmm0
    movaps xmmword ptr [eax + 10h], xmm5
    movaps xmmword ptr [eax + 20h], xmm6
    mov edx, eax
    jmp short block_5f8
block_5b7:
    mov byte ptr [ebp - 0a1h], 0
    jmp near ptr block_315
block_5c3:
    addps xmm0, xmm6
    movaps xmmword ptr [esi], xmm0
    movaps xmm0, xmm3
    addps xmm0, xmmword ptr [esi + 10h]
    movaps xmmword ptr [esi + 10h], xmm0
    movaps xmm0, xmm4
    addps xmm0, xmmword ptr [esi + 20h]
    movaps xmmword ptr [esi + 20h], xmm0
    movaps xmm0, xmmword ptr [edx]
    addps xmm3, xmmword ptr [edx + 10h]
    addps xmm4, xmmword ptr [edx + 20h]
    addps xmm0, xmm6
    movaps xmmword ptr [edx], xmm0
    movaps xmmword ptr [edx + 10h], xmm3
    movaps xmmword ptr [edx + 20h], xmm4
block_5f8:
    mov ecx, dword ptr [ebp - 0d4h]
    add ecx, dword ptr [ebp - 0c4h]
    add edx, dword ptr [ebp - 0d8h]
    add esi, dword ptr [ebp - 0c8h]
    dec dword ptr [ebp - 0b4h]
    mov dword ptr [ebp - 0d4h], ecx
    mov dword ptr [ebp - 0b0h], edx
    jne near ptr block_3ad
    jmp near ptr block_abb
block_62d:
    movaps xmm0, xmmword ptr [edi + 20h]
    mov edx, dword ptr [edi + 15ch]
    movaps xmmword ptr [ebp - 110h], xmm0
    mov dword ptr [ebp - 0f8h], ecx
    mov ecx, dword ptr [edi + 0fch]
    mov dword ptr [ebp - 0d4h], ecx
    mov ecx, dword ptr [ebp - 0a8h]
    movss xmm0, dword ptr [ecx + 80h]
    subss xmm0, xmm1
    xorps xmm2, xmm2
    movss xmm2, xmm0
    movaps xmm0, xmm2
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 240h], xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    movss xmm1, dword ptr [ecx + 88h]
    shufps xmm0, xmm0, 0
    shl eax, 4
    movaps xmmword ptr [ebp - 230h], xmm0
    movss xmm0, dword ptr [ecx + 8ch]
    subss xmm0, xmm1
    mov dword ptr [ebp - 0e0h], eax
    mov eax, dword ptr [ebp - 0d8h]
    lea eax, [eax + eax*2]
    xorps xmm2, xmm2
    movss xmm2, xmm0
    shl eax, 4
    movaps xmm0, xmm2
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 270h], xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    movss xmm1, dword ptr [ecx + 84h]
    mulss xmm1, dword ptr [FloatFour]
    mov dword ptr [ebp - 0c8h], eax
    mov eax, dword ptr [ebp - 0ach]
    cvttss2si edi, xmm1
    movss xmm1, dword ptr [ecx + 90h]
    mulss xmm1, dword ptr [FloatFour]
    shr edx, 2
    shl edx, 4
    lea eax, [eax + eax*2]
    cvttss2si ecx, xmm1
    movaps xmm1, xmmword ptr [FourOnes]
    shl eax, 4
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 290h], xmm0
    mov dword ptr [ebp - 0c4h], edi
    mov dword ptr [ebp - 0e8h], ecx
    mov dword ptr [ebp - 0e4h], edx
    mov dword ptr [ebp - 0d8h], eax
    jmp short block_747
    ALIGN 16
block_740:
    movaps xmm7, xmmword ptr [ebp - 190h]
block_747:
    mov edx, dword ptr [ebp - 0f8h]
    movaps xmm2, xmmword ptr [ebp - 110h]
    subps xmm2, xmmword ptr [edx]
    mov eax, dword ptr [ebp - 0d4h]
    mov ecx, dword ptr [ebp - 0cch]
    movaps xmm3, xmm1
    divps xmm3, xmm7
    movaps xmm0, xmm2
    minps xmm0, xmm7
    mulps xmm0, xmm3
    movaps xmm3, xmmword ptr [ebp - 1e0h]
    mulps xmm3, xmm0
    movaps xmmword ptr [ebp - 140h], xmm3
    movaps xmm3, xmmword ptr [ebp - 1d0h]
    mulps xmm3, xmm0
    movaps xmmword ptr [ebp - 1a0h], xmm0
    movaps xmmword ptr [ebp - 130h], xmm3
    movaps xmm3, xmmword ptr [ebp - 1c0h]
    mulps xmm3, xmm0
    rcpps xmm0, xmmword ptr [eax]
    mulps xmm0, xmm2
    minps xmm1, xmm0
    movaps xmm0, xmmword ptr [FourZeros]
    maxps xmm0, xmm1
    push ecx
    movaps xmmword ptr [ebp - 120h], xmm3
    movaps xmmword ptr [ebp - 220h], xmm0

; Evaluate the configured random start and end ranges for the lifetime lock.
    call RandomSimd
    mov edx, dword ptr [ebp - 0c4h]
    push edx
    lea eax, [ebp - 260h]
    push eax
    movaps xmmword ptr [ebp - 260h], xmm0
    call PowFixedPointSimd
    mov ecx, dword ptr [ebp - 0cch]
    mulps xmm0, xmmword ptr [ebp - 240h]
    addps xmm0, xmmword ptr [ebp - 230h]
    push ecx
    movaps xmmword ptr [ebp - 280h], xmm0
    call RandomSimd
    mov edx, dword ptr [ebp - 0e8h]
    push edx
    lea eax, [ebp - 250h]
    push eax
    movaps xmmword ptr [ebp - 250h], xmm0
    call PowFixedPointSimd
    movaps xmm1, xmmword ptr [FourOnes]
    mulps xmm0, xmmword ptr [ebp - 270h]
    movaps xmm4, xmmword ptr [FourZeros]
    add esp, 18h
    cmp byte ptr [ebp - 0a2h], 0
    movaps xmm5, xmm1
    jne short block_873
    addps xmm0, xmmword ptr [ebp - 290h]
    subps xmm0, xmmword ptr [ebp - 280h]
    movaps xmm2, xmmword ptr [ebp - 220h]
    subps xmm2, xmmword ptr [ebp - 280h]
    divps xmm2, xmm0
    movaps xmm0, xmm1
    minps xmm0, xmm2
    movaps xmm2, xmm4
    maxps xmm2, xmm0
    subps xmm5, xmm2
block_873:
    cmpltps xmm4, xmm5
    movmskps ecx, xmm4
    test ecx, ecx
    je near ptr block_a7f
    cmp byte ptr [ebp - 0a1h], 0
    movaps xmm7, xmmword ptr [ebp - 140h]
    movaps xmm3, xmmword ptr [ebp - 130h]
    movaps xmm4, xmmword ptr [ebp - 120h]
    mulps xmm7, xmm5
    movaps xmmword ptr [ebp - 140h], xmm7
    mulps xmm3, xmm5
    mulps xmm4, xmm5
    je near ptr block_934
    movaps xmm2, xmmword ptr [esi + 10h]
    movaps xmm0, xmmword ptr [esi]
    movaps xmm6, xmmword ptr [esi + 20h]
    addps xmm2, xmm3
    subps xmm2, xmmword ptr [ebp - 200h]
    addps xmm0, xmm7
    subps xmm0, xmmword ptr [ebp - 210h]
    movaps xmm7, xmm2
    mulps xmm0, xmm0
    addps xmm6, xmm4
    subps xmm6, xmmword ptr [ebp - 1f0h]
    mulps xmm7, xmm7
    addps xmm7, xmm0
    movaps xmm2, xmm6
    mulps xmm2, xmm2
    addps xmm7, xmm2
    sqrtps xmm2, xmm7
    mulps xmm2, xmmword ptr [ebp - 1b0h]
    movaps xmm7, xmmword ptr [ebp - 140h]
    movaps xmm0, xmm1
    minps xmm0, xmm2
    movaps xmm2, xmm1
    subps xmm2, xmm0
    mulps xmm2, xmmword ptr [ebp - 150h]
    addps xmm2, xmm1
    divps xmm0, xmm2
    movaps xmm2, xmm1
    subps xmm2, xmm0
    mulps xmm0, xmm5
    subps xmm1, xmm0
    mulps xmm7, xmm2
    mulps xmm3, xmm2
    mulps xmm4, xmm2
    movaps xmm5, xmm1
block_934:
    mov edx, dword ptr [ebp - 0a8h]
    cmp byte ptr [edx + 9ch], 0
    mov edi, dword ptr [ebp - 0b0h]
    je near ptr block_a38
    movaps xmm0, xmmword ptr [esi]
    mulps xmm5, xmmword ptr [ebp - 1a0h]
    movaps xmmword ptr [ebp - 180h], xmm0
    movaps xmm0, xmmword ptr [esi + 10h]
    movaps xmmword ptr [ebp - 170h], xmm0
    movaps xmm0, xmmword ptr [esi + 20h]
    movaps xmmword ptr [ebp - 160h], xmm0
    movaps xmm0, xmmword ptr [edi]
    movaps xmmword ptr [ebp - 40h], xmm0
    movaps xmm0, xmmword ptr [edi + 10h]
    lea eax, [ebp - 0a0h]
    movaps xmmword ptr [ebp - 30h], xmm0
    movaps xmm0, xmmword ptr [edi + 20h]
    push eax
    lea ecx, [ebp - 180h]
    movaps xmmword ptr [ebp - 1a0h], xmm5
    movaps xmmword ptr [ebp - 20h], xmm0
    call TransformFourVectors
    lea ecx, [ebp - 0a0h]
    push ecx
    lea ecx, [ebp - 40h]
    call TransformFourVectors
    movaps xmm6, xmmword ptr [ebp - 1a0h]
    movaps xmm0, xmmword ptr [ebp - 180h]
    subps xmm0, xmmword ptr [esi]
    movaps xmm1, xmmword ptr [ebp - 170h]
    subps xmm1, xmmword ptr [esi + 10h]
    movaps xmm2, xmmword ptr [ebp - 160h]
    subps xmm2, xmmword ptr [esi + 20h]
    movaps xmm3, xmmword ptr [ebp - 40h]
    subps xmm3, xmmword ptr [edi]
    movaps xmm4, xmmword ptr [ebp - 30h]
    subps xmm4, xmmword ptr [edi + 10h]
    movaps xmm5, xmmword ptr [ebp - 20h]
    subps xmm5, xmmword ptr [edi + 20h]
    mulps xmm1, xmm6
    addps xmm1, xmmword ptr [esi + 10h]
    movaps xmmword ptr [esi + 10h], xmm1
    mulps xmm0, xmm6
    addps xmm0, xmmword ptr [esi]
    movaps xmmword ptr [esi], xmm0
    mulps xmm2, xmm6
    addps xmm2, xmmword ptr [esi + 20h]
    movaps xmmword ptr [esi + 20h], xmm2
    mulps xmm3, xmm6
    addps xmm3, xmmword ptr [edi]
    mulps xmm4, xmm6
    addps xmm4, xmmword ptr [edi + 10h]
    mulps xmm5, xmm6
    addps xmm5, xmmword ptr [edi + 20h]
    movaps xmmword ptr [edi], xmm3
    movaps xmmword ptr [edi + 10h], xmm4
    movaps xmmword ptr [edi + 20h], xmm5
    movaps xmm1, xmmword ptr [FourOnes]
    jmp short block_a85
block_a38:
    mov eax, dword ptr [ebp - 0b0h]
    movaps xmm0, xmm7
    addps xmm0, xmmword ptr [esi]
    movaps xmmword ptr [esi], xmm0
    movaps xmm0, xmm3
    addps xmm0, xmmword ptr [esi + 10h]
    movaps xmmword ptr [esi + 10h], xmm0
    movaps xmm0, xmm4
    addps xmm0, xmmword ptr [esi + 20h]
    movaps xmmword ptr [esi + 20h], xmm0
    movaps xmm0, xmmword ptr [eax]
    addps xmm3, xmmword ptr [eax + 10h]
    addps xmm4, xmmword ptr [eax + 20h]
    addps xmm0, xmm7
    movaps xmmword ptr [eax], xmm0
    movaps xmmword ptr [eax + 10h], xmm3
    movaps xmmword ptr [eax + 20h], xmm4
    movaps xmm1, xmmword ptr [FourOnes]
    jmp short block_a85
block_a7f:
    mov edi, dword ptr [ebp - 0b0h]
block_a85:
    mov edx, dword ptr [ebp - 0e0h]
    mov eax, dword ptr [ebp - 0e4h]
    add edi, dword ptr [ebp - 0d8h]
    add dword ptr [ebp - 0f8h], edx
    add dword ptr [ebp - 0d4h], eax
    add esi, dword ptr [ebp - 0c8h]
    dec dword ptr [ebp - 0b4h]
    mov dword ptr [ebp - 0b0h], edi
    jne near ptr block_740
block_abb:
    mov eax, dword ptr [ebp - 0ech]
    movss xmm0, dword ptr [ebp - 0c0h]
    mov ecx, dword ptr [ebp - 0cch]
    movss dword ptr [eax], xmm0
    movss xmm0, dword ptr [ebp - 0bch]
    movss dword ptr [eax + 4], xmm0
    movss xmm0, dword ptr [ebp - 0b8h]
    movss dword ptr [eax + 8], xmm0
    movq xmm0, qword ptr [ebp - 70h]
    movq qword ptr [eax + 0ch], xmm0
    movq xmm0, qword ptr [ebp - 68h]
    movq qword ptr [eax + 14h], xmm0
    movq xmm0, qword ptr [ebp - 60h]
    movq qword ptr [eax + 1ch], xmm0
    movq xmm0, qword ptr [ebp - 58h]
    movq qword ptr [eax + 24h], xmm0
    movq xmm0, qword ptr [ebp - 50h]
    movq qword ptr [eax + 2ch], xmm0
    movq xmm0, qword ptr [ebp - 48h]
    push ecx
    movq qword ptr [eax + 34h], xmm0

; Release the random context after saving the control-point state.
    call ReleaseSimdRandomContext
    mov ecx, dword ptr [ebp - 4]
    add esp, 4
    pop edi
    xor ecx, ebp
    pop esi
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 0ch
_IfmPositionLockOperate ENDP
END
