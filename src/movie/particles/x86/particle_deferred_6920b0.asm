; C_OP_RenderDeferredLight::Render; the manager supplies deferred-light callbacks.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN FloatMinusOne:DWORD
EXTERN ParticleSystemManager:DWORD
.code
PUBLIC ParticleRenderDeferredLight
ParticleRenderDeferredLight PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 040h
    push     ebx
    push     esi
    mov      esi, dword ptr [ebp + 8]
    test     byte ptr [esi + 0350h], 4
    push     edi
    mov      edi, ecx
    jne      L_692501
    mov      ebx, dword ptr [ebp + 0ch]
    lea      eax, [ebx + 0dh]
    mov      ecx, 040h
L_6920d6:
    mov      byte ptr [eax], 0
    add      eax, 010h
    dec      ecx
    jne      SHORT L_6920d6
    cmp      byte ptr [ebx + 0404h], cl
    je       L_6924bc
    mov      dword ptr [ebp - 014h], ecx
    cmp      dword ptr [esi + 044h], ecx
    jle      L_6924bc
    movss    xmm5, dword ptr [FloatMinusOne]
    nop      
L_692100:
    mov      ebx, dword ptr [esi + 0124h]
    mov      eax, ecx
    cdq      
    and      edx, 3
    add      eax, edx
    mov      edx, dword ptr [esi + 0184h]
    sar      eax, 2
    imul     edx, eax
    and      ecx, 3
    add      edx, ecx
    mov      edx, dword ptr [ebx + edx*4]
    mov      ebx, dword ptr [ebp + 0ch]
    mov      dword ptr [ebp - 0ch], edx
    xor      edx, edx
    add      ebx, 0ch
    mov      dword ptr [ebp - 018h], eax
    mov      dword ptr [ebp - 010h], ecx
    mov      dword ptr [ebp + 8], 0ffffffffh
    mov      dword ptr [ebp - 8], edx
    mov      dword ptr [ebp - 4], ebx
L_692140:
    cmp      byte ptr [ebx], 1
    jne      SHORT L_692150
    mov      edx, dword ptr [ebp - 0ch]
    cmp      dword ptr [ebx - 8], edx
    mov      edx, dword ptr [ebp - 8]
    je       SHORT L_692175
L_692150:
    cmp      dword ptr [ebp + 8], -1
    jne      SHORT L_692161
    mov      ebx, dword ptr [ebp - 4]
    cmp      byte ptr [ebx], 0
    jne      SHORT L_692161
    mov      dword ptr [ebp + 8], edx
L_692161:
    mov      ebx, dword ptr [ebp - 4]
    inc      edx
    add      ebx, 010h
    mov      dword ptr [ebp - 8], edx
    mov      dword ptr [ebp - 4], ebx
    cmp      edx, 040h
    jl       SHORT L_692140
    jmp      SHORT L_69217a
L_692175:
    cmp      edx, -1
    jne      SHORT L_6921a2
L_69217a:
    mov      edx, dword ptr [ebp + 8]
    cmp      edx, -1
    je       L_6924a9
    mov      ebx, dword ptr [ebp - 0ch]
    mov      dword ptr [ebp + 8], edx
    shl      edx, 4
    add      edx, dword ptr [ebp + 0ch]
    mov      byte ptr [edx + 0ch], 1
    mov      dword ptr [edx + 4], ebx
    mov      dword ptr [edx], 0
    mov      edx, dword ptr [ebp + 8]
L_6921a2:
    shl      edx, 4
    add      edx, dword ptr [ebp + 0ch]
    mov      byte ptr [edx + 0dh], 1
    mov      ebx, dword ptr [esi + 0f8h]
    mov      dword ptr [ebp + 8], edx
    mov      edx, dword ptr [esi + 0158h]
    imul     edx, eax
    add      edx, ecx
    movss    xmm0, dword ptr [ebx + edx*4]
    lea      edx, [ebx + edx*4]
    mov      ebx, dword ptr [esi + 0110h]
    movss    dword ptr [ebp - 030h], xmm0
    movss    xmm0, dword ptr [edx + 010h]
    movss    dword ptr [ebp - 02ch], xmm0
    movss    xmm0, dword ptr [edx + 020h]
    mov      edx, dword ptr [esi + 0170h]
    imul     edx, eax
    add      edx, ecx
    lea      edx, [ebx + edx*4]
    mov      ebx, dword ptr [esi + 0104h]
    mov      dword ptr [ebp - 8], edx
    mov      edx, dword ptr [esi + 0164h]
    imul     edx, eax
    add      edx, ecx
    lea      edx, [ebx + edx*4]
    mov      ebx, dword ptr [esi + 014ch]
    movss    xmm2, dword ptr [edi + 0c4h]
    movss    xmm3, dword ptr [edi + 0c8h]
    mov      dword ptr [ebp - 0ch], edx
    mov      edx, dword ptr [esi + 01ach]
    imul     edx, eax
    movss    dword ptr [ebp - 028h], xmm0
    add      edx, ecx
    movss    xmm1, dword ptr [ebx + edx*4]
    lea      edx, [ebx + edx*4]
    mov      ebx, dword ptr [ebp - 8]
    mulss    xmm2, dword ptr [ebx + 010h]
    mulss    xmm3, dword ptr [ebx + 020h]
    movss    dword ptr [ebp - 024h], xmm1
    movss    xmm1, dword ptr [edx + 010h]
    movss    dword ptr [ebp - 020h], xmm1
    movss    xmm1, dword ptr [edx + 020h]
    mov      edx, dword ptr [esi + 0198h]
    movss    dword ptr [ebp - 01ch], xmm1
    imul     edx, eax
    movss    xmm1, dword ptr [edi + 0c0h]
    mulss    xmm1, dword ptr [ebx]
    mov      ebx, dword ptr [esi + 0174h]
    imul     ebx, eax
    add      ebx, dword ptr [ebp - 010h]
    mov      eax, dword ptr [esi + 0114h]
    add      edx, ecx
    cmp      byte ptr [edi + 0a1h], 0
    mov      ecx, dword ptr [esi + 0138h]
    movss    xmm0, dword ptr [ecx + edx*4]
    mulss    xmm0, dword ptr [eax + ebx*4]
    mulss    xmm0, dword ptr [edi + 0a8h]
    movss    dword ptr [ebp - 040h], xmm1
    movss    dword ptr [ebp - 03ch], xmm2
    movss    dword ptr [ebp - 038h], xmm3
    movss    dword ptr [ebp - 034h], xmm0
    je       L_692403
    mov      ecx, dword ptr [ebp + 0ch]
    cmp      dword ptr [ecx + 0400h], 0
    je       L_692403
    mov      eax, dword ptr [ebp - 018h]
    mov      edx, dword ptr [esi + 0168h]
    mov      ecx, dword ptr [ebp - 010h]
    imul     edx, eax
    mov      ebx, dword ptr [esi + 0108h]
    add      edx, ecx
    cmp      byte ptr [edi + 0a0h], 0
    lea      edx, [ebx + edx*4]
    mov      dword ptr [ebp - 018h], edx
    je       SHORT L_692352
    mov      edx, dword ptr [edi + 0cch]
    mov      ebx, dword ptr [esi + edx*4 + 0158h]
    mov      edx, dword ptr [esi + edx*4 + 0f8h]
    imul     ebx, eax
    add      ebx, ecx
    movss    xmm5, dword ptr [edx + ebx*4]
    mov      edx, dword ptr [edi + 0d0h]
    mov      ebx, dword ptr [esi + edx*4 + 0158h]
    mov      edx, dword ptr [esi + edx*4 + 0f8h]
    imul     ebx, eax
    add      ebx, ecx
    movss    xmm1, dword ptr [edx + ebx*4]
    mov      edx, dword ptr [edi + 0d4h]
    mov      ebx, dword ptr [esi + edx*4 + 0158h]
    imul     ebx, eax
    mov      eax, dword ptr [esi + edx*4 + 0f8h]
    add      ebx, ecx
    movss    xmm0, dword ptr [eax + ebx*4]
    jmp      SHORT L_692358
L_692352:
    movaps   xmm0, xmm5
    movaps   xmm1, xmm5
L_692358:
    mov      eax, dword ptr [ebp + 8]
    mov      ebx, dword ptr [ebp - 01ch]
    mov      ecx, dword ptr [ParticleSystemManager]
    mov      ecx, dword ptr [ecx + 013ch]
    push     eax
    mov      eax, dword ptr [ebp - 018h]
    movss    xmm2, dword ptr [eax]
    sub      esp, 020h
    movss    dword ptr [esp + 01ch], xmm2
    movss    dword ptr [esp + 018h], xmm0
    movss    xmm0, dword ptr [edi + 0b8h]
    movss    dword ptr [esp + 014h], xmm1
    mov      edx, dword ptr [ecx]
    movss    dword ptr [esp + 010h], xmm5
    movss    dword ptr [esp + 0ch], xmm0
    movq     xmm0, qword ptr [ebp - 024h]
    mov      eax, esp
    movq     qword ptr [eax], xmm0
    movss    xmm0, dword ptr [edi + 0b4h]
    mov      dword ptr [eax + 8], ebx
    sub      esp, 0ch
    movss    dword ptr [esp + 8], xmm0
    movss    xmm0, dword ptr [edi + 0b0h]
    movss    dword ptr [esp + 4], xmm0
    movss    xmm0, dword ptr [edi + 0ach]
    movss    dword ptr [esp], xmm0
    movss    xmm0, dword ptr [edi + 0a4h]
    lea      eax, [ebp - 040h]
    push     eax
    mov      eax, dword ptr [ebp - 0ch]
    mulss    xmm0, dword ptr [eax]
    push     ecx
    lea      eax, [ebp - 030h]
    movss    dword ptr [esp], xmm0
    push     eax
    mov      eax, dword ptr [ebp + 0ch]
    mov      eax, dword ptr [eax + 0400h]
    push     eax
    jmp      L_692499
L_692403:
    mov      eax, dword ptr [ParticleSystemManager]
    mov      ecx, dword ptr [eax + 013ch]
    mov      eax, dword ptr [ebp + 8]
    movss    xmm0, dword ptr [edi + 0b8h]
    mov      ebx, dword ptr [ebp - 01ch]
    push     eax
    sub      esp, 020h
    movss    dword ptr [esp + 01ch], xmm5
    movss    dword ptr [esp + 018h], xmm5
    mov      edx, dword ptr [ecx]
    movss    dword ptr [esp + 014h], xmm5
    movss    dword ptr [esp + 010h], xmm5
    movss    dword ptr [esp + 0ch], xmm0
    movq     xmm0, qword ptr [ebp - 024h]
    mov      eax, esp
    movq     qword ptr [eax], xmm0
    movss    xmm0, dword ptr [edi + 0b4h]
    sub      esp, 0ch
    mov      dword ptr [eax + 8], ebx
    movss    dword ptr [esp + 8], xmm0
    movss    xmm0, dword ptr [edi + 0b0h]
    movss    dword ptr [esp + 4], xmm0
    movss    xmm0, dword ptr [edi + 0ach]
    movss    dword ptr [esp], xmm0
    movss    xmm0, dword ptr [edi + 0a4h]
    lea      eax, [ebp - 040h]
    push     eax
    mov      eax, dword ptr [ebp - 0ch]
    mulss    xmm0, dword ptr [eax]
    push     ecx
    movss    dword ptr [esp], xmm0
    lea      eax, [ebp - 030h]
    push     eax
    push     0
L_692499:
    mov      edx, dword ptr [edx + 0ach]
    call     edx
    movss    xmm5, dword ptr [FloatMinusOne]
L_6924a9:
    mov      ecx, dword ptr [ebp - 014h]
    inc      ecx
    mov      dword ptr [ebp - 014h], ecx
    cmp      ecx, dword ptr [esi + 044h]
    jl       L_692100
    mov      ebx, dword ptr [ebp + 0ch]
L_6924bc:
    mov      esi, ebx
    mov      edi, 040h
L_6924c3:
    cmp      byte ptr [esi + 0dh], 0
    jne      SHORT L_6924f4
    cmp      byte ptr [esi + 0ch], 1
    jne      SHORT L_6924f4
    cmp      dword ptr [esi], 0
    je       SHORT L_6924f4
    mov      eax, dword ptr [ParticleSystemManager]
    mov      ecx, dword ptr [eax + 013ch]
    mov      edx, dword ptr [ecx]
    mov      eax, dword ptr [edx + 0b0h]
    push     esi
    call     eax
    mov      dword ptr [esi], 0
    mov      byte ptr [esi + 0ch], 0
L_6924f4:
    add      esi, 010h
    dec      edi
    jne      SHORT L_6924c3
    mov      byte ptr [ebx + 0404h], 0
L_692501:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
ParticleRenderDeferredLight ENDP
END
