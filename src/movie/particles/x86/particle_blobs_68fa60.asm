; C_OP_RenderBlobs::Render. The rebuild recipe checks all external relocations.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN FactoryGetTiler:NEAR
EXTERN SetupParticleVisibility:NEAR
EXTERN Allocate:NEAR
EXTERN AtExit:NEAR
EXTERN SetCubeWidth:NEAR
EXTERN SetRenderRadius:NEAR
EXTERN SetCutoffRadius:NEAR
EXTERN SetSignCallback:NEAR
EXTERN SetSign2Callback:NEAR
EXTERN SetCornerCallback:NEAR
EXTERN SetVertexCallback:NEAR
EXTERN GetMaterial:NEAR
EXTERN GetRenderList:NEAR
EXTERN GetBounds:NEAR
EXTERN TilerBeginFrame:NEAR
EXTERN ConstructParticle:NEAR
EXTERN Reallocate:NEAR
EXTERN TilerInsertParticle:NEAR
EXTERN TilerDrawSurface:NEAR
EXTERN TilerEndFrame:NEAR
EXTERN FactoryReturnTiler:NEAR
EXTERN TilerFactory:DWORD
EXTERN ParticleArrayGuard:DWORD
EXTERN ParticleArrayCount:DWORD
EXTERN ParticleArrayCapacity:DWORD
EXTERN ParticleArrayExitHandler:DWORD
EXTERN ParticleArrayData:DWORD
EXTERN RadiusClampScale:DWORD
EXTERN SignCallback:DWORD
EXTERN Sign2Callback:DWORD
EXTERN CornerCallback:DWORD
EXTERN VertexCallback:DWORD
EXTERN FloatHalf:DWORD
EXTERN ParticleManager:DWORD
EXTERN FloatOne:DWORD
.code
PUBLIC ParticleRenderBlobs
ParticleRenderBlobs PROC
    push     ebx
    mov      ebx, esp
    sub      esp, 8
    and      esp, 0fffffff0h
    add      esp, 4
    push     ebp
    mov      ebp, dword ptr [ebx + 4]
    mov      dword ptr [esp + 4], ebp
    mov      ebp, esp
    sub      esp, 088h
    push     esi
    mov      esi, ecx
    mov      ecx, dword ptr [TilerFactory]
    push     edi
    call     FactoryGetTiler
    movss    xmm0, dword ptr [esi + 0a0h]
    mov      edi, dword ptr [ebx + 0ch]
    movss    dword ptr [ebp - 010h], xmm0
    movss    xmm0, dword ptr [esi + 0a4h]
    mov      dword ptr [ebp - 0ch], eax
    mov      eax, dword ptr [ebx + 014h]
    cmp      byte ptr [eax + 8], 0
    movss    dword ptr [ebp - 8], xmm0
    movss    xmm0, dword ptr [esi + 0a8h]
    movss    dword ptr [ebp - 4], xmm0
    je       SHORT L_68fad7
    mov      ecx, dword ptr [ebx + 8]
    push     ecx
    lea      edx, [eax + 0ch]
    push     edx
    lea      ecx, [esi + 06ch]
    push     ecx
    push     eax
    push     edi
    call     SetupParticleVisibility
    add      esp, 014h
L_68fad7:
    mov      esi, dword ptr [esi + 0ach]
    test     esi, esi
    js       SHORT L_68fb33
    mov      eax, dword ptr [edi + 07ch]
    dec      eax
    cmp      esi, eax
    jl       SHORT L_68faeb
    mov      esi, eax
L_68faeb:
    lea      eax, [esi + esi*4]
    shl      eax, 5
    add      eax, dword ptr [edi + 080h]
    movq     xmm0, qword ptr [eax]
    mov      edx, dword ptr [eax + 8]
    movq     qword ptr [ebp - 024h], xmm0
    movss    xmm0, dword ptr [ebp - 024h]
    mulss    xmm0, dword ptr [ebp - 010h]
    movss    dword ptr [ebp - 010h], xmm0
    movss    xmm0, dword ptr [ebp - 020h]
    mulss    xmm0, dword ptr [ebp - 8]
    movss    dword ptr [ebp - 8], xmm0
    mov      dword ptr [ebp - 01ch], edx
    movss    xmm0, dword ptr [ebp - 01ch]
    mulss    xmm0, dword ptr [ebp - 4]
    movss    dword ptr [ebp - 4], xmm0
L_68fb33:
    mov      eax, 1
    test     byte ptr [ParticleArrayGuard], al
    jne      SHORT L_68fb76
    or       dword ptr [ParticleArrayGuard], eax
    push     0200h
    mov      dword ptr [ParticleArrayCount], 0
    mov      dword ptr [ParticleArrayCapacity], 010h
    call     Allocate
    push     OFFSET ParticleArrayExitHandler
    mov      dword ptr [ParticleArrayData], eax
    call     AtExit
    add      esp, 8
L_68fb76:
    movss    xmm0, dword ptr [ebp - 8]
    mulss    xmm0, dword ptr [RadiusClampScale]
    comiss   xmm0, dword ptr [ebp - 4]
    ja       SHORT L_68fb8e
    movss    dword ptr [ebp - 4], xmm0
L_68fb8e:
    movss    xmm0, dword ptr [ebp - 010h]
    push     ecx
    movss    dword ptr [esp], xmm0
    call     SetCubeWidth
    movss    xmm0, dword ptr [ebp - 4]
    movss    dword ptr [esp], xmm0
    call     SetRenderRadius
    movss    xmm0, dword ptr [ebp - 8]
    movss    dword ptr [esp], xmm0
    call     SetCutoffRadius
    push     OFFSET SignCallback
    call     SetSignCallback
    push     OFFSET Sign2Callback
    call     SetSign2Callback
    push     OFFSET CornerCallback
    push     020h
    call     SetCornerCallback
    push     OFFSET VertexCallback
    call     SetVertexCallback
    mov      ecx, dword ptr [edi + 060h]
    add      esp, 018h
    call     GetMaterial
    mov      edx, dword ptr [ebx + 8]
    mov      dword ptr [ebp - 010h], eax
    mov      eax, dword ptr [ebx + 014h]
    push     eax
    lea      ecx, [ebp - 014h]
    push     ecx
    push     0
    push     edx
    mov      ecx, edi
    call     GetRenderList
    mov      esi, dword ptr [edi + 0f8h]
    mov      dword ptr [ebp - 4], eax
    mov      eax, dword ptr [edi + 0158h]
    shr      eax, 2
    mov      dword ptr [ebp - 018h], eax
    lea      eax, [ebp - 03ch]
    push     eax
    lea      ecx, [ebp - 048h]
    push     ecx
    mov      ecx, edi
    call     GetBounds
    movss    xmm3, dword ptr [FloatHalf]
    movss    xmm0, dword ptr [ebp - 03ch]
    movss    xmm1, dword ptr [ebp - 038h]
    movss    xmm2, dword ptr [ebp - 034h]
    addss    xmm0, dword ptr [ebp - 048h]
    addss    xmm1, dword ptr [ebp - 044h]
    addss    xmm2, dword ptr [ebp - 040h]
    mov      edx, dword ptr [ParticleManager]
    mulss    xmm0, xmm3
    movss    dword ptr [ebp - 030h], xmm0
    mulss    xmm1, xmm3
    movss    dword ptr [ebp - 02ch], xmm1
    mulss    xmm2, xmm3
    movss    dword ptr [ebp - 028h], xmm2
    mov      ecx, dword ptr [edx + 013ch]
    mov      eax, dword ptr [ecx]
    mov      eax, dword ptr [eax + 080h]
    lea      edx, [ebp - 030h]
    push     edx
    call     eax
    mov      ecx, dword ptr [ebx + 8]
    mov      edx, dword ptr [ecx]
    mov      edx, dword ptr [edx + 024h]
    lea      eax, [ebp - 030h]
    push     eax
    mov      eax, dword ptr [ebp - 010h]
    push     eax
    call     edx
    xorps    xmm0, xmm0
    push     1
    lea      eax, [ebx + 8]
    push     eax
    lea      ecx, [ebp - 060h]
    movss    dword ptr [ebp - 060h], xmm0
    movss    dword ptr [ebp - 05ch], xmm0
    movss    dword ptr [ebp - 058h], xmm0
    movss    dword ptr [ebp - 054h], xmm0
    push     ecx
    mov      edi, dword ptr [ebp - 0ch]
    mov      ecx, edi
    call     TilerBeginFrame
    mov      eax, dword ptr [ebp - 014h]
    cmp      dword ptr [ParticleArrayCount], eax
    jge      L_68fd57
L_68fcd4:
    lea      ecx, [ebp - 080h]
    call     ConstructParticle
    mov      edi, eax
    mov      eax, dword ptr [ParticleArrayCount]
    cmp      eax, dword ptr [ParticleArrayCapacity]
    jl       SHORT L_68fd11
    mov      edx, dword ptr [ParticleArrayData]
    lea      eax, [eax + eax + 2]
    mov      dword ptr [ParticleArrayCapacity], eax
    shl      eax, 5
    push     eax
    push     edx
    call     Reallocate
    mov      dword ptr [ParticleArrayData], eax
    mov      eax, dword ptr [ParticleArrayCount]
    add      esp, 8
L_68fd11:
    movq     xmm0, qword ptr [edi]
    shl      eax, 5
    add      eax, dword ptr [ParticleArrayData]
    movq     qword ptr [eax], xmm0
    movq     xmm0, qword ptr [edi + 8]
    movq     qword ptr [eax + 8], xmm0
    movq     xmm0, qword ptr [edi + 010h]
    movq     qword ptr [eax + 010h], xmm0
    movq     xmm0, qword ptr [edi + 018h]
    movq     qword ptr [eax + 018h], xmm0
    mov      ecx, dword ptr [ParticleArrayCount]
    mov      eax, dword ptr [ebp - 014h]
    inc      ecx
    mov      dword ptr [ParticleArrayCount], ecx
    cmp      ecx, eax
    jl       SHORT L_68fcd4
    mov      edi, dword ptr [ebp - 0ch]
L_68fd57:
    xor      ecx, ecx
    mov      dword ptr [ebp - 8], ecx
    cmp      eax, ecx
    jle      NEAR PTR L_68fde0
    mov      edi, dword ptr [ebp - 4]
    mov      dword ptr [ebp - 010h], ecx
    add      edi, 4
    db 08dh, 049h, 00h ; alignment nop
L_68fd70:
    mov      ecx, dword ptr [edi - 010h]
    sub      edi, 010h
    movss    xmm2, dword ptr [FloatOne]
    mov      eax, ecx
    cdq      
    and      edx, 3
    add      eax, edx
    sar      eax, 2
    imul     eax, dword ptr [ebp - 018h]
    and      ecx, 3
    lea      edx, [ecx + eax*4]
    movss    xmm0, dword ptr [esi + edx*4 + 010h]
    lea      eax, [ecx + eax*4 + 8]
    movss    xmm1, dword ptr [esi + eax*4]
    fld      dword ptr [esi + edx*4]
    mov      eax, dword ptr [ebp - 010h]
    add      eax, dword ptr [ParticleArrayData]
    mov      ecx, dword ptr [ebp - 0ch]
    push     eax
    fstp     dword ptr [eax]
    movss    dword ptr [eax + 4], xmm0
    movss    dword ptr [eax + 8], xmm1
    movss    dword ptr [eax + 014h], xmm2
    movss    dword ptr [eax + 010h], xmm2
    call     TilerInsertParticle
    mov      eax, dword ptr [ebp - 8]
    add      dword ptr [ebp - 010h], 020h
    inc      eax
    mov      dword ptr [ebp - 8], eax
    cmp      eax, dword ptr [ebp - 014h]
    jl       SHORT L_68fd70
    mov      edi, dword ptr [ebp - 0ch]
L_68fde0:
    mov      ecx, edi
    call     TilerDrawSurface
    mov      ecx, edi
    call     TilerEndFrame
    mov      ecx, dword ptr [TilerFactory]
    push     edi
    call     FactoryReturnTiler
    pop      edi
    pop      esi
    mov      esp, ebp
    pop      ebp
    mov      esp, ebx
    pop      ebx
    ret      010h
ParticleRenderBlobs ENDP
END
