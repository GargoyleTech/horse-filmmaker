.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN UpdateParticleHitBoxes:NEAR
EXTERN ControlPointTransformAtTime:NEAR
EXTERN RotateParticleVector:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN SecurityCookie:DWORD
EXTERN ParticleSystemManager:DWORD

.const

.code
PUBLIC _IfmInitializeOnModel

_IfmInitializeOnModel PROC

; Initialize scalar particle positions on the selected model.
    push ebp
    mov ebp, esp
    sub esp, 0b58h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push ebx
    mov ebx, dword ptr [ebp + 0ch]
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, ecx
    lea eax, [edi + 8ch]
    push eax
    mov eax, dword ptr [edi + 70h]
    push eax
    mov ecx, esi
    mov dword ptr [ebp - 0b4ch], edi
    mov dword ptr [ebp - 0b48h], ebx

; Refresh the control point hit-box data before sampling its model.
    call UpdateParticleHitBoxes
    cmp byte ptr [edi + 10ch], 0
    mov ecx, dword ptr [edi + 88h]
    movq xmm0, qword ptr [edi + 80h]
    movq qword ptr [ebp - 0b58h], xmm0
    mov dword ptr [ebp - 0b50h], ecx
    je short block_09b
    movss xmm0, dword ptr [esi + 34h]
    mov eax, dword ptr [edi + 70h]
    lea edx, [ebp - 0b24h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    push eax
    mov ecx, esi

; Apply the control-point orientation to the initializer offset.
    call ControlPointTransformAtTime
    lea ecx, [ebp - 0b58h]
    push ecx
    lea edx, [ebp - 0b24h]
    push edx
    lea eax, [edi + 80h]
    push eax
    call RotateParticleVector
    add esp, 0ch
block_09b:
    mov eax, dword ptr [ebp + 10h]
    test eax, eax
    je near ptr block_790
    jmp short block_0b3
    jmp short block_0b0
    ALIGN 16
block_0b0:
    mov eax, dword ptr [ebp + 10h]
block_0b3:
    mov dword ptr [ebp - 0b44h], 64h
    cmp eax, 64h
    ja short block_0c8
    mov dword ptr [ebp - 0b44h], eax
block_0c8:
    mov eax, dword ptr [ParticleSystemManager]
    mov eax, dword ptr [eax + 13ch]
    mov edx, dword ptr [eax]
    movq xmm0, qword ptr [ebp - 0b58h]
    mov dword ptr [ebp - 0b28h], eax
    mov edx, dword ptr [edx + 40h]
    lea eax, [edi + 8ch]
    push eax
    mov eax, dword ptr [edi + 78h]
    push eax
    lea ecx, [ebp - 194h]
    push ecx
    mov ecx, dword ptr [ebp - 0b50h]
    lea eax, [ebp - 644h]
    push eax
    sub esp, 0ch
    mov eax, esp
    movq qword ptr [eax], xmm0
    movss xmm0, dword ptr [edi + 7ch]
    mov dword ptr [eax + 8], ecx
    mov ecx, dword ptr [edi + 74h]
    lea eax, [ebp - 0af4h]
    push eax
    mov eax, dword ptr [ebp - 0b44h]
    push ecx
    push ecx
    mov ecx, dword ptr [edi + 70h]
    movss dword ptr [esp], xmm0
    push eax
    push ecx
    mov ecx, dword ptr [ebp - 0b28h]
    push esi
    call edx
    mov ecx, dword ptr [ebp - 0b44h]
    xor eax, eax
    mov dword ptr [ebp - 0b2ch], eax
    cmp ecx, 4
    jl near ptr block_619
    lea eax, [ebx + 1]
    mov dword ptr [ebp - 0b28h], eax
    xor edi, edi
    ALIGN 16
block_160:
    mov eax, ebx
    cdq
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 158h]
    sar eax, 2
    imul edx, eax
    mov ecx, ebx
    mov ebx, dword ptr [esi + 0f8h]
    and ecx, 3
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 100h]
    mov dword ptr [ebp - 0b30h], edx
    mov edx, dword ptr [esi + 160h]
    imul edx, eax
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 134h]
    mov dword ptr [ebp - 0b34h], edx
    mov edx, dword ptr [esi + 194h]
    imul edx, eax
    movq xmm0, qword ptr [ebp + edi*1 - 0af4h]
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 190h]
    imul ebx, eax
    mov eax, dword ptr [esi + 130h]
    add ebx, ecx
    lea ecx, [eax + ebx*4]
    mov eax, dword ptr [ebp + edi*1 - 0aech]
    mov ebx, dword ptr [ebp + 14h]
    mov dword ptr [ebp - 0b38h], eax
    mov eax, dword ptr [ebp - 0b30h]
    movss xmm2, dword ptr [ebp - 0b38h]
    movq qword ptr [ebp - 0b40h], xmm0
    movss xmm0, dword ptr [ebp - 0b40h]
    movss xmm1, dword ptr [ebp - 0b3ch]
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
    mov eax, dword ptr [ebp - 0b34h]
    test eax, eax
    je short block_236
    test bl, 4
    je short block_236
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
block_236:
    test edx, edx
    je short block_25f
    test ebx, 8000h
    je short block_25f
    fld dword ptr [ebp + edi*1 - 644h]
    fstp dword ptr [edx]
    fld dword ptr [ebp + edi*1 - 640h]
    fstp dword ptr [edx + 10h]
    fld dword ptr [ebp + edi*1 - 63ch]
    fstp dword ptr [edx + 20h]
block_25f:
    test ecx, ecx
    je short block_27a
    test ebx, 4000h
    je short block_27a
    mov edx, dword ptr [ebp - 0b2ch]
    mov eax, dword ptr [ebp + edx*4 - 194h]
    mov dword ptr [ecx], eax
block_27a:
    mov ecx, dword ptr [ebp - 0b28h]
    mov ebx, dword ptr [esi + 0f8h]
    mov eax, ecx
    cdq
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 158h]
    sar eax, 2
    imul edx, eax
    and ecx, 3
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 100h]
    mov dword ptr [ebp - 0b30h], edx
    mov edx, dword ptr [esi + 160h]
    imul edx, eax
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 134h]
    mov dword ptr [ebp - 0b34h], edx
    mov edx, dword ptr [esi + 194h]
    imul edx, eax
    movq xmm0, qword ptr [ebp + edi*1 - 0ae8h]
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 190h]
    imul ebx, eax
    mov eax, dword ptr [esi + 130h]
    add ebx, ecx
    lea ecx, [eax + ebx*4]
    mov eax, dword ptr [ebp + edi*1 - 0ae0h]
    mov ebx, dword ptr [ebp + 14h]
    mov dword ptr [ebp - 0b38h], eax
    mov eax, dword ptr [ebp - 0b30h]
    movss xmm2, dword ptr [ebp - 0b38h]
    movq qword ptr [ebp - 0b40h], xmm0
    movss xmm0, dword ptr [ebp - 0b40h]
    movss xmm1, dword ptr [ebp - 0b3ch]
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
    mov eax, dword ptr [ebp - 0b34h]
    test eax, eax
    je short block_354
    test bl, 4
    je short block_354
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
block_354:
    test edx, edx
    je short block_37d
    test ebx, 8000h
    je short block_37d
    fld dword ptr [ebp + edi*1 - 638h]
    fstp dword ptr [edx]
    fld dword ptr [ebp + edi*1 - 634h]
    fstp dword ptr [edx + 10h]
    fld dword ptr [ebp + edi*1 - 630h]
    fstp dword ptr [edx + 20h]
block_37d:
    test ecx, ecx
    je short block_398
    test ebx, 4000h
    je short block_398
    mov edx, dword ptr [ebp - 0b2ch]
    mov eax, dword ptr [ebp + edx*4 - 190h]
    mov dword ptr [ecx], eax
block_398:
    mov ecx, dword ptr [ebp - 0b28h]
    mov ebx, dword ptr [esi + 0f8h]
    lea eax, [ecx + 1]
    cdq
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 158h]
    sar eax, 2
    imul edx, eax
    inc ecx
    and ecx, 3
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 100h]
    mov dword ptr [ebp - 0b30h], edx
    mov edx, dword ptr [esi + 160h]
    imul edx, eax
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 134h]
    mov dword ptr [ebp - 0b34h], edx
    mov edx, dword ptr [esi + 194h]
    imul edx, eax
    movq xmm0, qword ptr [ebp + edi*1 - 0adch]
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 190h]
    imul ebx, eax
    mov eax, dword ptr [esi + 130h]
    add ebx, ecx
    lea ecx, [eax + ebx*4]
    mov eax, dword ptr [ebp + edi*1 - 0ad4h]
    mov ebx, dword ptr [ebp + 14h]
    mov dword ptr [ebp - 0b38h], eax
    mov eax, dword ptr [ebp - 0b30h]
    movss xmm2, dword ptr [ebp - 0b38h]
    movq qword ptr [ebp - 0b40h], xmm0
    movss xmm0, dword ptr [ebp - 0b40h]
    movss xmm1, dword ptr [ebp - 0b3ch]
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
    mov eax, dword ptr [ebp - 0b34h]
    test eax, eax
    je short block_474
    test bl, 4
    je short block_474
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
block_474:
    test edx, edx
    je short block_49d
    test ebx, 8000h
    je short block_49d
    fld dword ptr [ebp + edi*1 - 62ch]
    fstp dword ptr [edx]
    fld dword ptr [ebp + edi*1 - 628h]
    fstp dword ptr [edx + 10h]
    fld dword ptr [ebp + edi*1 - 624h]
    fstp dword ptr [edx + 20h]
block_49d:
    test ecx, ecx
    je short block_4b8
    test ebx, 4000h
    je short block_4b8
    mov edx, dword ptr [ebp - 0b2ch]
    mov eax, dword ptr [ebp + edx*4 - 18ch]
    mov dword ptr [ecx], eax
block_4b8:
    mov ecx, dword ptr [ebp - 0b28h]
    mov ebx, dword ptr [esi + 0f8h]
    lea eax, [ecx + 2]
    cdq
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 158h]
    sar eax, 2
    imul edx, eax
    add ecx, -2
    and ecx, 3
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 100h]
    mov dword ptr [ebp - 0b30h], edx
    mov edx, dword ptr [esi + 160h]
    imul edx, eax
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 134h]
    mov dword ptr [ebp - 0b34h], edx
    mov edx, dword ptr [esi + 194h]
    imul edx, eax
    movq xmm0, qword ptr [ebp + edi*1 - 0ad0h]
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 190h]
    imul ebx, eax
    mov eax, dword ptr [esi + 130h]
    add ebx, ecx
    lea ecx, [eax + ebx*4]
    mov eax, dword ptr [ebp + edi*1 - 0ac8h]
    mov ebx, dword ptr [ebp + 14h]
    mov dword ptr [ebp - 0b38h], eax
    mov eax, dword ptr [ebp - 0b30h]
    movss xmm2, dword ptr [ebp - 0b38h]
    movq qword ptr [ebp - 0b40h], xmm0
    movss xmm0, dword ptr [ebp - 0b40h]
    movss xmm1, dword ptr [ebp - 0b3ch]
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
    mov eax, dword ptr [ebp - 0b34h]
    test eax, eax
    je short block_596
    test bl, 4
    je short block_596
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 10h], xmm1
    movss dword ptr [eax + 20h], xmm2
block_596:
    test edx, edx
    je short block_5bf
    test ebx, 8000h
    je short block_5bf
    fld dword ptr [ebp + edi*1 - 620h]
    fstp dword ptr [edx]
    fld dword ptr [ebp + edi*1 - 61ch]
    fstp dword ptr [edx + 10h]
    fld dword ptr [ebp + edi*1 - 618h]
    fstp dword ptr [edx + 20h]
block_5bf:
    mov eax, dword ptr [ebp - 0b2ch]
    test ecx, ecx
    je short block_5da
    test ebx, 4000h
    je short block_5da
    mov edx, dword ptr [ebp + eax*4 - 188h]
    mov dword ptr [ecx], edx
block_5da:
    mov ebx, dword ptr [ebp - 0b48h]
    mov ecx, dword ptr [ebp - 0b44h]
    add dword ptr [ebp - 0b28h], 4
    add eax, 4
    add ebx, 4
    add ecx, -3
    add edi, 30h
    mov dword ptr [ebp - 0b48h], ebx
    mov dword ptr [ebp - 0b2ch], eax
    cmp eax, ecx
    jl near ptr block_160
    mov edi, dword ptr [ebp - 0b4ch]
    mov ecx, dword ptr [ebp - 0b44h]
block_619:
    cmp eax, ecx
    jge near ptr block_787
    lea edx, [ebp + eax*4 - 194h]
    mov dword ptr [ebp - 0b28h], edx
    lea edx, [eax + eax*2]
    add edx, edx
    add edx, edx
    sub ecx, eax
    mov dword ptr [ebp - 0b2ch], edx
    mov dword ptr [ebp - 0b30h], ecx
block_643:
    mov edi, dword ptr [esi + 0f8h]
    mov eax, ebx
    cdq
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 158h]
    sar eax, 2
    imul edx, eax
    mov ecx, ebx
    mov ebx, dword ptr [esi + 100h]
    and ecx, 3
    add edx, ecx
    lea edx, [edi + edx*4]
    mov edi, dword ptr [esi + 160h]
    imul edi, eax
    add edi, ecx
    lea edi, [ebx + edi*4]
    mov ebx, dword ptr [esi + 134h]
    mov dword ptr [ebp - 0b34h], edi
    mov edi, dword ptr [esi + 194h]
    imul edi, eax
    add edi, ecx
    lea edi, [ebx + edi*4]
    mov ebx, dword ptr [esi + 190h]
    imul ebx, eax
    mov eax, dword ptr [esi + 130h]
    add ebx, ecx
    lea ebx, [eax + ebx*4]
    mov eax, dword ptr [ebp - 0b2ch]
    mov ecx, dword ptr [ebp + eax*1 - 0aech]
    movq xmm0, qword ptr [ebp + eax*1 - 0af4h]
    mov dword ptr [ebp - 0b38h], ecx
    mov ecx, dword ptr [ebp - 0b34h]
    movss xmm2, dword ptr [ebp - 0b38h]
    movq qword ptr [ebp - 0b40h], xmm0
    movss xmm0, dword ptr [ebp - 0b40h]
    movss xmm1, dword ptr [ebp - 0b3ch]
    movss dword ptr [edx], xmm0
    movss dword ptr [edx + 10h], xmm1
    movss dword ptr [edx + 20h], xmm2
    mov edx, dword ptr [ebp + 14h]
    test ecx, ecx
    je short block_713
    test dl, 4
    je short block_713
    movss dword ptr [ecx], xmm0
    movss dword ptr [ecx + 10h], xmm1
    movss dword ptr [ecx + 20h], xmm2
block_713:
    test edi, edi
    je short block_73c
    test edx, 8000h
    je short block_73c
    fld dword ptr [ebp + eax*1 - 644h]
    fstp dword ptr [edi]
    fld dword ptr [ebp + eax*1 - 640h]
    fstp dword ptr [edi + 10h]
    fld dword ptr [ebp + eax*1 - 63ch]
    fstp dword ptr [edi + 20h]
block_73c:
    test ebx, ebx
    je short block_752
    test edx, 4000h
    je short block_752
    mov edx, dword ptr [ebp - 0b28h]
    mov ecx, dword ptr [edx]
    mov dword ptr [ebx], ecx
block_752:
    mov ebx, dword ptr [ebp - 0b48h]
    add dword ptr [ebp - 0b28h], 4
    inc ebx
    add eax, 0ch
    dec dword ptr [ebp - 0b30h]
    mov dword ptr [ebp - 0b48h], ebx
    mov dword ptr [ebp - 0b2ch], eax
    jne near ptr block_643
    mov edi, dword ptr [ebp - 0b4ch]
    mov ecx, dword ptr [ebp - 0b44h]
block_787:
    sub dword ptr [ebp + 10h], ecx
    jne near ptr block_0b0
block_790:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx

; Restore the initializer frame and check its cookie.
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 14h
_IfmInitializeOnModel ENDP
END
