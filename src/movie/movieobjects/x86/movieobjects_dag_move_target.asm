; Stock CDmeDag::MoveToTarget RVA 004c7be0
 .686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN find_film_clip:NEAR
EXTERN find_film_ref:NEAR
EXTERN find_operators:NEAR
EXTERN build_clip_list:NEAR
EXTERN transform_matrix:NEAR
EXTERN identity_matrix:NEAR
EXTERN compute_world:NEAR
EXTERN matrix_column:NEAR
EXTERN find_channel:NEAR
EXTERN channel_get_log:NEAR
EXTERN find_channels_clip:NEAR
EXTERN clip_stack_ctor:NEAR
EXTERN build_clip_stack:NEAR
EXTERN cast_vector_layer:NEAR
EXTERN disable_undo:NEAR
EXTERN vector_ctor:NEAR
EXTERN time_vector_ctor:NEAR
EXTERN play_channels:NEAR
EXTERN set_abs_position:NEAR
EXTERN transform_position:NEAR
EXTERN vector_insert:NEAR
EXTERN time_memory_grow:NEAR
EXTERN memmove:NEAR
EXTERN child_media_time:NEAR
EXTERN vector_set_key:NEAR
EXTERN child_time_selection:NEAR
EXTERN undo_guard_release:NEAR
EXTERN play_channels_local:NEAR
EXTERN vector_destructor:NEAR
EXTERN clip_handle_purge:NEAR
EXTERN clip_stack_vector_destructor:NEAR
EXTERN check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN camera_literal:DWORD
EXTERN data_model:DWORD
EXTERN position_literal:DWORD
EXTERN undo_literal:DWORD
EXTERN float_two:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC dag_move_to_target
dag_move_to_target PROC
L0000:
    push ebp
L0001:
    mov ebp, esp
L0003:
    sub esp, 01c8h
L0009:
    mov eax, dword ptr [security_cookie]
L000e:
    xor eax, ebp
L0010:
    mov dword ptr [ebp - 4], eax
L0013:
    mov eax, dword ptr [ebp + 0ch]
L0016:
    push ebx
L0017:
    push esi
L0018:
    mov esi, dword ptr [ebp + 8]
L001b:
    push edi
L001c:
    mov ebx, ecx
L001e:
    mov ecx, dword ptr [ebp + 010h]
L0021:
    xor edi, edi
L0023:
    mov dword ptr [ebp - 0130h], ebx
L0029:
    mov dword ptr [ebp - 0f0h], eax
L002f:
    mov dword ptr [ebp - 0ech], ecx
L0035:
    cmp esi, edi
L0037:
    je near ptr L06b3
L003d:
    cmp esi, ebx
L003f:
    je near ptr L06b3
L0045:
    push ebx
L0046:
    call find_film_clip
L004b:
    add esp, 4
L004e:
    mov dword ptr [ebp - 0100h], eax
L0054:
    cmp eax, edi
L0056:
    jne short L006f
L0058:
    push edi
L0059:
    push 1
L005b:
    push OFFSET camera_literal
L0060:
    push ebx
L0061:
    call find_film_ref
L0066:
    add esp, 010h
L0069:
    mov dword ptr [ebp - 0100h], eax
L006f:
    lea edx, [ebp - 015ch]
L0075:
    push edx
L0076:
    lea eax, [ebp - 012ch]
L007c:
    push eax
L007d:
    mov ecx, ebx
L007f:
    mov dword ptr [ebp - 012ch], edi
L0085:
    mov dword ptr [ebp - 0128h], edi
L008b:
    mov dword ptr [ebp - 0124h], edi
L0091:
    mov dword ptr [ebp - 0120h], edi
L0097:
    mov dword ptr [ebp - 011ch], edi
L009d:
    mov dword ptr [ebp - 015ch], edi
L00a3:
    mov dword ptr [ebp - 0158h], edi
L00a9:
    mov dword ptr [ebp - 0154h], edi
L00af:
    mov dword ptr [ebp - 0150h], edi
L00b5:
    mov dword ptr [ebp - 014ch], edi
L00bb:
    call find_operators
L00c0:
    mov ecx, dword ptr [ebp - 0100h]
L00c6:
    mov edx, dword ptr [ebp - 0ech]
L00cc:
    push ecx
L00cd:
    push edx
L00ce:
    lea eax, [ebp - 0184h]
L00d4:
    push eax
L00d5:
    lea ecx, [ebp - 0170h]
L00db:
    push ecx
L00dc:
    lea edx, [ebp - 012ch]
L00e2:
    push edx
L00e3:
    mov dword ptr [ebp - 0170h], edi
L00e9:
    mov dword ptr [ebp - 016ch], edi
L00ef:
    mov dword ptr [ebp - 0168h], edi
L00f5:
    mov dword ptr [ebp - 0164h], edi
L00fb:
    mov dword ptr [ebp - 0160h], edi
L0101:
    mov dword ptr [ebp - 0184h], edi
L0107:
    mov dword ptr [ebp - 0180h], edi
L010d:
    mov dword ptr [ebp - 017ch], edi
L0113:
    mov dword ptr [ebp - 0178h], edi
L0119:
    mov dword ptr [ebp - 0174h], edi
L011f:
    call build_clip_list
L0124:
    mov ecx, dword ptr [data_model]
L012a:
    mov eax, dword ptr [ecx]
L012c:
    mov edx, dword ptr [ebx + 06ch]
L012f:
    mov eax, dword ptr [eax + 048h]
L0132:
    add esp, 014h
L0135:
    push edx
L0136:
    call eax
L0138:
    cmp eax, edi
L013a:
    je short L0149
L013c:
    lea ecx, [ebp - 034h]
L013f:
    push ecx
L0140:
    mov ecx, eax
L0142:
    call transform_matrix
L0147:
    jmp short L0155
L0149:
    lea edx, [ebp - 034h]
L014c:
    push edx
L014d:
    call identity_matrix
L0152:
    add esp, 4
L0155:
    lea eax, [ebp - 064h]
L0158:
    push eax
L0159:
    lea ecx, [ebp - 034h]
L015c:
    push ecx
L015d:
    mov ecx, ebx
L015f:
    call compute_world
L0164:
    lea edx, [ebp - 01b4h]
L016a:
    push edx
L016b:
    lea eax, [ebp - 064h]
L016e:
    push 3
L0170:
    push eax
L0171:
    call matrix_column
L0176:
    mov ecx, dword ptr [data_model]
L017c:
    mov edx, dword ptr [ecx]
L017e:
    mov eax, dword ptr [esi + 06ch]
L0181:
    mov edx, dword ptr [edx + 048h]
L0184:
    add esp, 0ch
L0187:
    push eax
L0188:
    call edx
L018a:
    cmp eax, edi
L018c:
    je short L019b
L018e:
    lea ecx, [ebp - 034h]
L0191:
    push ecx
L0192:
    mov ecx, eax
L0194:
    call transform_matrix
L0199:
    jmp short L01a7
L019b:
    lea edx, [ebp - 034h]
L019e:
    push edx
L019f:
    call identity_matrix
L01a4:
    add esp, 4
L01a7:
    lea eax, [ebp - 064h]
L01aa:
    push eax
L01ab:
    lea ecx, [ebp - 034h]
L01ae:
    push ecx
L01af:
    mov ecx, esi
L01b1:
    call compute_world
L01b6:
    lea edx, [ebp - 019ch]
L01bc:
    push edx
L01bd:
    lea eax, [ebp - 064h]
L01c0:
    push 3
L01c2:
    push eax
L01c3:
    call matrix_column
L01c8:
    movss xmm0, dword ptr [ebp - 019ch]
L01d0:
    subss xmm0, dword ptr [ebp - 01b4h]
L01d8:
    mov ecx, dword ptr [data_model]
L01de:
    mov edx, dword ptr [ecx]
L01e0:
    mov eax, dword ptr [ebx + 06ch]
L01e3:
    mov edx, dword ptr [edx + 048h]
L01e6:
    movss dword ptr [ebp - 013ch], xmm0
L01ee:
    movss xmm0, dword ptr [ebp - 0198h]
L01f6:
    subss xmm0, dword ptr [ebp - 01b0h]
L01fe:
    movss dword ptr [ebp - 0138h], xmm0
L0206:
    movss xmm0, dword ptr [ebp - 0194h]
L020e:
    subss xmm0, dword ptr [ebp - 01ach]
L0216:
    add esp, 0ch
L0219:
    push eax
L021a:
    movss dword ptr [ebp - 0134h], xmm0
L0222:
    call edx
L0224:
    push edi
L0225:
    push edi
L0226:
    push edi
L0227:
    push OFFSET position_literal
L022c:
    push eax
L022d:
    mov dword ptr [ebp - 0f4h], eax
L0233:
    mov eax, dword ptr [ebp - 0100h]
L0239:
    push eax
L023a:
    call find_channel
L023f:
    mov esi, eax
L0241:
    add esp, 018h
L0244:
    mov dword ptr [ebp - 0e8h], esi
L024a:
    cmp esi, edi
L024c:
    je near ptr L0687
L0252:
    mov ecx, dword ptr [data_model]
L0258:
    mov edx, dword ptr [ecx]
L025a:
    mov eax, dword ptr [edx + 0108h]
L0260:
    push edi
L0261:
    push OFFSET undo_literal
L0266:
    push OFFSET undo_literal
L026b:
    call eax
L026d:
    mov ecx, esi
L026f:
    call channel_get_log
L0274:
    push edi
L0275:
    mov esi, eax
L0277:
    mov eax, dword ptr [ebp - 0e8h]
L027d:
    push edi
L027e:
    push ecx
L027f:
    add eax, 4
L0282:
    mov ecx, esp
L0284:
    push eax
L0285:
    mov dword ptr [ebp - 0f8h], esi
L028b:
    mov dword ptr [ecx], 0ffffffffh
L0291:
    call find_channels_clip
L0296:
    add esp, 010h
L0299:
    mov dword ptr [ebp - 0e8h], eax
L029f:
    cmp eax, edi
L02a1:
    je near ptr L0677
L02a7:
    cmp esi, edi
L02a9:
    je near ptr L0677
L02af:
    push 1
L02b1:
    lea ecx, [ebp - 034h]
L02b4:
    call clip_stack_ctor
L02b9:
    mov ecx, dword ptr [ebp - 0100h]
L02bf:
    mov edx, dword ptr [ebp - 0ech]
L02c5:
    push ecx
L02c6:
    mov ecx, dword ptr [ebp - 0e8h]
L02cc:
    push edx
L02cd:
    lea eax, [ebp - 034h]
L02d0:
    push eax
L02d1:
    call build_clip_stack
L02d6:
    mov edx, dword ptr [esi]
L02d8:
    mov eax, dword ptr [edx + 0d8h]
L02de:
    push edi
L02df:
    mov ecx, esi
L02e1:
    call eax
L02e3:
    push eax
L02e4:
    call cast_vector_layer
L02e9:
    mov dword ptr [ebp - 0ech], eax
L02ef:
    mov eax, dword ptr [ebp - 0f0h]
L02f5:
    mov esi, dword ptr [eax + 0ch]
L02f8:
    mov edi, dword ptr [eax]
L02fa:
    add esp, 4
L02fd:
    lea ecx, [ebp - 0104h]
L0303:
    mov dword ptr [ebp - 0e8h], esi
L0309:
    mov byte ptr [ebp - 0e1h], 0
L0310:
    call disable_undo
L0315:
    mov ecx, dword ptr [ebp - 0f0h]
L031b:
    movd xmm1, dword ptr [ecx + 018h]
L0320:
    xorps xmm0, xmm0
L0323:
    sub esi, edi
L0325:
    cvtsi2sd xmm0, esi
L0329:
    cvtdq2pd xmm1, xmm1
L032d:
    divsd xmm0, xmm1
L0331:
    cvtpd2ps xmm0, xmm0
L0335:
    addss xmm0, dword ptr [float_two]
L033d:
    cvttss2si esi, xmm0
L0341:
    push esi
L0342:
    push 0
L0344:
    lea ecx, [ebp - 01c8h]
L034a:
    call vector_ctor
L034f:
    push esi
L0350:
    push 0
L0352:
    lea ecx, [ebp - 0118h]
L0358:
    call time_vector_ctor
L035d:
    mov esi, dword ptr [ebp - 010ch]
L0363:
    jmp short L0376
L0365:
    jmp short L0370
L0367:
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; long-form nop
L036e:
    mov edi, edi
L0370:
    mov ebx, dword ptr [ebp - 0130h]
L0376:
    mov eax, dword ptr [ebp - 0e8h]
L037c:
    cmp edi, eax
L037e:
    jl short L0389
L0380:
    mov edi, eax
L0382:
    mov byte ptr [ebp - 0e1h], 1
L0389:
    push 1
L038b:
    lea edx, [ebp - 0170h]
L0391:
    push edx
L0392:
    lea eax, [ebp - 015ch]
L0398:
    push eax
L0399:
    lea ecx, [ebp - 012ch]
L039f:
    push ecx
L03a0:
    push edi
L03a1:
    call play_channels
L03a6:
    mov ecx, dword ptr [data_model]
L03ac:
    mov edx, dword ptr [ecx]
L03ae:
    mov eax, dword ptr [ebx + 06ch]
L03b1:
    mov edx, dword ptr [edx + 048h]
L03b4:
    add esp, 014h
L03b7:
    push eax
L03b8:
    call edx
L03ba:
    test eax, eax
L03bc:
    je short L03cb
L03be:
    lea ecx, [ebp - 064h]
L03c1:
    push ecx
L03c2:
    mov ecx, eax
L03c4:
    call transform_matrix
L03c9:
    jmp short L03d7
L03cb:
    lea edx, [ebp - 064h]
L03ce:
    push edx
L03cf:
    call identity_matrix
L03d4:
    add esp, 4
L03d7:
    lea eax, [ebp - 094h]
L03dd:
    push eax
L03de:
    lea ecx, [ebp - 064h]
L03e1:
    push ecx
L03e2:
    mov ecx, ebx
L03e4:
    call compute_world
L03e9:
    lea edx, [ebp - 0190h]
L03ef:
    push edx
L03f0:
    lea eax, [ebp - 094h]
L03f6:
    push 3
L03f8:
    push eax
L03f9:
    call matrix_column
L03fe:
    movss xmm0, dword ptr [ebp - 0190h]
L0406:
    addss xmm0, dword ptr [ebp - 013ch]
L040e:
    movss dword ptr [ebp - 01a8h], xmm0
L0416:
    movss xmm0, dword ptr [ebp - 018ch]
L041e:
    addss xmm0, dword ptr [ebp - 0138h]
L0426:
    add esp, 0ch
L0429:
    movss dword ptr [ebp - 01a4h], xmm0
L0431:
    movss xmm0, dword ptr [ebp - 0188h]
L0439:
    addss xmm0, dword ptr [ebp - 0134h]
L0441:
    lea ecx, [ebp - 01a8h]
L0447:
    push ecx
L0448:
    mov ecx, ebx
L044a:
    movss dword ptr [ebp - 01a0h], xmm0
L0452:
    call set_abs_position
L0457:
    mov ecx, dword ptr [ebp - 0f4h]
L045d:
    call transform_position
L0462:
    movq xmm0, qword ptr [eax]
L0466:
    mov edx, dword ptr [eax + 8]
L0469:
    mov ecx, dword ptr [ebp - 01bch]
L046f:
    lea eax, [ebp - 0148h]
L0475:
    push eax
L0476:
    push ecx
L0477:
    lea ecx, [ebp - 01c8h]
L047d:
    movq qword ptr [ebp - 0148h], xmm0
L0485:
    mov dword ptr [ebp - 0140h], edx
L048b:
    call vector_insert
L0490:
    mov eax, dword ptr [ebp - 0114h]
L0496:
    lea edx, [esi + 1]
L0499:
    mov ebx, esi
L049b:
    cmp edx, eax
L049d:
    jle short L04b4
L049f:
    sub esi, eax
L04a1:
    inc esi
L04a2:
    push esi
L04a3:
    lea ecx, [ebp - 0118h]
L04a9:
    call time_memory_grow
L04ae:
    mov esi, dword ptr [ebp - 010ch]
L04b4:
    mov ecx, dword ptr [ebp - 0118h]
L04ba:
    inc esi
L04bb:
    mov eax, esi
L04bd:
    sub eax, ebx
L04bf:
    dec eax
L04c0:
    mov dword ptr [ebp - 010ch], esi
L04c6:
    mov dword ptr [ebp - 0108h], ecx
L04cc:
    test eax, eax
L04ce:
    jle short L04eb
L04d0:
    add eax, eax
L04d2:
    add eax, eax
L04d4:
    lea ecx, [ecx + ebx*4]
L04d7:
    push eax
L04d8:
    push ecx
L04d9:
    add ecx, 4
L04dc:
    push ecx
L04dd:
    call memmove
L04e2:
    mov ecx, dword ptr [ebp - 0118h]
L04e8:
    add esp, 0ch
L04eb:
    lea ebx, [ecx + ebx*4]
L04ee:
    test ebx, ebx
L04f0:
    je short L04f4
L04f2:
    mov dword ptr [ebx], edi
L04f4:
    mov ecx, dword ptr [ebp - 0f0h]
L04fa:
    add edi, dword ptr [ecx + 018h]
L04fd:
    cmp byte ptr [ebp - 0e1h], 0
L0504:
    je near ptr L0370
L050a:
    test esi, esi
L050c:
    jle short L0573
L050e:
    mov edi, dword ptr [ebp - 01c8h]
L0514:
    mov ebx, dword ptr [ebp - 0118h]
L051a:
    db 08dh, 09bh, 0, 0, 0, 0 ; long-form nop
L0520:
    mov edx, dword ptr [ebx]
L0522:
    push 1
L0524:
    push edx
L0525:
    lea eax, [ebp - 0f4h]
L052b:
    push eax
L052c:
    lea ecx, [ebp - 034h]
L052f:
    call child_media_time
L0534:
    mov ecx, dword ptr [ebp - 0ech]
L053a:
    test ecx, ecx
L053c:
    je short L056a
L053e:
    movq xmm0, qword ptr [edi]
L0542:
    push 0
L0544:
    movq qword ptr [ebp - 0148h], xmm0
L054c:
    mov edx, dword ptr [edi + 8]
L054f:
    push 0
L0551:
    lea eax, [ebp - 0148h]
L0557:
    mov dword ptr [ebp - 0140h], edx
L055d:
    mov edx, dword ptr [ebp - 0f4h]
L0563:
    push eax
L0564:
    push edx
L0565:
    call vector_set_key
L056a:
    add ebx, 4
L056d:
    add edi, 0ch
L0570:
    dec esi
L0571:
    jne short L0520
L0573:
    mov ebx, dword ptr [ebp - 0f0h]
L0579:
    mov ecx, 013h
L057e:
    mov esi, ebx
L0580:
    lea edi, [ebp - 0e0h]
L0586:
    push 1
L0588:
    lea eax, [ebp - 0e0h]
L058e:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L0590:
    push eax
L0591:
    lea ecx, [ebp - 034h]
L0594:
    call child_time_selection
L0599:
    mov esi, dword ptr [ebp - 0f8h]
L059f:
    mov edx, dword ptr [esi]
L05a1:
    mov edx, dword ptr [edx + 064h]
L05a4:
    push 0
L05a6:
    lea eax, [ebp - 0e0h]
L05ac:
    push eax
L05ad:
    mov ecx, esi
L05af:
    call edx
L05b1:
    mov ecx, dword ptr [data_model]
L05b7:
    mov eax, dword ptr [ecx]
L05b9:
    mov edx, dword ptr [eax + 0f4h]
L05bf:
    mov word ptr [ebp - 0f7h], 0
L05c8:
    mov dword ptr [ebp - 0fch], 0
L05d2:
    call edx
L05d4:
    mov ecx, dword ptr [data_model]
L05da:
    mov byte ptr [ebp - 0f8h], al
L05e0:
    mov eax, dword ptr [ecx]
L05e2:
    mov edx, dword ptr [eax + 0f0h]
L05e8:
    push 1
L05ea:
    call edx
L05ec:
    mov eax, dword ptr [esi]
L05ee:
    movss xmm0, dword ptr [ebx + 020h]
L05f3:
    mov edx, dword ptr [eax + 0e4h]
L05f9:
    push 0
L05fb:
    push 0
L05fd:
    push ecx
L05fe:
    mov ecx, esi
L0600:
    movss dword ptr [esp], xmm0
L0605:
    call edx
L0607:
    lea ecx, [ebp - 0fch]
L060d:
    call undo_guard_release
L0612:
    push 1
L0614:
    lea eax, [ebp - 015ch]
L061a:
    push eax
L061b:
    lea ecx, [ebp - 012ch]
L0621:
    push ecx
L0622:
    lea edx, [ebp - 0184h]
L0628:
    push edx
L0629:
    call play_channels_local
L062e:
    add esp, 010h
L0631:
    lea ecx, [ebp - 0118h]
L0637:
    call vector_destructor
L063c:
    lea ecx, [ebp - 01c8h]
L0642:
    call vector_destructor
L0647:
    lea ecx, [ebp - 0104h]
L064d:
    call undo_guard_release
L0652:
    lea ecx, [ebp - 034h]
L0655:
    call clip_handle_purge
L065a:
    cmp dword ptr [ebp - 02ch], 0
L065e:
    jl short L0677
L0660:
    mov eax, dword ptr [ebp - 034h]
L0663:
    test eax, eax
L0665:
    je short L0677
L0667:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L066d:
    mov ecx, dword ptr [ecx]
L066f:
    mov edx, dword ptr [ecx]
L0671:
    push eax
L0672:
    mov eax, dword ptr [edx + 014h]
L0675:
    call eax
L0677:
    mov ecx, dword ptr [data_model]
L067d:
    mov edx, dword ptr [ecx]
L067f:
    mov eax, dword ptr [edx + 010ch]
L0685:
    call eax
L0687:
    lea ecx, [ebp - 0184h]
L068d:
    call vector_destructor
L0692:
    lea ecx, [ebp - 0170h]
L0698:
    call clip_stack_vector_destructor
L069d:
    lea ecx, [ebp - 015ch]
L06a3:
    call vector_destructor
L06a8:
    lea ecx, [ebp - 012ch]
L06ae:
    call vector_destructor
L06b3:
    mov ecx, dword ptr [ebp - 4]
L06b6:
    pop edi
L06b7:
    pop esi
L06b8:
    xor ecx, ebp
L06ba:
    pop ebx
L06bb:
    call check_cookie
L06c0:
    mov esp, ebp
L06c2:
    pop ebp
L06c3:
    ret 0ch
dag_move_to_target ENDP
END


