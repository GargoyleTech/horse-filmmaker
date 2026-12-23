.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN GetParticleMaterial:NEAR
EXTERN SetupParticleVisibility:NEAR
EXTERN RenderOrientedMesh:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN RenderZRotatedMesh:NEAR
EXTERN RenderCameraFacingMesh:NEAR
EXTERN RenderLegacyCameraFacingMesh:NEAR
EXTERN SetOrientationIdentity:NEAR
EXTERN GetOrientationControlPoint:NEAR
EXTERN InitializeSpriteRenderInfo:NEAR
EXTERN RenderListWithGlow:NEAR
EXTERN InitializeMeshBuilder:NEAR
EXTERN BeginMesh:NEAR
EXTERN GetParticleBounds:NEAR
EXTERN RenderGlowSpriteCards:NEAR
EXTERN GenerateMeshIndices:NEAR
EXTERN RenderListWithNormals:NEAR
EXTERN RenderList:NEAR
EXTERN RenderNormalSpriteCards:NEAR
EXTERN RenderTwoSequenceCards:NEAR
EXTERN RenderSpriteCards:NEAR
EXTERN SecurityCookie:DWORD

.const
PUBLIC MaxSpriteCardCount
MaxSpriteCardCount REAL4 1024.0
PUBLIC OrientationMatrixParameter
OrientationMatrixParameter BYTE "$orientationMatrix",0
PUBLIC OrientationParameter
OrientationParameter BYTE "$orientation",0

.code
PUBLIC _IfmRenderParticleSprites

_IfmRenderParticleSprites PROC

; Set up particle visibility and choose regular meshes or sprite cards for the material.
    push ebp
    mov ebp, esp
    sub esp, 2b0h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    push ebx
    mov ebx, dword ptr [ebp + 14h]
    mov dword ptr [ebp - 230h], ecx
    mov ecx, dword ptr [ebp + 10h]
    push esi
    mov esi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 244h], ecx
    mov ecx, dword ptr [eax + 60h]
    push edi
    mov dword ptr [ebp - 234h], eax
    call GetParticleMaterial
    mov edi, eax
    test edi, edi
    je near ptr block_8c6
    cmp byte ptr [ebx + 10h], 0
    je short block_06e
    mov eax, dword ptr [ebp - 230h]
    push esi
    lea edx, [ebx + 14h]
    push edx
    mov edx, dword ptr [ebp - 234h]
    add eax, 6ch
    push eax
    lea ecx, [ebx + 8]
    push ecx
    push edx
    call SetupParticleVisibility
    add esp, 14h
block_06e:
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 0c0h]
    push ebx
    push OFFSET OrientationParameter
    mov ecx, edi
    call edx
    test eax, eax
    je short block_0b1
    mov ecx, dword ptr [ebp - 230h]
    mov edx, dword ptr [ecx + 0ach]
    cmp edx, 3
    jge short block_0a2
    test edx, edx
    jns short block_09d
    xor edx, edx
    jmp short block_0a7
block_09d:
    cmp edx, 3
    jl short block_0a7
block_0a2:
    mov edx, 3
block_0a7:
    mov ecx, eax
    mov eax, dword ptr [eax]
    push edx
    mov edx, dword ptr [eax + 10h]
    call edx
block_0b1:
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 24h]
    push 0
    push edi
    mov ecx, esi
    call edx
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, edi
    call edx
    test al, al
    jne near ptr block_1b1
    cmp byte ptr [ebx + 18h], al
    jne short block_0da
    mov byte ptr [ebx + 18h], 1
block_0da:
    mov ecx, dword ptr [ebp - 230h]
    mov eax, dword ptr [ecx + 0ach]
    sub eax, 0
    je short block_14d
    dec eax
    je short block_124
    dec eax
    jne near ptr block_8c6
    mov eax, dword ptr [ebp - 244h]
    mov ecx, dword ptr [ebp - 234h]
    push edi
    push esi
    push ebx
    push eax
    push ecx
    mov ecx, dword ptr [ebp - 230h]
    call RenderOrientedMesh
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 10h
block_124:
    mov edx, dword ptr [ebp - 244h]
    mov eax, dword ptr [ebp - 234h]
    push edi
    push esi
    push ebx
    push edx
    push eax
    call RenderZRotatedMesh
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 10h
block_14d:
    cmp byte ptr [ecx + 0a8h], 0
    push edi
    push esi
    push ebx
    jne short block_185
    mov ecx, dword ptr [ebp - 244h]
    mov edx, dword ptr [ebp - 234h]
    push ecx
    mov ecx, dword ptr [ebp - 230h]
    push edx
    call RenderCameraFacingMesh
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 10h
block_185:
    mov eax, dword ptr [ebp - 244h]
    mov ecx, dword ptr [ebp - 234h]
    push eax
    push ecx
    mov ecx, dword ptr [ebp - 230h]
    call RenderLegacyCameraFacingMesh
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 10h
block_1b1:
    mov edx, dword ptr [ebp - 230h]
    cmp dword ptr [edx + 0ach], 2
    jne short block_21e
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 0c0h]
    lea ecx, [ebx + 4]
    push ecx
    push OFFSET OrientationMatrixParameter
    mov ecx, edi
    call edx
    mov dword ptr [ebp - 238h], eax
    test eax, eax
    je short block_21e
    mov eax, dword ptr [ebp - 230h]
    mov eax, dword ptr [eax + 0b0h]
    test eax, eax
    jns short block_1fd
    lea ecx, [ebp - 44h]
    push ecx
    call SetOrientationIdentity
    add esp, 4
    jmp short block_20d
block_1fd:
    mov ecx, dword ptr [ebp - 234h]
    lea edx, [ebp - 44h]
    push edx
    push eax
    call GetOrientationControlPoint
block_20d:
    mov ecx, dword ptr [ebp - 238h]
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 4ch]
    lea edx, [ebp - 44h]
    push edx
    call eax
block_21e:
    mov ecx, dword ptr [ebp - 234h]
    mov edx, dword ptr [ecx + 8]
    mov eax, dword ptr [ebp - 230h]
    movss xmm1, dword ptr [eax + 0a4h]
    mulss xmm1, dword ptr [MaxSpriteCardCount]
    push edx
    sub esp, 8
    movss dword ptr [esp + 4], xmm1
    movss xmm1, dword ptr [eax + 0a0h]
    mulss xmm1, dword ptr [MaxSpriteCardCount]
    movss dword ptr [esp], xmm1
    push 0
    push ecx
    lea ecx, [ebp - 2b0h]
    call InitializeSpriteRenderInfo
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 1ech]
    push edi
    mov ecx, esi
    call edx
    mov edi, eax
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 1f0h]
    mov ecx, esi
    call edx
    mov ecx, eax
    mov eax, 2aaaaaabh
    imul ecx
    mov ecx, edx
    shr ecx, 1fh
    add ecx, edx
    mov eax, edi
    cdq
    and edx, 3
    add eax, edx
    sar eax, 2
    mov dword ptr [ebp - 248h], eax
    cmp eax, ecx
    jl short block_2b0
    mov dword ptr [ebp - 248h], ecx
block_2b0:
    cmp byte ptr [ebx + 19h], 0
    je near ptr block_572
    mov ecx, dword ptr [ebp - 234h]
    add ebx, 8
    push ebx
    lea eax, [ebp - 23ch]
    push eax
    push 1
    push esi
    push ecx

; Build and render the glow-card batches.
    call RenderListWithGlow
    mov dword ptr [ebp - 240h], eax
    mov eax, dword ptr [ebp - 23ch]
    add esp, 14h
    test eax, eax
    je near ptr block_8c6
    jmp short block_2f0
    ALIGN 16
block_2f0:
    mov edi, dword ptr [ebp - 248h]
    cmp dword ptr [ebp - 248h], eax
    jl short block_300
    mov edi, eax
block_300:
    mov edx, dword ptr [esi]
    push 0
    push 0
    sub eax, edi
    push 0
    mov dword ptr [ebp - 23ch], eax
    mov eax, dword ptr [edx + 0e4h]
    push 1
    mov ecx, esi
    call eax
    lea ecx, [ebp - 22ch]
    mov ebx, eax
    call InitializeMeshBuilder
    lea ecx, [edi + edi*2]
    add ecx, ecx
    push ecx
    lea edx, [edi*4]
    push edx
    push 2
    push ebx
    lea ecx, [ebp - 22ch]
    call BeginMesh
    lea eax, [ebp - 260h]
    push eax
    lea ecx, [ebp - 254h]
    push ecx
    mov ecx, dword ptr [ebp - 234h]
    mov dword ptr [ebp - 26ch], 0
    call GetParticleBounds
    test edi, edi
    jle short block_3a6
    mov dword ptr [ebp - 238h], edi
    mov edi, dword ptr [ebp - 240h]
block_378:
    mov edx, dword ptr [edi - 4]
    sub edi, 4
    push edx
    lea eax, [ebp - 2b0h]
    push eax
    lea ecx, [ebp - 22ch]
    push ecx
    mov ecx, dword ptr [ebp - 230h]
    call RenderGlowSpriteCards
    dec dword ptr [ebp - 238h]
    jne short block_378
    mov dword ptr [ebp - 240h], edi
block_3a6:
    cmp byte ptr [ebp - 170h], 0
    je short block_413
    mov ecx, dword ptr [ebp - 174h]
    lea eax, [ecx - 4]
    cmp eax, 6
    ja short block_400
    jmp dword ptr [eax*4 + OutlineIndexCounts]
block_3c4:
    mov eax, dword ptr [ebp - 88h]
    lea eax, [eax + eax*2]
    add eax, eax
    cdq
    and edx, 3
    add eax, edx
    sar eax, 2
    jmp short block_406
block_3da:
    xor eax, eax
    jmp short block_406
block_3de:
    mov eax, dword ptr [ebp - 88h]
    lea eax, [eax + eax*2 - 6]
    jmp short block_406
block_3ea:
    mov eax, dword ptr [ebp - 88h]
    lea eax, [eax + eax - 2]
    jmp short block_406
block_3f6:
    mov eax, dword ptr [ebp - 88h]
    add eax, eax
    jmp short block_406
block_400:
    mov eax, dword ptr [ebp - 88h]
block_406:
    push eax
    push ecx
    lea ecx, [ebp - 16ch]
    call GenerateMeshIndices
block_413:
    mov ecx, dword ptr [ebp - 178h]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 50h]
    lea eax, [ebp - 22ch]
    push eax
    mov eax, dword ptr [ebp - 154h]
    push eax
    mov eax, dword ptr [ebp - 88h]
    push eax
    call edx
    movss xmm0, dword ptr [ebp - 254h]
    movss xmm1, dword ptr [ebp - 260h]
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 50h]
    movss dword ptr [ebp - 44h], xmm0
    movss xmm0, dword ptr [ebp - 250h]
    xor edi, edi
    movss dword ptr [ebp - 40h], xmm0
    movss xmm0, dword ptr [ebp - 24ch]
    movss dword ptr [ebp - 34h], xmm1
    movss xmm1, dword ptr [ebp - 25ch]
    movss dword ptr [ebp - 3ch], xmm0
    xorps xmm0, xmm0
    movss dword ptr [ebp - 30h], xmm1
    movss xmm1, dword ptr [ebp - 258h]
    push 2
    mov ecx, esi
    mov dword ptr [ebp - 15ch], edi
    mov dword ptr [ebp - 158h], edi
    mov dword ptr [ebp - 8ch], edi
    mov dword ptr [ebp - 94h], edi
    mov dword ptr [ebp - 0ech], 0ffffffffh
    mov dword ptr [ebp - 178h], edi
    movss dword ptr [ebp - 38h], xmm0
    movss dword ptr [ebp - 2ch], xmm1
    movss dword ptr [ebp - 28h], xmm0
    movss dword ptr [ebp - 24h], xmm0
    movss dword ptr [ebp - 20h], xmm0
    movss dword ptr [ebp - 1ch], xmm0
    movss dword ptr [ebp - 18h], xmm0
    movss dword ptr [ebp - 14h], xmm0
    movss dword ptr [ebp - 10h], xmm0
    movss dword ptr [ebp - 0ch], xmm0
    movss dword ptr [ebp - 8], xmm0
    call edx
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 60h]
    lea ecx, [ebp - 44h]
    push ecx
    mov ecx, esi
    call edx
    mov ecx, dword ptr [ebp - 244h]
    mov eax, dword ptr [ebx]
    mov edx, dword ptr [eax + 64h]
    push edi
    push -1
    push ecx
    mov ecx, ebx
    call edx
    mov ecx, dword ptr [ebp - 94h]
    cmp ecx, edi
    je short block_52f
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 8]
    call edx
    test al, al
    je short block_52f
    mov ecx, dword ptr [ebp - 94h]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 10h]
    call edx
block_52f:
    mov ecx, dword ptr [ebp - 15ch]
    cmp ecx, edi
    je short block_551
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 8]
    call edx
    test al, al
    je short block_551
    mov ecx, dword ptr [ebp - 15ch]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 10h]
    call edx
block_551:
    mov eax, dword ptr [ebp - 23ch]
    cmp eax, edi
    jne near ptr block_2f0
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 10h
block_572:
    mov eax, dword ptr [ebp - 230h]
    xor edi, edi
    add ebx, 8
    cmp dword ptr [eax + 0ach], 3
    mov dword ptr [ebp - 240h], edi
    mov dword ptr [ebp - 238h], edi
    push ebx
    jne short block_5b1
    mov edx, dword ptr [ebp - 234h]
    lea ecx, [ebp - 23ch]
    push ecx
    push 1
    push esi
    push edx

; Select the sorted particle list with normals when the material needs them.
    call RenderListWithNormals
    mov dword ptr [ebp - 238h], eax
    jmp short block_5cd
block_5b1:
    mov ecx, dword ptr [ebp - 234h]
    lea eax, [ebp - 23ch]
    push eax
    push 1
    push esi
    push ecx
    call RenderList
    mov dword ptr [ebp - 240h], eax
block_5cd:
    mov eax, dword ptr [ebp - 23ch]
    add esp, 14h
    cmp eax, edi
    je near ptr block_8c6
    mov edi, edi
block_5e0:
    mov edi, dword ptr [ebp - 248h]
    cmp dword ptr [ebp - 248h], eax
    jl short block_5f0
    mov edi, eax
block_5f0:
    mov edx, dword ptr [esi]
    push 0
    push 0
    sub eax, edi
    push 0
    mov dword ptr [ebp - 23ch], eax
    mov eax, dword ptr [edx + 0e4h]
    push 1
    mov ecx, esi
    call eax
    mov ebx, eax
    lea ecx, [ebp - 22ch]
    mov dword ptr [ebp - 264h], ebx
    call InitializeMeshBuilder
    lea ecx, [edi + edi*2]
    add ecx, ecx
    push ecx
    lea edx, [edi*4]
    push edx
    push 2
    push ebx
    lea ecx, [ebp - 22ch]
    call BeginMesh
    lea eax, [ebp - 254h]
    push eax
    lea ecx, [ebp - 260h]
    push ecx
    mov ecx, dword ptr [ebp - 234h]
    mov dword ptr [ebp - 26ch], 0
    call GetParticleBounds
    mov ebx, dword ptr [ebp - 238h]
    test ebx, ebx
    je short block_69b
    test edi, edi
    jle near ptr block_709
block_670:
    mov edx, dword ptr [ebx - 4]
    sub ebx, 4
    push edx
    lea eax, [ebp - 2b0h]
    push eax
    lea ecx, [ebp - 22ch]
    push ecx
    mov ecx, dword ptr [ebp - 230h]

; Use the appropriate card writer for the sprite attributes and sequence mode.
    call RenderNormalSpriteCards
    dec edi
    jne short block_670
    mov dword ptr [ebp - 238h], ebx
    jmp short block_709
block_69b:
    cmp dword ptr [ebp - 200h], 0
    je short block_6d5
    test edi, edi
    jle short block_709
    mov ebx, dword ptr [ebp - 240h]
    mov edi, edi
block_6b0:
    mov edx, dword ptr [ebx - 4]
    sub ebx, 4
    push edx
    lea eax, [ebp - 2b0h]
    push eax
    lea ecx, [ebp - 22ch]
    push ecx
    mov ecx, dword ptr [ebp - 230h]
    call RenderTwoSequenceCards
    dec edi
    jne short block_6b0
    jmp short block_703
block_6d5:
    test edi, edi
    jle short block_709
    mov ebx, dword ptr [ebp - 240h]
    nop
block_6e0:
    mov edx, dword ptr [ebx - 4]
    sub ebx, 4
    push edx
    lea eax, [ebp - 2b0h]
    push eax
    lea ecx, [ebp - 22ch]
    push ecx
    mov ecx, dword ptr [ebp - 230h]
    call RenderSpriteCards
    dec edi
    jne short block_6e0
block_703:
    mov dword ptr [ebp - 240h], ebx
block_709:
    cmp byte ptr [ebp - 170h], 0
    je short block_776
    mov ecx, dword ptr [ebp - 174h]
    lea eax, [ecx - 4]
    cmp eax, 6
    ja short block_763
    jmp dword ptr [eax*4 + StandardIndexCounts]
block_727:
    mov eax, dword ptr [ebp - 88h]
    lea eax, [eax + eax*2]
    add eax, eax
    cdq
    and edx, 3
    add eax, edx
    sar eax, 2
    jmp short block_769
block_73d:
    xor eax, eax
    jmp short block_769
block_741:
    mov eax, dword ptr [ebp - 88h]
    lea eax, [eax + eax*2 - 6]
    jmp short block_769
block_74d:
    mov eax, dword ptr [ebp - 88h]
    lea eax, [eax + eax - 2]
    jmp short block_769
block_759:
    mov eax, dword ptr [ebp - 88h]
    add eax, eax
    jmp short block_769
block_763:
    mov eax, dword ptr [ebp - 88h]
block_769:
    push eax
    push ecx
    lea ecx, [ebp - 16ch]
    call GenerateMeshIndices
block_776:
    mov ecx, dword ptr [ebp - 178h]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 50h]
    lea eax, [ebp - 22ch]
    push eax
    mov eax, dword ptr [ebp - 154h]
    push eax
    mov eax, dword ptr [ebp - 88h]
    push eax
    call edx
    movss xmm0, dword ptr [ebp - 260h]
    movss xmm1, dword ptr [ebp - 254h]
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 50h]
    movss dword ptr [ebp - 44h], xmm0
    movss xmm0, dword ptr [ebp - 25ch]
    xor edi, edi
    movss dword ptr [ebp - 40h], xmm0
    movss xmm0, dword ptr [ebp - 258h]
    movss dword ptr [ebp - 34h], xmm1
    movss xmm1, dword ptr [ebp - 250h]
    movss dword ptr [ebp - 3ch], xmm0
    xorps xmm0, xmm0
    movss dword ptr [ebp - 30h], xmm1
    movss xmm1, dword ptr [ebp - 24ch]
    push 2
    mov ecx, esi
    mov dword ptr [ebp - 15ch], edi
    mov dword ptr [ebp - 158h], edi
    mov dword ptr [ebp - 8ch], edi
    mov dword ptr [ebp - 94h], edi
    mov dword ptr [ebp - 0ech], 0ffffffffh
    mov dword ptr [ebp - 178h], edi
    movss dword ptr [ebp - 38h], xmm0
    movss dword ptr [ebp - 2ch], xmm1
    movss dword ptr [ebp - 28h], xmm0
    movss dword ptr [ebp - 24h], xmm0
    movss dword ptr [ebp - 20h], xmm0
    movss dword ptr [ebp - 1ch], xmm0
    movss dword ptr [ebp - 18h], xmm0
    movss dword ptr [ebp - 14h], xmm0
    movss dword ptr [ebp - 10h], xmm0
    movss dword ptr [ebp - 0ch], xmm0
    movss dword ptr [ebp - 8], xmm0
    call edx
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 60h]
    lea ecx, [ebp - 44h]
    push ecx
    mov ecx, esi
    call edx
    mov ecx, dword ptr [ebp - 264h]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [ebp - 244h]
    mov eax, dword ptr [eax + 64h]
    push edi
    push -1
    push edx
    call eax
    mov ecx, dword ptr [ebp - 94h]
    cmp ecx, edi
    je short block_896
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 8]
    call eax
    test al, al
    je short block_896
    mov ecx, dword ptr [ebp - 94h]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 10h]
    call eax
block_896:
    mov ecx, dword ptr [ebp - 15ch]
    cmp ecx, edi
    je short block_8b8
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 8]
    call eax
    test al, al
    je short block_8b8
    mov ecx, dword ptr [ebp - 15ch]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 10h]
    call eax
block_8b8:
    mov eax, dword ptr [ebp - 23ch]
    cmp eax, edi
    jne near ptr block_5e0
block_8c6:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 10h
    ALIGN 4

; Index-count dispatch for outline and regular primitive types.
OutlineIndexCounts LABEL DWORD
    DWORD OFFSET block_3ea
    DWORD OFFSET block_3f6
    DWORD OFFSET block_3de
    DWORD OFFSET block_3c4
    DWORD OFFSET block_400
    DWORD OFFSET block_400
    DWORD OFFSET block_3da
StandardIndexCounts LABEL DWORD
    DWORD OFFSET block_74d
    DWORD OFFSET block_759
    DWORD OFFSET block_741
    DWORD OFFSET block_727
    DWORD OFFSET block_763
    DWORD OFFSET block_763
    DWORD OFFSET block_73d
_IfmRenderParticleSprites ENDP
END
