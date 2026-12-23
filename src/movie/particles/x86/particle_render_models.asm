; Render a model for each particle in the sorted render list.
; Query methods handle the engine-specific model dispatch.

.686p
.xmm
.model flat
option prologue:none
option epilogue:none

EXTERN angle_matrix:NEAR
EXTERN check_security_cookie:NEAR
EXTERN concat_transforms:NEAR
EXTERN get_render_list:NEAR
EXTERN has_particle_attribute:NEAR
EXTERN magnitude_bits:DWORD
EXTERN particle_system_manager:DWORD
EXTERN perpendicular_threshold:DWORD
EXTERN radians_to_degrees:DWORD
EXTERN scalar_one:DWORD
EXTERN security_cookie:DWORD
EXTERN set_scale_matrix:NEAR
EXTERN sign_bits:DWORD
EXTERN vector_normalize:NEAR
EXTERN vector_origin:DWORD

.code
PUBLIC ?Render@C_OP_RenderModels@@EBEXPAVIMatRenderContext@@PAVCParticleCollection@@ABVVector4D@@PAX@Z
?Render@C_OP_RenderModels@@EBEXPAVIMatRenderContext@@PAVCParticleCollection@@ABVVector4D@@PAX@Z PROC

    ; Align the frame and initialize particle visibility.
    push      ebx ; +0000
    mov       ebx, esp ; +0001
    sub       esp, 8 ; +0003
    and       esp, 0fffffff0h ; +0006
    add       esp, 4 ; +0009
    push      ebp ; +000c
    mov       ebp, dword ptr [ebx + 4] ; +000d
    mov       dword ptr [esp + 4], ebp ; +0010
    mov       ebp, esp ; +0014
    sub       esp, 0208h ; +0016
    mov       eax, dword ptr [security_cookie] ; +001c
    xor       eax, ebp ; +0021
    mov       dword ptr [ebp - 4], eax ; +0023
    mov       eax, dword ptr [ebx + 8] ; +0026
    movss     xmm0, dword ptr [scalar_one] ; +0029
    push      esi ; +0031
    mov       esi, dword ptr [ebx + 0ch] ; +0032
    push      edi ; +0035
    mov       edi, ecx ; +0036
    lea       ecx, [ebp - 010h] ; +0038
    push      ecx ; +003b
    lea       edx, [ebp - 0dch] ; +003c
    push      edx ; +0042
    push      0 ; +0043
    push      eax ; +0045
    mov       ecx, esi ; +0046
    mov       dword ptr [ebp - 0b8h], edi ; +0048
    movss     dword ptr [ebp - 010h], xmm0 ; +004e
    movss     dword ptr [ebp - 0ch], xmm0 ; +0053
    mov       byte ptr [ebp - 8], 0 ; +0058

    ; Collect particles to draw, then begin the draw-models query.
    call      get_render_list ; +005c
    mov       dword ptr [ebp - 0c8h], eax ; +0061
    mov       eax, dword ptr [particle_system_manager] ; +0067
    mov       ecx, dword ptr [eax + 013ch] ; +006c
    mov       edx, dword ptr [ecx] ; +0072
    mov       edx, dword ptr [edx + 0a0h] ; +0074
    push      esi ; +007a
    lea       eax, [esi + 0a8h] ; +007b
    push      eax ; +0081
    mov       eax, dword ptr [ebp - 0dch] ; +0082
    push      eax ; +0088
    call      edx ; +0089
    mov       eax, dword ptr [esi + 0158h] ; +008b
    shr       eax, 2 ; +0091
    mov       dword ptr [ebp - 01a0h], eax ; +0094
    mov       eax, dword ptr [esi + 0f8h] ; +009a
    mov       dword ptr [ebp - 0158h], eax ; +00a0
    mov       eax, dword ptr [edi + 02b8h] ; +00a6
    mov       edx, dword ptr [esi + eax*4 + 0f8h] ; +00ac
    mov       ecx, dword ptr [esi + eax*4 + 0158h] ; +00b3
    mov       eax, dword ptr [edi + 02bch] ; +00ba
    mov       dword ptr [ebp - 0174h], edx ; +00c0
    mov       edx, dword ptr [esi + eax*4 + 0158h] ; +00c6
    mov       eax, dword ptr [esi + eax*4 + 0f8h] ; +00cd
    mov       dword ptr [ebp - 0194h], eax ; +00d4
    mov       eax, dword ptr [edi + 02c4h] ; +00da
    shr       edx, 2 ; +00e0
    mov       dword ptr [ebp - 017ch], edx ; +00e3
    mov       edx, dword ptr [esi + eax*4 + 0158h] ; +00e9
    shr       edx, 2 ; +00f0
    mov       dword ptr [ebp - 01a4h], edx ; +00f3
    mov       edx, dword ptr [esi + eax*4 + 0f8h] ; +00f9
    mov       eax, dword ptr [edi + 02c0h] ; +0100
    mov       dword ptr [ebp - 0154h], edx ; +0106
    mov       edx, dword ptr [esi + eax*4 + 0158h] ; +010c
    mov       eax, dword ptr [esi + eax*4 + 0f8h] ; +0113
    mov       dword ptr [ebp - 01bch], eax ; +011a
    mov       eax, dword ptr [esi + 0170h] ; +0120
    shr       eax, 2 ; +0126
    mov       dword ptr [ebp - 01ach], eax ; +0129
    mov       eax, dword ptr [esi + 0174h] ; +012f
    shr       eax, 2 ; +0135
    mov       dword ptr [ebp - 01a8h], eax ; +0138
    mov       eax, dword ptr [esi + 0114h] ; +013e
    mov       dword ptr [ebp - 0170h], eax ; +0144
    mov       eax, dword ptr [esi + 0198h] ; +014a
    shr       eax, 2 ; +0150
    mov       dword ptr [ebp - 0150h], eax ; +0153
    mov       eax, dword ptr [esi + 0164h] ; +0159
    shr       eax, 2 ; +015f
    shr       edx, 2 ; +0162
    mov       dword ptr [ebp - 01c8h], eax ; +0165
    mov       eax, dword ptr [esi + 0104h] ; +016b
    mov       dword ptr [ebp - 01b4h], edx ; +0171
    mov       edx, dword ptr [esi + 0110h] ; +0177
    mov       dword ptr [ebp - 0178h], eax ; +017d
    mov       eax, dword ptr [esi + 0168h] ; +0183
    shr       ecx, 2 ; +0189
    mov       dword ptr [ebp - 0160h], edx ; +018c
    mov       edx, dword ptr [esi + 0138h] ; +0192
    shr       eax, 2 ; +0198
    mov       dword ptr [ebp - 01b8h], ecx ; +019b
    mov       dword ptr [ebp - 0168h], edx ; +01a1
    mov       dword ptr [ebp - 019ch], eax ; +01a7
    mov       eax, dword ptr [esi + 0188h] ; +01ad
    mov       edx, dword ptr [esi + 0108h] ; +01b3
    shr       eax, 2 ; +01b9
    mov       dword ptr [ebp - 01c0h], eax ; +01bc
    mov       eax, dword ptr [esi + 0128h] ; +01c2
    mov       dword ptr [ebp - 0190h], eax ; +01c8
    mov       eax, dword ptr [esi + 01a8h] ; +01ce
    shr       eax, 2 ; +01d4
    mov       dword ptr [ebp - 0198h], edx ; +01d7
    mov       edx, dword ptr [esi + 0148h] ; +01dd
    mov       dword ptr [ebp - 01b0h], eax ; +01e3
    mov       eax, dword ptr [edi + 02ach] ; +01e9
    mov       dword ptr [ebp - 0180h], edx ; +01ef
    mov       edx, dword ptr [esi + eax*4 + 0158h] ; +01f5
    mov       eax, dword ptr [esi + eax*4 + 0f8h] ; +01fc
    mov       dword ptr [ebp - 01cch], eax ; +0203
    mov       eax, dword ptr [esi + 0178h] ; +0209
    shr       eax, 2 ; +020f
    shr       edx, 2 ; +0212
    mov       dword ptr [ebp - 015ch], eax ; +0215
    mov       eax, dword ptr [edi + 02b0h] ; +021b
    mov       edi, dword ptr [edi + 02c8h] ; +0221
    mov       dword ptr [ebp - 01c4h], edx ; +0227
    mov       edx, dword ptr [esi + 0118h] ; +022d
    mov       dword ptr [ebp - 0164h], edx ; +0233
    mov       dword ptr [ebp - 0d8h], eax ; +0239

    ; Resolve the optional skin number from a control point.
    cmp       edi, -1 ; +023f
    jle       short start_particle_iteration ; +0242
    mov       eax, dword ptr [esi + 07ch] ; +0244
    dec       eax ; +0247
    cmp       edi, eax ; +0248
    jl        short L024E ; +024a
    mov       edi, eax ; +024c

L024E:
    lea       eax, [edi + edi*4] ; +024e
    shl       eax, 5 ; +0251
    add       eax, dword ptr [esi + 080h] ; +0254
    movq      xmm0, qword ptr [eax] ; +025a
    mov       edx, dword ptr [eax + 8] ; +025e
    movq      qword ptr [ebp - 014ch], xmm0 ; +0261
    cvttss2si eax, dword ptr [ebp - 014ch] ; +0269
    mov       dword ptr [ebp - 0144h], edx ; +0271
    mov       dword ptr [ebp - 0d8h], eax ; +0277

start_particle_iteration:
    cmp       dword ptr [ebp - 0dch], 0 ; +027d
    mov       dword ptr [ebp - 0f4h], 0 ; +0284
    jle       near ptr finish_draw_models ; +028e
    mov       eax, dword ptr [ebp - 0c8h] ; +0294
    add       eax, 4 ; +029a
    jmp       short render_particle ; +029d
    nop ; +029f

next_particle:
    mov       eax, dword ptr [ebp - 016ch] ; +02a0
    mov       ecx, dword ptr [ebp - 01b8h] ; +02a6

render_particle:
    mov       edi, dword ptr [eax - 010h] ; +02ac
    sub       eax, 010h ; +02af
    mov       dword ptr [ebp - 016ch], eax ; +02b2
    mov       eax, edi ; +02b8
    cdq ; +02ba
    and       edx, 3 ; +02bb
    add       eax, edx ; +02be
    mov       edx, dword ptr [ebp - 0174h] ; +02c0
    sar       eax, 2 ; +02c6
    mov       dword ptr [ebp - 0a4h], eax ; +02c9
    imul      eax, ecx ; +02cf
    mov       dword ptr [ebp - 0c8h], edi ; +02d2
    and       edi, 3 ; +02d8
    lea       ecx, [edi + eax*4] ; +02db
    cvttss2si eax, dword ptr [edx + ecx*4] ; +02de
    mov       ecx, dword ptr [ebp - 0b8h] ; +02e3
    mov       edx, dword ptr [ecx + 02bch] ; +02e9
    push      edx ; +02ef
    push      esi ; +02f0
    mov       dword ptr [ebp - 0f0h], eax ; +02f1
    mov       dword ptr [ebp - 0d0h], 1 ; +02f7

    ; Read a bodygroup attribute when the collection supplies it.
    call      has_particle_attribute ; +0301
    mov       ecx, dword ptr [ebp - 0b8h] ; +0306
    test      al, al ; +030c
    je        short L033A ; +030e
    cmp       dword ptr [ecx + 02bch], 013h ; +0310
    je        short L033A ; +0317
    mov       eax, dword ptr [ebp - 0a4h] ; +0319
    imul      eax, dword ptr [ebp - 017ch] ; +031f
    lea       edx, [edi + eax*4] ; +0326
    mov       eax, dword ptr [ebp - 0194h] ; +0329
    cvttss2si edx, dword ptr [eax + edx*4] ; +032f
    mov       dword ptr [ebp - 0d0h], edx ; +0334

L033A:
    cmp       byte ptr [ecx + 02d4h], 0 ; +033a
    mov       eax, dword ptr [ecx + 02b4h] ; +0341
    mov       dword ptr [ebp - 0b4h], eax ; +0347
    jne       short L0379 ; +034d
    cmp       dword ptr [ecx + 02c0h], 013h ; +034f
    je        short L0379 ; +0356
    mov       edx, dword ptr [ebp - 0a4h] ; +0358
    imul      edx, dword ptr [ebp - 01b4h] ; +035e
    lea       eax, [edi + edx*4] ; +0365
    mov       edx, dword ptr [ebp - 01bch] ; +0368
    cvttss2si eax, dword ptr [edx + eax*4] ; +036e
    mov       dword ptr [ebp - 0b4h], eax ; +0373

    ; Read the animation-rate multiplier when one is configured.
L0379:
    cmp       byte ptr [ecx + 02a6h], 0 ; +0379
    movss     xmm0, dword ptr [ecx + 02d0h] ; +0380
    movss     dword ptr [ebp - 0cch], xmm0 ; +0388
    je        short L03C2 ; +0390
    cmp       dword ptr [ecx + 02ach], 013h ; +0392
    je        short L03C2 ; +0399
    mov       ecx, dword ptr [ebp - 0a4h] ; +039b
    imul      ecx, dword ptr [ebp - 01c4h] ; +03a1
    mov       eax, dword ptr [ebp - 01cch] ; +03a8
    lea       edx, [edi + ecx*4] ; +03ae
    movss     xmm1, dword ptr [eax + edx*4] ; +03b1
    mulss     xmm1, xmm0 ; +03b6
    movss     dword ptr [ebp - 0cch], xmm1 ; +03ba

L03C2:
    mov       eax, dword ptr [ebp - 0a4h] ; +03c2
    imul      eax, dword ptr [ebp - 01a0h] ; +03c8
    mov       edx, dword ptr [ebp - 0158h] ; +03cf
    lea       ecx, [edi + eax*4] ; +03d5
    movss     xmm0, dword ptr [edx + ecx*4] ; +03d8
    movss     dword ptr [ebp - 018ch], xmm0 ; +03dd
    movss     xmm0, dword ptr [edx + ecx*4 + 010h] ; +03e5
    lea       ecx, [edi + eax*4 + 8] ; +03eb
    mov       eax, dword ptr [ebp - 0a4h] ; +03ef
    imul      eax, dword ptr [ebp - 01ach] ; +03f5
    movss     dword ptr [ebp - 0188h], xmm0 ; +03fc
    movss     xmm0, dword ptr [edx + ecx*4] ; +0404
    mov       edx, dword ptr [ebp - 0160h] ; +0409
    movss     dword ptr [ebp - 0184h], xmm0 ; +040f
    lea       ecx, [edi + eax*4] ; +0417
    movss     xmm0, dword ptr [edx + ecx*4] ; +041a
    movss     dword ptr [ebp - 0e4h], xmm0 ; +041f
    movss     xmm0, dword ptr [edx + ecx*4 + 010h] ; +0427
    movss     dword ptr [ebp - 0f8h], xmm0 ; +042d
    lea       eax, [edi + eax*4 + 8] ; +0435
    movss     xmm0, dword ptr [edx + eax*4] ; +0439
    mov       eax, dword ptr [ebp - 0a4h] ; +043e
    mov       edx, dword ptr [ebp - 0168h] ; +0444
    mov       ecx, eax ; +044a
    imul      ecx, dword ptr [ebp - 0150h] ; +044c
    add       ecx, ecx ; +0453
    movss     dword ptr [ebp - 0e8h], xmm0 ; +0455
    movaps    xmm0, xmmword ptr [edx + ecx*8] ; +045d
    mov       edx, dword ptr [ebp - 0170h] ; +0461
    mov       ecx, eax ; +0467
    imul      ecx, dword ptr [ebp - 01a8h] ; +0469
    add       ecx, ecx ; +0470
    movaps    xmm1, xmmword ptr [edx + ecx*8] ; +0472
    mov       ecx, eax ; +0476
    imul      ecx, dword ptr [ebp - 01c8h] ; +0478
    mulps     xmm0, xmm1 ; +047f
    lea       edx, [edi + ecx*4] ; +0482
    mov       ecx, dword ptr [ebp - 0178h] ; +0485
    movaps    xmmword ptr [ebp - 0200h], xmm0 ; +048b
    movss     xmm0, dword ptr [ebp + edi*4 - 0200h] ; +0492
    movss     dword ptr [ebp - 0ech], xmm0 ; +049b
    movss     xmm0, dword ptr [ecx + edx*4] ; +04a3
    mov       edx, eax ; +04a8
    imul      edx, dword ptr [ebp - 01b0h] ; +04aa
    lea       ecx, [edi + edx*4] ; +04b1
    mov       edx, dword ptr [ebp - 0180h] ; +04b4
    movss     xmm1, dword ptr [edx + ecx*4] ; +04ba
    mov       ecx, eax ; +04bf
    imul      eax, dword ptr [ebp - 019ch] ; +04c1
    imul      ecx, dword ptr [ebp - 01c0h] ; +04c8
    lea       edx, [edi + ecx*4] ; +04cf
    mov       ecx, dword ptr [ebp - 0190h] ; +04d2
    movss     dword ptr [ebp - 0d4h], xmm0 ; +04d8
    movss     xmm0, dword ptr [radians_to_degrees] ; +04e0
    mulss     xmm1, xmm0 ; +04e8
    movss     dword ptr [ebp - 01d8h], xmm1 ; +04ec
    movss     xmm1, dword ptr [ecx + edx*4] ; +04f4
    lea       edx, [edi + eax*4] ; +04f9
    mov       eax, dword ptr [ebp - 0198h] ; +04fc
    mulss     xmm1, xmm0 ; +0502
    movss     dword ptr [ebp - 01d4h], xmm1 ; +0506
    movss     xmm1, dword ptr [eax + edx*4] ; +050e
    lea       ecx, [ebp - 0a0h] ; +0513
    push      ecx ; +0519
    lea       edx, [ebp - 01d8h] ; +051a
    mulss     xmm1, xmm0 ; +0520
    push      edx ; +0524
    movss     dword ptr [ebp - 01d0h], xmm1 ; +0525

    ; Build the particle's pitch, yaw and roll rotation.
    call      angle_matrix ; +052d
    mov       eax, dword ptr [ebp - 0b8h] ; +0532
    add       esp, 8 ; +0538
    cmp       byte ptr [eax + 02a4h], 0 ; +053b
    je        short L0571 ; +0542
    movss     xmm0, dword ptr [ebp - 0d4h] ; +0544
    lea       ecx, [ebp - 040h] ; +054c
    push      ecx ; +054f
    sub       esp, 0ch ; +0550
    movss     dword ptr [esp + 8], xmm0 ; +0553
    movss     dword ptr [esp + 4], xmm0 ; +0559
    movss     dword ptr [esp], xmm0 ; +055f

    ; Use a scale matrix for particles whose normal is ignored.
    call      set_scale_matrix ; +0564
    add       esp, 010h ; +0569
    jmp       near ptr L0A0F ; +056c

L0571:
    mov       edx, dword ptr [esi + 01ach] ; +0571
    imul      edx, dword ptr [ebp - 0a4h] ; +0577
    mov       eax, dword ptr [esi + 014ch] ; +057e
    add       edx, edi ; +0584
    movss     xmm0, dword ptr [eax + edx*4] ; +0586
    lea       eax, [eax + edx*4] ; +058b
    movss     dword ptr [ebp - 0c4h], xmm0 ; +058e
    movss     xmm0, dword ptr [eax + 010h] ; +0596
    lea       ecx, [ebp - 0c4h] ; +059b
    movss     dword ptr [ebp - 0c0h], xmm0 ; +05a1
    movss     xmm0, dword ptr [eax + 020h] ; +05a9
    push      ecx ; +05ae
    movss     dword ptr [ebp - 0bch], xmm0 ; +05af

    ; Normalize the normal and build a perpendicular basis.
    call      vector_normalize ; +05b7
    fstp      st(0) ; +05bc
    movss     xmm0, dword ptr [ebp - 0c0h] ; +05be
    movss     xmm2, dword ptr [scalar_one] ; +05c6
    subss     xmm2, dword ptr [ebp - 0bch] ; +05ce
    mulss     xmm0, xmm0 ; +05d6
    mulss     xmm2, xmm0 ; +05da
    xorps     xmm0, xmm0 ; +05de
    addss     xmm2, dword ptr [ebp - 0bch] ; +05e1
    movss     dword ptr [ebp - 0ach], xmm0 ; +05e9
    movss     xmm0, dword ptr [ebp - 0c4h] ; +05f1
    xorps     xmm0, xmmword ptr [sign_bits] ; +05f9
    lea       edx, [ebp - 0b0h] ; +0600
    push      edx ; +0606
    movss     dword ptr [ebp - 0b0h], xmm2 ; +0607
    movss     dword ptr [ebp - 0a8h], xmm0 ; +060f
    call      vector_normalize ; +0617
    fstp      st(0) ; +061c
    movss     xmm1, dword ptr [ebp - 0ach] ; +061e
    movss     xmm3, dword ptr [ebp - 0b0h] ; +0626
    movss     xmm2, dword ptr [ebp - 0c0h] ; +062e
    movss     xmm5, dword ptr [ebp - 0bch] ; +0636
    movaps    xmm0, xmm1 ; +063e
    mulss     xmm0, xmm2 ; +0641
    movaps    xmm4, xmm3 ; +0645
    mulss     xmm4, dword ptr [ebp - 0c4h] ; +0648
    addss     xmm0, xmm4 ; +0650
    movss     xmm4, dword ptr [ebp - 0a8h] ; +0654
    movaps    xmm6, xmm4 ; +065c
    mulss     xmm6, xmm5 ; +065f
    addss     xmm0, xmm6 ; +0663
    movaps    xmm6, xmm0 ; +0667
    mulss     xmm6, dword ptr [ebp - 0c4h] ; +066a
    lea       eax, [ebp - 0b0h] ; +0672
    mulss     xmm2, xmm0 ; +0678
    mulss     xmm5, xmm0 ; +067c
    subss     xmm3, xmm6 ; +0680
    subss     xmm1, xmm2 ; +0684
    subss     xmm4, xmm5 ; +0688
    push      eax ; +068c
    movss     dword ptr [ebp - 0b0h], xmm3 ; +068d
    movss     dword ptr [ebp - 0ach], xmm1 ; +0695
    movss     dword ptr [ebp - 0a8h], xmm4 ; +069d
    call      vector_normalize ; +06a5
    fstp      st(0) ; +06aa
    movss     xmm5, dword ptr [ebp - 0ach] ; +06ac
    movss     xmm6, dword ptr [ebp - 0b0h] ; +06b4
    movss     xmm1, dword ptr [ebp - 0c0h] ; +06bc
    movss     xmm3, dword ptr [ebp - 0c4h] ; +06c4
    movss     xmm4, dword ptr [ebp - 0a8h] ; +06cc
    movaps    xmm2, xmm5 ; +06d4
    mulss     xmm2, xmm1 ; +06d7
    movaps    xmm0, xmm6 ; +06db
    mulss     xmm0, xmm3 ; +06de
    addss     xmm2, xmm0 ; +06e2
    movss     xmm0, dword ptr [ebp - 0bch] ; +06e6
    movaps    xmm7, xmm4 ; +06ee
    mulss     xmm7, xmm0 ; +06f1
    addss     xmm2, xmm7 ; +06f5
    movss     xmm7, dword ptr [magnitude_bits] ; +06f9
    add       esp, 0ch ; +0701
    andps     xmm2, xmm7 ; +0704
    comiss    xmm2, dword ptr [perpendicular_threshold] ; +0707
    jb        near ptr L081D ; +070e
    movss     xmm2, dword ptr [scalar_one] ; +0714
    xorps     xmm3, xmmword ptr [sign_bits] ; +071c
    subss     xmm2, xmm0 ; +0723
    mulss     xmm1, xmm1 ; +0727
    mulss     xmm2, xmm1 ; +072b
    addss     xmm2, xmm0 ; +072f
    xorps     xmm0, xmm0 ; +0733
    lea       ecx, [ebp - 0b0h] ; +0736
    push      ecx ; +073c
    movss     dword ptr [ebp - 0b0h], xmm2 ; +073d
    movss     dword ptr [ebp - 0ach], xmm0 ; +0745
    movss     dword ptr [ebp - 0a8h], xmm3 ; +074d
    call      vector_normalize ; +0755
    fstp      st(0) ; +075a
    movss     xmm1, dword ptr [ebp - 0ach] ; +075c
    movss     xmm3, dword ptr [ebp - 0b0h] ; +0764
    movss     xmm2, dword ptr [ebp - 0c0h] ; +076c
    movss     xmm7, dword ptr [ebp - 0c4h] ; +0774
    movss     xmm5, dword ptr [ebp - 0bch] ; +077c
    movaps    xmm0, xmm1 ; +0784
    mulss     xmm0, xmm2 ; +0787
    movaps    xmm4, xmm3 ; +078b
    mulss     xmm4, xmm7 ; +078e
    addss     xmm0, xmm4 ; +0792
    movss     xmm4, dword ptr [ebp - 0a8h] ; +0796
    movaps    xmm6, xmm4 ; +079e
    mulss     xmm6, xmm5 ; +07a1
    addss     xmm0, xmm6 ; +07a5
    movaps    xmm6, xmm0 ; +07a9
    lea       edx, [ebp - 0b0h] ; +07ac
    mulss     xmm6, xmm7 ; +07b2
    mulss     xmm2, xmm0 ; +07b6
    mulss     xmm5, xmm0 ; +07ba
    subss     xmm3, xmm6 ; +07be
    subss     xmm1, xmm2 ; +07c2
    subss     xmm4, xmm5 ; +07c6
    push      edx ; +07ca
    movss     dword ptr [ebp - 0b0h], xmm3 ; +07cb
    movss     dword ptr [ebp - 0ach], xmm1 ; +07d3
    movss     dword ptr [ebp - 0a8h], xmm4 ; +07db
    call      vector_normalize ; +07e3
    fstp      st(0) ; +07e8
    movss     xmm0, dword ptr [ebp - 0bch] ; +07ea
    movss     xmm1, dword ptr [ebp - 0c0h] ; +07f2
    movss     xmm3, dword ptr [ebp - 0c4h] ; +07fa
    movss     xmm4, dword ptr [ebp - 0a8h] ; +0802
    movss     xmm5, dword ptr [ebp - 0ach] ; +080a
    movss     xmm6, dword ptr [ebp - 0b0h] ; +0812
    add       esp, 8 ; +081a

L081D:
    mov       eax, dword ptr [ebp - 0b8h] ; +081d
    cmp       byte ptr [eax + 02a5h], 0 ; +0823
    movaps    xmm2, xmm4 ; +082a
    mulss     xmm2, xmm1 ; +082d
    movaps    xmm7, xmm5 ; +0831
    mulss     xmm7, xmm0 ; +0834
    subss     xmm2, xmm7 ; +0838
    movss     dword ptr [ebp - 0104h], xmm2 ; +083c
    movaps    xmm2, xmm0 ; +0844
    mulss     xmm2, xmm6 ; +0847
    movaps    xmm7, xmm4 ; +084b
    mulss     xmm7, xmm3 ; +084e
    subss     xmm2, xmm7 ; +0852
    movss     dword ptr [ebp - 0100h], xmm2 ; +0856
    movaps    xmm2, xmm1 ; +085e
    movaps    xmm7, xmm5 ; +0861
    mulss     xmm7, xmm3 ; +0864
    mulss     xmm2, xmm6 ; +0868
    subss     xmm7, xmm2 ; +086c
    movss     xmm2, dword ptr [ebp - 0d4h] ; +0870
    movss     dword ptr [ebp - 0fch], xmm7 ; +0878
    mulss     xmm3, xmm2 ; +0880
    mulss     xmm1, xmm2 ; +0884
    mulss     xmm0, xmm2 ; +0888
    je        near ptr L0920 ; +088c
    movss     dword ptr [ebp - 01e8h], xmm0 ; +0892
    movss     xmm0, dword ptr [sign_bits] ; +089a
    xorps     xmm6, xmm0 ; +08a2
    xorps     xmm5, xmm0 ; +08a5
    xorps     xmm0, xmm4 ; +08a8
    movss     xmm4, dword ptr [ebp - 0104h] ; +08ab
    mulss     xmm4, xmm2 ; +08b3
    movss     dword ptr [ebp - 01e4h], xmm4 ; +08b7
    movss     xmm4, dword ptr [ebp - 0100h] ; +08bf
    mulss     xmm0, xmm2 ; +08c7
    mulss     xmm4, xmm2 ; +08cb
    mulss     xmm7, xmm2 ; +08cf
    mulss     xmm6, xmm2 ; +08d3
    mulss     xmm5, xmm2 ; +08d7
    movss     xmm2, dword ptr [ebp - 01e4h] ; +08db
    movss     dword ptr [ebp - 011ch], xmm0 ; +08e3
    movss     xmm0, dword ptr [ebp - 01e8h] ; +08eb
    movss     dword ptr [ebp - 0140h], xmm2 ; +08f3
    movss     dword ptr [ebp - 0138h], xmm3 ; +08fb
    movss     dword ptr [ebp - 0130h], xmm4 ; +0903
    movss     dword ptr [ebp - 0120h], xmm7 ; +090b
    movss     dword ptr [ebp - 0118h], xmm0 ; +0913
    jmp       near ptr set_basis_origin ; +091b

L0920:
    movss     xmm7, dword ptr [ebp - 0104h] ; +0920
    mulss     xmm7, xmm2 ; +0928
    movss     dword ptr [ebp - 014ch], xmm7 ; +092c
    movss     xmm7, dword ptr [ebp - 0100h] ; +0934
    mulss     xmm7, xmm2 ; +093c
    movss     dword ptr [ebp - 0148h], xmm7 ; +0940
    movss     xmm7, dword ptr [ebp - 0fch] ; +0948
    mulss     xmm7, xmm2 ; +0950
    mulss     xmm4, xmm2 ; +0954
    mulss     xmm6, xmm2 ; +0958
    mulss     xmm5, xmm2 ; +095c
    movss     xmm2, dword ptr [ebp - 014ch] ; +0960
    movss     dword ptr [ebp - 0130h], xmm1 ; +0968
    movss     xmm1, dword ptr [ebp - 0148h] ; +0970
    movss     dword ptr [ebp - 0140h], xmm3 ; +0978
    movss     dword ptr [ebp - 0138h], xmm2 ; +0980
    movss     dword ptr [ebp - 0120h], xmm0 ; +0988
    movss     dword ptr [ebp - 011ch], xmm4 ; +0990
    movss     dword ptr [ebp - 0118h], xmm7 ; +0998

    ; Set the basis origin before composing it with the rotation.
set_basis_origin:
    movss     xmm0, dword ptr [vector_origin + 8] ; +09a0
    movss     xmm2, dword ptr [vector_origin] ; +09a8
    movss     dword ptr [ebp - 0114h], xmm0 ; +09b0
    movss     dword ptr [ebp - 0128h], xmm1 ; +09b8
    movss     xmm1, dword ptr [vector_origin + 4] ; +09c0
    movss     dword ptr [ebp - 013ch], xmm6 ; +09c8
    movss     dword ptr [ebp - 0134h], xmm2 ; +09d0
    movdqa    xmm0, xmmword ptr [ebp - 0140h] ; +09d8
    movdqa    xmmword ptr [ebp - 040h], xmm0 ; +09e0
    movss     dword ptr [ebp - 012ch], xmm5 ; +09e5
    movss     dword ptr [ebp - 0124h], xmm1 ; +09ed
    movdqa    xmm0, xmmword ptr [ebp - 0130h] ; +09f5
    movdqa    xmmword ptr [ebp - 030h], xmm0 ; +09fd
    movdqa    xmm0, xmmword ptr [ebp - 0120h] ; +0a02
    movdqa    xmmword ptr [ebp - 020h], xmm0 ; +0a0a

L0A0F:
    lea       ecx, [ebp - 070h] ; +0a0f
    push      ecx ; +0a12
    lea       edx, [ebp - 0a0h] ; +0a13
    push      edx ; +0a19
    lea       eax, [ebp - 040h] ; +0a1a
    push      eax ; +0a1d

    ; Compose the basis and rotation, then copy in the particle's world position.
    call      concat_transforms ; +0a1e
    movss     xmm0, dword ptr [ebp - 018ch] ; +0a23
    mov       edx, dword ptr [ebp - 0b8h] ; +0a2b
    movss     dword ptr [ebp - 064h], xmm0 ; +0a31
    movss     xmm0, dword ptr [ebp - 0188h] ; +0a36
    add       esp, 0ch ; +0a3e
    cmp       byte ptr [edx + 02a8h], 0 ; +0a41
    movss     dword ptr [ebp - 054h], xmm0 ; +0a48
    movss     xmm0, dword ptr [ebp - 0184h] ; +0a4d
    movss     dword ptr [ebp - 044h], xmm0 ; +0a55
    je        short L0A92 ; +0a5a
    cmp       dword ptr [edx + 02c4h], 013h ; +0a5c
    je        short L0A92 ; +0a63
    mov       eax, dword ptr [ebp - 0a4h] ; +0a65
    imul      eax, dword ptr [ebp - 01a4h] ; +0a6b
    movss     xmm1, dword ptr [scalar_one] ; +0a72
    lea       ecx, [edi + eax*4] ; +0a7a
    mov       eax, dword ptr [ebp - 0154h] ; +0a7d
    movss     xmm0, dword ptr [eax + ecx*4] ; +0a83
    movss     dword ptr [ebp - 0cch], xmm1 ; +0a88
    jmp       short L0ACD ; +0a90

L0A92:
    cmp       byte ptr [edx + 02a7h], 0 ; +0a92
    je        short L0AAD ; +0a99
    cmp       byte ptr [esi + 071h], 0 ; +0a9b
    je        short L0AAD ; +0a9f
    movss     xmm0, dword ptr [esi + 034h] ; +0aa1
    subss     xmm0, dword ptr [esi + 038h] ; +0aa6
    jmp       short L0ACD ; +0aab

L0AAD:
    mov       eax, dword ptr [ebp - 0a4h] ; +0aad
    imul      eax, dword ptr [ebp - 015ch] ; +0ab3
    movss     xmm0, dword ptr [esi + 034h] ; +0aba
    lea       ecx, [edi + eax*4] ; +0abf
    mov       eax, dword ptr [ebp - 0164h] ; +0ac2
    subss     xmm0, dword ptr [eax + ecx*4] ; +0ac8

L0ACD:
    mov       eax, dword ptr [edx + 02cch] ; +0acd
    movss     dword ptr [ebp - 0e0h], xmm0 ; +0ad3

    ; Resolve the optional model override from a control point.
    test      eax, eax ; +0adb
    js        near ptr draw_default_model ; +0add
    mov       ecx, dword ptr [esi + 07ch] ; +0ae3
    dec       ecx ; +0ae6
    cmp       eax, ecx ; +0ae7
    jge       short L0AED ; +0ae9
    mov       ecx, eax ; +0aeb

L0AED:
    mov       edi, dword ptr [esi + 080h] ; +0aed
    lea       ecx, [ecx + ecx*4] ; +0af3
    shl       ecx, 5 ; +0af6
    cmp       dword ptr [ecx + edi*1 + 070h], 0 ; +0af9
    je        near ptr draw_default_model ; +0afe
    cmp       byte ptr [edx + 02d4h], 0 ; +0b04
    je        short use_saved_animation_sequence ; +0b0b
    mov       ecx, dword ptr [particle_system_manager] ; +0b0d
    mov       edi, dword ptr [ecx + 013ch] ; +0b13
    mov       ecx, dword ptr [edi] ; +0b19
    add       edx, 0a0h ; +0b1b
    push      edx ; +0b21
    mov       dword ptr [ebp - 0b4h], ecx ; +0b22
    mov       edx, ecx ; +0b28
    push      eax ; +0b2a
    mov       eax, dword ptr [edx + 094h] ; +0b2b
    push      esi ; +0b31
    mov       ecx, edi ; +0b32
    call      eax ; +0b34
    mov       edx, dword ptr [ebp - 0b4h] ; +0b36
    push      eax ; +0b3c
    mov       eax, dword ptr [edx + 06ch] ; +0b3d
    mov       ecx, edi ; +0b40
    call      eax ; +0b42
    movss     xmm0, dword ptr [ebp - 0e0h] ; +0b44
    mov       edx, dword ptr [ebp - 0b8h] ; +0b4c
    mov       ecx, eax ; +0b52
    jmp       short draw_overridden_model ; +0b54

use_saved_animation_sequence:
    mov       ecx, dword ptr [ebp - 0b4h] ; +0b56

draw_overridden_model:
    movss     xmm1, dword ptr [ebp - 0ech] ; +0b5c
    sub       esp, 018h ; +0b64
    movss     dword ptr [esp + 014h], xmm1 ; +0b67
    movss     xmm1, dword ptr [ebp - 0e8h] ; +0b6d
    movss     dword ptr [esp + 010h], xmm1 ; +0b75
    movss     xmm1, dword ptr [ebp - 0f8h] ; +0b7b
    mov       eax, dword ptr [particle_system_manager] ; +0b83
    mov       edi, dword ptr [eax + 013ch] ; +0b88
    movss     dword ptr [esp + 0ch], xmm1 ; +0b8e
    movss     xmm1, dword ptr [ebp - 0e4h] ; +0b94
    mov       eax, dword ptr [edi] ; +0b9c
    mov       edx, dword ptr [edx + 02cch] ; +0b9e
    movss     dword ptr [esp + 8], xmm1 ; +0ba4
    movss     dword ptr [esp + 4], xmm0 ; +0baa
    movss     xmm0, dword ptr [ebp - 0cch] ; +0bb0
    movss     dword ptr [esp], xmm0 ; +0bb8
    push      ecx ; +0bbd
    mov       ecx, dword ptr [ebp - 0d8h] ; +0bbe
    push      ecx ; +0bc4
    mov       ecx, dword ptr [ebp - 0d0h] ; +0bc5
    push      ecx ; +0bcb
    mov       ecx, dword ptr [ebp - 0f0h] ; +0bcc
    push      ecx ; +0bd2
    mov       ecx, dword ptr [ebp - 0c8h] ; +0bd3
    push      ecx ; +0bd9
    push      esi ; +0bda
    lea       ecx, [ebp - 070h] ; +0bdb
    push      ecx ; +0bde
    push      edx ; +0bdf
    mov       dword ptr [ebp - 0b4h], eax ; +0be0
    mov       eax, dword ptr [eax + 094h] ; +0be6
    push      esi ; +0bec
    mov       ecx, edi ; +0bed
    call      eax ; +0bef
    mov       edx, dword ptr [ebp - 0b4h] ; +0bf1
    push      eax ; +0bf7
    mov       eax, dword ptr [edx + 09ch] ; +0bf8
    mov       ecx, edi ; +0bfe
    jmp       near ptr L0C96 ; +0c00

draw_default_model:
    movss     xmm1, dword ptr [ebp - 0ech] ; +0c05
    mov       edi, dword ptr [ebp - 0b4h] ; +0c0d
    sub       esp, 018h ; +0c13
    movss     dword ptr [esp + 014h], xmm1 ; +0c16
    movss     xmm1, dword ptr [ebp - 0e8h] ; +0c1c
    movss     dword ptr [esp + 010h], xmm1 ; +0c24
    movss     xmm1, dword ptr [ebp - 0f8h] ; +0c2a
    mov       ecx, dword ptr [particle_system_manager] ; +0c32
    mov       ecx, dword ptr [ecx + 013ch] ; +0c38
    movss     dword ptr [esp + 0ch], xmm1 ; +0c3e
    movss     xmm1, dword ptr [ebp - 0e4h] ; +0c44
    mov       eax, dword ptr [ecx] ; +0c4c
    mov       edx, dword ptr [edx + 02a0h] ; +0c4e
    mov       eax, dword ptr [eax + 09ch] ; +0c54
    movss     dword ptr [esp + 8], xmm1 ; +0c5a
    movss     dword ptr [esp + 4], xmm0 ; +0c60
    movss     xmm0, dword ptr [ebp - 0cch] ; +0c66
    movss     dword ptr [esp], xmm0 ; +0c6e
    push      edi ; +0c73
    mov       edi, dword ptr [ebp - 0d8h] ; +0c74
    push      edi ; +0c7a
    mov       edi, dword ptr [ebp - 0d0h] ; +0c7b
    push      edi ; +0c81
    mov       edi, dword ptr [ebp - 0f0h] ; +0c82
    push      edi ; +0c88
    mov       edi, dword ptr [ebp - 0c8h] ; +0c89
    push      edi ; +0c8f
    push      esi ; +0c90
    lea       edi, [ebp - 070h] ; +0c91
    push      edi ; +0c94
    push      edx ; +0c95

L0C96:
    call      eax ; +0c96

advance_particle:
    mov       eax, dword ptr [ebp - 0f4h] ; +0c98
    inc       eax ; +0c9e
    mov       dword ptr [ebp - 0f4h], eax ; +0c9f
    cmp       eax, dword ptr [ebp - 0dch] ; +0ca5
    jl        near ptr next_particle ; +0cab

finish_draw_models:
    mov       ecx, dword ptr [particle_system_manager] ; +0cb1
    mov       ecx, dword ptr [ecx + 013ch] ; +0cb7
    mov       edx, dword ptr [ecx] ; +0cbd
    mov       eax, dword ptr [edx + 0a4h] ; +0cbf
    push      esi ; +0cc5
    call      eax ; +0cc6
    mov       ecx, dword ptr [ebp - 4] ; +0cc8
    pop       edi ; +0ccb
    xor       ecx, ebp ; +0ccc
    pop       esi ; +0cce
    call      check_security_cookie ; +0ccf
    mov       esp, ebp ; +0cd4
    pop       ebp ; +0cd6
    mov       esp, ebx ; +0cd7
    pop       ebx ; +0cd9
    ret       010h ; +0cda
?Render@C_OP_RenderModels@@EBEXPAVIMatRenderContext@@PAVCParticleCollection@@ABVVector4D@@PAX@Z ENDP
END
