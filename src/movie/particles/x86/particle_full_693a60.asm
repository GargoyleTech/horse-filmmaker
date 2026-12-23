; GenerateExtendedData, distance sorting and full particle render data.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN Scalar256:DWORD
EXTERN Scalar255:DWORD
EXTERN FourOnes:DWORD
EXTERN FourZeros:DWORD
EXTERN Four8388608:DWORD
.code
PUBLIC ParticleGenerateFullDistance
ParticleGenerateFullDistance PROC
    push     ebx
    mov      ebx, esp
    sub      esp, 8
    and      esp, 0fffffff0h
    add      esp, 4
    push     ebp
    mov      ebp, dword ptr [ebx + 4]
    mov      dword ptr [esp + 4], ebp
    mov      ebp, esp
    sub      esp, 0108h
    push     esi
    push     edi
    mov      ecx, dword ptr [ebx + 024h]
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 0158h]
    mov      eax, dword ptr [ecx + 0f8h]
    shr      edx, 3
    mov      dword ptr [ebp - 040h], edx
    mov      dword ptr [ebp - 044h], eax
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 0170h]
    shr      edx, 3
    mov      dword ptr [ebp - 020h], edx
    mov      edx, dword ptr [ecx + 0110h]
    mov      dword ptr [ebp - 024h], edx
    mov      edx, dword ptr [ecx + 0114h]
    mov      dword ptr [ebp - 050h], edx
    mov      edx, dword ptr [ecx + 0138h]
    mov      dword ptr [ebp - 058h], edx
    mov      edx, dword ptr [ecx + 0104h]
    mov      dword ptr [ebp - 064h], edx
    mov      edx, dword ptr [ecx + 0168h]
    shr      edx, 2
    mov      dword ptr [ebp - 038h], edx
    mov      edx, dword ptr [ecx + 0108h]
    movaps   xmm0, xmmword ptr [ecx + 020h]
    mov      eax, dword ptr [ecx + 0174h]
    mov      dword ptr [ebp - 03ch], edx
    mov      edx, dword ptr [ecx + 0188h]
    shr      edx, 2
    mov      dword ptr [ebp - 030h], edx
    mov      edx, dword ptr [ecx + 0128h]
    mov      dword ptr [ebp - 034h], edx
    mov      edx, dword ptr [ecx + 017ch]
    shr      edx, 2
    mov      dword ptr [ebp - 010h], edx
    mov      edx, dword ptr [ecx + 011ch]
    mov      dword ptr [ebp - 014h], edx
    mov      edx, dword ptr [ecx + 018ch]
    movaps   xmmword ptr [ebp - 0a0h], xmm0
    movss    xmm0, dword ptr [Scalar256]
    movss    xmm4, dword ptr [Scalar255]
    shr      edx, 2
    shufps   xmm0, xmm0, 0
    mov      dword ptr [ebp - 018h], edx
    mov      edx, dword ptr [ecx + 012ch]
    movaps   xmmword ptr [ebp - 0c0h], xmm0
    movss    xmm0, dword ptr [ebx + 010h]
    mov      esi, dword ptr [ecx + 0198h]
    shufps   xmm0, xmm0, 0
    mov      dword ptr [ebp - 01ch], edx
    mov      edx, dword ptr [ecx + 0178h]
    mov      edi, dword ptr [ecx + 0164h]
    movaps   xmmword ptr [ebp - 0100h], xmm0
    movss    xmm0, dword ptr [ebx + 014h]
    shufps   xmm0, xmm0, 0
    shr      eax, 2
    shr      esi, 2
    shr      edi, 2
    shr      edx, 2
    movaps   xmmword ptr [ebp - 0f0h], xmm0
    movss    xmm0, dword ptr [ebx + 018h]
    mov      dword ptr [ebp - 028h], edx
    mov      edx, dword ptr [ecx + 0118h]
    shufps   xmm0, xmm0, 0
    mov      dword ptr [ebp - 02ch], edx
    mov      edx, dword ptr [ecx + 044h]
    mov      ecx, dword ptr [ebx + 020h]
    movaps   xmmword ptr [ebp - 0e0h], xmm0
    movss    xmm0, dword ptr [ecx]
    shufps   xmm0, xmm0, 0
    movaps   xmmword ptr [ebp - 0b0h], xmm0
    movss    xmm0, dword ptr [ecx + 4]
    mov      cl, byte ptr [ecx + 8]
    mov      byte ptr [ebp - 1], cl
    mov      ecx, dword ptr [ebp - 040h]
    shufps   xmm0, xmm0, 0
    mov      dword ptr [ebp - 8], edx
    movaps   xmmword ptr [ebp - 0d0h], xmm0
    shufps   xmm4, xmm4, 0
    lea      ecx, [ecx + ecx*2]
    shl      eax, 4
    mov      dword ptr [ebp - 06ch], eax
    mov      eax, dword ptr [ebp - 030h]
    mov      edx, dword ptr [ebx + 0ch]
    shl      eax, 4
    mov      dword ptr [ebp - 048h], eax
    mov      eax, dword ptr [ebp - 038h]
    shl      eax, 4
    mov      dword ptr [ebp - 070h], eax
    mov      eax, dword ptr [ebp - 010h]
    shl      eax, 4
    mov      dword ptr [ebp - 068h], eax
    mov      eax, dword ptr [ebp - 018h]
    shl      eax, 4
    shl      edi, 4
    mov      dword ptr [ebp - 07ch], eax
    mov      eax, dword ptr [ebp - 028h]
    mov      dword ptr [ebp - 074h], edi
    mov      edi, dword ptr [ebp - 020h]
    shl      eax, 4
    mov      dword ptr [ebp - 078h], eax
    mov      eax, dword ptr [ebx + 8]
    shl      esi, 4
    lea      edi, [edi + edi*2]
    add      edx, 8
    shl      ecx, 4
    shl      edi, 4
    mov      dword ptr [ebp - 05ch], esi
    mov      dword ptr [ebp - 0ch], edx
    add      eax, 8
    jmp      SHORT L_693c43
    mov      edi, edi
L_693c40:
    mov      edx, dword ptr [ebp - 0ch]
L_693c43:
    cmp      byte ptr [ebp - 1], 0
    lea      esi, [eax - 8]
    mov      dword ptr [edx - 8], esi
    lea      esi, [eax - 4]
    mov      dword ptr [edx - 4], esi
    mov      dword ptr [edx], eax
    lea      esi, [eax + 4]
    mov      dword ptr [edx + 4], esi
    mov      edx, dword ptr [ebp - 058h]
    movaps   xmm3, xmmword ptr [edx]
    mov      edx, dword ptr [ebp - 050h]
    mulps    xmm3, xmmword ptr [edx]
    mov      edx, dword ptr [ebp - 064h]
    movaps   xmm0, xmmword ptr [edx]
    movaps   xmmword ptr [ebp - 090h], xmm0
    je       SHORT L_693c9f
    mulps    xmm3, xmmword ptr [ebp - 0b0h]
    movaps   xmm1, xmmword ptr [FourOnes]
    mulps    xmm0, xmmword ptr [ebp - 0d0h]
    minps    xmm1, xmm3
    movaps   xmm3, xmmword ptr [FourZeros]
    maxps    xmm3, xmm1
    movaps   xmmword ptr [ebp - 090h], xmm0
L_693c9f:
    cmp      dword ptr [ebp - 018h], 0
    mov      edx, dword ptr [ebp - 044h]
    movaps   xmm6, xmmword ptr [edx + 010h]
    movaps   xmm5, xmmword ptr [edx]
    movaps   xmm2, xmmword ptr [edx + 020h]
    subps    xmm2, xmmword ptr [ebp - 0e0h]
    mov      esi, dword ptr [ebp - 024h]
    mulps    xmm2, xmm2
    movaps   xmm1, xmm6
    subps    xmm1, xmmword ptr [ebp - 0f0h]
    mulps    xmm1, xmm1
    addps    xmm2, xmm1
    movaps   xmm1, xmmword ptr [esi]
    mulps    xmm1, xmm4
    movaps   xmm0, xmm5
    subps    xmm0, xmmword ptr [ebp - 0100h]
    mulps    xmm0, xmm0
    addps    xmm2, xmm0
    movaps   xmm0, xmmword ptr [edx + 020h]
    movaps   xmmword ptr [eax + 028h], xmm0
    movaps   xmm0, xmmword ptr [Four8388608]
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax + 048h], xmm1
    movaps   xmm1, xmmword ptr [esi + 010h]
    mulps    xmm1, xmm4
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax + 058h], xmm1
    movaps   xmm1, xmmword ptr [esi + 020h]
    mov      esi, dword ptr [ebp - 02ch]
    mulps    xmm1, xmm4
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax - 8], xmm2
    movaps   xmm2, xmmword ptr [ebp - 0a0h]
    subps    xmm2, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 03ch]
    movaps   xmmword ptr [eax + 068h], xmm1
    movaps   xmm1, xmmword ptr [ebp - 090h]
    movaps   xmmword ptr [eax + 078h], xmm1
    movaps   xmm1, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 034h]
    mulps    xmm3, xmm4
    movaps   xmmword ptr [eax + 0a8h], xmm1
    movaps   xmm1, xmmword ptr [esi]
    addps    xmm3, xmm0
    movaps   xmmword ptr [eax + 8], xmm5
    movaps   xmmword ptr [eax + 018h], xmm6
    movaps   xmmword ptr [eax + 038h], xmm3
    movaps   xmmword ptr [eax + 088h], xmm2
    movaps   xmmword ptr [eax + 0b8h], xmm1
    je       SHORT L_693d7c
    mov      esi, dword ptr [ebp - 01ch]
    movaps   xmm1, xmmword ptr [ebp - 0c0h]
    mulps    xmm1, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 014h]
    addps    xmm1, xmmword ptr [esi]
    jmp      SHORT L_693d82
L_693d7c:
    mov      esi, dword ptr [ebp - 014h]
    movaps   xmm1, xmmword ptr [esi]
L_693d82:
    add      edx, ecx
    sub      dword ptr [ebp - 8], 4
    add      dword ptr [ebp - 0ch], 010h
    add      dword ptr [ebp - 024h], edi
    mov      dword ptr [ebp - 044h], edx
    mov      edx, dword ptr [ebp - 06ch]
    add      dword ptr [ebp - 050h], edx
    mov      edx, dword ptr [ebp - 05ch]
    add      dword ptr [ebp - 058h], edx
    mov      edx, dword ptr [ebp - 074h]
    add      dword ptr [ebp - 064h], edx
    mov      edx, dword ptr [ebp - 048h]
    add      dword ptr [ebp - 034h], edx
    mov      edx, dword ptr [ebp - 070h]
    add      dword ptr [ebp - 03ch], edx
    mov      edx, dword ptr [ebp - 068h]
    add      dword ptr [ebp - 014h], edx
    mov      edx, dword ptr [ebp - 07ch]
    add      dword ptr [ebp - 01ch], edx
    mov      edx, dword ptr [ebp - 078h]
    add      dword ptr [ebp - 02ch], edx
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax + 098h], xmm1
    add      eax, 0d0h
    cmp      dword ptr [ebp - 8], 0
    jg       L_693c40
    pop      edi
    pop      esi
    mov      esp, ebp
    pop      ebp
    mov      esp, ebx
    pop      ebx
    ret      
ParticleGenerateFullDistance ENDP
END
