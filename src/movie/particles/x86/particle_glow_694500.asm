; Unsorted extended particle render-data generator.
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
PUBLIC ParticleGenerateGlowUnsorted
ParticleGenerateGlowUnsorted PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 088h
    push     esi
    push     edi
    mov      ecx, dword ptr [ebp + 024h]
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 0158h]
    mov      eax, dword ptr [ecx + 0f8h]
    mov      dword ptr [ebp - 02ch], eax
    shr      edx, 3
    mov      dword ptr [ebp - 028h], edx
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 0170h]
    mov      eax, dword ptr [ecx + 0114h]
    mov      dword ptr [ebp - 088h], eax
    mov      eax, dword ptr [ecx + 0198h]
    shr      eax, 2
    mov      dword ptr [ebp - 018h], eax
    mov      eax, dword ptr [ecx + 0164h]
    shr      eax, 2
    mov      dword ptr [ebp - 038h], eax
    mov      eax, dword ptr [ecx + 0104h]
    mov      dword ptr [ebp - 03ch], eax
    mov      eax, dword ptr [ecx + 0168h]
    shr      eax, 2
    mov      dword ptr [ebp - 040h], eax
    mov      eax, dword ptr [ecx + 0188h]
    shr      eax, 2
    mov      dword ptr [ebp - 030h], eax
    mov      eax, dword ptr [ecx + 0128h]
    mov      dword ptr [ebp - 034h], eax
    mov      eax, dword ptr [ecx + 017ch]
    shr      eax, 2
    mov      dword ptr [ebp - 010h], eax
    mov      eax, dword ptr [ecx + 018ch]
    shr      eax, 2
    mov      dword ptr [ebp - 8], eax
    mov      eax, dword ptr [ecx + 012ch]
    shr      edx, 3
    movss    xmm0, dword ptr [Scalar256]
    mov      dword ptr [ebp - 0ch], eax
    mov      eax, dword ptr [ecx + 0178h]
    mov      dword ptr [ebp - 020h], edx
    mov      edx, dword ptr [ecx + 0110h]
    shr      eax, 2
    movaps   xmm4, xmmword ptr [ecx + 020h]
    mov      dword ptr [ebp - 024h], edx
    mov      edx, dword ptr [ecx + 0138h]
    mov      dword ptr [ebp - 048h], eax
    mov      eax, dword ptr [ecx + 01b4h]
    mov      dword ptr [ebp - 01ch], edx
    mov      edx, dword ptr [ecx + 0108h]
    shr      eax, 2
    mov      dword ptr [ebp - 044h], edx
    mov      edx, dword ptr [ecx + 011ch]
    mov      dword ptr [ebp - 050h], eax
    mov      eax, dword ptr [ecx + 0154h]
    mov      dword ptr [ebp - 014h], edx
    mov      edx, dword ptr [ecx + 0118h]
    mov      dword ptr [ebp - 054h], eax
    mov      dword ptr [ebp - 04ch], edx
    mov      eax, 0aaaaaaabh
    mul      dword ptr [ecx + 01b0h]
    shufps   xmm0, xmm0, 0
    mov      esi, dword ptr [ecx + 0150h]
    movaps   xmm7, xmm0
    mov      edi, dword ptr [ecx + 0174h]
    mov      eax, edx
    mov      edx, dword ptr [ecx + 044h]
    mov      ecx, dword ptr [ebp + 020h]
    movss    xmm0, dword ptr [ecx]
    shufps   xmm0, xmm0, 0
    movaps   xmm5, xmm0
    movss    xmm0, dword ptr [ecx + 4]
    mov      cl, byte ptr [ecx + 8]
    shufps   xmm0, xmm0, 0
    movaps   xmm6, xmm0
    movss    xmm0, dword ptr [Scalar255]
    shr      edi, 2
    shr      eax, 3
    mov      dword ptr [ebp - 4], edx
    mov      byte ptr [ebp + 027h], cl
    shufps   xmm0, xmm0, 0
    lea      ecx, [eax + eax*2]
    mov      eax, dword ptr [ebp - 050h]
    shl      eax, 4
    mov      dword ptr [ebp - 07ch], eax
    mov      eax, dword ptr [ebp - 028h]
    lea      eax, [eax + eax*2]
    shl      eax, 4
    mov      dword ptr [ebp - 060h], eax
    mov      eax, dword ptr [ebp - 018h]
    shl      eax, 4
    mov      dword ptr [ebp - 068h], eax
    mov      eax, dword ptr [ebp - 038h]
    shl      eax, 4
    mov      dword ptr [ebp - 078h], eax
    mov      eax, dword ptr [ebp - 020h]
    lea      eax, [eax + eax*2]
    shl      eax, 4
    mov      dword ptr [ebp - 070h], eax
    mov      eax, dword ptr [ebp - 030h]
    mov      edx, dword ptr [ebp + 0ch]
    shl      eax, 4
    mov      dword ptr [ebp - 05ch], eax
    mov      eax, dword ptr [ebp - 040h]
    shl      eax, 4
    mov      dword ptr [ebp - 064h], eax
    mov      eax, dword ptr [ebp - 010h]
    shl      eax, 4
    mov      dword ptr [ebp - 06ch], eax
    mov      eax, dword ptr [ebp - 8]
    shl      eax, 4
    mov      dword ptr [ebp - 074h], eax
    mov      eax, dword ptr [ebp - 048h]
    shl      eax, 4
    mov      dword ptr [ebp - 058h], eax
    mov      eax, dword ptr [ebp + 8]
    shl      edi, 4
    add      edx, 8
    shl      ecx, 4
    movaps   xmm2, xmm0
    mov      dword ptr [ebp - 080h], edi
    mov      dword ptr [ebp + 020h], edx
    add      eax, 8
    jmp      SHORT L_6946e3
    db 08dh, 09bh, 000h, 000h, 000h, 000h ; alignment nop
L_6946e0:
    mov      edx, dword ptr [ebp + 020h]
L_6946e3:
    cmp      byte ptr [ebp + 027h], 0
    lea      edi, [eax - 8]
    mov      dword ptr [edx - 8], edi
    lea      edi, [eax - 4]
    mov      dword ptr [edx - 4], edi
    mov      dword ptr [edx], eax
    lea      edi, [eax + 4]
    mov      dword ptr [edx + 4], edi
    mov      edx, dword ptr [ebp - 01ch]
    movaps   xmm0, xmmword ptr [edx]
    mov      edx, dword ptr [ebp - 088h]
    mulps    xmm0, xmmword ptr [edx]
    mov      edx, dword ptr [ebp - 03ch]
    movaps   xmm3, xmmword ptr [edx]
    je       SHORT L_69472c
    movaps   xmm1, xmmword ptr [FourOnes]
    mulps    xmm0, xmm5
    minps    xmm1, xmm0
    movaps   xmm0, xmmword ptr [FourZeros]
    maxps    xmm0, xmm1
    mulps    xmm3, xmm6
L_69472c:
    cmp      dword ptr [ebp - 8], 0
    mov      edx, dword ptr [ebp - 02ch]
    movaps   xmm1, xmmword ptr [edx]
    mulps    xmm0, xmm2
    movaps   xmmword ptr [eax + 8], xmm1
    movaps   xmm1, xmmword ptr [edx + 010h]
    movaps   xmmword ptr [eax + 018h], xmm1
    movaps   xmm1, xmmword ptr [edx + 020h]
    mov      edx, dword ptr [ebp - 024h]
    movaps   xmmword ptr [eax + 028h], xmm1
    movaps   xmm1, xmmword ptr [Four8388608]
    addps    xmm0, xmm1
    movaps   xmmword ptr [eax + 038h], xmm0
    movaps   xmm0, xmmword ptr [edx]
    mulps    xmm0, xmm2
    addps    xmm0, xmm1
    movaps   xmmword ptr [eax + 048h], xmm0
    movaps   xmm0, xmmword ptr [edx + 010h]
    mulps    xmm0, xmm2
    addps    xmm0, xmm1
    movaps   xmmword ptr [eax + 058h], xmm0
    movaps   xmm0, xmmword ptr [edx + 020h]
    mov      edx, dword ptr [ebp - 04ch]
    movaps   xmmword ptr [eax + 078h], xmm3
    mulps    xmm0, xmm2
    addps    xmm0, xmm1
    movaps   xmm3, xmm4
    subps    xmm3, xmmword ptr [edx]
    mov      edx, dword ptr [ebp - 044h]
    movaps   xmmword ptr [eax + 068h], xmm0
    movaps   xmm0, xmmword ptr [edx]
    mov      edx, dword ptr [ebp - 034h]
    movaps   xmmword ptr [eax + 0a8h], xmm0
    movaps   xmm0, xmmword ptr [edx]
    movaps   xmmword ptr [eax + 088h], xmm3
    movaps   xmmword ptr [eax + 0b8h], xmm0
    je       SHORT L_6947c8
    mov      edx, dword ptr [ebp - 0ch]
    movaps   xmm0, xmm7
    mulps    xmm0, xmmword ptr [edx]
    mov      edx, dword ptr [ebp - 014h]
    addps    xmm0, xmmword ptr [edx]
    jmp      SHORT L_6947ce
L_6947c8:
    mov      edx, dword ptr [ebp - 014h]
    movaps   xmm0, xmmword ptr [edx]
L_6947ce:
    mov      edx, dword ptr [ebp - 054h]
    addps    xmm0, xmm1
    movaps   xmmword ptr [eax + 098h], xmm0
    movaps   xmm0, xmmword ptr [esi]
    movaps   xmmword ptr [eax + 0c8h], xmm0
    movaps   xmm0, xmmword ptr [esi + 010h]
    movaps   xmmword ptr [eax + 0d8h], xmm0
    movaps   xmm0, xmmword ptr [esi + 020h]
    movaps   xmmword ptr [eax + 0e8h], xmm0
    movaps   xmm0, xmmword ptr [edx]
    add      edx, dword ptr [ebp - 07ch]
    sub      dword ptr [ebp - 4], 4
    mov      dword ptr [ebp - 054h], edx
    mov      edx, dword ptr [ebp - 060h]
    add      dword ptr [ebp - 02ch], edx
    mov      edx, dword ptr [ebp - 080h]
    add      dword ptr [ebp - 088h], edx
    mov      edx, dword ptr [ebp - 068h]
    add      dword ptr [ebp - 01ch], edx
    mov      edx, dword ptr [ebp - 078h]
    add      dword ptr [ebp - 03ch], edx
    mov      edx, dword ptr [ebp - 070h]
    add      dword ptr [ebp - 024h], edx
    mov      edx, dword ptr [ebp - 05ch]
    add      dword ptr [ebp - 034h], edx
    mov      edx, dword ptr [ebp - 064h]
    add      dword ptr [ebp - 044h], edx
    mov      edx, dword ptr [ebp - 06ch]
    add      dword ptr [ebp - 014h], edx
    mov      edx, dword ptr [ebp - 074h]
    add      dword ptr [ebp - 0ch], edx
    mov      edx, dword ptr [ebp - 058h]
    add      dword ptr [ebp + 020h], 010h
    add      dword ptr [ebp - 04ch], edx
    movaps   xmmword ptr [eax + 0f8h], xmm0
    add      esi, ecx
    add      eax, 0110h
    cmp      dword ptr [ebp - 4], 0
    jg       L_6946e0
    pop      edi
    pop      esi
    mov      esp, ebp
    pop      ebp
    ret      
ParticleGenerateGlowUnsorted ENDP
END
