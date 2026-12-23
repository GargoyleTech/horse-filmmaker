.686p
.xmm
.model flat
option prologue:none
option epilogue:none

EXTERN __imp__Plat_MSTime:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN allocate_bytes:NEAR
EXTERN clear_memory:NEAR
EXTERN compute_camera_space_material:NEAR
EXTERN compute_definition_flag_14:NEAR
EXTERN compute_full_frame_buffer:NEAR
EXTERN compute_is_batchable:NEAR
EXTERN compute_is_order_important:NEAR
EXTERN compute_is_translucent:NEAR
EXTERN compute_power_of_two_frame_buffer:NEAR
EXTERN contains_opaque_collections:NEAR
EXTERN create_by_handle:NEAR
EXTERN create_by_id:NEAR
EXTERN find_or_load_sheet:NEAR
EXTERN find_or_load_snapshot_definition:NEAR
EXTERN init_storage:NEAR
EXTERN inverse_byte_maximum:DWORD
EXTERN label_texture_usage:NEAR
EXTERN negative_max_float:DWORD
EXTERN negative_one_float:DWORD
EXTERN one_float:DWORD
EXTERN particle_system_manager:DWORD
EXTERN remove_intrusive_node:NEAR
EXTERN set_control_point_snapshot:NEAR
EXTERN shift_left_64:NEAR
EXTERN sign_bit_mask:DWORD
EXTERN trail_length_default:DWORD

.code
PUBLIC ?Init@CParticleCollection@@AAEXPAVCParticleSystemDefinition@@MH@Z
?Init@CParticleCollection@@AAEXPAVCParticleSystemDefinition@@MH@Z PROC

    ; Replace the definition reference, then link into its collection list.
    push      ebp ; +0000
    mov       ebp, esp ; +0001
    sub       esp, 024h ; +0003
    push      esi ; +0006
    mov       esi, ecx ; +0007
    mov       ecx, dword ptr [esi + 060h] ; +0009
    push      edi ; +000c
    mov       edi, dword ptr [ebp + 8] ; +000d
    cmp       ecx, edi ; +0010
    je        short L0048 ; +0012
    test      ecx, ecx ; +0014
    je        short L0028 ; +0016
    lea       eax, [esi + 058h] ; +0018
    push      eax ; +001b
    call      remove_intrusive_node ; +001c
    mov       dword ptr [esi + 060h], 0 ; +0021

L0028:
    lea       eax, [esi + 058h] ; +0028
    mov       dword ptr [eax + 8], edi ; +002b
    test      edi, edi ; +002e
    je        short L0048 ; +0030
    mov       ecx, dword ptr [edi] ; +0032
    mov       dword ptr [eax], ecx ; +0034
    mov       ecx, dword ptr [edi] ; +0036
    test      ecx, ecx ; +0038
    je        short L003F ; +003a
    mov       dword ptr [ecx + 4], eax ; +003c

L003F:
    mov       dword ptr [eax + 4], 0 ; +003f
    mov       dword ptr [edi], eax ; +0046

L0048:
    mov       eax, dword ptr [esi + 060h] ; +0048
    inc       dword ptr [eax + 0380h] ; +004b
    mov       eax, dword ptr [esi + 060h] ; +0051
    xor       ecx, ecx ; +0054
    mov       dword ptr [esi + 039ch], ecx ; +0056
    mov       edx, dword ptr [eax + 0260h] ; +005c
    mov       dword ptr [esi + 0398h], edx ; +0062
    mov       dword ptr [eax + 0260h], esi ; +0068
    mov       eax, dword ptr [esi + 0398h] ; +006e
    cmp       eax, ecx ; +0074
    je        short L007E ; +0076
    mov       dword ptr [eax + 039ch], esi ; +0078

L007E:
    mov       dword ptr [esi + 0b4h], ecx ; +007e

    ; Initialize attribute storage and attach the particle sheet.
    push      edi ; +0084
    mov       ecx, esi ; +0085
    call      init_storage ; +0087
    mov       ecx, dword ptr [particle_system_manager] ; +008c
    push      edi ; +0092
    call      find_or_load_sheet ; +0093
    mov       ecx, dword ptr [esi + 8] ; +0098
    mov       dword ptr [ebp + 8], eax ; +009b
    cmp       ecx, eax ; +009e
    je        short L00D3 ; +00a0
    test      ecx, ecx ; +00a2
    je        short L00B3 ; +00a4
    push      esi ; +00a6
    call      remove_intrusive_node ; +00a7
    mov       dword ptr [esi + 8], 0 ; +00ac

L00B3:
    mov       eax, dword ptr [ebp + 8] ; +00b3
    mov       dword ptr [esi + 8], eax ; +00b6
    test      eax, eax ; +00b9
    je        short L00D3 ; +00bb
    mov       ecx, dword ptr [eax] ; +00bd
    mov       dword ptr [esi], ecx ; +00bf
    mov       ecx, dword ptr [eax] ; +00c1
    test      ecx, ecx ; +00c3
    je        short L00CA ; +00c5
    mov       dword ptr [ecx + 4], esi ; +00c7

L00CA:
    mov       dword ptr [esi + 4], 0 ; +00ca
    mov       dword ptr [eax], esi ; +00d1

L00D3:
    mov       eax, dword ptr [ebp + 010h] ; +00d3
    test      eax, eax ; +00d6
    setne     dl ; +00d8
    xor       dl, byte ptr [esi + 0354h] ; +00db
    and       dl, 1 ; +00e1
    xor       byte ptr [esi + 0354h], dl ; +00e4
    test      byte ptr [esi + 0354h], 1 ; +00ea
    je        short L00FB ; +00f1
    mov       dword ptr [esi + 0368h], eax ; +00f3
    jmp       short L010D ; +00f9

L00FB:
    mov       dword ptr [esi + 0368h], esi ; +00fb

    ; Use the supplied random seed, or derive a seed from time and this collection.
    call      dword ptr [__imp__Plat_MSTime] ; +0101
    add       dword ptr [esi + 0368h], eax ; +0107

L010D:
    mov       eax, dword ptr [esi + 0338h] ; +010d
    xorps     xmm0, xmm0 ; +0113
    movss     dword ptr [eax + 0ch], xmm0 ; +0116
    movss     dword ptr [eax + 8], xmm0 ; +011b
    movss     dword ptr [eax + 4], xmm0 ; +0120
    movss     dword ptr [eax], xmm0 ; +0125
    movss     dword ptr [eax + 01ch], xmm0 ; +0129
    movss     dword ptr [eax + 018h], xmm0 ; +012e
    movss     dword ptr [eax + 014h], xmm0 ; +0133
    movss     dword ptr [eax + 010h], xmm0 ; +0138
    movss     dword ptr [eax + 02ch], xmm0 ; +013d
    movss     dword ptr [eax + 028h], xmm0 ; +0142
    movss     dword ptr [eax + 024h], xmm0 ; +0147
    movss     dword ptr [eax + 020h], xmm0 ; +014c
    mov       eax, dword ptr [esi + 0338h] ; +0151
    movss     dword ptr [eax + 06ch], xmm0 ; +0157
    movss     dword ptr [eax + 068h], xmm0 ; +015c
    movss     dword ptr [eax + 064h], xmm0 ; +0161
    movss     dword ptr [eax + 060h], xmm0 ; +0166
    movss     dword ptr [eax + 07ch], xmm0 ; +016b
    movss     dword ptr [eax + 078h], xmm0 ; +0170
    movss     dword ptr [eax + 074h], xmm0 ; +0175
    movss     dword ptr [eax + 070h], xmm0 ; +017a
    movss     dword ptr [eax + 08ch], xmm0 ; +017f
    movss     dword ptr [eax + 088h], xmm0 ; +0187
    movss     dword ptr [eax + 084h], xmm0 ; +018f
    movss     dword ptr [eax + 080h], xmm0 ; +0197
    movss     xmm1, dword ptr [edi + 03ach] ; +019f
    mov       eax, dword ptr [esi + 0338h] ; +01a7
    movss     dword ptr [eax + 03ch], xmm1 ; +01ad
    movss     dword ptr [eax + 038h], xmm1 ; +01b2
    movss     dword ptr [eax + 034h], xmm1 ; +01b7
    movss     dword ptr [eax + 030h], xmm1 ; +01bc
    movss     xmm1, dword ptr [edi + 03a0h] ; +01c1
    mov       eax, dword ptr [esi + 0338h] ; +01c9
    movss     dword ptr [eax + 09ch], xmm1 ; +01cf
    movss     dword ptr [eax + 098h], xmm1 ; +01d7
    movss     dword ptr [eax + 094h], xmm1 ; +01df
    movss     dword ptr [eax + 090h], xmm1 ; +01e7
    movss     xmm1, dword ptr [edi + 03a4h] ; +01ef
    mov       eax, dword ptr [esi + 0338h] ; +01f7
    movss     dword ptr [eax + 0cch], xmm1 ; +01fd
    movss     dword ptr [eax + 0c8h], xmm1 ; +0205
    movss     dword ptr [eax + 0c4h], xmm1 ; +020d
    movss     dword ptr [eax + 0c0h], xmm1 ; +0215
    mov       eax, dword ptr [esi + 0338h] ; +021d
    movss     xmm1, dword ptr [edi + 03a8h] ; +0223
    movss     xmm4, dword ptr [inverse_byte_maximum] ; +022b
    movss     dword ptr [eax + 0fch], xmm1 ; +0233
    movss     dword ptr [eax + 0f8h], xmm1 ; +023b
    movss     dword ptr [eax + 0f4h], xmm1 ; +0243
    movss     dword ptr [eax + 0f0h], xmm1 ; +024b
    movzx     eax, byte ptr [edi + 0390h] ; +0253
    movzx     ecx, byte ptr [edi + 0391h] ; +025a
    movzx     edx, byte ptr [edi + 0392h] ; +0261
    xorps     xmm1, xmm1 ; +0268
    cvtsi2ss  xmm1, eax ; +026b
    mov       eax, dword ptr [esi + 0338h] ; +026f
    mulss     xmm1, xmm4 ; +0275
    xorps     xmm2, xmm2 ; +0279
    xorps     xmm3, xmm3 ; +027c
    movss     dword ptr [eax + 012ch], xmm1 ; +027f
    movss     dword ptr [eax + 0128h], xmm1 ; +0287
    movss     dword ptr [eax + 0124h], xmm1 ; +028f
    movss     dword ptr [eax + 0120h], xmm1 ; +0297
    cvtsi2ss  xmm2, ecx ; +029f
    mulss     xmm2, xmm4 ; +02a3
    cvtsi2ss  xmm3, edx ; +02a7
    mulss     xmm3, xmm4 ; +02ab
    movss     dword ptr [eax + 013ch], xmm2 ; +02af
    movss     dword ptr [eax + 0138h], xmm2 ; +02b7
    movss     dword ptr [eax + 0134h], xmm2 ; +02bf
    movss     dword ptr [eax + 0130h], xmm2 ; +02c7
    movss     dword ptr [eax + 014ch], xmm3 ; +02cf
    movss     dword ptr [eax + 0148h], xmm3 ; +02d7
    movss     dword ptr [eax + 0144h], xmm3 ; +02df
    movss     dword ptr [eax + 0140h], xmm3 ; +02e7
    movzx     eax, byte ptr [edi + 0393h] ; +02ef
    xorps     xmm1, xmm1 ; +02f6
    cvtsi2ss  xmm1, eax ; +02f9
    mulss     xmm1, xmm4 ; +02fd
    mov       eax, dword ptr [esi + 0338h] ; +0301
    movss     dword ptr [eax + 015ch], xmm1 ; +0307
    movss     dword ptr [eax + 0158h], xmm1 ; +030f
    movss     dword ptr [eax + 0154h], xmm1 ; +0317
    movss     dword ptr [eax + 0150h], xmm1 ; +031f
    mov       eax, dword ptr [esi + 0338h] ; +0327
    movss     dword ptr [eax + 018ch], xmm0 ; +032d
    movss     dword ptr [eax + 0188h], xmm0 ; +0335
    movss     dword ptr [eax + 0184h], xmm0 ; +033d
    movss     dword ptr [eax + 0180h], xmm0 ; +0345
    movd      xmm1, dword ptr [edi + 03b0h] ; +034d
    mov       eax, dword ptr [esi + 0338h] ; +0355
    cvtdq2ps  xmm1, xmm1 ; +035b
    movss     dword ptr [eax + 01bch], xmm1 ; +035e
    movss     dword ptr [eax + 01b8h], xmm1 ; +0366
    movss     dword ptr [eax + 01b4h], xmm1 ; +036e
    movss     dword ptr [eax + 01b0h], xmm1 ; +0376
    movd      xmm1, dword ptr [edi + 03b4h] ; +037e
    mov       eax, dword ptr [esi + 0338h] ; +0386
    cvtdq2ps  xmm1, xmm1 ; +038c
    movss     dword ptr [eax + 027ch], xmm1 ; +038f
    movss     dword ptr [eax + 0278h], xmm1 ; +0397
    movss     dword ptr [eax + 0274h], xmm1 ; +039f
    movss     dword ptr [eax + 0270h], xmm1 ; +03a7
    mov       eax, dword ptr [esi + 0338h] ; +03af
    movss     xmm1, dword ptr [trail_length_default] ; +03b5
    movss     dword ptr [eax + 01ech], xmm1 ; +03bd
    movss     dword ptr [eax + 01e8h], xmm1 ; +03c5
    movss     dword ptr [eax + 01e4h], xmm1 ; +03cd
    movss     dword ptr [eax + 01e0h], xmm1 ; +03d5
    mov       eax, dword ptr [esi + 0338h] ; +03dd
    movss     dword ptr [eax + 021ch], xmm0 ; +03e3
    movss     dword ptr [eax + 0218h], xmm0 ; +03eb
    movss     dword ptr [eax + 0214h], xmm0 ; +03f3
    movss     dword ptr [eax + 0210h], xmm0 ; +03fb
    mov       eax, dword ptr [esi + 0338h] ; +0403
    movss     xmm1, dword ptr [one_float] ; +0409
    movss     dword ptr [eax + 024ch], xmm0 ; +0411
    movss     dword ptr [eax + 0248h], xmm0 ; +0419
    movss     dword ptr [eax + 0244h], xmm0 ; +0421
    movss     dword ptr [eax + 0240h], xmm0 ; +0429
    mov       eax, dword ptr [esi + 0338h] ; +0431
    movss     dword ptr [eax + 030ch], xmm1 ; +0437
    movss     dword ptr [eax + 0308h], xmm1 ; +043f
    movss     dword ptr [eax + 0304h], xmm1 ; +0447
    movss     dword ptr [eax + 0300h], xmm1 ; +044f
    mov       eax, dword ptr [esi + 0338h] ; +0457
    movss     dword ptr [eax + 03cch], xmm0 ; +045d
    movss     dword ptr [eax + 03c8h], xmm0 ; +0465
    movss     dword ptr [eax + 03c4h], xmm0 ; +046d
    movss     dword ptr [eax + 03c0h], xmm0 ; +0475
    mov       eax, dword ptr [esi + 0338h] ; +047d
    movss     xmm2, dword ptr [edi + 0394h] ; +0483
    movss     xmm3, dword ptr [edi + 0398h] ; +048b
    movss     xmm4, dword ptr [edi + 039ch] ; +0493
    movss     dword ptr [eax + 03fch], xmm2 ; +049b
    movss     dword ptr [eax + 03f8h], xmm2 ; +04a3
    movss     dword ptr [eax + 03f4h], xmm2 ; +04ab
    movss     dword ptr [eax + 03f0h], xmm2 ; +04b3
    movss     dword ptr [eax + 040ch], xmm3 ; +04bb
    movss     dword ptr [eax + 0408h], xmm3 ; +04c3
    movss     dword ptr [eax + 0404h], xmm3 ; +04cb
    movss     dword ptr [eax + 0400h], xmm3 ; +04d3
    movss     dword ptr [eax + 041ch], xmm4 ; +04db
    movss     dword ptr [eax + 0418h], xmm4 ; +04e3
    movss     dword ptr [eax + 0414h], xmm4 ; +04eb
    movss     dword ptr [eax + 0410h], xmm4 ; +04f3
    mov       eax, dword ptr [esi + 0338h] ; +04fb
    movss     dword ptr [eax + 042ch], xmm1 ; +0501
    movss     dword ptr [eax + 0428h], xmm1 ; +0509
    movss     dword ptr [eax + 0424h], xmm1 ; +0511
    movss     dword ptr [eax + 0420h], xmm1 ; +0519
    movss     dword ptr [eax + 043ch], xmm1 ; +0521
    movss     dword ptr [eax + 0438h], xmm1 ; +0529
    movss     dword ptr [eax + 0434h], xmm1 ; +0531
    movss     dword ptr [eax + 0430h], xmm1 ; +0539
    movss     dword ptr [eax + 044ch], xmm1 ; +0541
    movss     dword ptr [eax + 0448h], xmm1 ; +0549
    movss     dword ptr [eax + 0444h], xmm1 ; +0551
    movss     dword ptr [eax + 0440h], xmm1 ; +0559
    mov       eax, dword ptr [esi + 0338h] ; +0561
    movss     dword ptr [eax + 045ch], xmm1 ; +0567
    movss     dword ptr [eax + 0458h], xmm1 ; +056f
    movss     dword ptr [eax + 0454h], xmm1 ; +0577
    movss     dword ptr [eax + 0450h], xmm1 ; +057f
    movss     xmm1, dword ptr [ebp + 0ch] ; +0587
    xorps     xmm1, xmmword ptr [sign_bit_mask] ; +058c
    mov       ecx, dword ptr [esi + 060h] ; +0593
    movss     dword ptr [esi + 034h], xmm1 ; +0596
    xorps     xmm2, xmm2 ; +059b
    movss     xmm2, xmm1 ; +059e
    movaps    xmm1, xmm2 ; +05a2
    shufps    xmm1, xmm1, 0 ; +05a5
    movaps    xmmword ptr [esi + 020h], xmm1 ; +05a9
    movss     dword ptr [esi + 054h], xmm0 ; +05ad
    mov       eax, dword ptr [ecx + 03e4h] ; +05b2
    test      eax, eax ; +05b8
    je        short L05E6 ; +05ba
    mov       edx, dword ptr [__imp__g_pMemAlloc] ; +05bc
    mov       ecx, dword ptr [edx] ; +05c2
    mov       edx, dword ptr [ecx] ; +05c4
    add       eax, 013h ; +05c6
    push      eax ; +05c9
    mov       eax, dword ptr [edx + 4] ; +05ca
    call      eax ; +05cd
    test      eax, eax ; +05cf
    jne       short L05D7 ; +05d1
    xor       ecx, ecx ; +05d3
    jmp       short L05E0 ; +05d5

L05D7:
    lea       ecx, [eax + 013h] ; +05d7
    and       ecx, 0fffffff0h ; +05da
    mov       dword ptr [ecx - 4], eax ; +05dd

L05E0:
    mov       dword ptr [esi + 084h], ecx ; +05e0

L05E6:
    mov       ecx, dword ptr [particle_system_manager] ; +05e6
    movss     xmm0, dword ptr [edi + 03fch] ; +05ec
    addss     xmm0, dword ptr [ecx + 0158h] ; +05f4
    movss     dword ptr [esi + 050h], xmm0 ; +05fc
    mov       edx, dword ptr [edi + 018h] ; +0601
    mov       dword ptr [esi + 0340h], edx ; +0604
    mov       eax, dword ptr [edi + 01ch] ; +060a
    mov       dword ptr [esi + 0344h], eax ; +060d
    mov       ecx, dword ptr [edi + 020h] ; +0613
    mov       dword ptr [esi + 0348h], ecx ; +0616
    mov       edx, dword ptr [edi + 024h] ; +061c
    mov       dword ptr [esi + 034ch], edx ; +061f
    mov       eax, dword ptr [edi + 04ach] ; +0625
    test      eax, eax ; +062b
    jle       near ptr L0777 ; +062d
    mov       dword ptr [ebp + 8], 0 ; +0633
    mov       dword ptr [ebp + 0ch], eax ; +063a
    db        08dh, 049h, 000h ; +063d neutral lea, fixed displacement width

L0640:
    cmp       dword ptr [ebp + 010h], 0 ; +0640
    je        short L064D ; +0644
    add       dword ptr [ebp + 010h], 081h ; +0646

L064D:
    mov       eax, dword ptr [edi + 04a0h] ; +064d
    mov       ecx, dword ptr [ebp + 8] ; +0653
    movss     xmm0, dword ptr [eax + ecx*1 + 018h] ; +0656
    add       eax, ecx ; +065c
    cmp       byte ptr [eax + 014h], 0 ; +065e
    je        short L067F ; +0662
    mov       edx, dword ptr [ebp + 010h] ; +0664
    mov       eax, dword ptr [eax + 010h] ; +0667
    push      edx ; +066a
    push      ecx ; +066b
    mov       ecx, dword ptr [particle_system_manager] ; +066c
    movss     dword ptr [esp], xmm0 ; +0672
    push      eax ; +0677

    ; Create a child collection using the stored particle-system handle.
    call      create_by_handle ; +0678
    jmp       short L0695 ; +067d

L067F:
    mov       ecx, dword ptr [ebp + 010h] ; +067f
    push      ecx ; +0682
    push      ecx ; +0683
    mov       ecx, dword ptr [particle_system_manager] ; +0684
    movss     dword ptr [esp], xmm0 ; +068a
    push      eax ; +068f

    ; Create a child collection using the stored particle-system identifier.
    call      create_by_id ; +0690

L0695:
    xor       edx, edx ; +0695
    cmp       eax, edx ; +0697
    je        near ptr L076A ; +0699
    mov       dword ptr [eax + 0a0h], esi ; +069f
    mov       dword ptr [eax + 088h], edx ; +06a5
    mov       ecx, dword ptr [esi + 0a4h] ; +06ab
    cmp       ecx, edx ; +06b1
    jne       short L06C3 ; +06b3
    mov       dword ptr [esi + 0a4h], eax ; +06b5
    mov       dword ptr [eax + 08ch], edx ; +06bb
    jmp       short L06EA ; +06c1

L06C3:
    cmp       dword ptr [ecx + 088h], edx ; +06c3
    je        short L06DE ; +06c9
    jmp       short L06D0 ; +06cb
    db        08dh, 049h, 000h ; +06cd neutral lea, fixed displacement width

L06D0:
    mov       ecx, dword ptr [ecx + 088h] ; +06d0
    cmp       dword ptr [ecx + 088h], edx ; +06d6
    jne       short L06D0 ; +06dc

L06DE:
    mov       dword ptr [ecx + 088h], eax ; +06de
    mov       dword ptr [eax + 08ch], ecx ; +06e4

L06EA:
    mov       dword ptr [eax + 088h], edx ; +06ea
    mov       ecx, dword ptr [esi + 0a4h] ; +06f0
    xor       edx, edx ; +06f6
    test      ecx, ecx ; +06f8
    je        short L070B ; +06fa
    db        08dh, 064h, 024h, 000h ; +06fc neutral lea, fixed displacement width

L0700:
    mov       ecx, dword ptr [ecx + 088h] ; +0700
    inc       edx ; +0706
    test      ecx, ecx ; +0707
    jne       short L0700 ; +0709

L070B:
    mov       ecx, dword ptr [eax + 060h] ; +070b
    mov       ecx, dword ptr [ecx + 0400h] ; +070e
    imul      ecx, edx ; +0714
    add       dword ptr [eax + 0364h], ecx ; +0717
    mov       edx, dword ptr [eax + 0340h] ; +071d
    or        dword ptr [esi + 0340h], edx ; +0723
    mov       ecx, dword ptr [eax + 0344h] ; +0729
    or        dword ptr [esi + 0344h], ecx ; +072f
    mov       edx, dword ptr [eax + 0348h] ; +0735
    or        dword ptr [esi + 0348h], edx ; +073b
    mov       ecx, dword ptr [eax + 034ch] ; +0741
    or        dword ptr [esi + 034ch], ecx ; +0747
    mov       edx, dword ptr [edi + 04a0h] ; +074d
    mov       ecx, dword ptr [ebp + 8] ; +0753
    cmp       byte ptr [ecx + edx*1 + 01ch], 0 ; +0756
    je        short L076A ; +075b
    movss     xmm0, dword ptr [negative_max_float] ; +075d
    movss     dword ptr [eax + 034h], xmm0 ; +0765

L076A:
    add       dword ptr [ebp + 8], 020h ; +076a
    dec       dword ptr [ebp + 0ch] ; +076e
    jne       near ptr L0640 ; +0771

L0777:
    cmp       dword ptr [esi + 060h], 0 ; +0777
    je        near ptr L0BC9 ; +077b
    mov       ecx, esi ; +0781

    ; Compute the recursive renderer flags for the collection.
    call      compute_is_translucent ; +0783
    add       al, al ; +0788
    add       al, al ; +078a
    add       al, al ; +078c
    xor       al, byte ptr [esi + 0354h] ; +078e
    mov       ecx, esi ; +0794
    and       al, 8 ; +0796
    xor       byte ptr [esi + 0354h], al ; +0798
    call      compute_is_translucent ; +079e
    test      al, al ; +07a3
    je        short L07AE ; +07a5
    mov       ecx, esi ; +07a7
    call      contains_opaque_collections ; +07a9

L07AE:
    shl       al, 4 ; +07ae
    xor       al, byte ptr [esi + 0354h] ; +07b1
    mov       ecx, esi ; +07b7
    and       al, 010h ; +07b9
    xor       byte ptr [esi + 0354h], al ; +07bb
    call      compute_is_batchable ; +07c1
    mov       dl, byte ptr [esi + 0355h] ; +07c6
    xor       dl, al ; +07cc
    and       dl, 1 ; +07ce
    xor       byte ptr [esi + 0355h], dl ; +07d1
    mov       ecx, esi ; +07d7
    call      compute_is_order_important ; +07d9
    add       al, al ; +07de
    xor       al, byte ptr [esi + 0355h] ; +07e0
    mov       dword ptr [ebp + 010h], 0 ; +07e6
    and       al, 2 ; +07ed
    xor       byte ptr [esi + 0355h], al ; +07ef
    mov       eax, dword ptr [esi + 060h] ; +07f5
    mov       eax, dword ptr [eax + 0470h] ; +07f8
    mov       dword ptr [ebp + 8], eax ; +07fe
    test      eax, eax ; +0801
    jle       short L083C ; +0803
    jmp       short L0810 ; +0805
    db        08dh, 0a4h, 024h, 000h, 000h, 000h, 000h ; +0807 neutral lea, fixed displacement width
    mov       edi, edi ; +080e

L0810:
    mov       ecx, dword ptr [esi + 060h] ; +0810
    mov       edx, dword ptr [ecx + 0464h] ; +0813
    mov       eax, dword ptr [ebp + 010h] ; +0819
    mov       ecx, dword ptr [edx + eax*4] ; +081c
    mov       edx, dword ptr [ecx] ; +081f
    mov       eax, dword ptr [edx + 044h] ; +0821
    push      1 ; +0824
    call      eax ; +0826
    test      al, al ; +0828
    jne       near ptr L08B6 ; +082a
    mov       eax, dword ptr [ebp + 010h] ; +0830
    inc       eax ; +0833
    mov       dword ptr [ebp + 010h], eax ; +0834
    cmp       eax, dword ptr [ebp + 8] ; +0837
    jl        short L0810 ; +083a

L083C:
    xor       al, al ; +083c

L083E:
    add       al, al ; +083e
    add       al, al ; +0840
    xor       al, byte ptr [esi + 0355h] ; +0842
    mov       ecx, esi ; +0848
    and       al, 4 ; +084a
    xor       byte ptr [esi + 0355h], al ; +084c

    ; Label material flags and compute aggregate framebuffer usage.
    call      label_texture_usage ; +0852
    mov       ecx, esi ; +0857
    call      compute_camera_space_material ; +0859
    shl       al, 5 ; +085e
    xor       al, byte ptr [esi + 0354h] ; +0861
    mov       ecx, esi ; +0867
    and       al, 020h ; +0869
    xor       byte ptr [esi + 0354h], al ; +086b
    call      compute_power_of_two_frame_buffer ; +0871
    shl       al, 6 ; +0876
    xor       al, byte ptr [esi + 0354h] ; +0879
    mov       ecx, esi ; +087f
    and       al, 040h ; +0881
    xor       byte ptr [esi + 0354h], al ; +0883
    call      compute_full_frame_buffer ; +0889
    mov       cl, byte ptr [esi + 0354h] ; +088e
    shl       al, 7 ; +0894
    and       cl, 07fh ; +0897
    or        cl, al ; +089a
    mov       eax, dword ptr [esi + 060h] ; +089c
    mov       byte ptr [esi + 0354h], cl ; +089f
    test      eax, eax ; +08a5
    je        short L08D9 ; +08a7
    test      dword ptr [eax + 0ch], 04000h ; +08a9
    je        short L08BA ; +08b0

L08B2:
    mov       al, 1 ; +08b2
    jmp       short L08DB ; +08b4

L08B6:
    mov       al, 1 ; +08b6
    jmp       short L083E ; +08b8

L08BA:
    mov       edx, dword ptr [esi + 0a4h] ; +08ba
    test      edx, edx ; +08c0
    je        short L08D9 ; +08c2

L08C4:
    mov       ecx, edx ; +08c4
    call      compute_definition_flag_14 ; +08c6
    test      al, al ; +08cb
    jne       short L08B2 ; +08cd
    mov       edx, dword ptr [edx + 088h] ; +08cf
    test      edx, edx ; +08d5
    jne       short L08C4 ; +08d7

L08D9:
    xor       al, al ; +08d9

L08DB:
    add       al, al ; +08db
    add       al, al ; +08dd
    add       al, al ; +08df
    xor       al, byte ptr [esi + 0355h] ; +08e1
    mov       byte ptr [esi + 071h], 0 ; +08e7
    and       al, 8 ; +08eb
    xor       byte ptr [esi + 0355h], al ; +08ed
    mov       dword ptr [ebp + 010h], 03fh ; +08f3
    db        08dh, 09bh, 000h, 000h, 000h, 000h ; +08fa neutral lea, fixed displacement width

L0900:
    mov       ecx, dword ptr [ebp + 010h] ; +0900
    mov       eax, 1 ; +0903
    xor       edx, edx ; +0908
    call      shift_left_64 ; +090a
    and       eax, dword ptr [esi + 0340h] ; +090f
    and       edx, dword ptr [esi + 0344h] ; +0915
    or        eax, edx ; +091b
    jne       short L097B ; +091d
    mov       ecx, dword ptr [ebp + 010h] ; +091f
    lea       ecx, [ecx - 1] ; +0922
    mov       eax, 1 ; +0925
    xor       edx, edx ; +092a
    call      shift_left_64 ; +092c
    and       eax, dword ptr [esi + 0340h] ; +0931
    and       edx, dword ptr [esi + 0344h] ; +0937
    or        eax, edx ; +093d
    jne       short L0972 ; +093f
    mov       ecx, dword ptr [ebp + 010h] ; +0941
    mov       eax, 1 ; +0944
    xor       edx, edx ; +0949
    add       ecx, -2 ; +094b
    call      shift_left_64 ; +094e
    and       eax, dword ptr [esi + 0340h] ; +0953
    and       edx, dword ptr [esi + 0344h] ; +0959
    or        eax, edx ; +095f
    jne       short L0977 ; +0961
    mov       eax, dword ptr [ebp + 010h] ; +0963
    sub       eax, 3 ; +0966
    mov       dword ptr [ebp + 010h], eax ; +0969
    test      eax, eax ; +096c
    jg        short L0900 ; +096e
    jmp       short L097B ; +0970

L0972:
    dec       dword ptr [ebp + 010h] ; +0972
    jmp       short L097B ; +0975

L0977:
    sub       dword ptr [ebp + 010h], 2 ; +0977

L097B:
    mov       eax, dword ptr [ebp + 010h] ; +097b
    add       eax, 2 ; +097e
    mov       dword ptr [ebp + 010h], 040h ; +0981
    cmp       eax, 040h ; +0988
    jg        short L0990 ; +098b
    mov       dword ptr [ebp + 010h], eax ; +098d

L0990:
    mov       eax, dword ptr [ebp + 010h] ; +0990
    mov       dword ptr [esi + 07ch], eax ; +0993
    xor       ecx, ecx ; +0996
    mov       edx, 0a0h ; +0998
    mul       edx ; +099d
    seto      cl ; +099f
    neg       ecx ; +09a2
    or        ecx, eax ; +09a4
    xor       eax, eax ; +09a6
    add       ecx, 4 ; +09a8
    setb      al ; +09ab
    neg       eax ; +09ae
    or        eax, ecx ; +09b0
    push      eax ; +09b2

    ; Allocate the control-point records.
    call      allocate_bytes ; +09b3
    xor       ecx, ecx ; +09b8
    add       esp, 4 ; +09ba
    cmp       eax, ecx ; +09bd
    je        short L0A0E ; +09bf
    mov       edx, dword ptr [ebp + 010h] ; +09c1
    mov       dword ptr [eax], edx ; +09c4
    add       eax, 4 ; +09c6
    dec       edx ; +09c9
    mov       dword ptr [ebp + 010h], eax ; +09ca
    cmp       edx, ecx ; +09cd
    jl        short L0A0A ; +09cf
    movss     xmm0, dword ptr [negative_one_float] ; +09d1
    add       eax, 084h ; +09d9
    mov       edi, edi ; +09de

L09E0:
    mov       dword ptr [eax - 4], ecx ; +09e0
    mov       dword ptr [eax - 8], ecx ; +09e3
    mov       dword ptr [eax], ecx ; +09e6
    mov       dword ptr [eax - 014h], ecx ; +09e8
    mov       dword ptr [eax - 010h], ecx ; +09eb
    movss     dword ptr [eax + 4], xmm0 ; +09ee
    mov       dword ptr [eax + 0ch], ecx ; +09f3
    mov       dword ptr [eax + 010h], ecx ; +09f6
    mov       dword ptr [eax + 014h], ecx ; +09f9
    mov       dword ptr [eax + 018h], ecx ; +09fc
    add       eax, 0a0h ; +09ff
    dec       edx ; +0a04
    jns       short L09E0 ; +0a05
    mov       eax, dword ptr [ebp + 010h] ; +0a07

L0A0A:
    mov       edx, eax ; +0a0a
    jmp       short L0A10 ; +0a0c

L0A0E:
    xor       edx, edx ; +0a0e

L0A10:
    mov       eax, dword ptr [esi + 07ch] ; +0a10
    lea       eax, [eax + eax*4] ; +0a13
    shl       eax, 5 ; +0a16
    push      eax ; +0a19
    push      ecx ; +0a1a
    push      edx ; +0a1b
    mov       dword ptr [esi + 080h], edx ; +0a1c

    ; Zero the records before setting their basis vectors.
    call      clear_memory ; +0a22
    xor       eax, eax ; +0a27
    add       esp, 0ch ; +0a29
    cmp       dword ptr [esi + 07ch], eax ; +0a2c
    jle       short L0A9A ; +0a2f
    movss     xmm0, dword ptr [one_float] ; +0a31
    db        08dh, 0a4h, 024h, 000h, 000h, 000h, 000h ; +0a39 neutral lea, fixed displacement width

L0A40:
    mov       ecx, dword ptr [esi + 07ch] ; +0a40
    dec       ecx ; +0a43
    cmp       eax, ecx ; +0a44
    jge       short L0A4A ; +0a46
    mov       ecx, eax ; +0a48

L0A4A:
    mov       edx, dword ptr [esi + 080h] ; +0a4a
    lea       ecx, [ecx + ecx*4] ; +0a50
    shl       ecx, 5 ; +0a53
    movss     dword ptr [ecx + edx*1 + 01ch], xmm0 ; +0a56
    mov       ecx, dword ptr [esi + 07ch] ; +0a5c
    dec       ecx ; +0a5f
    cmp       eax, ecx ; +0a60
    jge       short L0A66 ; +0a62
    mov       ecx, eax ; +0a64

L0A66:
    mov       edx, dword ptr [esi + 080h] ; +0a66
    lea       ecx, [ecx + ecx*4] ; +0a6c
    shl       ecx, 5 ; +0a6f
    movss     dword ptr [ecx + edx*1 + 02ch], xmm0 ; +0a72
    mov       ecx, dword ptr [esi + 07ch] ; +0a78
    dec       ecx ; +0a7b
    cmp       eax, ecx ; +0a7c
    jge       short L0A82 ; +0a7e
    mov       ecx, eax ; +0a80

L0A82:
    mov       edx, dword ptr [esi + 080h] ; +0a82
    lea       ecx, [ecx + ecx*4] ; +0a88
    shl       ecx, 5 ; +0a8b
    inc       eax ; +0a8e
    movss     dword ptr [ecx + edx*1 + 030h], xmm0 ; +0a8f
    cmp       eax, dword ptr [esi + 07ch] ; +0a95
    jl        short L0A40 ; +0a98

L0A9A:
    mov       eax, dword ptr [esi + 060h] ; +0a9a
    lea       ecx, [eax + 0428h] ; +0a9d
    lea       edx, [eax + 043ch] ; +0aa3
    mov       dword ptr [ebp - 024h], ecx ; +0aa9
    mov       dword ptr [ebp - 020h], edx ; +0aac
    lea       ecx, [eax + 0450h] ; +0aaf
    lea       edx, [eax + 0464h] ; +0ab5
    mov       dword ptr [ebp - 01ch], ecx ; +0abb
    mov       dword ptr [ebp - 018h], edx ; +0abe
    lea       ecx, [eax + 0478h] ; +0ac1
    lea       edx, [eax + 048ch] ; +0ac7
    add       eax, 04b4h ; +0acd
    mov       dword ptr [ebp - 014h], ecx ; +0ad2
    mov       dword ptr [ebp - 010h], edx ; +0ad5
    mov       dword ptr [ebp + 8], 0 ; +0ad8
    mov       dword ptr [ebp + 0ch], eax ; +0adf

L0AE2:
    mov       eax, dword ptr [ebp + 8] ; +0ae2
    mov       eax, dword ptr [ebp + eax*4 - 024h] ; +0ae5
    mov       dword ptr [ebp - 4], eax ; +0ae9
    mov       eax, dword ptr [eax + 0ch] ; +0aec
    mov       dword ptr [ebp - 0ch], eax ; +0aef
    mov       dword ptr [ebp + 010h], 0 ; +0af2
    test      eax, eax ; +0af9
    jle       short L0B34 ; +0afb
    db        08dh, 049h, 000h ; +0afd neutral lea, fixed displacement width

L0B00:
    mov       ecx, dword ptr [ebp - 4] ; +0b00
    mov       edx, dword ptr [ecx] ; +0b03
    mov       ecx, dword ptr [ebp + 010h] ; +0b05
    mov       eax, dword ptr [edx + ecx*4] ; +0b08
    mov       edx, dword ptr [ebp + 0ch] ; +0b0b
    mov       edx, dword ptr [edx] ; +0b0e
    mov       ecx, dword ptr [edx + ecx*4] ; +0b10
    add       ecx, dword ptr [esi + 084h] ; +0b13
    mov       dword ptr [ebp - 8], eax ; +0b19
    mov       eax, dword ptr [eax] ; +0b1c
    mov       edx, dword ptr [eax + 8] ; +0b1e
    push      ecx ; +0b21
    mov       ecx, dword ptr [ebp - 8] ; +0b22
    push      esi ; +0b25
    call      edx ; +0b26
    mov       eax, dword ptr [ebp + 010h] ; +0b28
    inc       eax ; +0b2b
    mov       dword ptr [ebp + 010h], eax ; +0b2c
    cmp       eax, dword ptr [ebp - 0ch] ; +0b2f
    jl        short L0B00 ; +0b32

L0B34:
    mov       eax, dword ptr [ebp + 8] ; +0b34
    add       dword ptr [ebp + 0ch], 014h ; +0b37
    inc       eax ; +0b3b
    mov       dword ptr [ebp + 8], eax ; +0b3c
    cmp       eax, 6 ; +0b3f
    jb        short L0AE2 ; +0b42
    mov       ecx, dword ptr [particle_system_manager] ; +0b44
    push      edi ; +0b4a

    ; Look up the definition's cached snapshot.
    call      find_or_load_snapshot_definition ; +0b4b
    mov       edx, dword ptr [esi + 014h] ; +0b50
    lea       ecx, [esi + 0ch] ; +0b53
    mov       dword ptr [ebp + 010h], eax ; +0b56
    cmp       edx, eax ; +0b59
    je        short L0BBA ; +0b5b
    test      edx, edx ; +0b5d
    je        short L0B9D ; +0b5f
    mov       edx, dword ptr [ecx + 4] ; +0b61
    test      edx, edx ; +0b64
    je        short L0B7A ; +0b66
    mov       eax, dword ptr [ecx] ; +0b68
    mov       dword ptr [edx], eax ; +0b6a
    mov       eax, dword ptr [ecx] ; +0b6c
    test      eax, eax ; +0b6e
    je        short L0B90 ; +0b70
    mov       edx, dword ptr [ecx + 4] ; +0b72
    mov       dword ptr [eax + 4], edx ; +0b75
    jmp       short L0B90 ; +0b78

L0B7A:
    mov       edx, dword ptr [ecx + 8] ; +0b7a
    cmp       dword ptr [edx], ecx ; +0b7d
    jne       short L0B93 ; +0b7f
    mov       eax, dword ptr [ecx] ; +0b81
    mov       dword ptr [edx], eax ; +0b83
    test      eax, eax ; +0b85
    je        short L0B90 ; +0b87
    mov       dword ptr [eax + 4], 0 ; +0b89

L0B90:
    mov       eax, dword ptr [ebp + 010h] ; +0b90

L0B93:
    xor       edx, edx ; +0b93
    mov       dword ptr [ecx + 4], edx ; +0b95
    mov       dword ptr [ecx], edx ; +0b98
    mov       dword ptr [ecx + 8], edx ; +0b9a

L0B9D:
    mov       dword ptr [ecx + 8], eax ; +0b9d
    test      eax, eax ; +0ba0
    je        short L0BBA ; +0ba2
    mov       edx, dword ptr [eax] ; +0ba4
    mov       dword ptr [ecx], edx ; +0ba6
    mov       edx, dword ptr [eax] ; +0ba8
    test      edx, edx ; +0baa
    je        short L0BB1 ; +0bac
    mov       dword ptr [edx + 4], ecx ; +0bae

L0BB1:
    mov       dword ptr [ecx + 4], 0 ; +0bb1
    mov       dword ptr [eax], ecx ; +0bb8

L0BBA:
    mov       eax, dword ptr [esi + 014h] ; +0bba
    mov       ecx, dword ptr [edi + 040h] ; +0bbd
    push      eax ; +0bc0
    push      ecx ; +0bc1
    mov       ecx, esi ; +0bc2

    ; Attach that snapshot to the definition's designated control point.
    call      set_control_point_snapshot ; +0bc4

L0BC9:
    pop       edi ; +0bc9
    pop       esi ; +0bca
    mov       esp, ebp ; +0bcb
    pop       ebp ; +0bcd
    ret       0ch ; +0bce
?Init@CParticleCollection@@AAEXPAVCParticleSystemDefinition@@MH@Z ENDP
END
