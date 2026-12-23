.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN AllocateCollisionContext:NEAR
EXTERN NormalizeVelocity:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN SecurityCookie:DWORD
EXTERN InvalidPoint:DWORD
EXTERN ParticleSystemManager:DWORD

.const
PUBLIC FloatOne
FloatOne REAL4 1.0
PUBLIC NegativeOne
NegativeOne REAL4 -1.0
PUBLIC DirectionEpsilon
DirectionEpsilon DWORD 34000000h
    ALIGN 16
PUBLIC MaxFloatLanes
MaxFloatLanes DWORD 4 DUP (7f7fffffh)
PUBLIC FloatZero
FloatZero REAL4 0.0

.code
PUBLIC _IfmInitializeLifespanFromVelocity

_IfmInitializeLifespanFromVelocity PROC

; Initialize the particle lifetime estimates and reuse the world collision context.
    push ebx
    mov ebx, esp
    sub esp, 8
    and esp, 0fffffff0h
    add esp, 4
    push ebp
    mov ebp, dword ptr [ebx + 4]
    mov dword ptr [esp + 4], ebp
    mov ebp, esp
    sub esp, 1a8h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebx + 8]
    push esi
    mov dword ptr [ebp - 90h], ecx
    mov ecx, dword ptr [eax + 0a0h]
    push edi
    mov edi, dword ptr [ebx + 0ch]
    mov dword ptr [ebp - 7ch], eax
    mov dword ptr [ebp - 98h], edi
    lea esi, [ecx + 98h]
    test ecx, ecx
    jne short block_053
    lea esi, [eax + 98h]
block_053:
    cmp dword ptr [esi], 0
    jne short block_07f
    push 1f10h

; Allocate collision-context storage on the first update that needs it.
    call AllocateCollisionContext
    mov dword ptr [esi], eax
    add esp, 4
    xor ecx, ecx
    mov dword ptr [eax + 1ec0h], ecx
    mov eax, dword ptr [esi]
    mov dword ptr [eax + 1ec0h], ecx
    mov edx, dword ptr [esi]
    mov dword ptr [edx + 1ec4h], ecx
block_07f:
    cmp dword ptr [ebx + 10h], 0
    mov eax, dword ptr [ebp - 90h]
    movss xmm0, dword ptr [eax + 84h]
    mulss xmm0, xmm0
    movss dword ptr [ebp - 0c8h], xmm0
    movss xmm0, dword ptr [eax + 80h]
    movaps xmm2, xmm0
    subss xmm2, dword ptr [eax + 7ch]
    mov esi, dword ptr [esi]
    movss dword ptr [ebp - 94h], xmm2
    addss xmm2, dword ptr [DirectionEpsilon]
    divss xmm0, xmm2
    movss xmm2, dword ptr [eax + 78h]
    movss dword ptr [ebp - 0c4h], xmm0
    movss xmm0, dword ptr [eax + 70h]
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 130h], xmm0
    movss xmm0, dword ptr [eax + 74h]
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 120h], xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm2
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 110h], xmm0
    movss xmm0, dword ptr [eax + 7ch]
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 140h], xmm0
    je near ptr block_7ab
block_118:
    mov eax, edi
    cdq
    and edx, 3
    add eax, edx
    mov edx, dword ptr [ebp - 7ch]
    mov ecx, edi
    mov edi, dword ptr [edx + 158h]
    mov edx, dword ptr [edx + 0f8h]
    sar eax, 2
    imul edi, eax
    and ecx, 3
    add edi, ecx
    lea edx, [edx + edi*4]
    mov dword ptr [ebp - 0c0h], edx
    mov edx, dword ptr [ebp - 7ch]
    mov edi, dword ptr [edx + 160h]
    mov edx, dword ptr [edx + 100h]
    imul edi, eax
    xorps xmm5, xmm5
    dec dword ptr [ebx + 10h]
    add edi, ecx
    lea edx, [edx + edi*4]
    mov edi, dword ptr [ebp - 7ch]
    mov edi, dword ptr [edi + 15ch]
    imul edi, eax
    add edi, ecx
    mov ecx, dword ptr [ebp - 7ch]
    mov eax, dword ptr [ecx + 0fch]
    movss xmm0, dword ptr [eax + edi*4]
    comiss xmm0, xmm5
    lea eax, [eax + edi*4]
    mov dword ptr [ebp - 8ch], eax
    jb near ptr block_794
    mov eax, dword ptr [ebp - 0c0h]
    movss xmm0, dword ptr [eax + 10h]
    movss xmm4, dword ptr [eax]
    movss xmm1, dword ptr [eax + 20h]
    movss xmm2, dword ptr [FloatOne]
    divss xmm2, dword ptr [ecx + 4ch]
    movss dword ptr [ebp - 0b8h], xmm0
    subss xmm0, dword ptr [edx + 10h]
    mulss xmm0, xmm2
    movss dword ptr [ebp - 0b4h], xmm1
    subss xmm1, dword ptr [edx + 20h]
    movss dword ptr [ebp - 0ach], xmm0
    movss dword ptr [ebp - 0bch], xmm4
    subss xmm4, dword ptr [edx]
    mulss xmm0, xmm0
    movaps xmm3, xmm2
    mulss xmm3, xmm4
    movss dword ptr [ebp - 0b0h], xmm3
    mulss xmm1, xmm2
    movss dword ptr [ebp - 0a8h], xmm1
    mulss xmm3, xmm3
    addss xmm3, xmm0
    xorps xmm0, xmm0
    mulss xmm1, xmm1
    addss xmm3, xmm1
    movss xmm0, xmm3
    sqrtss xmm0, xmm0
    movaps xmmword ptr [ebp - 100h], xmm0
    movss xmm0, dword ptr [ebp - 100h]
    ucomiss xmm0, xmm5
    lahf
    test ah, 44h
    jnp near ptr block_794
    lea ecx, [ebp - 0b0h]
    push ecx

; Normalize a velocity direction before computing its collision lifetime.
    call NormalizeVelocity
    fstp st
    mov edi, dword ptr [ebp - 90h]
    movss xmm3, dword ptr [edi + 7ch]
    movss xmm5, dword ptr [ebp - 0ach]
    movss xmm4, dword ptr [ebp - 0b0h]
    movss xmm2, dword ptr [ebp - 0a8h]
    movaps xmm0, xmm3
    mulss xmm0, xmm4
    addss xmm0, dword ptr [ebp - 0bch]
    movss dword ptr [ebp - 88h], xmm0
    movaps xmm1, xmm5
    mulss xmm1, xmm3
    addss xmm1, dword ptr [ebp - 0b8h]
    mulss xmm2, xmm3
    movss xmm3, dword ptr [ebp - 94h]
    addss xmm2, dword ptr [ebp - 0b4h]
    mulss xmm4, xmm3
    addss xmm4, xmm0
    xorps xmm6, xmm6
    movss xmm6, xmm0
    movaps xmm0, xmm6
    shufps xmm0, xmm0, 0
    movaps xmm7, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 190h], xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm2
    shufps xmm0, xmm0, 0
    movaps xmm6, xmm0
    xorps xmm0, xmm0
    movss xmm0, xmm4
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 170h], xmm0
    xorps xmm0, xmm0
    mulss xmm5, xmm3
    mulss xmm3, dword ptr [ebp - 0a8h]
    addss xmm5, xmm1
    movss xmm0, xmm5
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [ebp - 160h], xmm0
    addss xmm3, xmm2
    xorps xmm0, xmm0
    xor ecx, ecx
    add esp, 4
    movss dword ptr [ebp - 84h], xmm1
    movaps xmm1, xmmword ptr [MaxFloatLanes]
    movss xmm0, xmm3
    shufps xmm0, xmm0, 0
    movss dword ptr [ebp - 80h], xmm2
    movss dword ptr [ebp - 0a4h], xmm4
    movss dword ptr [ebp - 0a0h], xmm5
    movss dword ptr [ebp - 9ch], xmm3
    movaps xmmword ptr [ebp - 150h], xmm0
    movaps xmmword ptr [ebp - 0f0h], xmm1
    cmp dword ptr [esi + 1ec0h], ecx
    jle near ptr block_432
    lea eax, [esi + 7d0h]
block_371:
    cmp byte ptr [esi + ecx*1 + 1ed8h], 0
    je near ptr block_422
    movaps xmm2, xmmword ptr [eax - 10h]
    subps xmm2, xmmword ptr [ebp - 160h]
    movaps xmm5, xmmword ptr [eax]
    subps xmm5, xmmword ptr [ebp - 150h]
    movaps xmm4, xmmword ptr [eax - 7c0h]
    movaps xmm0, xmmword ptr [eax - 7b0h]
    movaps xmm1, xmmword ptr [eax - 20h]
    subps xmm1, xmmword ptr [ebp - 170h]
    movaps xmm3, xmmword ptr [eax - 7d0h]
    subps xmm4, xmmword ptr [ebp - 190h]
    subps xmm0, xmm6
    mulps xmm0, xmm0
    mulps xmm2, xmm2
    mulps xmm5, xmm5
    addps xmm5, xmm2
    subps xmm3, xmm7
    mulps xmm4, xmm4
    addps xmm0, xmm4
    mulps xmm1, xmm1
    mulps xmm3, xmm3
    addps xmm5, xmm1
    movaps xmm1, xmmword ptr [ebp - 0f0h]
    addps xmm0, xmm3
    maxps xmm0, xmm5
    movaps xmm2, xmm0
    cmpleps xmm2, xmm1
    movmskps edx, xmm2
    test edx, edx
    je short block_422
    movaps xmm1, xmm0
    movaps xmm0, xmmword ptr [eax + 790h]
    movaps xmmword ptr [ebp - 40h], xmm0
    movaps xmm0, xmmword ptr [eax + 7a0h]
    movaps xmmword ptr [ebp - 30h], xmm0
    movaps xmm0, xmmword ptr [eax + 7b0h]
    movaps xmmword ptr [ebp - 0f0h], xmm1
    movaps xmmword ptr [ebp - 20h], xmm0
block_422:
    inc ecx
    add eax, 30h
    cmp ecx, dword ptr [esi + 1ec0h]
    jl near ptr block_371
block_432:
    movss xmm0, dword ptr [ebp - 0c8h]
    shufps xmm0, xmm0, 0
    cmpleps xmm1, xmm0
    movmskps eax, xmm1
    test eax, eax
    jne near ptr block_6d9
    mov ecx, dword ptr [ParticleSystemManager]
    mov ecx, dword ptr [ecx + 13ch]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 2ch]
    push 1
    lea eax, [ebp - 78h]
    push eax
    mov eax, dword ptr [edi + 88h]
    push eax
    mov eax, dword ptr [edi + 114h]
    push 0
    push eax
    lea eax, [ebp - 0a4h]
    push eax
    lea eax, [ebp - 88h]
    push eax
    call edx
    mov eax, dword ptr [ebp - 58h]
    movss xmm5, dword ptr [ebp - 4ch]
    movss xmm7, dword ptr [FloatOne]
    movq xmm0, qword ptr [ebp - 60h]
    mov ecx, dword ptr [ebp - 64h]
    movss xmm2, dword ptr [InvalidPoint + 8]
    movss xmm1, dword ptr [InvalidPoint + 4]
    ucomiss xmm5, xmm7
    mov dword ptr [ebp - 0cch], eax
    movq qword ptr [ebp - 0d4h], xmm0
    movq xmm0, qword ptr [ebp - 6ch]
    lahf
    movq qword ptr [ebp - 0e0h], xmm0
    movss xmm0, dword ptr [InvalidPoint]
    mov dword ptr [ebp - 0d8h], ecx
    test ah, 44h
    jp short block_4e9
    movaps xmm3, xmm0
    movaps xmm4, xmm1
    movaps xmm6, xmm2
    jmp short block_501
block_4e9:
    movss xmm6, dword ptr [ebp - 0cch]
    movss xmm4, dword ptr [ebp - 0d0h]
    movss xmm3, dword ptr [ebp - 0d4h]
block_501:
    subss xmm7, dword ptr [ebp - 0c4h]
    comiss xmm7, xmm5
    jae short block_52f
    cmp byte ptr [ebp - 41h], 0
    jne short block_52f
    movss xmm5, dword ptr [ebp - 94h]
    ucomiss xmm5, dword ptr [FloatZero]
    lahf
    test ah, 44h
    jnp short block_52f
    cmp byte ptr [ebp - 42h], 0
    je short block_53a
block_52f:
    movaps xmm3, xmm0
    movaps xmm4, xmm1
    movaps xmm6, xmm2
    jmp short block_552
block_53a:
    movss xmm2, dword ptr [ebp - 0d8h]
    movss xmm1, dword ptr [ebp - 0dch]
    movss xmm0, dword ptr [ebp - 0e0h]
block_552:
    mov eax, dword ptr [esi + 1ec4h]
    xorps xmm5, xmm5
    movss xmm5, xmm0
    movaps xmm0, xmm5
    lea ecx, [eax + eax*2 + 0f6h]
    add ecx, ecx
    mov edx, 1
    mov byte ptr [eax + esi*1 + 1ed8h], dl
    movaps xmm5, xmm0
    shufps xmm5, xmm0, 0
    movaps xmmword ptr [esi + ecx*8], xmm5
    xorps xmm5, xmm5
    movss xmm5, xmm1
    movaps xmm1, xmm5
    movaps xmm5, xmm1
    shufps xmm5, xmm1, 0
    movaps xmmword ptr [esi + ecx*8 + 10h], xmm5
    xorps xmm5, xmm5
    movss xmm5, xmm2
    movaps xmm2, xmm5
    movaps xmm5, xmm2
    shufps xmm5, xmm2, 0
    movaps xmmword ptr [esi + ecx*8 + 20h], xmm5
    lea ecx, [eax + eax*2 + 171h]
    add ecx, ecx
    xorps xmm5, xmm5
    movss xmm5, xmm3
    movaps xmm3, xmm5
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [esi + ecx*8], xmm3
    xorps xmm3, xmm3
    movss xmm3, xmm4
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [esi + ecx*8 + 10h], xmm3
    xorps xmm3, xmm3
    movss xmm3, xmm6
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [esi + ecx*8 + 20h], xmm3
    movss xmm3, dword ptr [ebp - 88h]
    shufps xmm3, xmm3, 0
    lea ecx, [eax + eax*2]
    add ecx, ecx
    movaps xmmword ptr [esi + ecx*8], xmm3
    movss xmm3, dword ptr [ebp - 84h]
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [esi + ecx*8 + 10h], xmm3
    movss xmm3, dword ptr [ebp - 80h]
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [esi + ecx*8 + 20h], xmm3
    movss xmm3, dword ptr [ebp - 0a4h]
    shufps xmm3, xmm3, 0
    lea eax, [eax + eax*2 + 7bh]
    add eax, eax
    movaps xmmword ptr [esi + eax*8], xmm3
    movss xmm3, dword ptr [ebp - 0a0h]
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [esi + eax*8 + 10h], xmm3
    movss xmm3, dword ptr [ebp - 9ch]
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [esi + eax*8 + 20h], xmm3
    movss xmm3, dword ptr [ebp - 88h]
    add dword ptr [esi + 1ec4h], edx
    movss xmm4, dword ptr [ebp - 80h]
    mov eax, dword ptr [esi + 1ec4h]
    shufps xmm3, xmm3, 0
    movaps xmm7, xmm3
    movss xmm3, dword ptr [ebp - 84h]
    shufps xmm3, xmm3, 0
    movaps xmmword ptr [ebp - 190h], xmm3
    xorps xmm3, xmm3
    movss xmm3, xmm4
    shufps xmm3, xmm3, 0
    shufps xmm0, xmm0, 0
    shufps xmm1, xmm1, 0
    shufps xmm2, xmm2, 0
    movaps xmm6, xmm3
    movaps xmmword ptr [ebp - 40h], xmm0
    movaps xmmword ptr [ebp - 30h], xmm1
    movaps xmmword ptr [ebp - 20h], xmm2
    cmp eax, dword ptr [edi + 90h]
    jle short block_6c0
    mov dword ptr [esi + 1ec4h], 0
block_6c0:
    mov eax, dword ptr [esi + 1ec0h]
    mov edi, dword ptr [edi + 90h]
    inc eax
    cmp edi, eax
    jge short block_6d3
    mov eax, edi
block_6d3:
    mov dword ptr [esi + 1ec0h], eax
block_6d9:
    movss xmm0, dword ptr [InvalidPoint]
    ucomiss xmm0, dword ptr [ebp - 40h]
    lahf
    test ah, 44h
    jp short block_723
    movss xmm0, dword ptr [InvalidPoint + 4]
    ucomiss xmm0, dword ptr [ebp - 30h]
    lahf
    test ah, 44h
    jp short block_723
    movss xmm0, dword ptr [InvalidPoint + 8]
    ucomiss xmm0, dword ptr [ebp - 20h]
    lahf
    test ah, 44h
    jp short block_723
    mov edx, dword ptr [ebp - 8ch]
    movss xmm0, dword ptr [NegativeOne]
    movss dword ptr [edx], xmm0
    jmp short block_794
block_723:
    subps xmm7, xmmword ptr [ebp - 40h]
    movaps xmm0, xmmword ptr [ebp - 190h]
    subps xmm0, xmmword ptr [ebp - 30h]
    mulps xmm0, xmmword ptr [ebp - 120h]
    mulps xmm7, xmmword ptr [ebp - 130h]
    subps xmm6, xmmword ptr [ebp - 20h]
    mulps xmm6, xmmword ptr [ebp - 110h]
    mov eax, dword ptr [ebp - 8ch]
    mulps xmm0, xmm0
    mulps xmm7, xmm7
    addps xmm7, xmm0
    movaps xmm1, xmm6
    mulps xmm1, xmm1
    addps xmm7, xmm1
    sqrtps xmm0, xmm7
    addps xmm0, xmmword ptr [ebp - 140h]
    movaps xmmword ptr [ebp - 0f0h], xmm0
    movss xmm0, dword ptr [ebp - 100h]
    addss xmm0, dword ptr [DirectionEpsilon]
    movss xmm1, dword ptr [ebp - 0f0h]
    divss xmm1, xmm0
    movss dword ptr [eax], xmm1
block_794:
    mov edi, dword ptr [ebp - 98h]
    inc edi
    cmp dword ptr [ebx + 10h], 0
    mov dword ptr [ebp - 98h], edi
    jne near ptr block_118
block_7ab:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi

; Restore the initializer state and check the original frame cookie.
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    mov esp, ebx
    pop ebx
    ret 14h
_IfmInitializeLifespanFromVelocity ENDP
END
