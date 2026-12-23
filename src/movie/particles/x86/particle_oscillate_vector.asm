; Evaluate and apply vector oscillation to four particle lanes at a time.
.686p
.xmm
.model flat
option prologue:none
option epilogue:none

EXTERN simd_zero:DWORD
EXTERN simd_one:DWORD
EXTERN simd_two:DWORD
EXTERN simd_four:DWORD
EXTERN simd_two_to_the_23:DWORD
EXTERN simd_clear_sign:DWORD
EXTERN simd_sign:DWORD
EXTERN simd_clear_lsb:DWORD
EXTERN particle_random_floats:DWORD

.code
PUBLIC ?Operate@C_OP_OscillateVector@@EBEXPAVCParticleCollection@@MPAX@Z
?Operate@C_OP_OscillateVector@@EBEXPAVCParticleCollection@@MPAX@Z PROC

    ; Prepare the particle attribute iterators and replicated operator parameters.
    push      ebx ; +0000
    mov       ebx, esp ; +0001
    sub       esp, 8 ; +0003
    and       esp, 0fffffff0h ; +0006
    add       esp, 4 ; +0009
    push      ebp ; +000c
    mov       ebp, dword ptr [ebx + 4] ; +000d
    mov       dword ptr [esp + 4], ebp ; +0010
    mov       ebp, esp ; +0014
    sub       esp, 0358h ; +0016
    push      esi ; +001c
    push      edi ; +001d
    mov       edi, dword ptr [ebx + 8] ; +001e
    mov       eax, dword ptr [edi + 0118h] ; +0021
    movss     xmm0, dword ptr [edi + 048h] ; +0027
    mulss     xmm0, dword ptr [ebx + 0ch] ; +002c
    mov       edx, dword ptr [edi + 0fch] ; +0031
    movaps    xmm6, xmmword ptr [edi + 020h] ; +0037
    mov       dword ptr [ebp - 040h], eax ; +003b
    mov       eax, dword ptr [edi + 015ch] ; +003e
    shr       eax, 2 ; +0044
    mov       dword ptr [ebp - 028h], eax ; +0047
    mov       eax, dword ptr [edi + 0184h] ; +004a
    shr       eax, 2 ; +0050
    mov       esi, ecx ; +0053
    movss     xmm1, dword ptr [esi + 0a4h] ; +0055
    mov       dword ptr [ebp - 014h], eax ; +005d
    mov       eax, dword ptr [edi + 0124h] ; +0060
    mov       dword ptr [ebp - 018h], eax ; +0066
    mov       dword ptr [ebp - 02ch], edx ; +0069
    mov       edx, dword ptr [esi + 09ch] ; +006c
    mov       ecx, dword ptr [edi + 0178h] ; +0072
    xorps     xmm4, xmm4 ; +0078
    movss     xmm4, xmm0 ; +007b
    movss     xmm0, dword ptr [esi + 0b4h] ; +007f
    shufps    xmm0, xmm0, 0 ; +0087
    movaps    xmm5, xmm0 ; +008b
    movss     xmm0, dword ptr [esi + 0b8h] ; +008e
    shufps    xmm0, xmm0, 0 ; +0096
    movaps    xmmword ptr [ebp - 0200h], xmm0 ; +009a
    mov       eax, 0aaaaaaabh ; +00a1
    mul       dword ptr [edi + edx*4 + 0158h] ; +00a6
    mov       eax, dword ptr [esi + 09ch] ; +00ad
    movss     xmm2, dword ptr [esi + 088h] ; +00b3
    movaps    xmmword ptr [ebp - 0100h], xmm5 ; +00bb
    mulps     xmm5, xmm6 ; +00c2
    addps     xmm5, xmm0 ; +00c5
    xorps     xmm0, xmm0 ; +00c8
    movss     xmm0, xmm1 ; +00cb
    shufps    xmm0, xmm0, 0 ; +00cf
    movaps    xmmword ptr [ebp - 02f0h], xmm0 ; +00d3
    movss     xmm0, dword ptr [esi + 0a8h] ; +00da
    subss     xmm0, xmm1 ; +00e2
    xorps     xmm1, xmm1 ; +00e6
    movss     xmm1, xmm0 ; +00e9
    shr       edx, 3 ; +00ed
    movaps    xmm0, xmm1 ; +00f0
    movss     xmm1, dword ptr [esi + 0ach] ; +00f3
    shufps    xmm0, xmm0, 0 ; +00fb
    movaps    xmmword ptr [ebp - 01c0h], xmm0 ; +00ff
    xorps     xmm0, xmm0 ; +0106
    movss     xmm0, xmm1 ; +0109
    shufps    xmm0, xmm0, 0 ; +010d
    mov       dword ptr [ebp - 020h], edx ; +0111
    mov       edx, dword ptr [edi + eax*4 + 0f8h] ; +0114
    movaps    xmmword ptr [ebp - 02e0h], xmm0 ; +011b
    movss     xmm0, dword ptr [esi + 0b0h] ; +0122
    subss     xmm0, xmm1 ; +012a
    mov       dword ptr [ebp - 024h], edx ; +012e
    mov       eax, 0aaaaaaabh ; +0131
    mul       dword ptr [edi + 0160h] ; +0136
    mov       eax, dword ptr [edi + 0100h] ; +013c
    xorps     xmm1, xmm1 ; +0142
    movss     xmm1, xmm0 ; +0145
    movaps    xmm0, xmm1 ; +0149
    movss     xmm1, dword ptr [esi + 084h] ; +014c
    shufps    xmm0, xmm0, 0 ; +0154
    movaps    xmmword ptr [ebp - 0240h], xmm0 ; +0158
    xorps     xmm0, xmm0 ; +015f
    mov       dword ptr [ebp - 038h], eax ; +0162
    mov       eax, dword ptr [edi + 036ch] ; +0165
    movss     xmm0, xmm1 ; +016b
    shr       ecx, 2 ; +016f
    shufps    xmm4, xmm4, 0 ; +0172
    shufps    xmm0, xmm0, 0 ; +0176
    shr       edx, 3 ; +017a
    movaps    xmmword ptr [ebp - 0180h], xmm6 ; +017d
    mov       dword ptr [ebp - 01ch], eax ; +0184
    movaps    xmmword ptr [ebp - 0190h], xmm4 ; +0187
    movaps    xmmword ptr [ebp - 01a0h], xmm5 ; +018e
    movaps    xmmword ptr [ebp - 01f0h], xmm0 ; +0195
    xorps     xmm0, xmm0 ; +019c
    movss     xmm0, xmm2 ; +019f
    movss     xmm3, dword ptr [esi + 08ch] ; +01a3
    shufps    xmm0, xmm0, 0 ; +01ab
    movaps    xmmword ptr [ebp - 01e0h], xmm0 ; +01af
    xorps     xmm0, xmm0 ; +01b6
    movss     xmm0, xmm3 ; +01b9
    shufps    xmm0, xmm0, 0 ; +01bd
    movaps    xmmword ptr [ebp - 01d0h], xmm0 ; +01c1
    movss     xmm0, dword ptr [esi + 090h] ; +01c8
    subss     xmm0, xmm1 ; +01d0
    movss     xmm1, dword ptr [esi + 094h] ; +01d4
    mov       eax, dword ptr [edi + 030h] ; +01dc
    subss     xmm1, xmm2 ; +01df
    movss     xmm2, dword ptr [esi + 098h] ; +01e3
    subss     xmm2, xmm3 ; +01eb
    xorps     xmm3, xmm3 ; +01ef
    movss     xmm3, xmm0 ; +01f2
    movaps    xmm0, xmm3 ; +01f6
    shufps    xmm0, xmm0, 0 ; +01f9
    movaps    xmmword ptr [ebp - 02a0h], xmm0 ; +01fd
    xorps     xmm0, xmm0 ; +0204
    movss     xmm0, xmm1 ; +0207
    shufps    xmm0, xmm0, 0 ; +020b
    movaps    xmmword ptr [ebp - 0290h], xmm0 ; +020f
    xorps     xmm0, xmm0 ; +0216
    movss     xmm0, xmm2 ; +0219
    shufps    xmm0, xmm0, 0 ; +021d
    movss     xmm1, dword ptr [esi + 07ch] ; +0221
    subss     xmm1, dword ptr [esi + 070h] ; +0226
    movaps    xmmword ptr [ebp - 0280h], xmm0 ; +022b
    movss     xmm0, dword ptr [esi + 06ch] ; +0232
    movss     xmm2, dword ptr [esi + 080h] ; +0237
    shufps    xmm0, xmm0, 0 ; +023f
    subss     xmm2, dword ptr [esi + 074h] ; +0243
    movaps    xmmword ptr [ebp - 0270h], xmm0 ; +0248
    movss     xmm0, dword ptr [esi + 070h] ; +024f
    shufps    xmm0, xmm0, 0 ; +0254
    movaps    xmmword ptr [ebp - 0260h], xmm0 ; +0258
    movss     xmm0, dword ptr [esi + 074h] ; +025f
    shufps    xmm0, xmm0, 0 ; +0264
    mov       dword ptr [ebp - 030h], eax ; +0268
    mov       eax, dword ptr [ebp - 028h] ; +026b
    movaps    xmmword ptr [ebp - 0250h], xmm0 ; +026e
    movss     xmm0, dword ptr [esi + 078h] ; +0275
    subss     xmm0, dword ptr [esi + 06ch] ; +027a
    shl       eax, 4 ; +027f
    mov       dword ptr [ebp - 044h], eax ; +0282
    mov       eax, dword ptr [ebp - 020h] ; +0285
    xorps     xmm3, xmm3 ; +0288
    movss     xmm3, xmm0 ; +028b
    lea       eax, [eax + eax*2] ; +028f
    shl       eax, 4 ; +0292
    movaps    xmm0, xmm3 ; +0295
    shufps    xmm0, xmm0, 0 ; +0298
    movaps    xmmword ptr [ebp - 0230h], xmm0 ; +029c
    xorps     xmm0, xmm0 ; +02a3
    movss     xmm0, xmm1 ; +02a6
    shufps    xmm0, xmm0, 0 ; +02aa
    mov       dword ptr [ebp - 050h], eax ; +02ae
    mov       eax, dword ptr [ebp - 014h] ; +02b1
    movaps    xmmword ptr [ebp - 0220h], xmm0 ; +02b4
    xorps     xmm0, xmm0 ; +02bb
    shl       ecx, 4 ; +02be
    shl       eax, 4 ; +02c1
    lea       edx, [edx + edx*2] ; +02c4
    movss     xmm0, xmm2 ; +02c7
    shl       edx, 4 ; +02cb
    shufps    xmm0, xmm0, 0 ; +02ce
    movaps    xmmword ptr [ebp - 0210h], xmm0 ; +02d2
    mov       dword ptr [ebp - 054h], ecx ; +02d9
    mov       dword ptr [ebp - 048h], eax ; +02dc
    mov       dword ptr [ebp - 04ch], edx ; +02df

    ; Evaluate one block of four particle lifetimes.
L02E2:
    cmp       byte ptr [esi + 0a1h], 0 ; +02e2
    mov       ecx, dword ptr [ebp - 02ch] ; +02e9
    movaps    xmm1, xmmword ptr [ecx] ; +02ec
    movaps    xmm2, xmmword ptr [simd_zero] ; +02ef
    cmpltps   xmm2, xmm1 ; +02f6
    je        short L0314 ; +02fa
    mov       edx, dword ptr [ebp - 040h] ; +02fc
    movaps    xmm0, xmm6 ; +02ff
    subps     xmm0, xmmword ptr [edx] ; +0302
    rcpps     xmm1, xmm1 ; +0305
    movaps    xmmword ptr [ebp - 0f0h], xmm0 ; +0308
    mulps     xmm1, xmm0 ; +030f
    jmp       short L0324 ; +0312

L0314:
    mov       eax, dword ptr [ebp - 040h] ; +0314
    movaps    xmm1, xmm6 ; +0317
    subps     xmm1, xmmword ptr [eax] ; +031a
    movaps    xmmword ptr [ebp - 0f0h], xmm1 ; +031d

L0324:
    mov       eax, dword ptr [edi + 0368h] ; +0324
    add       eax, dword ptr [ebp - 01ch] ; +032a
    mov       ecx, dword ptr [ebp - 018h] ; +032d
    mov       ecx, dword ptr [ecx] ; +0330
    lea       edx, [eax + ecx*1 + 0bh] ; +0332
    and       edx, 0fffh ; +0336
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +033c
    mov       edx, dword ptr [ebp - 018h] ; +0345
    mov       edx, dword ptr [edx + 4] ; +0348
    mov       dword ptr [ebp - 010h], eax ; +034b
    lea       eax, [eax + edx*1 + 0bh] ; +034e
    and       eax, 0fffh ; +0352
    movss     dword ptr [ebp - 0b0h], xmm0 ; +0357
    movss     xmm0, dword ptr [eax*4 + particle_random_floats] ; +035f
    mov       dword ptr [ebp - 8], edx ; +0368
    mov       edx, dword ptr [ebp - 018h] ; +036b
    mov       eax, dword ptr [edx + 8] ; +036e
    mov       edx, dword ptr [ebp - 010h] ; +0371
    mov       dword ptr [ebp - 4], eax ; +0374
    lea       eax, [edx + eax*1 + 0bh] ; +0377
    mov       edx, dword ptr [ebp - 018h] ; +037b
    and       eax, 0fffh ; +037e
    movss     dword ptr [ebp - 0ach], xmm0 ; +0383
    movss     xmm0, dword ptr [eax*4 + particle_random_floats] ; +038b
    mov       eax, dword ptr [edx + 0ch] ; +0394
    mov       edx, dword ptr [ebp - 010h] ; +0397
    mov       dword ptr [ebp - 0ch], eax ; +039a
    lea       eax, [edx + eax*1 + 0bh] ; +039d
    movss     dword ptr [ebp - 0a8h], xmm0 ; +03a1
    and       eax, 0fffh ; +03a9
    movss     xmm0, dword ptr [eax*4 + particle_random_floats] ; +03ae
    mov       eax, edx ; +03b7
    movss     dword ptr [ebp - 0a4h], xmm0 ; +03b9
    lea       edx, [eax + ecx*1 + 0ch] ; +03c1
    and       edx, 0fffh ; +03c5
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +03cb
    mov       edx, dword ptr [ebp - 8] ; +03d4
    lea       eax, [eax + edx*1 + 0ch] ; +03d7
    mov       edx, dword ptr [ebp - 4] ; +03db
    movss     dword ptr [ebp - 0c0h], xmm0 ; +03de
    and       eax, 0fffh ; +03e6
    movss     xmm0, dword ptr [eax*4 + particle_random_floats] ; +03eb
    mov       eax, dword ptr [ebp - 010h] ; +03f4
    movss     dword ptr [ebp - 0bch], xmm0 ; +03f7
    lea       edx, [eax + edx*1 + 0ch] ; +03ff
    mov       eax, dword ptr [ebp - 0ch] ; +0403
    and       edx, 0fffh ; +0406
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +040c
    mov       edx, dword ptr [ebp - 010h] ; +0415
    movss     dword ptr [ebp - 0b8h], xmm0 ; +0418
    lea       eax, [edx + eax*1 + 0ch] ; +0420
    and       eax, 0fffh ; +0424
    movss     xmm0, dword ptr [eax*4 + particle_random_floats] ; +0429
    movss     dword ptr [ebp - 0b4h], xmm0 ; +0432
    movaps    xmm0, xmmword ptr [ebp - 0b0h] ; +043a
    mulps     xmm0, xmmword ptr [ebp - 01c0h] ; +0441
    addps     xmm0, xmmword ptr [ebp - 02f0h] ; +0448
    cmpleps   xmm0, xmm1 ; +044f
    andps     xmm0, xmm2 ; +0453
    movaps    xmm2, xmmword ptr [ebp - 0c0h] ; +0456
    mulps     xmm2, xmmword ptr [ebp - 0240h] ; +045d
    addps     xmm2, xmmword ptr [ebp - 02e0h] ; +0464
    cmpltps   xmm1, xmm2 ; +046b
    andps     xmm0, xmm1 ; +046f
    movmskps  edx, xmm0 ; +0472
    movaps    xmmword ptr [ebp - 01b0h], xmm0 ; +0475
    test      edx, edx ; +047c

    ; Skip blocks whose particles all fall outside their sampled time windows.
    je        near ptr L0B71 ; +047e
    mov       eax, dword ptr [edi + 0368h] ; +0484
    add       eax, dword ptr [ebp - 01ch] ; +048a
    movaps    xmm1, xmmword ptr [ebp - 01f0h] ; +048d
    lea       edx, [eax + ecx*1 + 8] ; +0494
    and       edx, 0fffh ; +0498
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +049e
    mov       edx, dword ptr [ebp - 8] ; +04a7
    lea       edx, [eax + edx*1 + 8] ; +04aa
    and       edx, 0fffh ; +04ae
    movss     dword ptr [ebp - 0a0h], xmm0 ; +04b4
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +04bc
    mov       edx, dword ptr [ebp - 4] ; +04c5
    lea       edx, [eax + edx*1 + 8] ; +04c8
    and       edx, 0fffh ; +04cc
    movss     dword ptr [ebp - 09ch], xmm0 ; +04d2
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +04da
    mov       edx, dword ptr [ebp - 0ch] ; +04e3
    lea       edx, [eax + edx*1 + 8] ; +04e6
    and       edx, 0fffh ; +04ea
    movss     dword ptr [ebp - 098h], xmm0 ; +04f0
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +04f8
    movss     dword ptr [ebp - 094h], xmm0 ; +0501
    lea       edx, [eax + ecx*1 + 0ch] ; +0509
    and       edx, 0fffh ; +050d
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +0513
    mov       edx, dword ptr [ebp - 8] ; +051c
    lea       edx, [eax + edx*1 + 0ch] ; +051f
    and       edx, 0fffh ; +0523
    movss     dword ptr [ebp - 0e0h], xmm0 ; +0529
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +0531
    mov       edx, dword ptr [ebp - 4] ; +053a
    lea       edx, [eax + edx*1 + 0ch] ; +053d
    and       edx, 0fffh ; +0541
    movss     dword ptr [ebp - 0dch], xmm0 ; +0547
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +054f
    mov       edx, dword ptr [ebp - 0ch] ; +0558
    lea       edx, [eax + edx*1 + 0ch] ; +055b
    and       edx, 0fffh ; +055f
    movss     dword ptr [ebp - 0d8h], xmm0 ; +0565
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +056d
    lea       edx, [eax + ecx*1 + 0fh] ; +0576
    and       edx, 0fffh ; +057a
    movss     dword ptr [ebp - 0d4h], xmm0 ; +0580
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +0588
    mov       edx, dword ptr [ebp - 8] ; +0591
    lea       edx, [eax + edx*1 + 0fh] ; +0594
    and       edx, 0fffh ; +0598
    movss     dword ptr [ebp - 080h], xmm0 ; +059e
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +05a3
    mov       edx, dword ptr [ebp - 4] ; +05ac
    lea       edx, [eax + edx*1 + 0fh] ; +05af
    movaps    xmm3, xmmword ptr [ebp - 0a0h] ; +05b3
    movaps    xmm6, xmmword ptr [ebp - 0e0h] ; +05ba
    and       edx, 0fffh ; +05c1
    mulps     xmm3, xmmword ptr [ebp - 02a0h] ; +05c7
    mulps     xmm6, xmmword ptr [ebp - 0290h] ; +05ce
    addps     xmm6, xmmword ptr [ebp - 01e0h] ; +05d5
    movss     dword ptr [ebp - 07ch], xmm0 ; +05dc
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +05e1
    mov       edx, dword ptr [ebp - 0ch] ; +05ea
    lea       eax, [eax + edx*1 + 0fh] ; +05ed
    and       eax, 0fffh ; +05f1
    movss     dword ptr [ebp - 078h], xmm0 ; +05f6
    movss     xmm0, dword ptr [eax*4 + particle_random_floats] ; +05fb
    mov       eax, dword ptr [ebp - 01ch] ; +0604
    add       eax, dword ptr [edi + 0368h] ; +0607
    movss     dword ptr [ebp - 074h], xmm0 ; +060d
    movaps    xmm2, xmmword ptr [ebp - 080h] ; +0612
    mulps     xmm2, xmmword ptr [ebp - 0280h] ; +0616
    addps     xmm2, xmmword ptr [ebp - 01d0h] ; +061d
    lea       edx, [eax + ecx*1 + 3] ; +0624
    and       edx, 0fffh ; +0628
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +062e
    mov       edx, dword ptr [ebp - 8] ; +0637
    lea       edx, [eax + edx*1 + 3] ; +063a
    and       edx, 0fffh ; +063e
    movss     dword ptr [ebp - 090h], xmm0 ; +0644
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +064c
    addps     xmm1, xmm3 ; +0655
    movaps    xmmword ptr [ebp - 0300h], xmm2 ; +0658
    movss     dword ptr [ebp - 08ch], xmm0 ; +065f
    mov       edx, dword ptr [ebp - 4] ; +0667
    lea       edx, [eax + edx*1 + 3] ; +066a
    and       edx, 0fffh ; +066e
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +0674
    mov       edx, dword ptr [ebp - 0ch] ; +067d
    lea       edx, [eax + edx*1 + 3] ; +0680
    and       edx, 0fffh ; +0684
    movss     dword ptr [ebp - 088h], xmm0 ; +068a
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +0692
    lea       edx, [eax + ecx*1 + 7] ; +069b
    and       edx, 0fffh ; +069f
    movss     dword ptr [ebp - 084h], xmm0 ; +06a5
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +06ad
    mov       edx, dword ptr [ebp - 8] ; +06b6
    lea       edx, [eax + edx*1 + 7] ; +06b9
    and       edx, 0fffh ; +06bd
    movss     dword ptr [ebp - 070h], xmm0 ; +06c3
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +06c8
    mov       edx, dword ptr [ebp - 4] ; +06d1
    lea       edx, [eax + edx*1 + 7] ; +06d4
    movss     dword ptr [ebp - 06ch], xmm0 ; +06d8
    and       edx, 0fffh ; +06dd
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +06e3
    mov       edx, dword ptr [ebp - 0ch] ; +06ec
    movaps    xmm7, xmmword ptr [ebp - 090h] ; +06ef
    mulps     xmm7, xmmword ptr [ebp - 0230h] ; +06f6
    lea       edx, [eax + edx*1 + 7] ; +06fd
    movss     dword ptr [ebp - 068h], xmm0 ; +0701
    lea       ecx, [eax + ecx*1 + 9] ; +0706
    and       edx, 0fffh ; +070a
    movss     xmm0, dword ptr [edx*4 + particle_random_floats] ; +0710
    mov       edx, dword ptr [ebp - 8] ; +0719
    movss     dword ptr [ebp - 064h], xmm0 ; +071c
    movaps    xmm2, xmmword ptr [ebp - 070h] ; +0721
    mulps     xmm2, xmmword ptr [ebp - 0220h] ; +0725
    addps     xmm2, xmmword ptr [ebp - 0260h] ; +072c
    and       ecx, 0fffh ; +0733
    movss     xmm0, dword ptr [ecx*4 + particle_random_floats] ; +0739
    lea       ecx, [eax + edx*1 + 9] ; +0742
    mov       edx, dword ptr [ebp - 4] ; +0746
    movss     dword ptr [ebp - 0d0h], xmm0 ; +0749
    and       ecx, 0fffh ; +0751
    movss     xmm0, dword ptr [ecx*4 + particle_random_floats] ; +0757
    lea       ecx, [eax + edx*1 + 9] ; +0760
    mov       edx, dword ptr [ebp - 0ch] ; +0764
    movss     dword ptr [ebp - 0cch], xmm0 ; +0767
    and       ecx, 0fffh ; +076f
    movss     xmm0, dword ptr [ecx*4 + particle_random_floats] ; +0775
    movss     dword ptr [ebp - 0c8h], xmm0 ; +077e
    lea       eax, [eax + edx*1 + 9] ; +0786
    and       eax, 0fffh ; +078a
    cmp       byte ptr [esi + 0a0h], 0 ; +078f
    movss     xmm0, dword ptr [eax*4 + particle_random_floats] ; +0796
    movss     dword ptr [ebp - 0c4h], xmm0 ; +079f
    movaps    xmm3, xmmword ptr [ebp - 0d0h] ; +07a7
    mulps     xmm3, xmmword ptr [ebp - 0210h] ; +07ae
    movaps    xmm0, xmmword ptr [ebp - 0270h] ; +07b5
    addps     xmm3, xmmword ptr [ebp - 0250h] ; +07bc
    addps     xmm0, xmm7 ; +07c3

    ; Choose proportional lifetime or absolute time for the oscillation phase.
    je        short L0816 ; +07c6
    mov       ecx, dword ptr [ebp - 02ch] ; +07c8
    movaps    xmm5, xmmword ptr [ecx] ; +07cb
    movaps    xmm7, xmmword ptr [ebp - 0200h] ; +07ce
    rcpps     xmm5, xmm5 ; +07d5
    mulps     xmm5, xmmword ptr [ebp - 0f0h] ; +07d8
    mulps     xmm1, xmm5 ; +07df
    mulps     xmm1, xmmword ptr [ebp - 0100h] ; +07e2
    addps     xmm1, xmm7 ; +07e9
    movaps    xmmword ptr [ebp - 0140h], xmm1 ; +07ec
    movaps    xmm1, xmmword ptr [ebp - 0300h] ; +07f3
    mulps     xmm6, xmm5 ; +07fa
    mulps     xmm6, xmmword ptr [ebp - 0100h] ; +07fd
    mulps     xmm1, xmm5 ; +0804
    mulps     xmm1, xmmword ptr [ebp - 0100h] ; +0807
    addps     xmm6, xmm7 ; +080e
    addps     xmm1, xmm7 ; +0811
    jmp       short L082D ; +0814

L0816:
    mulps     xmm1, xmm5 ; +0816
    movaps    xmmword ptr [ebp - 0140h], xmm1 ; +0819
    movaps    xmm1, xmmword ptr [ebp - 0300h] ; +0820
    mulps     xmm6, xmm5 ; +0827
    mulps     xmm1, xmm5 ; +082a

L082D:
    mov       eax, dword ptr [ebp - 024h] ; +082d
    mulps     xmm0, xmm4 ; +0830
    mulps     xmm2, xmm4 ; +0833
    movaps    xmm5, xmmword ptr [simd_one] ; +0836
    mulps     xmm3, xmm4 ; +083d
    movaps    xmm4, xmmword ptr [simd_two_to_the_23] ; +0840
    movaps    xmmword ptr [ebp - 02d0h], xmm0 ; +0847
    movaps    xmm0, xmmword ptr [eax] ; +084e
    movaps    xmmword ptr [ebp - 0120h], xmm1 ; +0851
    movaps    xmmword ptr [ebp - 02c0h], xmm2 ; +0858
    movaps    xmmword ptr [ebp - 0170h], xmm0 ; +085f
    movaps    xmm0, xmmword ptr [eax + 010h] ; +0866
    movaps    xmmword ptr [ebp - 0130h], xmm6 ; +086a
    movaps    xmm6, xmmword ptr [simd_clear_sign] ; +0871
    movaps    xmmword ptr [ebp - 0160h], xmm0 ; +0878
    movaps    xmm0, xmmword ptr [eax + 020h] ; +087f
    movaps    xmmword ptr [ebp - 0150h], xmm0 ; +0883
    movaps    xmm0, xmm6 ; +088a
    andps     xmm0, xmmword ptr [ebp - 0140h] ; +088d
    movaps    xmmword ptr [ebp - 02b0h], xmm3 ; +0894
    movaps    xmm1, xmm0 ; +089b
    addps     xmm1, xmm4 ; +089e
    andps     xmm1, xmmword ptr [simd_clear_lsb] ; +08a1
    subps     xmm1, xmm4 ; +08a8
    movaps    xmm3, xmm1 ; +08ab
    subps     xmm3, xmmword ptr [simd_two] ; +08ae
    movaps    xmm2, xmm0 ; +08b5
    cmpltps   xmm2, xmm1 ; +08b8
    andps     xmm3, xmm2 ; +08bc
    andnps    xmm2, xmm1 ; +08bf
    orps      xmm3, xmm2 ; +08c2
    subps     xmm0, xmm3 ; +08c5
    movaps    xmm1, xmm5 ; +08c8
    cmpleps   xmm1, xmm0 ; +08cb
    movaps    xmm2, xmm1 ; +08cf
    xorps     xmm1, xmmword ptr [ebp - 0140h] ; +08d2
    andps     xmm1, xmmword ptr [simd_sign] ; +08d9
    andps     xmm2, xmm5 ; +08e0
    subps     xmm0, xmm2 ; +08e3
    movaps    xmmword ptr [ebp - 0f0h], xmm0 ; +08e6
    movaps    xmm2, xmm0 ; +08ed
    movaps    xmm0, xmmword ptr [simd_four] ; +08f0
    mulps     xmm2, xmm0 ; +08f7
    movaps    xmm3, xmm0 ; +08fa
    subps     xmm3, xmm2 ; +08fd
    mulps     xmm3, xmmword ptr [ebp - 0f0h] ; +0900
    xorps     xmm3, xmm1 ; +0907
    mulps     xmm3, xmmword ptr [ebp - 02d0h] ; +090a
    movaps    xmm1, xmm6 ; +0911
    andps     xmm1, xmmword ptr [ebp - 0130h] ; +0914
    movaps    xmmword ptr [ebp - 0110h], xmm6 ; +091b
    movaps    xmm2, xmm1 ; +0922
    addps     xmm2, xmm4 ; +0925
    andps     xmm2, xmmword ptr [simd_clear_lsb] ; +0928
    subps     xmm2, xmm4 ; +092f
    movaps    xmm6, xmm2 ; +0932
    subps     xmm6, xmmword ptr [simd_two] ; +0935
    movaps    xmm4, xmm1 ; +093c
    cmpltps   xmm4, xmm2 ; +093f
    andps     xmm6, xmm4 ; +0943
    andnps    xmm4, xmm2 ; +0946
    orps      xmm6, xmm4 ; +0949
    subps     xmm1, xmm6 ; +094c
    movaps    xmm2, xmm5 ; +094f
    cmpleps   xmm2, xmm1 ; +0952
    movaps    xmm4, xmm2 ; +0956
    xorps     xmm2, xmmword ptr [ebp - 0130h] ; +0959
    andps     xmm2, xmmword ptr [simd_sign] ; +0960
    andps     xmm4, xmm5 ; +0967
    subps     xmm1, xmm4 ; +096a
    movaps    xmm6, xmm1 ; +096d
    mulps     xmm6, xmm0 ; +0970
    movaps    xmm4, xmm0 ; +0973
    subps     xmm4, xmm6 ; +0976
    mulps     xmm4, xmm1 ; +0979
    xorps     xmm4, xmm2 ; +097c
    movaps    xmm2, xmmword ptr [ebp - 0110h] ; +097f
    andps     xmm2, xmmword ptr [ebp - 0120h] ; +0986
    mulps     xmm4, xmmword ptr [ebp - 02c0h] ; +098d
    movaps    xmmword ptr [ebp - 0110h], xmm2 ; +0994
    movaps    xmm1, xmm2 ; +099b
    addps     xmm1, xmmword ptr [simd_two_to_the_23] ; +099e
    andps     xmm1, xmmword ptr [simd_clear_lsb] ; +09a5
    subps     xmm1, xmmword ptr [simd_two_to_the_23] ; +09ac
    mov       ecx, dword ptr [esi + 09ch] ; +09b3
    movaps    xmm7, xmmword ptr [ebp - 0150h] ; +09b9
    cmpltps   xmm2, xmm1 ; +09c0
    movaps    xmm6, xmm1 ; +09c4
    subps     xmm6, xmmword ptr [simd_two] ; +09c7
    andps     xmm6, xmm2 ; +09ce
    andnps    xmm2, xmm1 ; +09d1
    orps      xmm6, xmm2 ; +09d4
    movaps    xmm2, xmmword ptr [ebp - 0110h] ; +09d7
    subps     xmm2, xmm6 ; +09de
    movaps    xmm1, xmm5 ; +09e1
    cmpleps   xmm1, xmm2 ; +09e4
    movaps    xmm6, xmm1 ; +09e8
    xorps     xmm1, xmmword ptr [ebp - 0120h] ; +09eb
    andps     xmm1, xmmword ptr [simd_sign] ; +09f2
    andps     xmm6, xmm5 ; +09f9
    subps     xmm2, xmm6 ; +09fc
    movaps    xmm6, xmm2 ; +09ff
    mulps     xmm6, xmm0 ; +0a02
    subps     xmm0, xmm6 ; +0a05
    movaps    xmm6, xmmword ptr [ebp - 0160h] ; +0a08
    mov       edx, 1 ; +0a0f
    mulps     xmm0, xmm2 ; +0a14
    shl       edx, cl ; +0a17
    xorps     xmm1, xmm0 ; +0a19
    mulps     xmm1, xmmword ptr [ebp - 02b0h] ; +0a1c
    movaps    xmm0, xmmword ptr [ebp - 0170h] ; +0a23
    movaps    xmmword ptr [ebp - 0330h], xmm1 ; +0a2a
    movaps    xmm2, xmm0 ; +0a31
    addps     xmm7, xmm1 ; +0a34
    movaps    xmm1, xmmword ptr [ebp - 01b0h] ; +0a37
    addps     xmm2, xmm3 ; +0a3e
    addps     xmm6, xmm4 ; +0a41
    test      edx, 0c100c0h ; +0a44

    ; Clamp normalized color fields before applying the active-lane masks.
    je        short L0AAB ; +0a4a
    minps     xmm2, xmm5 ; +0a4c
    maxps     xmm2, xmmword ptr [simd_zero] ; +0a4f
    movaps    xmm5, xmm1 ; +0a56
    andnps    xmm5, xmm0 ; +0a59
    andps     xmm2, xmm1 ; +0a5c
    orps      xmm2, xmm5 ; +0a5f
    movaps    xmmword ptr [eax], xmm2 ; +0a62
    minps     xmm6, xmmword ptr [simd_one] ; +0a65
    maxps     xmm6, xmmword ptr [simd_zero] ; +0a6c
    movaps    xmm0, xmm1 ; +0a73
    andnps    xmm0, xmmword ptr [ebp - 0160h] ; +0a76
    andps     xmm6, xmm1 ; +0a7d
    orps      xmm6, xmm0 ; +0a80
    movaps    xmmword ptr [eax + 010h], xmm6 ; +0a83
    minps     xmm7, xmmword ptr [simd_one] ; +0a87
    maxps     xmm7, xmmword ptr [simd_zero] ; +0a8e
    movaps    xmm0, xmm1 ; +0a95
    andnps    xmm0, xmmword ptr [ebp - 0150h] ; +0a98
    andps     xmm7, xmm1 ; +0a9f
    orps      xmm7, xmm0 ; +0aa2
    movaps    xmmword ptr [eax + 020h], xmm7 ; +0aa5
    jmp       short L0AE2 ; +0aa9

L0AAB:
    movaps    xmm5, xmm1 ; +0aab
    andnps    xmm5, xmm0 ; +0aae
    movaps    xmm0, xmm1 ; +0ab1
    andnps    xmm0, xmmword ptr [ebp - 0160h] ; +0ab4
    andps     xmm6, xmm1 ; +0abb
    orps      xmm0, xmm6 ; +0abe
    movaps    xmmword ptr [eax + 010h], xmm0 ; +0ac1
    movaps    xmm0, xmm1 ; +0ac5
    andnps    xmm0, xmmword ptr [ebp - 0150h] ; +0ac8
    andps     xmm2, xmm1 ; +0acf
    andps     xmm7, xmm1 ; +0ad2
    orps      xmm5, xmm2 ; +0ad5
    orps      xmm0, xmm7 ; +0ad8
    movaps    xmmword ptr [eax], xmm5 ; +0adb
    movaps    xmmword ptr [eax + 020h], xmm0 ; +0ade

L0AE2:
    cmp       byte ptr [esi + 0a2h], 0 ; +0ae2
    je        short L0B5C ; +0ae9
    cmp       dword ptr [esi + 09ch], 0 ; +0aeb
    jne       short L0B5C ; +0af2
    mov       eax, dword ptr [ebp - 038h] ; +0af4
    movaps    xmm6, xmmword ptr [eax] ; +0af7
    movaps    xmm7, xmmword ptr [eax + 010h] ; +0afa
    movaps    xmm2, xmmword ptr [eax + 020h] ; +0afe
    addps     xmm2, xmmword ptr [ebp - 0330h] ; +0b02
    movaps    xmm5, xmm6 ; +0b09
    addps     xmm5, xmm3 ; +0b0c
    movaps    xmm3, xmm1 ; +0b0f
    andnps    xmm3, xmm6 ; +0b12
    movaps    xmm6, xmmword ptr [ebp - 0180h] ; +0b15
    andps     xmm5, xmm1 ; +0b1c
    orps      xmm3, xmm5 ; +0b1f
    movaps    xmm5, xmmword ptr [ebp - 01a0h] ; +0b22
    movaps    xmmword ptr [eax], xmm3 ; +0b29
    movaps    xmm0, xmm7 ; +0b2c
    addps     xmm0, xmm4 ; +0b2f
    movaps    xmm4, xmmword ptr [ebp - 0190h] ; +0b32
    andps     xmm0, xmm1 ; +0b39
    movaps    xmm3, xmm1 ; +0b3c
    andnps    xmm3, xmm7 ; +0b3f
    orps      xmm0, xmm3 ; +0b42
    movaps    xmmword ptr [eax + 010h], xmm0 ; +0b45
    movaps    xmm0, xmmword ptr [eax + 020h] ; +0b49
    andps     xmm2, xmm1 ; +0b4d
    andnps    xmm1, xmm0 ; +0b50
    orps      xmm2, xmm1 ; +0b53
    movaps    xmmword ptr [eax + 020h], xmm2 ; +0b56
    jmp       short L0B74 ; +0b5a

L0B5C:
    movaps    xmm5, xmmword ptr [ebp - 01a0h] ; +0b5c
    movaps    xmm4, xmmword ptr [ebp - 0190h] ; +0b63
    movaps    xmm6, xmmword ptr [ebp - 0180h] ; +0b6a

L0B71:
    mov       eax, dword ptr [ebp - 038h] ; +0b71

L0B74:
    mov       ecx, dword ptr [ebp - 054h] ; +0b74
    mov       edx, dword ptr [ebp - 044h] ; +0b77
    add       dword ptr [ebp - 040h], ecx ; +0b7a
    add       dword ptr [ebp - 02ch], edx ; +0b7d
    mov       ecx, dword ptr [ebp - 050h] ; +0b80
    mov       edx, dword ptr [ebp - 048h] ; +0b83
    add       eax, dword ptr [ebp - 04ch] ; +0b86
    add       dword ptr [ebp - 024h], ecx ; +0b89
    add       dword ptr [ebp - 018h], edx ; +0b8c
    dec       dword ptr [ebp - 030h] ; +0b8f
    mov       dword ptr [ebp - 038h], eax ; +0b92

    ; Advance to the next padded block of particles.
    jne       near ptr L02E2 ; +0b95
    pop       edi ; +0b9b
    pop       esi ; +0b9c
    mov       esp, ebp ; +0b9d
    pop       ebp ; +0b9f
    mov       esp, ebx ; +0ba0
    pop       ebx ; +0ba2
    ret       0ch ; +0ba3
?Operate@C_OP_OscillateVector@@EBEXPAVCParticleCollection@@MPAX@Z ENDP
END
