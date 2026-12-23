.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN CheckSecurityCookie:NEAR
EXTERN SecurityCookie:DWORD
EXTERN ParticleSystemManager:DWORD

.const
PUBLIC FloatOne
FloatOne REAL4 1.0
PUBLIC DoubleOnePercent
DoubleOnePercent REAL8 0.01
PUBLIC Double300
Double300 REAL8 300.0
PUBLIC DoubleFive
DoubleFive REAL8 5.0
    ALIGN 16
PUBLIC FourZeros
FourZeros REAL4 4 DUP (0.0)
    ALIGN 16
PUBLIC FourOnes
FourOnes REAL4 4 DUP (1.0)
    ALIGN 16
PUBLIC FourTwos
FourTwos REAL4 4 DUP (2.0)
    ALIGN 16
PUBLIC MaxFloatLanes
MaxFloatLanes DWORD 4 DUP (7f7fffffh)

.code
PUBLIC _IfmWorldIntersectTNew

_IfmWorldIntersectTNew PROC

; Initialize the four-lane intersection fractions and normals.
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 178h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebx + 10h]
    movaps xmm0, xmmword ptr [FourZeros]
    movaps xmmword ptr [eax], xmm0
    movaps xmm0, xmmword ptr [FourZeros]
    movaps xmmword ptr [eax + 10h], xmm0
    movaps xmm0, xmmword ptr [FourZeros]
    push esi
    movaps xmmword ptr [eax + 20h], xmm0
    movaps xmm0, xmmword ptr [FourZeros]
    push edi
    mov edi, dword ptr [ebx + 18h]
    movaps xmmword ptr [eax + 30h], xmm0
    movaps xmm0, xmmword ptr [FourZeros]
    mov dword ptr [ebp - 0c0h], edx
    mov dword ptr [ebp - 0d0h], ecx
    mov dword ptr [ebp - 0c8h], eax
    mov dword ptr [ebp - 0b4h], edi
    movaps xmmword ptr [eax + 40h], xmm0
    test edi, edi
    je near ptr restore_stack_frame
    cmp dword ptr [ebx + 14h], 3
    movaps xmm0, xmmword ptr [FourTwos]
    movaps xmmword ptr [eax], xmm0
    jne near ptr complete_intersection
    movaps xmm0, xmmword ptr [FourTwos]
    movaps xmmword ptr [eax], xmm0
    mov edi, dword ptr [edi + 1ec0h]
    movaps xmm1, xmmword ptr [MaxFloatLanes]
    movaps xmm4, xmmword ptr [FourZeros]
    xor esi, esi
    movaps xmmword ptr [ebp - 0e0h], xmm1
    mov dword ptr [ebp - 0b8h], edi
    test edi, edi
    jle near ptr block_3bb
    mov eax, dword ptr [ebp - 0b4h]
    add eax, 7d0h

; Track the closest cached plane to each particle path.
scan_active_planes:
    mov edi, dword ptr [ebp - 0b4h]
    cmp byte ptr [edi + esi*1 + 1ed8h], 0
    je near ptr next_active_plane
    movaps xmm6, xmmword ptr [eax - 7d0h]
    movaps xmm3, xmmword ptr [eax - 7c0h]
    movaps xmm2, xmmword ptr [eax - 10h]
    movaps xmm0, xmmword ptr [ecx]
    movaps xmm7, xmmword ptr [eax]
    movaps xmm1, xmmword ptr [ecx + 10h]
    movaps xmm5, xmmword ptr [eax - 20h]
    movaps xmm4, xmmword ptr [ecx + 20h]
    subps xmm0, xmm6
    movaps xmmword ptr [ebp - 160h], xmm0
    movaps xmm0, xmmword ptr [eax - 7b0h]
    subps xmm4, xmm0
    subps xmm1, xmm3
    movaps xmmword ptr [ebp - 150h], xmm1
    movaps xmmword ptr [ebp - 0f0h], xmm2
    subps xmm2, xmm3
    movaps xmm3, xmm7
    subps xmm3, xmm0
    movaps xmmword ptr [ebp - 140h], xmm4
    movaps xmm0, xmm2
    mulps xmm0, xmm2
    movaps xmmword ptr [ebp - 170h], xmm7
    movaps xmm7, xmmword ptr [ebp - 150h]
    mulps xmm7, xmm2
    movaps xmm1, xmm5
    subps xmm1, xmm6
    movaps xmm4, xmm1
    mulps xmm4, xmm1
    addps xmm4, xmm0
    movaps xmm0, xmm3
    mulps xmm0, xmm3
    addps xmm4, xmm0
    movaps xmm0, xmmword ptr [ebp - 160h]
    mulps xmm0, xmm1
    addps xmm0, xmm7
    movaps xmm7, xmmword ptr [ebp - 140h]
    mulps xmm7, xmm3
    addps xmm0, xmm7
    rcpps xmm6, xmm4
    movaps xmm7, xmm6
    mulps xmm7, xmm6
    mulps xmm7, xmm4
    movaps xmm4, xmmword ptr [eax - 7c0h]
    addps xmm6, xmm6
    subps xmm6, xmm7
    movaps xmm7, xmmword ptr [edx]
    mulps xmm0, xmm6
    minps xmm0, xmmword ptr [FourOnes]
    maxps xmm0, xmmword ptr [FourZeros]
    mulps xmm2, xmm0
    subps xmm2, xmmword ptr [ebp - 150h]
    mulps xmm1, xmm0
    subps xmm1, xmmword ptr [ebp - 160h]
    mulps xmm3, xmm0
    subps xmm3, xmmword ptr [ebp - 140h]
    movaps xmm0, xmmword ptr [eax - 7b0h]
    movaps xmmword ptr [ebp - 120h], xmm2
    movaps xmm2, xmmword ptr [edx + 20h]
    subps xmm2, xmm0
    movaps xmm6, xmm1
    movaps xmm1, xmmword ptr [edx + 10h]
    movaps xmmword ptr [ebp - 130h], xmm3
    movaps xmm3, xmmword ptr [eax - 7d0h]
    subps xmm1, xmm4
    subps xmm7, xmm3
    subps xmm5, xmm3
    movaps xmm3, xmmword ptr [ebp - 170h]
    movaps xmmword ptr [ebp - 90h], xmm2
    movaps xmm2, xmmword ptr [ebp - 0f0h]
    subps xmm2, xmm4
    subps xmm3, xmm0
    movaps xmmword ptr [ebp - 0a0h], xmm1
    movaps xmm1, xmm5
    movaps xmm4, xmm1
    movaps xmm0, xmm2
    mulps xmm0, xmm2
    mulps xmm4, xmm1
    addps xmm4, xmm0
    movaps xmm0, xmm3
    movaps xmmword ptr [ebp - 0b0h], xmm7
    mulps xmm0, xmm3
    addps xmm4, xmm0
    movaps xmm0, xmm7
    movaps xmm7, xmmword ptr [ebp - 0a0h]
    mulps xmm7, xmm2
    mulps xmm0, xmm1
    addps xmm0, xmm7
    movaps xmm7, xmmword ptr [ebp - 90h]
    mulps xmm7, xmm3
    addps xmm0, xmm7
    rcpps xmm5, xmm4
    movaps xmm7, xmm5
    mulps xmm7, xmm5
    addps xmm5, xmm5
    mulps xmm7, xmm4
    movaps xmm4, xmmword ptr [FourZeros]
    subps xmm5, xmm7
    mulps xmm0, xmm5
    minps xmm0, xmmword ptr [FourOnes]
    maxps xmm0, xmm4
    mulps xmm2, xmm0
    subps xmm2, xmmword ptr [ebp - 0a0h]
    mulps xmm3, xmm0
    subps xmm3, xmmword ptr [ebp - 90h]
    mulps xmm1, xmm0
    subps xmm1, xmmword ptr [ebp - 0b0h]
    mulps xmm2, xmm2
    movaps xmm0, xmm1
    movaps xmm1, xmm3
    movaps xmm3, xmmword ptr [ebp - 130h]
    mulps xmm3, xmm3
    movaps xmmword ptr [ebp - 130h], xmm3
    movaps xmm3, xmmword ptr [ebp - 120h]
    movaps xmm5, xmmword ptr [ebp - 130h]
    mulps xmm3, xmm3
    addps xmm5, xmm3
    mulps xmm1, xmm1
    addps xmm1, xmm2
    movaps xmm2, xmmword ptr [ebp - 0e0h]
    movaps xmm3, xmm2
    mulps xmm0, xmm0
    addps xmm1, xmm0
    mulps xmm6, xmm6
    addps xmm5, xmm6
    maxps xmm1, xmm5
    movaps xmm0, xmm1
    cmpleps xmm0, xmm2
    andps xmm1, xmm2
    movaps xmm2, xmmword ptr [eax + 790h]
    andnps xmm3, xmm0
    andps xmm2, xmm0
    orps xmm1, xmm3
    movaps xmm3, xmm0
    andnps xmm3, xmmword ptr [ebp - 70h]
    orps xmm2, xmm3
    movaps xmmword ptr [ebp - 70h], xmm2
    movaps xmm2, xmmword ptr [eax + 7a0h]
    andps xmm2, xmm0
    movaps xmm3, xmm0
    andnps xmm3, xmmword ptr [ebp - 60h]
    orps xmm2, xmm3
    movaps xmmword ptr [ebp - 60h], xmm2
    movaps xmm2, xmmword ptr [eax + 7b0h]
    andps xmm2, xmm0
    movaps xmm3, xmm0
    andnps xmm3, xmmword ptr [ebp - 50h]
    orps xmm2, xmm3
    movaps xmmword ptr [ebp - 50h], xmm2
    movaps xmm2, xmmword ptr [eax + 0f40h]
    andps xmm2, xmm0
    movaps xmm3, xmm0
    andnps xmm3, xmmword ptr [ebp - 40h]
    orps xmm2, xmm3
    movaps xmmword ptr [ebp - 40h], xmm2
    movaps xmm2, xmmword ptr [eax + 0f50h]
    andps xmm2, xmm0
    movaps xmm3, xmm0
    andnps xmm3, xmmword ptr [ebp - 30h]
    orps xmm2, xmm3
    movaps xmmword ptr [ebp - 30h], xmm2
    movaps xmm2, xmmword ptr [eax + 0f60h]
    movaps xmmword ptr [ebp - 0e0h], xmm1
    andps xmm2, xmm0
    andnps xmm0, xmmword ptr [ebp - 20h]
    orps xmm2, xmm0
    movaps xmmword ptr [ebp - 20h], xmm2
next_active_plane:
    inc esi
    add eax, 30h
    cmp esi, dword ptr [ebp - 0b8h]
    jl near ptr scan_active_planes
    mov eax, dword ptr [ebp - 0c8h]
block_3bb:
    movss xmm2, dword ptr [ebx + 20h]
    mov esi, dword ptr [ebx + 1ch]
    xorps xmm0, xmm0
    movss xmm0, xmm2
    shufps xmm0, xmm0, 0
    cmpltps xmm0, xmm1
    movaps xmm1, xmmword ptr [esi]
    andps xmm0, xmm1
    movmskps esi, xmm0
    mov dword ptr [ebp - 0f8h], esi
    test esi, esi
    je near ptr block_68c
    mov eax, ecx
    sub eax, edx
    mov dword ptr [ebp - 100h], eax
    lea eax, [ebp - 70h]
    sub eax, edx
    mov dword ptr [ebp - 104h], eax
    lea eax, [ebp - 40h]
    sub eax, edx
    mov dword ptr [ebp - 0cch], eax
    lea eax, [ebp - 70h]
    sub eax, ecx
    mov dword ptr [ebp - 0f4h], eax
    lea eax, [ebp - 60h]
    sub eax, ecx
    mov dword ptr [ebp - 0fch], eax
    lea eax, [ebp - 40h]
    sub eax, ecx
    mov dword ptr [ebp - 0c4h], eax
    lea eax, [ebp - 30h]
    sub eax, ecx
    mov dword ptr [ebp - 0b4h], 1
    mov esi, ecx
    lea edi, [edx + 20h]
    mov dword ptr [ebp - 0bch], eax
    mov dword ptr [ebp - 0b8h], 4
block_44e:
    mov eax, dword ptr [ebp - 0f8h]
    test dword ptr [ebp - 0b4h], eax
    je near ptr block_65f
    movss xmm4, dword ptr [edi - 20h]
    movss xmm5, dword ptr [edi - 10h]
    movss xmm0, dword ptr [esi]
    movss xmm1, dword ptr [esi + 10h]
    mov ecx, dword ptr [ebp - 100h]
    movss xmm6, dword ptr [edi]
    movss xmm2, dword ptr [ecx + edi*1]
    subss xmm0, xmm4
    subss xmm1, xmm5
    movaps xmm3, xmm0
    mulss xmm3, xmm0
    movaps xmm7, xmm1
    mulss xmm7, xmm1
    addss xmm3, xmm7
    subss xmm2, xmm6
    movaps xmm7, xmm2
    mulss xmm7, xmm2
    addss xmm3, xmm7
    xorps xmm7, xmm7
    movss dword ptr [ebp - 0dch], xmm4
    movss dword ptr [ebp - 0d8h], xmm5
    movss dword ptr [ebp - 0d4h], xmm6
    movss xmm7, xmm3
    sqrtss xmm7, xmm7
    movaps xmmword ptr [ebp - 120h], xmm7
    movss xmm3, dword ptr [ebp - 120h]
    xorps xmm7, xmm7
    cvtps2pd xmm7, xmm3
    addsd xmm7, qword ptr [DoubleOnePercent]
    movsd xmm3, qword ptr [Double300]
    divsd xmm3, xmm7
    movsd xmm7, qword ptr [DoubleFive]
    comisd xmm7, xmm3
    jbe short trace_particle_lane
    movapd xmm3, xmm7

; Trace an out-of-range lane through the particle query interface.
trace_particle_lane:
    mov edx, dword ptr [ParticleSystemManager]
    cvtpd2ps xmm3, xmm3
    push 1
    mulss xmm0, xmm3
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    addss xmm0, xmm4
    movss dword ptr [ebp - 0ech], xmm0
    addss xmm1, xmm5
    movss dword ptr [ebp - 0e8h], xmm1
    addss xmm2, xmm6
    movss dword ptr [ebp - 0e4h], xmm2
    mov ecx, dword ptr [edx + 13ch]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 2ch]
    lea edx, [ebp - 0b0h]
    push edx
    mov edx, dword ptr [ebx + 8]
    push edx
    mov edx, dword ptr [ebx + 0ch]
    push 0
    push edx
    lea edx, [ebp - 0ech]
    push edx
    lea edx, [ebp - 0dch]
    push edx
    call eax
    movss xmm0, dword ptr [ebp - 84h]
    movss xmm1, dword ptr [FloatOne]
    comiss xmm1, xmm0
    jbe near ptr clear_missed_lane_normal
    movss xmm2, dword ptr [ebp - 0ech]
    subss xmm2, dword ptr [ebp - 0dch]
    mov ecx, dword ptr [ebp - 0f4h]
    mov edx, dword ptr [ebp - 0fch]
    movss xmm1, dword ptr [ebp - 0d4h]
    mov eax, dword ptr [ebp - 104h]
    mulss xmm2, xmm0
    addss xmm2, dword ptr [ebp - 0dch]
    movss dword ptr [ecx + esi*1], xmm2
    movss xmm2, dword ptr [ebp - 0e8h]
    subss xmm2, dword ptr [ebp - 0d8h]
    mov ecx, dword ptr [ebp - 0c4h]
    mulss xmm2, xmm0
    addss xmm2, dword ptr [ebp - 0d8h]
    movss dword ptr [edx + esi*1], xmm2
    movss xmm2, dword ptr [ebp - 0e4h]
    mov edx, dword ptr [ebp - 0bch]
    subss xmm2, xmm1
    mulss xmm2, xmm0
    movss xmm0, dword ptr [ebp - 98h]
    movss dword ptr [ecx + esi*1], xmm0
    movss xmm0, dword ptr [ebp - 94h]
    addss xmm2, xmm1
    movss dword ptr [edx + esi*1], xmm0
    movss xmm0, dword ptr [ebp - 90h]
    movss dword ptr [eax + edi*1], xmm2
    jmp short measure_plane_crossings
clear_missed_lane_normal:
    xorps xmm0, xmm0
    mov ecx, dword ptr [ebp - 0c4h]
    mov edx, dword ptr [ebp - 0bch]
    movss dword ptr [ecx + esi*1], xmm0
    movss dword ptr [edx + esi*1], xmm0

; Compute signed distances and update the matched crossing lanes.
measure_plane_crossings:
    mov eax, dword ptr [ebp - 0cch]
    mov edx, dword ptr [ebp - 0c0h]
    mov ecx, dword ptr [ebp - 0d0h]
    movss dword ptr [eax + edi*1], xmm0
block_65f:
    mov eax, dword ptr [ebp - 0b4h]
    add esi, 4
    add edi, 4
    rol eax, 1
    dec dword ptr [ebp - 0b8h]
    mov dword ptr [ebp - 0b4h], eax
    jne near ptr block_44e
    movaps xmm4, xmmword ptr [FourZeros]
    mov eax, dword ptr [ebp - 0c8h]
block_68c:
    movaps xmm2, xmmword ptr [edx]
    movaps xmm0, xmmword ptr [edx + 10h]
    subps xmm0, xmmword ptr [ebp - 60h]
    mulps xmm0, xmmword ptr [ebp - 30h]
    subps xmm2, xmmword ptr [ebp - 70h]
    movaps xmm3, xmmword ptr [edx + 20h]
    subps xmm3, xmmword ptr [ebp - 50h]
    mulps xmm2, xmmword ptr [ebp - 40h]
    movaps xmm7, xmmword ptr [ebp - 20h]
    movaps xmm5, xmmword ptr [ecx]
    movaps xmm1, xmmword ptr [ecx + 10h]
    subps xmm5, xmmword ptr [ebp - 70h]
    subps xmm1, xmmword ptr [ebp - 60h]
    movaps xmm6, xmmword ptr [ecx + 20h]
    mulps xmm5, xmmword ptr [ebp - 40h]
    subps xmm6, xmmword ptr [ebp - 50h]
    mov ecx, dword ptr [ebx + 1ch]
    addps xmm2, xmm0
    mulps xmm3, xmm7
    addps xmm2, xmm3
    movaps xmm3, xmmword ptr [ebp - 30h]
    mulps xmm1, xmm3
    addps xmm1, xmm5
    mulps xmm6, xmm7
    addps xmm1, xmm6
    movaps xmm0, xmm1
    cmpltps xmm0, xmm4
    movaps xmm5, xmm4
    cmpleps xmm5, xmm2
    andps xmm0, xmm5
    andps xmm0, xmmword ptr [ecx]
    movmskps edx, xmm0
    test edx, edx
    je short block_777
    movaps xmm5, xmm2
    subps xmm5, xmm1
    divps xmm2, xmm5
    movaps xmm5, xmmword ptr [eax]
    movaps xmm1, xmm2
    cmpltps xmm1, xmm5
    andps xmm1, xmm0
    movmskps ecx, xmm1
    test ecx, ecx
    je short block_777
    andps xmm2, xmm1
    movaps xmm0, xmm1
    andnps xmm0, xmm5
    orps xmm0, xmm2
    movaps xmm2, xmmword ptr [eax + 20h]
    movaps xmmword ptr [eax], xmm0
    movaps xmm0, xmm1
    andnps xmm0, xmm2
    movaps xmm2, xmm1
    andps xmm2, xmmword ptr [ebp - 40h]
    orps xmm0, xmm2
    movaps xmm2, xmmword ptr [eax + 30h]
    movaps xmmword ptr [eax + 20h], xmm0
    movaps xmm0, xmm1
    andnps xmm0, xmm2
    movaps xmm2, xmm1
    andps xmm2, xmm3
    orps xmm0, xmm2
    movaps xmm2, xmmword ptr [eax + 40h]
    movaps xmmword ptr [eax + 30h], xmm0
    movaps xmm0, xmm1
    andnps xmm0, xmm2
    andps xmm1, xmm7
    orps xmm0, xmm1
    movaps xmmword ptr [eax + 40h], xmm0

; Finish the leftover time fractions for the four lanes.
complete_intersection:
    movaps xmm4, xmmword ptr [FourZeros]
block_777:
    movaps xmm0, xmmword ptr [FourOnes]
    subps xmm0, xmmword ptr [eax]
    maxps xmm4, xmm0
    movaps xmmword ptr [eax + 10h], xmm4
restore_stack_frame:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret
_IfmWorldIntersectTNew ENDP
END
