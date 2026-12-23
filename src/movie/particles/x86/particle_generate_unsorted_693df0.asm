.686p
.xmm
.model flat
option prologue:none
option epilogue:none
EXTERN k128:DWORD
EXTERN k255:DWORD
EXTERN ones:DWORD
EXTERN zeros:DWORD
EXTERN bias:DWORD
.code
PUBLIC _ParticleGenerateUnsorted693df0
_ParticleGenerateUnsorted693df0 PROC
    push      ebp ; +0000
    mov       ebp, esp ; +0001
    sub       esp, 074h ; +0003
    push      esi ; +0006
    push      edi ; +0007
    mov       ecx, dword ptr [ebp + 024h] ; +0008
    mov       eax, 0aaaaaaabh ; +000b
    mul       dword ptr [ecx + 0158h] ; +0010
    mov       eax, dword ptr [ecx + 0f8h] ; +0016
    shr       edx, 3 ; +001c
    mov       dword ptr [ebp - 058h], edx ; +001f
    mov       dword ptr [ebp - 05ch], eax ; +0022
    mov       eax, 0aaaaaaabh ; +0025
    mul       dword ptr [ecx + 0170h] ; +002a
    shr       edx, 3 ; +0030
    mov       dword ptr [ebp - 038h], edx ; +0033
    mov       edx, dword ptr [ecx + 0110h] ; +0036
    mov       dword ptr [ebp - 03ch], edx ; +003c
    mov       edx, dword ptr [ecx + 0114h] ; +003f
    mov       dword ptr [ebp - 064h], edx ; +0045
    mov       edx, dword ptr [ecx + 0138h] ; +0048
    mov       dword ptr [ebp - 06ch], edx ; +004e
    mov       edx, dword ptr [ecx + 0104h] ; +0051
    mov       dword ptr [ebp - 074h], edx ; +0057
    mov       edx, dword ptr [ecx + 0168h] ; +005a
    shr       edx, 2 ; +0060
    mov       dword ptr [ebp - 048h], edx ; +0063
    mov       edx, dword ptr [ecx + 0108h] ; +0066
    mov       dword ptr [ebp - 04ch], edx ; +006c
    mov       edx, dword ptr [ecx + 0188h] ; +006f
    shr       edx, 2 ; +0075
    mov       dword ptr [ebp - 040h], edx ; +0078
    mov       edx, dword ptr [ecx + 0128h] ; +007b
    movss     xmm0, dword ptr [k128] ; +0081
    mov       eax, dword ptr [ecx + 0174h] ; +0089
    movaps    xmm4, xmmword ptr [ecx + 020h] ; +008f
    mov       dword ptr [ebp - 044h], edx ; +0093
    mov       edx, dword ptr [ecx + 017ch] ; +0096
    shr       edx, 2 ; +009c
    mov       dword ptr [ebp - 028h], edx ; +009f
    mov       edx, dword ptr [ecx + 011ch] ; +00a2
    mov       dword ptr [ebp - 02ch], edx ; +00a8
    mov       edx, dword ptr [ecx + 018ch] ; +00ab
    shr       edx, 2 ; +00b1
    mov       dword ptr [ebp - 030h], edx ; +00b4
    mov       edx, dword ptr [ecx + 012ch] ; +00b7
    mov       dword ptr [ebp - 034h], edx ; +00bd
    mov       edx, dword ptr [ecx + 0178h] ; +00c0
    shr       edx, 2 ; +00c6
    mov       esi, dword ptr [ecx + 0198h] ; +00c9
    mov       edi, dword ptr [ecx + 0164h] ; +00cf
    mov       dword ptr [ebp - 050h], edx ; +00d5
    mov       edx, dword ptr [ecx + 0118h] ; +00d8
    shufps    xmm0, xmm0, 0 ; +00de
    movaps    xmm7, xmm0 ; +00e2
    mov       dword ptr [ebp - 054h], edx ; +00e5
    mov       edx, dword ptr [ecx + 044h] ; +00e8
    mov       ecx, dword ptr [ebp + 020h] ; +00eb
    movss     xmm0, dword ptr [ecx] ; +00ee
    shufps    xmm0, xmm0, 0 ; +00f2
    movaps    xmm5, xmm0 ; +00f6
    movss     xmm0, dword ptr [ecx + 4] ; +00f9
    mov       cl, byte ptr [ecx + 8] ; +00fe
    mov       byte ptr [ebp + 027h], cl ; +0101
    mov       ecx, dword ptr [ebp - 058h] ; +0104
    shr       eax, 2 ; +0107
    shr       esi, 2 ; +010a
    shr       edi, 2 ; +010d
    lea       ecx, [ecx + ecx*2] ; +0110
    shl       eax, 4 ; +0113
    shl       esi, 4 ; +0116
    shufps    xmm0, xmm0, 0 ; +0119
    shl       ecx, 4 ; +011d
    shl       edi, 4 ; +0120
    movaps    xmm6, xmm0 ; +0123
    movss     xmm0, dword ptr [k255] ; +0126
    mov       dword ptr [ebp - 010h], edi ; +012e
    mov       edi, dword ptr [ebp - 038h] ; +0131
    shufps    xmm0, xmm0, 0 ; +0134
    mov       dword ptr [ebp - 4], edx ; +0138
    movaps    xmm2, xmm0 ; +013b
    mov       dword ptr [ebp - 8], eax ; +013e
    mov       dword ptr [ebp - 0ch], esi ; +0141
    lea       edi, [edi + edi*2] ; +0144
    mov       eax, dword ptr [ebp - 040h] ; +0147
    mov       edx, dword ptr [ebp + 0ch] ; +014a
    shl       eax, 4 ; +014d
    mov       dword ptr [ebp - 014h], eax ; +0150
    mov       eax, dword ptr [ebp - 048h] ; +0153
    shl       eax, 4 ; +0156
    mov       dword ptr [ebp - 018h], eax ; +0159
    mov       eax, dword ptr [ebp - 028h] ; +015c
    shl       eax, 4 ; +015f
    mov       dword ptr [ebp - 01ch], eax ; +0162
    mov       eax, dword ptr [ebp - 030h] ; +0165
    shl       eax, 4 ; +0168
    mov       dword ptr [ebp - 020h], eax ; +016b
    mov       eax, dword ptr [ebp - 050h] ; +016e
    shl       eax, 4 ; +0171
    mov       dword ptr [ebp - 024h], eax ; +0174
    mov       eax, dword ptr [ebp + 8] ; +0177
    add       edx, 8 ; +017a
    shl       edi, 4 ; +017d
    mov       dword ptr [ebp + 020h], edx ; +0180
    add       eax, 8 ; +0183
    jmp       L693f83 ; +0186
    jmp       L693f80 ; +0188
    align 16
L693f80:
    mov       edx, dword ptr [ebp + 020h] ; +0190
L693f83:
    cmp       byte ptr [ebp + 027h], 0 ; +0193
    lea       esi, [eax - 8] ; +0197
    mov       dword ptr [edx - 8], esi ; +019a
    lea       esi, [eax - 4] ; +019d
    mov       dword ptr [edx - 4], esi ; +01a0
    mov       dword ptr [edx], eax ; +01a3
    lea       esi, [eax + 4] ; +01a5
    mov       dword ptr [edx + 4], esi ; +01a8
    mov       edx, dword ptr [ebp - 06ch] ; +01ab
    movaps    xmm0, xmmword ptr [edx] ; +01ae
    mov       edx, dword ptr [ebp - 064h] ; +01b1
    mulps     xmm0, xmmword ptr [edx] ; +01b4
    mov       edx, dword ptr [ebp - 074h] ; +01b7
    movaps    xmm3, xmmword ptr [edx] ; +01ba
    je        L693fc9 ; +01bd
    movaps    xmm1, xmmword ptr [ones] ; +01bf
    mulps     xmm0, xmm5 ; +01c6
    minps     xmm1, xmm0 ; +01c9
    movaps    xmm0, xmmword ptr [zeros] ; +01cc
    maxps     xmm0, xmm1 ; +01d3
    mulps     xmm3, xmm6 ; +01d6
L693fc9:
    cmp       dword ptr [ebp - 030h], 0 ; +01d9
    mov       edx, dword ptr [ebp - 05ch] ; +01dd
    movaps    xmm1, xmmword ptr [edx] ; +01e0
    mov       esi, dword ptr [ebp - 03ch] ; +01e3
    mulps     xmm0, xmm2 ; +01e6
    movaps    xmmword ptr [eax + 8], xmm1 ; +01e9
    movaps    xmm1, xmmword ptr [edx + 010h] ; +01ed
    movaps    xmmword ptr [eax + 018h], xmm1 ; +01f1
    movaps    xmm1, xmmword ptr [edx + 020h] ; +01f5
    movaps    xmmword ptr [eax + 028h], xmm1 ; +01f9
    movaps    xmm1, xmmword ptr [bias] ; +01fd
    addps     xmm0, xmm1 ; +0204
    movaps    xmmword ptr [eax + 038h], xmm0 ; +0207
    movaps    xmm0, xmmword ptr [esi] ; +020b
    mulps     xmm0, xmm2 ; +020e
    addps     xmm0, xmm1 ; +0211
    movaps    xmmword ptr [eax + 048h], xmm0 ; +0214
    movaps    xmm0, xmmword ptr [esi + 010h] ; +0218
    mulps     xmm0, xmm2 ; +021c
    addps     xmm0, xmm1 ; +021f
    movaps    xmmword ptr [eax + 058h], xmm0 ; +0222
    movaps    xmm0, xmmword ptr [esi + 020h] ; +0226
    mov       esi, dword ptr [ebp - 054h] ; +022a
    movaps    xmmword ptr [eax + 078h], xmm3 ; +022d
    mulps     xmm0, xmm2 ; +0231
    addps     xmm0, xmm1 ; +0234
    movaps    xmm3, xmm4 ; +0237
    subps     xmm3, xmmword ptr [esi] ; +023a
    mov       esi, dword ptr [ebp - 04ch] ; +023d
    movaps    xmmword ptr [eax + 068h], xmm0 ; +0240
    movaps    xmm0, xmmword ptr [esi] ; +0244
    mov       esi, dword ptr [ebp - 044h] ; +0247
    movaps    xmmword ptr [eax + 0a8h], xmm0 ; +024a
    movaps    xmm0, xmmword ptr [esi] ; +0251
    movaps    xmmword ptr [eax + 088h], xmm3 ; +0254
    movaps    xmmword ptr [eax + 0b8h], xmm0 ; +025b
    je        L694065 ; +0262
    mov       esi, dword ptr [ebp - 034h] ; +0264
    movaps    xmm0, xmm7 ; +0267
    mulps     xmm0, xmmword ptr [esi] ; +026a
    mov       esi, dword ptr [ebp - 02ch] ; +026d
    addps     xmm0, xmmword ptr [esi] ; +0270
    jmp       L69406b ; +0273
L694065:
    mov       esi, dword ptr [ebp - 02ch] ; +0275
    movaps    xmm0, xmmword ptr [esi] ; +0278
L69406b:
    add       edx, ecx ; +027b
    sub       dword ptr [ebp - 4], 4 ; +027d
    add       dword ptr [ebp + 020h], 010h ; +0281
    add       dword ptr [ebp - 03ch], edi ; +0285
    mov       dword ptr [ebp - 05ch], edx ; +0288
    mov       edx, dword ptr [ebp - 8] ; +028b
    add       dword ptr [ebp - 064h], edx ; +028e
    mov       edx, dword ptr [ebp - 0ch] ; +0291
    add       dword ptr [ebp - 06ch], edx ; +0294
    mov       edx, dword ptr [ebp - 010h] ; +0297
    add       dword ptr [ebp - 074h], edx ; +029a
    mov       edx, dword ptr [ebp - 014h] ; +029d
    add       dword ptr [ebp - 044h], edx ; +02a0
    mov       edx, dword ptr [ebp - 018h] ; +02a3
    add       dword ptr [ebp - 04ch], edx ; +02a6
    mov       edx, dword ptr [ebp - 01ch] ; +02a9
    add       dword ptr [ebp - 02ch], edx ; +02ac
    mov       edx, dword ptr [ebp - 020h] ; +02af
    add       dword ptr [ebp - 034h], edx ; +02b2
    mov       edx, dword ptr [ebp - 024h] ; +02b5
    add       dword ptr [ebp - 054h], edx ; +02b8
    addps     xmm0, xmm1 ; +02bb
    movaps    xmmword ptr [eax + 098h], xmm0 ; +02be
    add       eax, 0d0h ; +02c5
    cmp       dword ptr [ebp - 4], 0 ; +02ca
    jg        L693f80 ; +02ce
    pop       edi ; +02d4
    pop       esi ; +02d5
    mov       esp, ebp ; +02d6
    pop       ebp ; +02d8
    ret        ; +02d9
_ParticleGenerateUnsorted693df0 ENDP
END

