; GenerateExtendedData, distance sorting with particle normals.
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
PUBLIC ParticleGenerateNormalsDistance
ParticleGenerateNormalsDistance PROC
    push     ebx
    mov      ebx, esp
    sub      esp, 8
    and      esp, 0fffffff0h
    add      esp, 4
    push     ebp
    mov      ebp, dword ptr [ebx + 4]
    mov      dword ptr [esp + 4], ebp
    mov      ebp, esp
    sub      esp, 0118h
    push     esi
    push     edi
    mov      ecx, dword ptr [ebx + 024h]
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 0158h]
    mov      eax, dword ptr [ecx + 0f8h]
    mov      dword ptr [ebp - 04ch], eax
    shr      edx, 3
    mov      dword ptr [ebp - 048h], edx
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 0170h]
    mov      eax, dword ptr [ecx + 0114h]
    mov      dword ptr [ebp - 064h], eax
    mov      eax, dword ptr [ecx + 0164h]
    shr      eax, 2
    mov      dword ptr [ebp - 030h], eax
    mov      eax, dword ptr [ecx + 0104h]
    mov      dword ptr [ebp - 034h], eax
    mov      eax, dword ptr [ecx + 0168h]
    shr      eax, 2
    mov      dword ptr [ebp - 038h], eax
    mov      eax, dword ptr [ecx + 0188h]
    shr      eax, 2
    movaps   xmm0, xmmword ptr [ecx + 020h]
    mov      dword ptr [ebp - 028h], eax
    mov      eax, dword ptr [ecx + 0128h]
    mov      dword ptr [ebp - 02ch], eax
    mov      eax, dword ptr [ecx + 017ch]
    shr      eax, 2
    shr      edx, 3
    mov      dword ptr [ebp - 018h], eax
    mov      eax, dword ptr [ecx + 018ch]
    mov      dword ptr [ebp - 020h], edx
    mov      edx, dword ptr [ecx + 0110h]
    shr      eax, 2
    mov      dword ptr [ebp - 024h], edx
    mov      edx, dword ptr [ecx + 0138h]
    mov      dword ptr [ebp - 010h], eax
    mov      eax, dword ptr [ecx + 012ch]
    mov      dword ptr [ebp - 070h], edx
    mov      edx, dword ptr [ecx + 0108h]
    movaps   xmmword ptr [ebp - 0b0h], xmm0
    movss    xmm0, dword ptr [Scalar256]
    mov      dword ptr [ebp - 014h], eax
    mov      eax, dword ptr [ecx + 0178h]
    mov      dword ptr [ebp - 03ch], edx
    mov      edx, dword ptr [ecx + 011ch]
    shufps   xmm0, xmm0, 0
    shr      eax, 2
    movaps   xmmword ptr [ebp - 0d0h], xmm0
    movss    xmm0, dword ptr [ebx + 010h]
    mov      dword ptr [ebp - 01ch], edx
    mov      edx, dword ptr [ecx + 0118h]
    mov      dword ptr [ebp - 040h], eax
    shufps   xmm0, xmm0, 0
    movaps   xmmword ptr [ebp - 0110h], xmm0
    movss    xmm0, dword ptr [ebx + 014h]
    mov      dword ptr [ebp - 044h], edx
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 01ach]
    mov      eax, dword ptr [ecx + 044h]
    shufps   xmm0, xmm0, 0
    movaps   xmmword ptr [ebp - 0100h], xmm0
    movss    xmm0, dword ptr [ebx + 018h]
    mov      esi, dword ptr [ecx + 0174h]
    shufps   xmm0, xmm0, 0
    movaps   xmmword ptr [ebp - 0f0h], xmm0
    mov      edi, dword ptr [ecx + 0198h]
    mov      dword ptr [ebp - 0ch], eax
    mov      eax, dword ptr [ebx + 020h]
    movss    xmm0, dword ptr [eax]
    shufps   xmm0, xmm0, 0
    shr      esi, 2
    shr      edi, 2
    shr      edx, 3
    movaps   xmmword ptr [ebp - 0c0h], xmm0
    movss    xmm0, dword ptr [eax + 4]
    mov      dword ptr [ebp - 058h], edx
    mov      edx, dword ptr [ecx + 014ch]
    shufps   xmm0, xmm0, 0
    movaps   xmmword ptr [ebp - 0e0h], xmm0
    mov      cl, byte ptr [eax + 8]
    mov      eax, dword ptr [ebp - 058h]
    lea      eax, [eax + eax*2]
    shl      eax, 4
    mov      dword ptr [ebp - 068h], eax
    mov      eax, dword ptr [ebp - 048h]
    lea      eax, [eax + eax*2]
    shl      eax, 4
    mov      dword ptr [ebp - 074h], eax
    mov      eax, dword ptr [ebp - 030h]
    shl      eax, 4
    mov      dword ptr [ebp - 088h], eax
    mov      eax, dword ptr [ebp - 028h]
    shl      eax, 4
    movss    xmm4, dword ptr [Scalar255]
    mov      dword ptr [ebp - 080h], eax
    mov      eax, dword ptr [ebp - 038h]
    shl      eax, 4
    mov      dword ptr [ebp - 07ch], eax
    mov      eax, dword ptr [ebp - 018h]
    shl      eax, 4
    mov      dword ptr [ebp - 084h], eax
    mov      eax, dword ptr [ebp - 010h]
    shl      eax, 4
    shl      edi, 4
    mov      dword ptr [ebp - 054h], eax
    mov      eax, dword ptr [ebp - 040h]
    mov      dword ptr [ebp - 050h], edi
    mov      edi, dword ptr [ebp - 020h]
    shl      eax, 4
    mov      byte ptr [ebp - 1], cl
    mov      ecx, dword ptr [ebx + 0ch]
    mov      dword ptr [ebp - 058h], eax
    mov      eax, dword ptr [ebx + 8]
    shl      esi, 4
    lea      edi, [edi + edi*2]
    add      ecx, 8
    shl      edi, 4
    shufps   xmm4, xmm4, 0
    mov      dword ptr [ebp - 078h], esi
    mov      dword ptr [ebp - 8], ecx
    add      eax, 8
    jmp      SHORT L_694a83
L_694a80:
    mov      ecx, dword ptr [ebp - 8]
L_694a83:
    cmp      byte ptr [ebp - 1], 0
    lea      esi, [eax - 8]
    mov      dword ptr [ecx - 8], esi
    lea      esi, [eax - 4]
    mov      dword ptr [ecx - 4], esi
    mov      dword ptr [ecx], eax
    lea      esi, [eax + 4]
    mov      dword ptr [ecx + 4], esi
    mov      ecx, dword ptr [ebp - 070h]
    movaps   xmm3, xmmword ptr [ecx]
    mov      ecx, dword ptr [ebp - 064h]
    mulps    xmm3, xmmword ptr [ecx]
    mov      ecx, dword ptr [ebp - 034h]
    movaps   xmm0, xmmword ptr [ecx]
    movaps   xmmword ptr [ebp - 0a0h], xmm0
    je       SHORT L_694adf
    mulps    xmm3, xmmword ptr [ebp - 0c0h]
    movaps   xmm1, xmmword ptr [FourOnes]
    mulps    xmm0, xmmword ptr [ebp - 0e0h]
    minps    xmm1, xmm3
    movaps   xmm3, xmmword ptr [FourZeros]
    maxps    xmm3, xmm1
    movaps   xmmword ptr [ebp - 0a0h], xmm0
L_694adf:
    cmp      dword ptr [ebp - 010h], 0
    mov      ecx, dword ptr [ebp - 04ch]
    movaps   xmm6, xmmword ptr [ecx + 010h]
    movaps   xmm5, xmmword ptr [ecx]
    movaps   xmm2, xmmword ptr [ecx + 020h]
    subps    xmm2, xmmword ptr [ebp - 0f0h]
    mov      esi, dword ptr [ebp - 024h]
    mulps    xmm2, xmm2
    movaps   xmm1, xmm6
    subps    xmm1, xmmword ptr [ebp - 0100h]
    mulps    xmm1, xmm1
    addps    xmm2, xmm1
    movaps   xmm1, xmmword ptr [esi]
    mulps    xmm1, xmm4
    movaps   xmm0, xmm5
    subps    xmm0, xmmword ptr [ebp - 0110h]
    mulps    xmm0, xmm0
    addps    xmm2, xmm0
    movaps   xmm0, xmmword ptr [ecx + 020h]
    movaps   xmmword ptr [eax + 028h], xmm0
    movaps   xmm0, xmmword ptr [Four8388608]
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax + 048h], xmm1
    movaps   xmm1, xmmword ptr [esi + 010h]
    mulps    xmm1, xmm4
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax + 058h], xmm1
    movaps   xmm1, xmmword ptr [esi + 020h]
    mov      esi, dword ptr [ebp - 044h]
    mulps    xmm1, xmm4
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax - 8], xmm2
    movaps   xmm2, xmmword ptr [ebp - 0b0h]
    subps    xmm2, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 03ch]
    movaps   xmmword ptr [eax + 068h], xmm1
    movaps   xmm1, xmmword ptr [ebp - 0a0h]
    movaps   xmmword ptr [eax + 078h], xmm1
    movaps   xmm1, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 02ch]
    mulps    xmm3, xmm4
    movaps   xmmword ptr [eax + 0a8h], xmm1
    movaps   xmm1, xmmword ptr [esi]
    addps    xmm3, xmm0
    movaps   xmmword ptr [eax + 8], xmm5
    movaps   xmmword ptr [eax + 018h], xmm6
    movaps   xmmword ptr [eax + 038h], xmm3
    movaps   xmmword ptr [eax + 088h], xmm2
    movaps   xmmword ptr [eax + 0b8h], xmm1
    je       SHORT L_694bbc
    mov      esi, dword ptr [ebp - 014h]
    movaps   xmm1, xmmword ptr [ebp - 0d0h]
    mulps    xmm1, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 01ch]
    addps    xmm1, xmmword ptr [esi]
    jmp      SHORT L_694bc2
L_694bbc:
    mov      esi, dword ptr [ebp - 01ch]
    movaps   xmm1, xmmword ptr [esi]
L_694bc2:
    add      ecx, dword ptr [ebp - 074h]
    sub      dword ptr [ebp - 0ch], 4
    add      dword ptr [ebp - 8], 010h
    add      dword ptr [ebp - 024h], edi
    mov      dword ptr [ebp - 04ch], ecx
    mov      ecx, dword ptr [ebp - 078h]
    add      dword ptr [ebp - 064h], ecx
    mov      ecx, dword ptr [ebp - 050h]
    add      dword ptr [ebp - 070h], ecx
    mov      ecx, dword ptr [ebp - 088h]
    add      dword ptr [ebp - 034h], ecx
    mov      ecx, dword ptr [ebp - 080h]
    add      dword ptr [ebp - 02ch], ecx
    mov      ecx, dword ptr [ebp - 07ch]
    add      dword ptr [ebp - 03ch], ecx
    mov      ecx, dword ptr [ebp - 084h]
    add      dword ptr [ebp - 01ch], ecx
    mov      ecx, dword ptr [ebp - 054h]
    add      dword ptr [ebp - 014h], ecx
    mov      ecx, dword ptr [ebp - 058h]
    add      dword ptr [ebp - 044h], ecx
    addps    xmm1, xmm0
    movaps   xmm0, xmmword ptr [edx]
    movaps   xmmword ptr [eax + 0c8h], xmm0
    movaps   xmm0, xmmword ptr [edx + 010h]
    movaps   xmmword ptr [eax + 0d8h], xmm0
    movaps   xmm0, xmmword ptr [edx + 020h]
    add      edx, dword ptr [ebp - 068h]
    movaps   xmmword ptr [eax + 098h], xmm1
    movaps   xmmword ptr [eax + 0e8h], xmm0
    add      eax, 0100h
    cmp      dword ptr [ebp - 0ch], 0
    jg       L_694a80
    pop      edi
    pop      esi
    mov      esp, ebp
    pop      ebp
    mov      esp, ebx
    pop      ebx
    ret      
ParticleGenerateNormalsDistance ENDP
END
