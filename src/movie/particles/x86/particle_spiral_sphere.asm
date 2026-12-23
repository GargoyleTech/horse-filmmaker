; C_INIT_CreateSpiralSphere scalar initializer, RVA 0x5fd1f0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN vector_normalize:NEAR
EXTERN vector_transform:NEAR
EXTERN matrix_get_column:NEAR
EXTERN get_cp_transform_at_time:NEAR
EXTERN check_cookie:NEAR
EXTERN cosf_runtime:NEAR
EXTERN sinf_runtime:NEAR
EXTERN security_cookie:DWORD
EXTERN double_five:DWORD
EXTERN float_three:DWORD
EXTERN double_pi:DWORD
EXTERN float_one:DWORD
EXTERN float_two:DWORD
EXTERN float_half:DWORD
EXTERN random_float_table:DWORD
.code
PUBLIC spiral_sphere_init
spiral_sphere_init PROC
L5fd1f0:
    push ebp
L5fd1f1:
    mov ebp, esp
L5fd1f3:
    sub esp, 0b4h
L5fd1f9:
    mov eax, dword ptr [security_cookie]
L5fd1fe:
    xor eax, ebp
L5fd200:
    mov dword ptr [ebp - 4], eax
L5fd203:
    mov edx, dword ptr [ebp + 010h]
L5fd206:
    mov eax, ecx
L5fd208:
    cmp byte ptr [eax + 088h], 0
L5fd20f:
    mov ecx, dword ptr [ebp + 0ch]
L5fd212:
    movd xmm1, dword ptr [eax + 078h]
L5fd217:
    movss xmm0, dword ptr [eax + 07ch]
L5fd21c:
    movss xmm3, dword ptr [eax + 080h]
L5fd224:
    movss xmm2, dword ptr [eax + 084h]
L5fd22c:
    push ebx
L5fd22d:
    push esi
L5fd22e:
    mov esi, dword ptr [ebp + 8]
L5fd231:
    push edi
L5fd232:
    mov edi, dword ptr [ebp + 018h]
L5fd235:
    cvtdq2ps xmm1, xmm1
L5fd238:
    mov dword ptr [ebp - 070h], eax
L5fd23b:
    mov dword ptr [ebp - 060h], ecx
L5fd23e:
    movss dword ptr [ebp - 05ch], xmm0
L5fd243:
    movss dword ptr [ebp - 054h], xmm3
L5fd248:
    movss dword ptr [ebp - 038h], xmm1
L5fd24d:
    je short L5fd25f
L5fd24f:
    xorps xmm4, xmm4
L5fd252:
    cvtsi2ss xmm4, edx
L5fd256:
    mulss xmm1, xmm4
L5fd25a:
    movss dword ptr [ebp - 038h], xmm1
L5fd25f:
    sqrtsd xmm4, qword ptr [double_five]
L5fd267:
    movss xmm5, dword ptr [float_three]
L5fd26f:
    mov eax, dword ptr [eax + 074h]
L5fd272:
    cvtsd2ss xmm4, xmm4
L5fd276:
    subss xmm5, xmm4
L5fd27a:
    cvtps2pd xmm4, xmm5
L5fd27d:
    mulsd xmm4, qword ptr [double_pi]
L5fd285:
    cvtpd2ps xmm4, xmm4
L5fd289:
    movss dword ptr [ebp - 080h], xmm4
L5fd28e:
    cmp eax, -1
L5fd291:
    je short L5fd2eb
L5fd293:
    mov ebx, dword ptr [esi + 07ch]
L5fd296:
    dec ebx
L5fd297:
    cmp eax, ebx
L5fd299:
    jl short L5fd29d
L5fd29b:
    mov eax, ebx
L5fd29d:
    lea eax, [eax + eax*4]
L5fd2a0:
    shl eax, 5
L5fd2a3:
    add eax, dword ptr [esi + 080h]
L5fd2a9:
    movq xmm4, qword ptr [eax]
L5fd2ad:
    mov eax, dword ptr [eax + 8]
L5fd2b0:
    movq qword ptr [ebp - 050h], xmm4
L5fd2b5:
    movss xmm4, dword ptr [ebp - 050h]
L5fd2ba:
    mulss xmm1, dword ptr [ebp - 04ch]
L5fd2bf:
    mulss xmm4, xmm0
L5fd2c3:
    mov dword ptr [ebp - 048h], eax
L5fd2c6:
    movss xmm0, dword ptr [ebp - 048h]
L5fd2cb:
    movss dword ptr [ebp - 05ch], xmm4
L5fd2d0:
    movaps xmm4, xmm0
L5fd2d3:
    mulss xmm4, xmm3
L5fd2d7:
    movaps xmm3, xmm4
L5fd2da:
    mulss xmm0, xmm2
L5fd2de:
    movss dword ptr [ebp - 038h], xmm1
L5fd2e3:
    movss dword ptr [ebp - 054h], xmm3
L5fd2e8:
    movaps xmm2, xmm0
L5fd2eb:
    movss xmm4, dword ptr [float_one]
L5fd2f3:
    comiss xmm4, xmm1
L5fd2f6:
    jbe short L5fd2fd
L5fd2f8:
    movaps xmm5, xmm4
L5fd2fb:
    jmp short L5fd300
L5fd2fd:
    movaps xmm5, xmm1
L5fd300:
    movss xmm0, dword ptr [float_two]
L5fd308:
    divss xmm0, xmm5
L5fd30c:
    movss dword ptr [ebp - 084h], xmm0
L5fd314:
    test edx, edx
L5fd316:
    je near ptr L5fd5ed
L5fd31c:
    subss xmm2, xmm3
L5fd320:
    movss dword ptr [ebp - 074h], xmm2
L5fd325:
    jmp short L5fd33d
L5fd327:
    jmp short L5fd330
L5fd329:
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment nop
L5fd330:
    movss xmm1, dword ptr [ebp - 038h]
L5fd335:
    movss xmm4, dword ptr [float_one]
L5fd33d:
    mov eax, dword ptr [edi]
L5fd33f:
    dec edx
L5fd340:
    xorps xmm2, xmm2
L5fd343:
    cvtsi2ss xmm2, eax
L5fd347:
    comiss xmm2, xmm1
L5fd34a:
    mov dword ptr [ebp + 010h], edx
L5fd34d:
    ja short L5fd353
L5fd34f:
    test eax, eax
L5fd351:
    jne short L5fd372
L5fd353:
    mulss xmm0, dword ptr [float_half]
L5fd35b:
    xorps xmm1, xmm1
L5fd35e:
    subss xmm4, xmm0
L5fd362:
    mov dword ptr [edi], 0
L5fd368:
    movss dword ptr [edi + 4], xmm1
L5fd36d:
    movss dword ptr [edi + 8], xmm4
L5fd372:
    mov ebx, dword ptr [esi + 0f8h]
L5fd378:
    mov eax, ecx
L5fd37a:
    cdq
L5fd37b:
    and edx, 3
L5fd37e:
    add eax, edx
L5fd380:
    mov edx, dword ptr [esi + 0158h]
L5fd386:
    sar eax, 2
L5fd389:
    imul edx, eax
L5fd38c:
    and ecx, 3
L5fd38f:
    add edx, ecx
L5fd391:
    lea edx, [ebx + edx*4]
L5fd394:
    mov ebx, dword ptr [esi + 0100h]
L5fd39a:
    mov dword ptr [ebp - 07ch], edx
L5fd39d:
    mov edx, dword ptr [esi + 0160h]
L5fd3a3:
    imul edx, eax
L5fd3a6:
    add edx, ecx
L5fd3a8:
    lea ebx, [ebx + edx*4]
L5fd3ab:
    lea edx, [ebp - 034h]
L5fd3ae:
    push edx
L5fd3af:
    mov edx, dword ptr [esi + 0178h]
L5fd3b5:
    imul edx, eax
L5fd3b8:
    mov eax, dword ptr [esi + 0118h]
L5fd3be:
    add edx, ecx
L5fd3c0:
    movss xmm0, dword ptr [eax + edx*4]
L5fd3c5:
    push ecx
L5fd3c6:
    mov ecx, dword ptr [ebp - 070h]
L5fd3c9:
    mov edx, dword ptr [ecx + 070h]
L5fd3cc:
    movss dword ptr [esp], xmm0
L5fd3d1:
    push edx
L5fd3d2:
    mov ecx, esi
L5fd3d4:
    call get_cp_transform_at_time
L5fd3d9:
    lea eax, [ebp - 0a8h]
L5fd3df:
    push eax
L5fd3e0:
    lea ecx, [ebp - 034h]
L5fd3e3:
    push 3
L5fd3e5:
    push ecx
L5fd3e6:
    call matrix_get_column
L5fd3eb:
    movss xmm0, dword ptr [edi + 8]
L5fd3f0:
    xorps xmm1, xmm1
L5fd3f3:
    movss dword ptr [ebp - 078h], xmm0
L5fd3f8:
    mulss xmm0, xmm0
L5fd3fc:
    movss dword ptr [ebp - 068h], xmm0
L5fd401:
    movss xmm0, dword ptr [float_one]
L5fd409:
    subss xmm0, dword ptr [ebp - 068h]
L5fd40e:
    add esp, 0ch
L5fd411:
    comiss xmm1, xmm0
L5fd414:
    jbe short L5fd419
L5fd416:
    movaps xmm0, xmm1
L5fd419:
    sqrtss xmm0, xmm0
L5fd41d:
    movss dword ptr [ebp - 058h], xmm0
L5fd422:
    movss xmm0, dword ptr [edi + 4]
L5fd427:
    movss dword ptr [ebp - 06ch], xmm0
L5fd42c:
    call cosf_runtime
L5fd431:
    mulss xmm0, dword ptr [ebp - 058h]
L5fd436:
    movss dword ptr [ebp - 0b4h], xmm0
L5fd43e:
    movss xmm0, dword ptr [ebp - 06ch]
L5fd443:
    call sinf_runtime
L5fd448:
    mov eax, dword ptr [esi + 0364h]
L5fd44e:
    mov ecx, dword ptr [esi + 0368h]
L5fd454:
    mulss xmm0, dword ptr [ebp - 058h]
L5fd459:
    movss xmm3, dword ptr [ebp - 05ch]
L5fd45e:
    movss xmm1, dword ptr [ebp - 078h]
L5fd463:
    movss xmm2, dword ptr [ebp - 0b4h]
L5fd46b:
    lea edx, [eax + 1]
L5fd46e:
    add ecx, eax
L5fd470:
    mov dword ptr [esi + 0364h], edx
L5fd476:
    mulss xmm0, xmm3
L5fd47a:
    and ecx, 0fffh
L5fd480:
    lea edx, [ebp - 09ch]
L5fd486:
    movss dword ptr [ebp - 040h], xmm0
L5fd48b:
    movss xmm0, dword ptr [ecx*4 + random_float_table]
L5fd494:
    mulss xmm0, dword ptr [ebp - 074h]
L5fd499:
    push edx
L5fd49a:
    lea eax, [ebp - 034h]
L5fd49d:
    push eax
L5fd49e:
    lea ecx, [ebp - 044h]
L5fd4a1:
    mulss xmm2, xmm3
L5fd4a5:
    mulss xmm1, xmm3
L5fd4a9:
    push ecx
L5fd4aa:
    movss dword ptr [ebp - 044h], xmm2
L5fd4af:
    movss dword ptr [ebp - 03ch], xmm1
L5fd4b4:
    movss dword ptr [ebp - 064h], xmm0
L5fd4b9:
    call vector_transform
L5fd4be:
    movss xmm0, dword ptr [ebp - 09ch]
L5fd4c6:
    movss xmm2, dword ptr [ebp - 094h]
L5fd4ce:
    movss xmm1, dword ptr [ebp - 098h]
L5fd4d6:
    movss dword ptr [ebp - 044h], xmm0
L5fd4db:
    subss xmm0, dword ptr [ebp - 0a8h]
L5fd4e3:
    movss dword ptr [ebp - 03ch], xmm2
L5fd4e8:
    subss xmm2, dword ptr [ebp - 0a0h]
L5fd4f0:
    movss dword ptr [ebp - 040h], xmm1
L5fd4f5:
    subss xmm1, dword ptr [ebp - 0a4h]
L5fd4fd:
    movss dword ptr [ebp - 088h], xmm2
L5fd505:
    mov edx, dword ptr [ebp - 088h]
L5fd50b:
    lea eax, [ebp - 050h]
L5fd50e:
    movss dword ptr [ebp - 090h], xmm0
L5fd516:
    movss dword ptr [ebp - 08ch], xmm1
L5fd51e:
    movq xmm0, qword ptr [ebp - 090h]
L5fd526:
    push eax
L5fd527:
    movq qword ptr [ebp - 050h], xmm0
L5fd52c:
    mov dword ptr [ebp - 048h], edx
L5fd52f:
    call vector_normalize
L5fd534:
    fstp st(0)
L5fd536:
    movss xmm0, dword ptr [ebp - 064h]
L5fd53b:
    addss xmm0, dword ptr [ebp - 054h]
L5fd540:
    mulss xmm0, dword ptr [esi + 04ch]
L5fd545:
    movss xmm4, dword ptr [ebp - 044h]
L5fd54a:
    movss xmm1, dword ptr [ebp - 050h]
L5fd54f:
    movss xmm2, dword ptr [ebp - 04ch]
L5fd554:
    movss xmm3, dword ptr [ebp - 048h]
L5fd559:
    mov eax, dword ptr [ebp - 07ch]
L5fd55c:
    mulss xmm2, xmm0
L5fd560:
    mulss xmm3, xmm0
L5fd564:
    mulss xmm1, xmm0
L5fd568:
    movaps xmm0, xmm4
L5fd56b:
    subss xmm0, xmm1
L5fd56f:
    movss xmm1, dword ptr [ebp - 040h]
L5fd574:
    subss xmm1, xmm2
L5fd578:
    movss xmm2, dword ptr [ebp - 03ch]
L5fd57d:
    subss xmm2, xmm3
L5fd581:
    movss dword ptr [eax], xmm4
L5fd585:
    movss xmm3, dword ptr [ebp - 040h]
L5fd58a:
    add esp, 010h
L5fd58d:
    movss dword ptr [eax + 010h], xmm3
L5fd592:
    movss xmm3, dword ptr [ebp - 03ch]
L5fd597:
    movss dword ptr [eax + 020h], xmm3
L5fd59c:
    test ebx, ebx
L5fd59e:
    je short L5fd5b4
L5fd5a0:
    test byte ptr [ebp + 014h], 4
L5fd5a4:
    je short L5fd5b4
L5fd5a6:
    movss dword ptr [ebx], xmm0
L5fd5aa:
    movss dword ptr [ebx + 010h], xmm1
L5fd5af:
    movss dword ptr [ebx + 020h], xmm2
L5fd5b4:
    movss xmm1, dword ptr [edi + 8]
L5fd5b9:
    movss xmm0, dword ptr [ebp - 084h]
L5fd5c1:
    mov ecx, dword ptr [ebp - 060h]
L5fd5c4:
    mov edx, dword ptr [ebp + 010h]
L5fd5c7:
    inc dword ptr [edi]
L5fd5c9:
    subss xmm1, xmm0
L5fd5cd:
    movss dword ptr [edi + 8], xmm1
L5fd5d2:
    movss xmm1, dword ptr [ebp - 080h]
L5fd5d7:
    addss xmm1, dword ptr [edi + 4]
L5fd5dc:
    inc ecx
L5fd5dd:
    movss dword ptr [edi + 4], xmm1
L5fd5e2:
    mov dword ptr [ebp - 060h], ecx
L5fd5e5:
    test edx, edx
L5fd5e7:
    jne near ptr L5fd330
L5fd5ed:
    mov ecx, dword ptr [ebp - 4]
L5fd5f0:
    pop edi
L5fd5f1:
    pop esi
L5fd5f2:
    xor ecx, ebp
L5fd5f4:
    pop ebx
L5fd5f5:
    call check_cookie
L5fd5fa:
    mov esp, ebp
L5fd5fc:
    pop ebp
L5fd5fd:
    ret 014h
spiral_sphere_init ENDP
END

