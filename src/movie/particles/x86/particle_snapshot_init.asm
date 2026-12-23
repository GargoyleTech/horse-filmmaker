; C_INIT_InitFromCPSnapshot initializer, stock RVA 62c330.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN vector_transform:NEAR
EXTERN get_float_attribute_write:NEAR
EXTERN get_cp_transform_current:NEAR
EXTERN get_particle_attribute_type:NEAR
EXTERN snapshot_has_attribute:NEAR
EXTERN check_cookie:NEAR
EXTERN memcpy_runtime:NEAR
EXTERN __imp__Warning:DWORD
EXTERN missing_snapshot_warning:DWORD
EXTERN unsupported_type_warning:DWORD
EXTERN default_frame_time:DWORD
EXTERN unknown_framerate_warning:DWORD
EXTERN missing_xyz_warning:DWORD
EXTERN float_zero:DWORD
EXTERN particle_system_mgr:DWORD
EXTERN security_cookie:DWORD
EXTERN missing_snapshot_warning_count:DWORD
EXTERN unsupported_type_warning_count:DWORD
.code
PUBLIC particle_snapshot_init
particle_snapshot_init PROC
L62c330:
    push ebp
L62c331:
    mov ebp, esp
L62c333:
    sub esp, 08ch
L62c339:
    mov eax, dword ptr [security_cookie]
L62c33e:
    xor eax, ebp
L62c340:
    mov dword ptr [ebp - 4], eax
L62c343:
    mov eax, dword ptr [ebp + 018h]
L62c346:
    push ebx
L62c347:
    mov ebx, dword ptr [ebp + 0ch]
L62c34a:
    push edi
L62c34b:
    mov edi, ecx
L62c34d:
    mov ecx, dword ptr [ebp + 8]
L62c350:
    mov dword ptr [ebp - 070h], eax
L62c353:
    mov eax, dword ptr [edi + 078h]
L62c356:
    mov dword ptr [ebp - 060h], edi
L62c359:
    mov dword ptr [ebp - 040h], ecx
L62c35c:
    mov dword ptr [ebp - 044h], ebx
L62c35f:
    cmp eax, -1
L62c362:
    je near ptr L62c7d5
L62c368:
    cmp dword ptr [ecx + eax*4 + 0f8h], 0
L62c370:
    je near ptr L62c7d5
L62c376:
    mov edx, dword ptr [edi + 070h]
L62c379:
    push esi
L62c37a:
    cmp edx, -1
L62c37d:
    jne short L62c386
L62c37f:
    xor esi, esi
L62c381:
    mov dword ptr [ebp - 050h], esi
L62c384:
    jmp short L62c3a8
L62c386:
    mov esi, dword ptr [ecx + 07ch]
L62c389:
    dec esi
L62c38a:
    cmp edx, esi
L62c38c:
    jl short L62c390
L62c38e:
    mov edx, esi
L62c390:
    mov ecx, dword ptr [ecx + 080h]
L62c396:
    lea edx, [edx + edx*4]
L62c399:
    shl edx, 5
L62c39c:
    mov edx, dword ptr [edx + ecx*1 + 084h]
L62c3a3:
    mov dword ptr [ebp - 050h], edx
L62c3a6:
    mov esi, edx
L62c3a8:
    mov ecx, dword ptr [particle_system_mgr]
L62c3ae:
    push eax
L62c3af:
    call get_particle_attribute_type
L62c3b4:
    mov ecx, dword ptr [edi + 078h]
L62c3b7:
    mov dword ptr [ebp - 068h], eax
L62c3ba:
    mov eax, 1
L62c3bf:
    shl eax, cl
L62c3c1:
    mov dword ptr [ebp - 048h], eax
L62c3c4:
    mov eax, dword ptr [ebp - 040h]
L62c3c7:
    movss xmm0, dword ptr [eax + 04ch]
L62c3cc:
    movss dword ptr [ebp - 064h], xmm0
L62c3d1:
    cmp ecx, 2
L62c3d4:
    jne short L62c411
L62c3d6:
    cmp dword ptr [eax + 0f8h], 0
L62c3dd:
    jne short L62c3e9
L62c3df:
    push OFFSET missing_xyz_warning
L62c3e4:
    jmp near ptr L62c7cb
L62c3e9:
    ucomiss xmm0, dword ptr [float_zero]
L62c3f0:
    lahf
L62c3f1:
    test ah, 044h
L62c3f4:
    jp short L62c411
L62c3f6:
    push OFFSET unknown_framerate_warning
L62c3fb:
    call dword ptr [__imp__Warning]
L62c401:
    movss xmm0, dword ptr [default_frame_time]
L62c409:
    add esp, 4
L62c40c:
    movss dword ptr [ebp - 064h], xmm0
L62c411:
    test esi, esi
L62c413:
    je near ptr L62c7b7
L62c419:
    mov eax, dword ptr [esi + 0328h]
L62c41f:
    cmp dword ptr [eax], 0
L62c422:
    je near ptr L62c7b7
L62c428:
    mov ecx, dword ptr [ebp - 068h]
L62c42b:
    mov edx, dword ptr [edi + 074h]
L62c42e:
    push ecx
L62c42f:
    push edx
L62c430:
    mov ecx, esi
L62c432:
    call snapshot_has_attribute
L62c437:
    test al, al
L62c439:
    je near ptr L62c7b7
L62c43f:
    mov eax, dword ptr [edi + 07ch]
L62c442:
    cmp eax, -1
L62c445:
    je short L62c4a5
L62c447:
    test dword ptr [ebp - 048h], 0200005h
L62c44e:
    je short L62c4a5
L62c450:
    lea ecx, [ebp - 034h]
L62c453:
    push ecx
L62c454:
    mov ecx, dword ptr [ebp - 040h]
L62c457:
    push eax
L62c458:
    mov byte ptr [ebp - 035h], 1
L62c45c:
    call get_cp_transform_current
L62c461:
    test dword ptr [ebp - 048h], 0200004h
L62c468:
    je short L62c47c
L62c46a:
    xorps xmm0, xmm0
L62c46d:
    movss dword ptr [ebp - 8], xmm0
L62c472:
    movss dword ptr [ebp - 018h], xmm0
L62c477:
    movss dword ptr [ebp - 028h], xmm0
L62c47c:
    mov edx, dword ptr [esi + 0328h]
L62c482:
    mov ecx, dword ptr [edx]
L62c484:
    mov eax, dword ptr [ebp - 070h]
L62c487:
    mov eax, dword ptr [eax]
L62c489:
    xor edx, edx
L62c48b:
    div ecx
L62c48d:
    mov eax, dword ptr [ebp + 010h]
L62c490:
    add eax, ebx
L62c492:
    mov dword ptr [ebp - 08ch], ecx
L62c498:
    mov dword ptr [ebp - 06ch], eax
L62c49b:
    cmp ebx, eax
L62c49d:
    jae near ptr L62c79c
L62c4a3:
    jmp short L62c4b6
L62c4a5:
    mov byte ptr [ebp - 035h], 0
L62c4a9:
    jmp short L62c47c
L62c4ab:
    jmp short L62c4b0
L62c4ad:
    db 08dh, 049h, 000h ; three-byte alignment nop: lea ecx, [ecx+0]
L62c4b0:
    mov ecx, dword ptr [ebp - 08ch]
L62c4b6:
    sub eax, ebx
L62c4b8:
    sub ecx, edx
L62c4ba:
    mov dword ptr [ebp - 03ch], eax
L62c4bd:
    cmp eax, ecx
L62c4bf:
    jb short L62c4c4
L62c4c1:
    mov dword ptr [ebp - 03ch], ecx
L62c4c4:
    mov ecx, dword ptr [ebp - 068h]
L62c4c7:
    mov eax, ecx
L62c4c9:
    sub eax, 0
L62c4cc:
    je near ptr L62c744
L62c4d2:
    dec eax
L62c4d3:
    je short L62c544
L62c4d5:
    dec eax
L62c4d6:
    je short L62c503
L62c4d8:
    cmp dword ptr [unsupported_type_warning_count], 0ah
L62c4df:
    jge short L62c4f6
L62c4e1:
    inc dword ptr [unsupported_type_warning_count]
L62c4e7:
    push ecx
L62c4e8:
    push OFFSET unsupported_type_warning
L62c4ed:
    call dword ptr [__imp__Warning]
L62c4f3:
    add esp, 8
L62c4f6:
    mov ecx, dword ptr [ebp - 06ch]
L62c4f9:
    mov dword ptr [ebp - 044h], ecx
L62c4fc:
    mov ebx, ecx
L62c4fe:
    jmp near ptr L62c78f
L62c503:
    mov ecx, dword ptr [ebp - 03ch]
L62c506:
    mov eax, dword ptr [edi + 074h]
L62c509:
    mov eax, dword ptr [esi + eax*4 + 032ch]
L62c510:
    add ecx, ecx
L62c512:
    add ecx, ecx
L62c514:
    push ecx
L62c515:
    mov ecx, dword ptr [esi + 0328h]
L62c51b:
    mov ecx, dword ptr [ecx + eax*4 + 0118h]
L62c522:
    imul ecx, edx
L62c525:
    mov edx, ecx
L62c527:
    mov ecx, dword ptr [esi + 0328h]
L62c52d:
    add edx, dword ptr [ecx + eax*4 + 018h]
L62c531:
    mov ecx, dword ptr [ebp - 040h]
L62c534:
    push edx
L62c535:
    mov edx, dword ptr [edi + 078h]
L62c538:
    push ebx
L62c539:
    push edx
L62c53a:
    call get_float_attribute_write
L62c53f:
    jmp near ptr L62c780
L62c544:
    cmp dword ptr [ebp - 03ch], 0
L62c548:
    je near ptr L62c78f
L62c54e:
    mov dword ptr [ebp - 048h], edx
L62c551:
    mov eax, dword ptr [edi + 074h]
L62c554:
    mov ecx, dword ptr [esi + eax*4 + 032ch]
L62c55b:
    mov eax, dword ptr [ebp - 048h]
L62c55e:
    mov esi, dword ptr [esi + 0328h]
L62c564:
    cdq
L62c565:
    and edx, 3
L62c568:
    add eax, edx
L62c56a:
    mov edx, dword ptr [ebp - 048h]
L62c56d:
    sar eax, 2
L62c570:
    imul eax, dword ptr [esi + ecx*4 + 0118h]
L62c578:
    mov ecx, dword ptr [esi + ecx*4 + 018h]
L62c57c:
    mov esi, dword ptr [edi + 078h]
L62c57f:
    and edx, 3
L62c582:
    add eax, edx
L62c584:
    movss xmm0, dword ptr [ecx + eax*4]
L62c589:
    lea ecx, [ecx + eax*4]
L62c58c:
    dec dword ptr [ebp - 03ch]
L62c58f:
    mov eax, ebx
L62c591:
    cdq
L62c592:
    and edx, 3
L62c595:
    lea edi, [edx + eax*1]
L62c598:
    mov eax, dword ptr [ebp - 040h]
L62c59b:
    mov edx, dword ptr [eax + esi*4 + 0158h]
L62c5a2:
    mov eax, dword ptr [eax + esi*4 + 0f8h]
L62c5a9:
    sar edi, 2
L62c5ac:
    imul edx, edi
L62c5af:
    and ebx, 3
L62c5b2:
    add edx, ebx
L62c5b4:
    movss dword ptr [ebp - 05ch], xmm0
L62c5b9:
    movss xmm1, dword ptr [ecx + 010h]
L62c5be:
    lea eax, [eax + edx*4]
L62c5c1:
    movss dword ptr [ebp - 058h], xmm1
L62c5c6:
    movss xmm2, dword ptr [ecx + 020h]
L62c5cb:
    mov dword ptr [ebp - 04ch], eax
L62c5ce:
    movss dword ptr [ebp - 054h], xmm2
L62c5d3:
    cmp esi, 2
L62c5d6:
    jne near ptr L62c694
L62c5dc:
    cmp byte ptr [ebp - 035h], 0
L62c5e0:
    movss xmm5, dword ptr [ebp - 064h]
L62c5e5:
    mulss xmm0, xmm5
L62c5e9:
    mulss xmm1, xmm5
L62c5ed:
    mulss xmm2, xmm5
L62c5f1:
    movaps xmm3, xmm0
L62c5f4:
    movaps xmm4, xmm1
L62c5f7:
    movaps xmm5, xmm2
L62c5fa:
    movss dword ptr [ebp - 088h], xmm3
L62c602:
    movss dword ptr [ebp - 084h], xmm4
L62c60a:
    movss dword ptr [ebp - 080h], xmm5
L62c60f:
    je short L62c64f
L62c611:
    lea ecx, [ebp - 07ch]
L62c614:
    push ecx
L62c615:
    lea edx, [ebp - 034h]
L62c618:
    push edx
L62c619:
    lea eax, [ebp - 088h]
L62c61f:
    push eax
L62c620:
    call vector_transform
L62c625:
    movss xmm3, dword ptr [ebp - 07ch]
L62c62a:
    movss xmm4, dword ptr [ebp - 078h]
L62c62f:
    movss xmm5, dword ptr [ebp - 074h]
L62c634:
    mov eax, dword ptr [ebp - 04ch]
L62c637:
    add esp, 0ch
L62c63a:
    movss dword ptr [ebp - 088h], xmm3
L62c642:
    movss dword ptr [ebp - 084h], xmm4
L62c64a:
    movss dword ptr [ebp - 080h], xmm5
L62c64f:
    mov edx, dword ptr [ebp - 040h]
L62c652:
    mov ecx, dword ptr [edx + 0158h]
L62c658:
    mov esi, dword ptr [edx + 0f8h]
L62c65e:
    imul ecx, edi
L62c661:
    add ecx, ebx
L62c663:
    movss xmm0, dword ptr [esi + ecx*4]
L62c668:
    movss xmm1, dword ptr [esi + ecx*4 + 010h]
L62c66e:
    movss xmm2, dword ptr [esi + ecx*4 + 020h]
L62c674:
    lea ecx, [esi + ecx*4]
L62c677:
    subss xmm0, xmm3
L62c67b:
    subss xmm1, xmm4
L62c67f:
    subss xmm2, xmm5
L62c683:
    movss dword ptr [ebp - 05ch], xmm0
L62c688:
    movss dword ptr [ebp - 058h], xmm1
L62c68d:
    movss dword ptr [ebp - 054h], xmm2
L62c692:
    jmp short L62c6d2
L62c694:
    cmp byte ptr [ebp - 035h], 0
L62c698:
    je short L62c6cf
L62c69a:
    lea edx, [ebp - 07ch]
L62c69d:
    push edx
L62c69e:
    lea eax, [ebp - 034h]
L62c6a1:
    push eax
L62c6a2:
    lea ecx, [ebp - 05ch]
L62c6a5:
    push ecx
L62c6a6:
    call vector_transform
L62c6ab:
    movss xmm1, dword ptr [ebp - 078h]
L62c6b0:
    movss xmm0, dword ptr [ebp - 07ch]
L62c6b5:
    mov eax, dword ptr [ebp - 04ch]
L62c6b8:
    movss dword ptr [ebp - 058h], xmm1
L62c6bd:
    movss xmm1, dword ptr [ebp - 074h]
L62c6c2:
    add esp, 0ch
L62c6c5:
    movss dword ptr [ebp - 05ch], xmm0
L62c6ca:
    movss dword ptr [ebp - 054h], xmm1
L62c6cf:
    mov edx, dword ptr [ebp - 040h]
L62c6d2:
    movss dword ptr [eax], xmm0
L62c6d6:
    movss xmm0, dword ptr [ebp - 058h]
L62c6db:
    movss dword ptr [eax + 010h], xmm0
L62c6e0:
    movss xmm0, dword ptr [ebp - 054h]
L62c6e5:
    movss dword ptr [eax + 020h], xmm0
L62c6ea:
    mov eax, dword ptr [ebp - 060h]
L62c6ed:
    cmp dword ptr [eax + 078h], 0
L62c6f1:
    jne short L62c724
L62c6f3:
    mov ecx, dword ptr [edx + 0160h]
L62c6f9:
    mov edx, dword ptr [edx + 0100h]
L62c6ff:
    imul ecx, edi
L62c702:
    movss xmm0, dword ptr [ebp - 05ch]
L62c707:
    add ecx, ebx
L62c709:
    lea eax, [edx + ecx*4]
L62c70c:
    movss dword ptr [eax], xmm0
L62c710:
    movss xmm0, dword ptr [ebp - 058h]
L62c715:
    movss dword ptr [eax + 010h], xmm0
L62c71a:
    movss xmm0, dword ptr [ebp - 054h]
L62c71f:
    movss dword ptr [eax + 020h], xmm0
L62c724:
    mov esi, dword ptr [ebp - 050h]
L62c727:
    mov edi, dword ptr [ebp - 060h]
L62c72a:
    mov eax, 1
L62c72f:
    add dword ptr [ebp - 044h], eax
L62c732:
    add dword ptr [ebp - 048h], eax
L62c735:
    cmp dword ptr [ebp - 03ch], 0
L62c739:
    mov ebx, dword ptr [ebp - 044h]
L62c73c:
    jne near ptr L62c551
L62c742:
    jmp short L62c78f
L62c744:
    mov ecx, dword ptr [ebp - 03ch]
L62c747:
    mov eax, dword ptr [edi + 074h]
L62c74a:
    mov eax, dword ptr [esi + eax*4 + 032ch]
L62c751:
    add ecx, ecx
L62c753:
    add ecx, ecx
L62c755:
    push ecx
L62c756:
    mov ecx, dword ptr [esi + 0328h]
L62c75c:
    mov ecx, dword ptr [ecx + eax*4 + 0118h]
L62c763:
    imul ecx, edx
L62c766:
    mov edx, ecx
L62c768:
    mov ecx, dword ptr [esi + 0328h]
L62c76e:
    add edx, dword ptr [ecx + eax*4 + 018h]
L62c772:
    mov ecx, dword ptr [ebp - 040h]
L62c775:
    push edx
L62c776:
    mov edx, dword ptr [edi + 078h]
L62c779:
    push ebx
L62c77a:
    push edx
L62c77b:
    call get_float_attribute_write
L62c780:
    push eax
L62c781:
    call memcpy_runtime
L62c786:
    add esp, 0ch
L62c789:
    add ebx, dword ptr [ebp - 03ch]
L62c78c:
    mov dword ptr [ebp - 044h], ebx
L62c78f:
    mov eax, dword ptr [ebp - 06ch]
L62c792:
    xor edx, edx
L62c794:
    cmp ebx, eax
L62c796:
    jb near ptr L62c4b0
L62c79c:
    mov eax, dword ptr [ebp - 070h]
L62c79f:
    mov ecx, dword ptr [ebp + 010h]
L62c7a2:
    add dword ptr [eax], ecx
L62c7a4:
    pop esi
L62c7a5:
    pop edi
L62c7a6:
    pop ebx
L62c7a7:
    mov ecx, dword ptr [ebp - 4]
L62c7aa:
    xor ecx, ebp
L62c7ac:
    call check_cookie
L62c7b1:
    mov esp, ebp
L62c7b3:
    pop ebp
L62c7b4:
    ret 014h
L62c7b7:
    cmp dword ptr [missing_snapshot_warning_count], 0ah
L62c7be:
    jge short L62c7d4
L62c7c0:
    inc dword ptr [missing_snapshot_warning_count]
L62c7c6:
    push OFFSET missing_snapshot_warning
L62c7cb:
    call dword ptr [__imp__Warning]
L62c7d1:
    add esp, 4
L62c7d4:
    pop esi
L62c7d5:
    mov ecx, dword ptr [ebp - 4]
L62c7d8:
    pop edi
L62c7d9:
    xor ecx, ebp
L62c7db:
    pop ebx
L62c7dc:
    call check_cookie
L62c7e1:
    mov esp, ebp
L62c7e3:
    pop ebp
L62c7e4:
    ret 014h
particle_snapshot_init ENDP
END




