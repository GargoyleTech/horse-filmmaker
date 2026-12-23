; CDmeRigIKConstraintOperator::CalculateOrientations, RVA 005d0730
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN data_model:DWORD
EXTERN dag_get_transform:NEAR
EXTERN dag_parent_world_matrix:NEAR
EXTERN matrix_copy:NEAR
EXTERN matrix_uniform_scale:NEAR
EXTERN float_one:DWORD
EXTERN matrix_invert:NEAR
EXTERN compute_target_position:NEAR
EXTERN vector_transform:NEAR
EXTERN transform_get_position:NEAR
EXTERN dag_find_transform_control:NEAR
EXTERN control_default_position:NEAR
EXTERN vec3_origin_x:DWORD
EXTERN vec3_origin_y:DWORD
EXTERN vec3_origin_z:DWORD
EXTERN vector_normalize:NEAR
EXTERN float_zero:DWORD
EXTERN dag_get_abs_position:NEAR
EXTERN vector_rotate:NEAR
EXTERN float_two:DWORD
EXTERN ik_aim_at:NEAR
EXTERN quaternion_mult:NEAR
EXTERN quaternion_invert:NEAR
EXTERN check_cookie:NEAR
.code
PUBLIC rig_calculate_orientations
rig_calculate_orientations PROC
L0000:
    push ebx
L0001:
    mov ebx, esp
L0003:
    sub esp, 8
L0006:
    and esp, 0fffffff0h
L0009:
    add esp, 4
L000c:
    push ebp
L000d:
    mov ebp, dword ptr [ebx + 4]
L0010:
    mov dword ptr [esp + 4], ebp
L0014:
    mov ebp, esp
L0016:
    sub esp, 0178h
L001c:
    mov eax, dword ptr [security_cookie]
L0021:
    xor eax, ebp
L0023:
    mov dword ptr [ebp - 4], eax
L0026:
    mov eax, dword ptr [ebx + 8]
L0029:
    mov edx, dword ptr [ebx + 010h]
L002c:
    push esi
L002d:
    mov esi, ecx
L002f:
    mov ecx, dword ptr [ebx + 0ch]
L0032:
    mov dword ptr [ebp - 0110h], eax
L0038:
    mov eax, dword ptr [ebx + 014h]
L003b:
    mov dword ptr [ebp - 0120h], ecx
L0041:
    mov ecx, dword ptr [data_model]
L0047:
    mov dword ptr [ebp - 011ch], edx
L004d:
    mov edx, dword ptr [ecx]
L004f:
    mov edx, dword ptr [edx + 048h]
L0052:
    mov dword ptr [ebp - 0118h], eax
L0058:
    mov eax, dword ptr [esi + 0d8h]
L005e:
    push edi
L005f:
    push eax
L0060:
    call edx
L0062:
    mov ecx, dword ptr [data_model]
L0068:
    mov edx, dword ptr [ecx]
L006a:
    mov eax, dword ptr [eax + 05ch]
L006d:
    mov edx, dword ptr [edx + 048h]
L0070:
    push eax
L0071:
    call edx
L0073:
    mov ecx, dword ptr [data_model]
L0079:
    mov edx, dword ptr [esi + 0e4h]
L007f:
    mov edi, eax
L0081:
    mov eax, dword ptr [ecx]
L0083:
    mov eax, dword ptr [eax + 048h]
L0086:
    push edx
L0087:
    call eax
L0089:
    mov ecx, dword ptr [data_model]
L008f:
    mov edx, dword ptr [ecx]
L0091:
    mov eax, dword ptr [eax + 05ch]
L0094:
    mov edx, dword ptr [edx + 048h]
L0097:
    push eax
L0098:
    call edx
L009a:
    mov ecx, dword ptr [data_model]
L00a0:
    mov edx, dword ptr [esi + 0f0h]
L00a6:
    mov dword ptr [ebp - 0100h], eax
L00ac:
    mov eax, dword ptr [ecx]
L00ae:
    mov eax, dword ptr [eax + 048h]
L00b1:
    push edx
L00b2:
    call eax
L00b4:
    mov ecx, dword ptr [data_model]
L00ba:
    mov edx, dword ptr [ecx]
L00bc:
    mov eax, dword ptr [eax + 05ch]
L00bf:
    mov edx, dword ptr [edx + 048h]
L00c2:
    push eax
L00c3:
    call edx
L00c5:
    mov ecx, edi
L00c7:
    mov dword ptr [ebp - 0fch], eax
L00cd:
    call dag_get_transform
L00d2:
    mov ecx, dword ptr [ebp - 0100h]
L00d8:
    mov dword ptr [ebp - 0ach], eax
L00de:
    call dag_get_transform
L00e3:
    mov ecx, dword ptr [ebp - 0fch]
L00e9:
    mov dword ptr [ebp - 0a8h], eax
L00ef:
    call dag_get_transform
L00f4:
    mov dword ptr [ebp - 0e0h], eax
L00fa:
    lea eax, [ebp - 094h]
L0100:
    push eax
L0101:
    mov ecx, edi
L0103:
    call dag_parent_world_matrix
L0108:
    lea ecx, [ebp - 034h]
L010b:
    push ecx
L010c:
    lea edx, [ebp - 094h]
L0112:
    push edx
L0113:
    call matrix_copy
L0118:
    lea eax, [ebp - 034h]
L011b:
    push eax
L011c:
    call matrix_uniform_scale
L0121:
    fstp dword ptr [ebp - 098h]
L0127:
    movss xmm0, dword ptr [ebp - 098h]
L012f:
    movss xmm1, dword ptr [float_one]
L0137:
    mulss xmm0, xmm0
L013b:
    movss dword ptr [ebp - 098h], xmm0
L0143:
    movss xmm2, dword ptr [ebp - 098h]
L014b:
    movaps xmm0, xmm1
L014e:
    add esp, 0ch
L0151:
    divss xmm0, xmm2
L0155:
    ucomiss xmm0, xmm1
L0158:
    lahf 
L0159:
    test ah, 044h
L015c:
    jnp short L01dc
L015e:
    movss xmm1, dword ptr [ebp - 034h]
L0163:
    mulss xmm1, xmm0
L0167:
    movss dword ptr [ebp - 034h], xmm1
L016c:
    movss xmm1, dword ptr [ebp - 030h]
L0171:
    mulss xmm1, xmm0
L0175:
    movss dword ptr [ebp - 030h], xmm1
L017a:
    movss xmm1, dword ptr [ebp - 02ch]
L017f:
    mulss xmm1, xmm0
L0183:
    movss dword ptr [ebp - 02ch], xmm1
L0188:
    movss xmm1, dword ptr [ebp - 024h]
L018d:
    mulss xmm1, xmm0
L0191:
    movss dword ptr [ebp - 024h], xmm1
L0196:
    movss xmm1, dword ptr [ebp - 020h]
L019b:
    mulss xmm1, xmm0
L019f:
    movss dword ptr [ebp - 020h], xmm1
L01a4:
    movss xmm1, dword ptr [ebp - 01ch]
L01a9:
    mulss xmm1, xmm0
L01ad:
    movss dword ptr [ebp - 01ch], xmm1
L01b2:
    movss xmm1, dword ptr [ebp - 014h]
L01b7:
    mulss xmm1, xmm0
L01bb:
    movss dword ptr [ebp - 014h], xmm1
L01c0:
    movss xmm1, dword ptr [ebp - 010h]
L01c5:
    mulss xmm1, xmm0
L01c9:
    movss dword ptr [ebp - 010h], xmm1
L01ce:
    movss xmm1, dword ptr [ebp - 0ch]
L01d3:
    mulss xmm1, xmm0
L01d7:
    movss dword ptr [ebp - 0ch], xmm1
L01dc:
    lea ecx, [ebp - 064h]
L01df:
    push ecx
L01e0:
    lea edx, [ebp - 034h]
L01e3:
    push edx
L01e4:
    call matrix_invert
L01e9:
    add esp, 8
L01ec:
    lea eax, [ebp - 012ch]
L01f2:
    push eax
L01f3:
    mov ecx, esi
L01f5:
    call compute_target_position
L01fa:
    fstp dword ptr [ebp - 0114h]
L0200:
    lea ecx, [ebp - 0f8h]
L0206:
    push ecx
L0207:
    lea edx, [ebp - 064h]
L020a:
    push edx
L020b:
    lea eax, [ebp - 012ch]
L0211:
    push eax
L0212:
    call vector_transform
L0217:
    mov ecx, dword ptr [ebp - 0ach]
L021d:
    add esp, 0ch
L0220:
    call transform_get_position
L0225:
    mov ecx, dword ptr [eax + 8]
L0228:
    movq xmm0, qword ptr [eax]
L022c:
    mov dword ptr [ebp - 0b0h], ecx
L0232:
    mov ecx, edi
L0234:
    movq qword ptr [ebp - 0b8h], xmm0
L023c:
    call dag_find_transform_control
L0241:
    test eax, eax
L0243:
    je short L02c4
L0245:
    mov ecx, eax
L0247:
    call control_default_position
L024c:
    movq xmm0, qword ptr [eax]
L0250:
    movss xmm1, dword ptr [vec3_origin_x]
L0258:
    mov edx, dword ptr [eax + 8]
L025b:
    movq qword ptr [ebp - 0a4h], xmm0
L0263:
    movss xmm0, dword ptr [ebp - 0a4h]
L026b:
    movss xmm2, dword ptr [ebp - 0a0h]
L0273:
    ucomiss xmm1, xmm0
L0276:
    lahf 
L0277:
    mov dword ptr [ebp - 09ch], edx
L027d:
    movss xmm1, dword ptr [ebp - 09ch]
L0285:
    test ah, 044h
L0288:
    jp short L02ac
L028a:
    movss xmm3, dword ptr [vec3_origin_y]
L0292:
    ucomiss xmm3, xmm2
L0295:
    lahf 
L0296:
    test ah, 044h
L0299:
    jp short L02ac
L029b:
    movss xmm3, dword ptr [vec3_origin_z]
L02a3:
    ucomiss xmm3, xmm1
L02a6:
    lahf 
L02a7:
    test ah, 044h
L02aa:
    jnp short L02c4
L02ac:
    movss dword ptr [ebp - 0b8h], xmm0
L02b4:
    movss dword ptr [ebp - 0b4h], xmm2
L02bc:
    movss dword ptr [ebp - 0b0h], xmm1
L02c4:
    movss xmm0, dword ptr [ebp - 0f8h]
L02cc:
    subss xmm0, dword ptr [ebp - 0b8h]
L02d4:
    movss dword ptr [ebp - 0a4h], xmm0
L02dc:
    movss xmm0, dword ptr [ebp - 0f4h]
L02e4:
    subss xmm0, dword ptr [ebp - 0b4h]
L02ec:
    movss dword ptr [ebp - 0a0h], xmm0
L02f4:
    movss xmm0, dword ptr [ebp - 0f0h]
L02fc:
    subss xmm0, dword ptr [ebp - 0b0h]
L0304:
    movss dword ptr [ebp - 09ch], xmm0
L030c:
    mov eax, dword ptr [ebp - 09ch]
L0312:
    movq xmm0, qword ptr [ebp - 0a4h]
L031a:
    lea ecx, [ebp - 0ech]
L0320:
    push ecx
L0321:
    movq qword ptr [ebp - 0ech], xmm0
L0329:
    mov dword ptr [ebp - 0e4h], eax
L032f:
    call vector_normalize
L0334:
    fstp dword ptr [ebp - 098h]
L033a:
    mov ecx, dword ptr [ebp - 0a8h]
L0340:
    add esp, 4
L0343:
    call transform_get_position
L0348:
    movss xmm0, dword ptr [eax + 8]
L034d:
    movss xmm1, dword ptr [eax + 4]
L0352:
    movss xmm2, dword ptr [eax]
L0356:
    mov ecx, dword ptr [ebp - 0e0h]
L035c:
    mulss xmm0, xmm0
L0360:
    mulss xmm2, xmm2
L0364:
    mulss xmm1, xmm1
L0368:
    addss xmm2, xmm1
L036c:
    addss xmm2, xmm0
L0370:
    xorps xmm0, xmm0
L0373:
    movss xmm0, xmm2
L0377:
    sqrtss xmm0, xmm0
L037b:
    movaps xmmword ptr [ebp - 0d0h], xmm0
L0382:
    movss xmm0, dword ptr [ebp - 0d0h]
L038a:
    movss dword ptr [ebp - 0a8h], xmm0
L0392:
    call transform_get_position
L0397:
    movss xmm0, dword ptr [eax + 8]
L039c:
    movss xmm1, dword ptr [eax + 4]
L03a1:
    movss xmm2, dword ptr [eax]
L03a5:
    mov ecx, dword ptr [ebp - 0100h]
L03ab:
    mulss xmm0, xmm0
L03af:
    mulss xmm2, xmm2
L03b3:
    mulss xmm1, xmm1
L03b7:
    addss xmm2, xmm1
L03bb:
    addss xmm2, xmm0
L03bf:
    xorps xmm0, xmm0
L03c2:
    movss xmm0, xmm2
L03c6:
    sqrtss xmm0, xmm0
L03ca:
    movaps xmmword ptr [ebp - 0d0h], xmm0
L03d1:
    movss xmm0, dword ptr [ebp - 0d0h]
L03d9:
    movss dword ptr [ebp - 0ach], xmm0
L03e1:
    call dag_find_transform_control
L03e6:
    test eax, eax
L03e8:
    je short L043e
L03ea:
    mov ecx, eax
L03ec:
    call control_default_position
L03f1:
    movss xmm0, dword ptr [eax + 8]
L03f6:
    movss xmm1, dword ptr [eax + 4]
L03fb:
    movss xmm2, dword ptr [eax]
L03ff:
    mulss xmm0, xmm0
L0403:
    mulss xmm2, xmm2
L0407:
    mulss xmm1, xmm1
L040b:
    addss xmm2, xmm1
L040f:
    addss xmm2, xmm0
L0413:
    xorps xmm0, xmm0
L0416:
    movss xmm0, xmm2
L041a:
    sqrtss xmm0, xmm0
L041e:
    movaps xmmword ptr [ebp - 0d0h], xmm0
L0425:
    movss xmm0, dword ptr [ebp - 0d0h]
L042d:
    comiss xmm0, dword ptr [float_zero]
L0434:
    jbe short L043e
L0436:
    movss dword ptr [ebp - 0a8h], xmm0
L043e:
    mov ecx, dword ptr [ebp - 0fch]
L0444:
    call dag_find_transform_control
L0449:
    test eax, eax
L044b:
    je short L04a1
L044d:
    mov ecx, eax
L044f:
    call control_default_position
L0454:
    movss xmm0, dword ptr [eax + 8]
L0459:
    movss xmm1, dword ptr [eax + 4]
L045e:
    movss xmm2, dword ptr [eax]
L0462:
    mulss xmm0, xmm0
L0466:
    mulss xmm2, xmm2
L046a:
    mulss xmm1, xmm1
L046e:
    addss xmm2, xmm1
L0472:
    addss xmm2, xmm0
L0476:
    xorps xmm0, xmm0
L0479:
    movss xmm0, xmm2
L047d:
    sqrtss xmm0, xmm0
L0481:
    movaps xmmword ptr [ebp - 0d0h], xmm0
L0488:
    movss xmm0, dword ptr [ebp - 0d0h]
L0490:
    comiss xmm0, dword ptr [float_zero]
L0497:
    jbe short L04a1
L0499:
    movss dword ptr [ebp - 0ach], xmm0
L04a1:
    movss xmm0, dword ptr [ebp - 0ach]
L04a9:
    addss xmm0, dword ptr [ebp - 0a8h]
L04b1:
    movss xmm3, dword ptr [ebp - 098h]
L04b9:
    comiss xmm0, xmm3
L04bc:
    ja short L04c9
L04be:
    movaps xmm3, xmm0
L04c1:
    movss dword ptr [ebp - 098h], xmm3
L04c9:
    movss xmm0, dword ptr [ebp - 0ech]
L04d1:
    movss xmm1, dword ptr [ebp - 0e8h]
L04d9:
    movss xmm2, dword ptr [ebp - 0e4h]
L04e1:
    mov ecx, dword ptr [data_model]
L04e7:
    mov eax, dword ptr [esi + 0cch]
L04ed:
    mulss xmm0, xmm3
L04f1:
    addss xmm0, dword ptr [ebp - 0b8h]
L04f9:
    mulss xmm1, xmm3
L04fd:
    addss xmm1, dword ptr [ebp - 0b4h]
L0505:
    mulss xmm2, xmm3
L0509:
    addss xmm2, dword ptr [ebp - 0b0h]
L0511:
    movss dword ptr [ebp - 0f8h], xmm0
L0519:
    movss dword ptr [ebp - 0f4h], xmm1
L0521:
    movss dword ptr [ebp - 0f0h], xmm2
L0529:
    mov edx, dword ptr [ecx]
L052b:
    mov edx, dword ptr [edx + 048h]
L052e:
    push eax
L052f:
    call edx
L0531:
    test eax, eax
L0533:
    je short L05b2
L0535:
    lea ecx, [ebp - 0cch]
L053b:
    push ecx
L053c:
    mov ecx, eax
L053e:
    call dag_get_abs_position
L0543:
    lea edx, [ebp - 0a4h]
L0549:
    push edx
L054a:
    lea eax, [ebp - 064h]
L054d:
    push eax
L054e:
    lea ecx, [ebp - 0cch]
L0554:
    push ecx
L0555:
    call vector_transform
L055a:
    movss xmm0, dword ptr [ebp - 0a4h]
L0562:
    movss xmm1, dword ptr [ebp - 0a0h]
L056a:
    movss xmm2, dword ptr [ebp - 09ch]
L0572:
    subss xmm0, dword ptr [ebp - 0b8h]
L057a:
    subss xmm1, dword ptr [ebp - 0b4h]
L0582:
    subss xmm2, dword ptr [ebp - 0b0h]
L058a:
    lea edx, [ebp - 0dch]
L0590:
    push edx
L0591:
    movss dword ptr [ebp - 0dch], xmm0
L0599:
    movss dword ptr [ebp - 0d8h], xmm1
L05a1:
    movss dword ptr [ebp - 0d4h], xmm2
L05a9:
    call vector_normalize
L05ae:
    fstp st(0)
L05b0:
    jmp short L05fe
L05b2:
    lea eax, [ebp - 0dch]
L05b8:
    push eax
L05b9:
    lea ecx, [ebp - 064h]
L05bc:
    push ecx
L05bd:
    lea edx, [esi + 0bch]
L05c3:
    push edx
L05c4:
    call vector_rotate
L05c9:
    lea eax, [ebp - 064h]
L05cc:
    push eax
L05cd:
    call matrix_uniform_scale
L05d2:
    fld1 
L05d4:
    fdivrp st(1), st(0)
L05d6:
    fld dword ptr [ebp - 0dch]
L05dc:
    fmul st(0), st(1)
L05de:
    fstp dword ptr [ebp - 0dch]
L05e4:
    fld dword ptr [ebp - 0d8h]
L05ea:
    fmul st(0), st(1)
L05ec:
    fstp dword ptr [ebp - 0d8h]
L05f2:
    fmul dword ptr [ebp - 0d4h]
L05f8:
    fstp dword ptr [ebp - 0d4h]
L05fe:
    movss xmm1, dword ptr [ebp - 0ech]
L0606:
    movss xmm3, dword ptr [ebp - 0d8h]
L060e:
    movss xmm2, dword ptr [ebp - 0dch]
L0616:
    movss xmm4, dword ptr [ebp - 0e8h]
L061e:
    movss xmm6, dword ptr [ebp - 0e4h]
L0626:
    movaps xmm0, xmm1
L0629:
    mulss xmm0, xmm2
L062d:
    movaps xmm5, xmm3
L0630:
    mulss xmm5, xmm4
L0634:
    addss xmm0, xmm5
L0638:
    movss xmm5, dword ptr [ebp - 0d4h]
L0640:
    movaps xmm7, xmm5
L0643:
    mulss xmm7, xmm6
L0647:
    addss xmm0, xmm7
L064b:
    lea ecx, [ebp - 010ch]
L0651:
    add esp, 010h
L0654:
    mulss xmm1, xmm0
L0658:
    mulss xmm4, xmm0
L065c:
    mulss xmm6, xmm0
L0660:
    subss xmm2, xmm1
L0664:
    subss xmm3, xmm4
L0668:
    subss xmm5, xmm6
L066c:
    push ecx
L066d:
    movss dword ptr [ebp - 010ch], xmm2
L0675:
    movss dword ptr [ebp - 0108h], xmm3
L067d:
    movss dword ptr [ebp - 0104h], xmm5
L0685:
    call vector_normalize
L068a:
    fstp st(0)
L068c:
    movss xmm0, dword ptr [ebp - 0ach]
L0694:
    movss xmm2, dword ptr [ebp - 098h]
L069c:
    movss xmm1, dword ptr [ebp - 0a8h]
L06a4:
    mulss xmm0, xmm0
L06a8:
    movss dword ptr [ebp - 0e0h], xmm0
L06b0:
    movaps xmm3, xmm2
L06b3:
    mulss xmm3, xmm2
L06b7:
    mulss xmm2, dword ptr [float_two]
L06bf:
    mulss xmm1, xmm1
L06c3:
    movaps xmm0, xmm1
L06c6:
    subss xmm0, dword ptr [ebp - 0e0h]
L06ce:
    addss xmm0, xmm3
L06d2:
    divss xmm0, xmm2
L06d6:
    movaps xmm2, xmm0
L06d9:
    mulss xmm2, xmm0
L06dd:
    subss xmm1, xmm2
L06e1:
    xorps xmm2, xmm2
L06e4:
    add esp, 4
L06e7:
    comiss xmm2, xmm1
L06ea:
    jbe short L06ef
L06ec:
    movaps xmm1, xmm2
L06ef:
    movss xmm4, dword ptr [ebp - 010ch]
L06f7:
    movss xmm5, dword ptr [ebp - 0108h]
L06ff:
    movss xmm6, dword ptr [ebp - 0104h]
L0707:
    movss xmm2, dword ptr [ebp - 0e8h]
L070f:
    movss xmm3, dword ptr [ebp - 0e4h]
L0717:
    sqrtss xmm1, xmm1
L071b:
    mulss xmm5, xmm1
L071f:
    mulss xmm6, xmm1
L0723:
    mulss xmm4, xmm1
L0727:
    movss xmm1, dword ptr [ebp - 0ech]
L072f:
    lea edx, [ebp - 014ch]
L0735:
    push edx
L0736:
    lea eax, [ebp - 010ch]
L073c:
    mulss xmm1, xmm0
L0740:
    mulss xmm2, xmm0
L0744:
    mulss xmm3, xmm0
L0748:
    addss xmm1, xmm4
L074c:
    addss xmm2, xmm5
L0750:
    addss xmm3, xmm6
L0754:
    push eax
L0755:
    lea ecx, [ebp - 0cch]
L075b:
    movss dword ptr [ebp - 0cch], xmm1
L0763:
    addss xmm1, dword ptr [ebp - 0b8h]
L076b:
    movss dword ptr [ebp - 0c8h], xmm2
L0773:
    addss xmm2, dword ptr [ebp - 0b4h]
L077b:
    movss dword ptr [ebp - 0c4h], xmm3
L0783:
    addss xmm3, dword ptr [ebp - 0b0h]
L078b:
    push ecx
L078c:
    mov ecx, esi
L078e:
    movss dword ptr [ebp - 0a4h], xmm1
L0796:
    movss dword ptr [ebp - 0a0h], xmm2
L079e:
    movss dword ptr [ebp - 09ch], xmm3
L07a6:
    call ik_aim_at
L07ab:
    mov edi, dword ptr [ebp - 0110h]
L07b1:
    mov edx, dword ptr [ebp - 011ch]
L07b7:
    push edi
L07b8:
    push edx
L07b9:
    lea eax, [ebp - 014ch]
L07bf:
    push eax
L07c0:
    call quaternion_mult
L07c5:
    movss xmm0, dword ptr [ebp - 0f8h]
L07cd:
    subss xmm0, dword ptr [ebp - 0a4h]
L07d5:
    add esp, 0ch
L07d8:
    movss dword ptr [ebp - 0cch], xmm0
L07e0:
    movss xmm0, dword ptr [ebp - 0f4h]
L07e8:
    subss xmm0, dword ptr [ebp - 0a0h]
L07f0:
    lea ecx, [ebp - 015ch]
L07f6:
    push ecx
L07f7:
    lea edx, [ebp - 010ch]
L07fd:
    movss dword ptr [ebp - 0c8h], xmm0
L0805:
    movss xmm0, dword ptr [ebp - 0f0h]
L080d:
    subss xmm0, dword ptr [ebp - 09ch]
L0815:
    push edx
L0816:
    lea eax, [ebp - 0cch]
L081c:
    push eax
L081d:
    mov ecx, esi
L081f:
    movss dword ptr [ebp - 0c4h], xmm0
L0827:
    call ik_aim_at
L082c:
    lea ecx, [ebp - 013ch]
L0832:
    push ecx
L0833:
    push edi
L0834:
    call quaternion_invert
L0839:
    lea edx, [ebp - 016ch]
L083f:
    push edx
L0840:
    lea eax, [ebp - 015ch]
L0846:
    push eax
L0847:
    lea ecx, [ebp - 013ch]
L084d:
    push ecx
L084e:
    call quaternion_mult
L0853:
    mov edx, dword ptr [ebp - 0120h]
L0859:
    mov eax, dword ptr [ebp - 0118h]
L085f:
    push edx
L0860:
    push eax
L0861:
    lea ecx, [ebp - 016ch]
L0867:
    push ecx
L0868:
    call quaternion_mult
L086d:
    fld dword ptr [ebp - 0114h]
L0873:
    mov ecx, dword ptr [ebp - 4]
L0876:
    add esp, 020h
L0879:
    pop edi
L087a:
    pop esi
L087b:
    xor ecx, ebp
L087d:
    call check_cookie
L0882:
    mov esp, ebp
L0884:
    pop ebp
L0885:
    mov esp, ebx
L0887:
    pop ebx
L0888:
    ret 010h
rig_calculate_orientations ENDP
END
