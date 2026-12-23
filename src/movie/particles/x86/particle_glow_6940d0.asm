; GenerateExtendedData, distance sort, per-particle glow.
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
PUBLIC ParticleGenerateGlowDistance
ParticleGenerateGlowDistance PROC
    push     ebx
    mov      ebx, esp
    sub      esp, 8
    and      esp, 0fffffff0h
    add      esp, 4
    push     ebp
    mov      ebp, dword ptr [ebx + 4]
    mov      dword ptr [esp + 4], ebp
    mov      ebp, esp
    sub      esp, 0128h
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
    mov      dword ptr [ebp - 06ch], eax
    mov      eax, dword ptr [ecx + 0164h]
    shr      eax, 2
    mov      dword ptr [ebp - 040h], eax
    mov      eax, dword ptr [ecx + 0104h]
    mov      dword ptr [ebp - 044h], eax
    mov      eax, dword ptr [ecx + 0168h]
    shr      eax, 2
    mov      dword ptr [ebp - 030h], eax
    mov      eax, dword ptr [ecx + 0188h]
    shr      eax, 2
    mov      dword ptr [ebp - 028h], eax
    mov      eax, dword ptr [ecx + 0128h]
    mov      dword ptr [ebp - 02ch], eax
    mov      eax, dword ptr [ecx + 017ch]
    shr      eax, 2
    mov      dword ptr [ebp - 018h], eax
    mov      eax, dword ptr [ecx + 018ch]
    shr      eax, 2
    movaps   xmm0, xmmword ptr [ecx + 020h]
    mov      dword ptr [ebp - 010h], eax
    mov      eax, dword ptr [ecx + 012ch]
    shr      edx, 3
    mov      dword ptr [ebp - 014h], eax
    mov      eax, dword ptr [ecx + 0178h]
    mov      dword ptr [ebp - 020h], edx
    mov      edx, dword ptr [ecx + 0110h]
    shr      eax, 2
    mov      dword ptr [ebp - 024h], edx
    mov      edx, dword ptr [ecx + 0138h]
    mov      dword ptr [ebp - 038h], eax
    mov      eax, dword ptr [ecx + 01b4h]
    mov      dword ptr [ebp - 078h], edx
    mov      edx, dword ptr [ecx + 0108h]
    shr      eax, 2
    mov      dword ptr [ebp - 034h], edx
    mov      edx, dword ptr [ecx + 011ch]
    mov      dword ptr [ebp - 050h], eax
    mov      eax, dword ptr [ecx + 0154h]
    mov      dword ptr [ebp - 01ch], edx
    mov      edx, dword ptr [ecx + 0118h]
    mov      dword ptr [ebp - 054h], eax
    movaps   xmmword ptr [ebp - 0c0h], xmm0
    movss    xmm0, dword ptr [Scalar256]
    mov      dword ptr [ebp - 03ch], edx
    shufps   xmm0, xmm0, 0
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 01b0h]
    mov      eax, dword ptr [ecx + 044h]
    movaps   xmmword ptr [ebp - 0e0h], xmm0
    movss    xmm0, dword ptr [ebx + 010h]
    shufps   xmm0, xmm0, 0
    mov      esi, dword ptr [ecx + 0174h]
    movaps   xmmword ptr [ebp - 0120h], xmm0
    movss    xmm0, dword ptr [ebx + 014h]
    mov      edi, dword ptr [ecx + 0198h]
    shufps   xmm0, xmm0, 0
    movaps   xmmword ptr [ebp - 0110h], xmm0
    movss    xmm0, dword ptr [ebx + 018h]
    shr      esi, 2
    shr      edi, 2
    shr      edx, 3
    mov      dword ptr [ebp - 0ch], eax
    mov      eax, dword ptr [ebx + 020h]
    shufps   xmm0, xmm0, 0
    mov      dword ptr [ebp - 08ch], edx
    mov      edx, dword ptr [ecx + 0150h]
    movaps   xmmword ptr [ebp - 0100h], xmm0
    movss    xmm0, dword ptr [eax]
    mov      cl, byte ptr [eax + 8]
    shufps   xmm0, xmm0, 0
    movaps   xmmword ptr [ebp - 0d0h], xmm0
    movss    xmm0, dword ptr [eax + 4]
    mov      eax, dword ptr [ebp - 08ch]
    lea      eax, [eax + eax*2]
    shl      eax, 4
    mov      dword ptr [ebp - 080h], eax
    mov      eax, dword ptr [ebp - 050h]
    shl      eax, 4
    mov      dword ptr [ebp - 088h], eax
    mov      eax, dword ptr [ebp - 048h]
    lea      eax, [eax + eax*2]
    shl      eax, 4
    mov      dword ptr [ebp - 064h], eax
    mov      eax, dword ptr [ebp - 040h]
    shl      eax, 4
    mov      dword ptr [ebp - 070h], eax
    mov      eax, dword ptr [ebp - 028h]
    shl      eax, 4
    movss    xmm4, dword ptr [Scalar255]
    mov      dword ptr [ebp - 094h], eax
    mov      eax, dword ptr [ebp - 030h]
    shl      eax, 4
    mov      dword ptr [ebp - 084h], eax
    mov      eax, dword ptr [ebp - 018h]
    shl      eax, 4
    mov      dword ptr [ebp - 05ch], eax
    mov      eax, dword ptr [ebp - 010h]
    shl      eax, 4
    shl      edi, 4
    mov      dword ptr [ebp - 060h], eax
    mov      eax, dword ptr [ebp - 038h]
    mov      dword ptr [ebp - 07ch], edi
    mov      edi, dword ptr [ebp - 020h]
    shl      eax, 4
    mov      byte ptr [ebp - 1], cl
    mov      ecx, dword ptr [ebx + 0ch]
    mov      dword ptr [ebp - 08ch], eax
    mov      eax, dword ptr [ebx + 8]
    shl      esi, 4
    lea      edi, [edi + edi*2]
    add      ecx, 8
    shufps   xmm0, xmm0, 0
    shl      edi, 4
    movaps   xmmword ptr [ebp - 0f0h], xmm0
    shufps   xmm4, xmm4, 0
    mov      dword ptr [ebp - 058h], esi
    mov      dword ptr [ebp - 8], ecx
    add      eax, 8
    jmp      SHORT L_694313
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; six-byte alignment nop
L_694310:
    mov      ecx, dword ptr [ebp - 8]
L_694313:
    cmp      byte ptr [ebp - 1], 0
    lea      esi, [eax - 8]
    mov      dword ptr [ecx - 8], esi
    lea      esi, [eax - 4]
    mov      dword ptr [ecx - 4], esi
    mov      dword ptr [ecx], eax
    lea      esi, [eax + 4]
    mov      dword ptr [ecx + 4], esi
    mov      ecx, dword ptr [ebp - 078h]
    movaps   xmm3, xmmword ptr [ecx]
    mov      ecx, dword ptr [ebp - 06ch]
    mulps    xmm3, xmmword ptr [ecx]
    mov      ecx, dword ptr [ebp - 044h]
    movaps   xmm0, xmmword ptr [ecx]
    movaps   xmmword ptr [ebp - 0b0h], xmm0
    je       SHORT L_69436f
    mulps    xmm3, xmmword ptr [ebp - 0d0h]
    movaps   xmm1, xmmword ptr [FourOnes]
    mulps    xmm0, xmmword ptr [ebp - 0f0h]
    minps    xmm1, xmm3
    movaps   xmm3, xmmword ptr [FourZeros]
    maxps    xmm3, xmm1
    movaps   xmmword ptr [ebp - 0b0h], xmm0
L_69436f:
    cmp      dword ptr [ebp - 010h], 0
    mov      ecx, dword ptr [ebp - 04ch]
    movaps   xmm6, xmmword ptr [ecx + 010h]
    movaps   xmm5, xmmword ptr [ecx]
    movaps   xmm2, xmmword ptr [ecx + 020h]
    subps    xmm2, xmmword ptr [ebp - 0100h]
    mov      esi, dword ptr [ebp - 024h]
    mulps    xmm2, xmm2
    movaps   xmm1, xmm6
    subps    xmm1, xmmword ptr [ebp - 0110h]
    mulps    xmm1, xmm1
    addps    xmm2, xmm1
    movaps   xmm1, xmmword ptr [esi]
    mulps    xmm1, xmm4
    movaps   xmm0, xmm5
    subps    xmm0, xmmword ptr [ebp - 0120h]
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
    mov      esi, dword ptr [ebp - 03ch]
    mulps    xmm1, xmm4
    addps    xmm1, xmm0
    movaps   xmmword ptr [eax - 8], xmm2
    movaps   xmm2, xmmword ptr [ebp - 0c0h]
    subps    xmm2, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 034h]
    movaps   xmmword ptr [eax + 068h], xmm1
    movaps   xmm1, xmmword ptr [ebp - 0b0h]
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
    je       SHORT L_69444c
    mov      esi, dword ptr [ebp - 014h]
    movaps   xmm1, xmmword ptr [ebp - 0e0h]
    mulps    xmm1, xmmword ptr [esi]
    mov      esi, dword ptr [ebp - 01ch]
    addps    xmm1, xmmword ptr [esi]
    jmp      SHORT L_694452
L_69444c:
    mov      esi, dword ptr [ebp - 01ch]
    movaps   xmm1, xmmword ptr [esi]
L_694452:
    add      ecx, dword ptr [ebp - 064h]
    mov      esi, dword ptr [ebp - 054h]
    sub      dword ptr [ebp - 0ch], 4
    add      dword ptr [ebp - 8], 010h
    add      dword ptr [ebp - 024h], edi
    mov      dword ptr [ebp - 04ch], ecx
    mov      ecx, dword ptr [ebp - 058h]
    add      dword ptr [ebp - 06ch], ecx
    mov      ecx, dword ptr [ebp - 07ch]
    add      dword ptr [ebp - 078h], ecx
    mov      ecx, dword ptr [ebp - 070h]
    add      dword ptr [ebp - 044h], ecx
    mov      ecx, dword ptr [ebp - 094h]
    add      dword ptr [ebp - 02ch], ecx
    mov      ecx, dword ptr [ebp - 084h]
    add      dword ptr [ebp - 034h], ecx
    mov      ecx, dword ptr [ebp - 05ch]
    add      dword ptr [ebp - 01ch], ecx
    mov      ecx, dword ptr [ebp - 060h]
    add      dword ptr [ebp - 014h], ecx
    mov      ecx, dword ptr [ebp - 08ch]
    add      dword ptr [ebp - 03ch], ecx
    addps    xmm1, xmm0
    movaps   xmm0, xmmword ptr [edx]
    movaps   xmmword ptr [eax + 0c8h], xmm0
    movaps   xmm0, xmmword ptr [edx + 010h]
    movaps   xmmword ptr [eax + 0d8h], xmm0
    movaps   xmm0, xmmword ptr [edx + 020h]
    add      edx, dword ptr [ebp - 080h]
    movaps   xmmword ptr [eax + 0e8h], xmm0
    movaps   xmm0, xmmword ptr [esi]
    add      esi, dword ptr [ebp - 088h]
    movaps   xmmword ptr [eax + 098h], xmm1
    movaps   xmmword ptr [eax + 0f8h], xmm0
    add      eax, 0110h
    cmp      dword ptr [ebp - 0ch], 0
    mov      dword ptr [ebp - 054h], esi
    jg       L_694310
    pop      edi
    pop      esi
    mov      esp, ebp
    pop      ebp
    mov      esp, ebx
    pop      ebx
    ret      
ParticleGenerateGlowDistance ENDP
END
