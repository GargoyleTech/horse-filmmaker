; CDmAnimUtils::CompileKeyTimeList; typed relocations are resolved in the verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN undo_release:PROC
EXTERN find_channels_clip:PROC
EXTERN clip_stack_purge:PROC
EXTERN time_vector_grow:PROC
EXTERN tree_first:PROC
EXTERN tree_next:PROC
EXTERN tree_last:PROC
EXTERN tree_remove_all:PROC
EXTERN tree_destruct:PROC
EXTERN tree_insert_unique:PROC
EXTERN clip_from_child_time:PROC
EXTERN stack_from_child_time:PROC
EXTERN build_clip_stack:PROC
EXTERN channel_get_log:PROC
EXTERN log_key_count:PROC
EXTERN memory_move:PROC
EXTERN time_less:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN data_model:DWORD
EXTERN channel_class_type:DWORD

.code
PUBLIC ?CompileKeyTimeList@CDmAnimUtils@@CAXABV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@AAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@PBVDmeLog_TimeSelection_t@@VDmeTime_t@@PAVCDmeClip@@4@Z
?CompileKeyTimeList@CDmAnimUtils@@CAXABV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@AAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@PBVDmeLog_TimeSelection_t@@VDmeTime_t@@PAVCDmeClip@@4@Z PROC
L3f9350:
    push ebp
L3f9351:
    mov ebp, esp
L3f9353:
    sub esp, 07ch
L3f9356:
    mov ecx, dword ptr [data_model]
L3f935c:
    mov eax, dword ptr [ecx]
L3f935e:
    mov edx, dword ptr [eax + 0f4h]
L3f9364:
    push ebx
L3f9365:
    push esi
L3f9366:
    xor esi, esi
L3f9368:
    push edi
L3f9369:
    mov word ptr [ebp - 023h], si
L3f936d:
    mov dword ptr [ebp - 028h], esi
L3f9370:
    call edx
L3f9372:
    mov ecx, dword ptr [data_model]
L3f9378:
    mov byte ptr [ebp - 024h], al
L3f937b:
    mov eax, dword ptr [ecx]
L3f937d:
    mov edx, dword ptr [eax + 0f0h]
L3f9383:
    push esi
L3f9384:
    call edx
L3f9386:
    mov edi, dword ptr [ebp + 010h]
L3f9389:
    or eax, 0ffffffffh
L3f938c:
    mov dword ptr [ebp - 04ch], OFFSET time_less
L3f9393:
    mov dword ptr [ebp - 048h], esi
L3f9396:
    mov dword ptr [ebp - 044h], esi
L3f9399:
    mov dword ptr [ebp - 040h], esi
L3f939c:
    mov dword ptr [ebp - 03ch], eax
L3f939f:
    mov dword ptr [ebp - 038h], esi
L3f93a2:
    mov dword ptr [ebp - 034h], eax
L3f93a5:
    mov dword ptr [ebp - 030h], eax
L3f93a8:
    mov dword ptr [ebp - 02ch], esi
L3f93ab:
    cmp edi, esi
L3f93ad:
    je SHORT L3f93ce
L3f93af:
    mov eax, dword ptr [ebp + 014h]
L3f93b2:
    cmp eax, 080000000h
L3f93b7:
    je SHORT L3f93ce
L3f93b9:
    cmp eax, dword ptr [edi]
L3f93bb:
    jle SHORT L3f93ce
L3f93bd:
    cmp eax, dword ptr [edi + 0ch]
L3f93c0:
    jge SHORT L3f93ce
L3f93c2:
    lea eax, [ebp + 014h]
L3f93c5:
    push eax
L3f93c6:
    lea ecx, [ebp - 04ch]
L3f93c9:
    call tree_insert_unique
L3f93ce:
    mov ecx, dword ptr [ebp + 8]
L3f93d1:
    mov eax, dword ptr [ecx + 0ch]
L3f93d4:
    mov dword ptr [ebp - 020h], eax
L3f93d7:
    mov dword ptr [ebp - 4], esi
L3f93da:
    cmp eax, esi
L3f93dc:
    jle NEAR PTR L3f95fe
L3f93e2:
    mov edx, dword ptr [ebp + 8]
L3f93e5:
    mov eax, dword ptr [edx]
L3f93e7:
    mov ecx, dword ptr [ebp - 4]
L3f93ea:
    mov esi, dword ptr [eax + ecx*4]
L3f93ed:
    test esi, esi
L3f93ef:
    je NEAR PTR L3f95ee
L3f93f5:
    add esi, 4
L3f93f8:
    je NEAR PTR L3f95ee
L3f93fe:
    mov edx, dword ptr [channel_class_type]
L3f9404:
    push ecx
L3f9405:
    mov eax, esp
L3f9407:
    mov dword ptr [eax], edx
L3f9409:
    mov eax, dword ptr [esi]
L3f940b:
    mov edx, dword ptr [eax + 010h]
L3f940e:
    mov ecx, esi
L3f9410:
    call edx
L3f9412:
    test al, al
L3f9414:
    je NEAR PTR L3f95ee
L3f941a:
    add esi, -4
L3f941d:
    je NEAR PTR L3f95ee
L3f9423:
    mov ecx, esi
L3f9425:
    call channel_get_log
L3f942a:
    mov ebx, eax
L3f942c:
    mov dword ptr [ebp - 018h], ebx
L3f942f:
    test ebx, ebx
L3f9431:
    je NEAR PTR L3f95ee
L3f9437:
    mov ecx, ebx
L3f9439:
    call log_key_count
L3f943e:
    mov dword ptr [ebp + 010h], eax
L3f9441:
    cmp eax, 2
L3f9444:
    jl NEAR PTR L3f95ee
L3f944a:
    push 0
L3f944c:
    push 0
L3f944e:
    push ecx
L3f944f:
    mov eax, esp
L3f9451:
    add esi, 4
L3f9454:
    push esi
L3f9455:
    mov dword ptr [eax], 0ffffffffh
L3f945b:
    call find_channels_clip
L3f9460:
    mov esi, eax
L3f9462:
    add esp, 010h
L3f9465:
    test esi, esi
L3f9467:
    je NEAR PTR L3f95a1
L3f946d:
    mov ecx, dword ptr [ebp + 01ch]
L3f9470:
    xor eax, eax
L3f9472:
    mov dword ptr [ebp - 07ch], eax
L3f9475:
    mov dword ptr [ebp - 078h], eax
L3f9478:
    mov dword ptr [ebp - 074h], eax
L3f947b:
    mov dword ptr [ebp - 070h], eax
L3f947e:
    mov dword ptr [ebp - 06ch], eax
L3f9481:
    mov eax, 080000000h
L3f9486:
    mov dword ptr [ebp - 068h], eax
L3f9489:
    mov dword ptr [ebp - 064h], eax
L3f948c:
    mov dword ptr [ebp - 060h], eax
L3f948f:
    mov eax, dword ptr [ebp + 018h]
L3f9492:
    push eax
L3f9493:
    push ecx
L3f9494:
    lea edx, [ebp - 07ch]
L3f9497:
    push edx
L3f9498:
    mov ecx, esi
L3f949a:
    mov word ptr [ebp - 054h], 0100h
L3f94a0:
    call build_clip_stack
L3f94a5:
    test al, al
L3f94a7:
    je SHORT L3f9510
L3f94a9:
    xor esi, esi
L3f94ab:
    cmp dword ptr [ebp + 010h], esi
L3f94ae:
    jle NEAR PTR L3f957a
L3f94b4:
    mov eax, dword ptr [ebx]
L3f94b6:
    mov edx, dword ptr [eax + 0ach]
L3f94bc:
    push esi
L3f94bd:
    lea ecx, [ebp - 014h]
L3f94c0:
    push ecx
L3f94c1:
    mov ecx, ebx
L3f94c3:
    call edx
L3f94c5:
    mov eax, dword ptr [ebp - 014h]
L3f94c8:
    lea ecx, [eax + 07ffffffeh]
L3f94ce:
    cmp ecx, -4
L3f94d1:
    ja SHORT L3f9508
L3f94d3:
    push 0
L3f94d5:
    push eax
L3f94d6:
    lea edx, [ebp - 8]
L3f94d9:
    push edx
L3f94da:
    lea ecx, [ebp - 07ch]
L3f94dd:
    call stack_from_child_time
L3f94e2:
    mov eax, dword ptr [ebp - 8]
L3f94e5:
    test edi, edi
L3f94e7:
    je SHORT L3f94f2
L3f94e9:
    cmp eax, dword ptr [edi]
L3f94eb:
    jl SHORT L3f9508
L3f94ed:
    cmp eax, dword ptr [edi + 0ch]
L3f94f0:
    jg SHORT L3f9508
L3f94f2:
    add eax, 07ffffffeh
L3f94f7:
    cmp eax, -4
L3f94fa:
    ja SHORT L3f9508
L3f94fc:
    lea eax, [ebp - 8]
L3f94ff:
    push eax
L3f9500:
    lea ecx, [ebp - 04ch]
L3f9503:
    call tree_insert_unique
L3f9508:
    inc esi
L3f9509:
    cmp esi, dword ptr [ebp + 010h]
L3f950c:
    jl SHORT L3f94b4
L3f950e:
    jmp SHORT L3f957a
L3f9510:
    xor ebx, ebx
L3f9512:
    cmp dword ptr [ebp + 010h], ebx
L3f9515:
    jle SHORT L3f957a
L3f9517:
    jmp SHORT L3f9520
L3f9519:
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; alignment nop
L3f9520:
    mov ecx, dword ptr [ebp - 018h]
L3f9523:
    mov edx, dword ptr [ecx]
L3f9525:
    mov edx, dword ptr [edx + 0ach]
L3f952b:
    push ebx
L3f952c:
    lea eax, [ebp - 01ch]
L3f952f:
    push eax
L3f9530:
    call edx
L3f9532:
    mov eax, dword ptr [ebp - 01ch]
L3f9535:
    lea ecx, [eax + 07ffffffeh]
L3f953b:
    cmp ecx, -4
L3f953e:
    ja SHORT L3f9574
L3f9540:
    push 0
L3f9542:
    push eax
L3f9543:
    lea edx, [ebp - 0ch]
L3f9546:
    push edx
L3f9547:
    mov ecx, esi
L3f9549:
    call clip_from_child_time
L3f954e:
    mov eax, dword ptr [ebp - 0ch]
L3f9551:
    test edi, edi
L3f9553:
    je SHORT L3f955e
L3f9555:
    cmp eax, dword ptr [edi]
L3f9557:
    jl SHORT L3f9574
L3f9559:
    cmp eax, dword ptr [edi + 0ch]
L3f955c:
    jg SHORT L3f9574
L3f955e:
    add eax, 07ffffffeh
L3f9563:
    cmp eax, -4
L3f9566:
    ja SHORT L3f9574
L3f9568:
    lea eax, [ebp - 0ch]
L3f956b:
    push eax
L3f956c:
    lea ecx, [ebp - 04ch]
L3f956f:
    call tree_insert_unique
L3f9574:
    inc ebx
L3f9575:
    cmp ebx, dword ptr [ebp + 010h]
L3f9578:
    jl SHORT L3f9520
L3f957a:
    lea ecx, [ebp - 07ch]
L3f957d:
    call clip_stack_purge
L3f9582:
    cmp dword ptr [ebp - 074h], 0
L3f9586:
    jl SHORT L3f95ee
L3f9588:
    mov eax, dword ptr [ebp - 07ch]
L3f958b:
    test eax, eax
L3f958d:
    je SHORT L3f95ee
L3f958f:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L3f9595:
    mov ecx, dword ptr [ecx]
L3f9597:
    mov edx, dword ptr [ecx]
L3f9599:
    push eax
L3f959a:
    mov eax, dword ptr [edx + 014h]
L3f959d:
    call eax
L3f959f:
    jmp SHORT L3f95ee
L3f95a1:
    xor esi, esi
L3f95a3:
    cmp dword ptr [ebp + 010h], esi
L3f95a6:
    jle SHORT L3f95ee
L3f95a8:
    jmp SHORT L3f95b0
L3f95aa:
    db 08dh, 09bh, 0, 0, 0, 0 ; alignment nop
L3f95b0:
    mov edx, dword ptr [ebx]
L3f95b2:
    mov edx, dword ptr [edx + 0ach]
L3f95b8:
    push esi
L3f95b9:
    lea eax, [ebp - 010h]
L3f95bc:
    push eax
L3f95bd:
    mov ecx, ebx
L3f95bf:
    call edx
L3f95c1:
    mov eax, dword ptr [ebp - 010h]
L3f95c4:
    lea ecx, [eax + 07ffffffeh]
L3f95ca:
    cmp ecx, -4
L3f95cd:
    ja SHORT L3f95e8
L3f95cf:
    test edi, edi
L3f95d1:
    je SHORT L3f95dc
L3f95d3:
    cmp eax, dword ptr [edi]
L3f95d5:
    jl SHORT L3f95e8
L3f95d7:
    cmp eax, dword ptr [edi + 0ch]
L3f95da:
    jg SHORT L3f95e8
L3f95dc:
    lea edx, [ebp - 010h]
L3f95df:
    push edx
L3f95e0:
    lea ecx, [ebp - 04ch]
L3f95e3:
    call tree_insert_unique
L3f95e8:
    inc esi
L3f95e9:
    cmp esi, dword ptr [ebp + 010h]
L3f95ec:
    jl SHORT L3f95b0
L3f95ee:
    mov eax, dword ptr [ebp - 4]
L3f95f1:
    inc eax
L3f95f2:
    mov dword ptr [ebp - 4], eax
L3f95f5:
    cmp eax, dword ptr [ebp - 020h]
L3f95f8:
    jl NEAR PTR L3f93e2
L3f95fe:
    cmp dword ptr [ebp - 038h], 0
L3f9602:
    mov esi, dword ptr [ebp + 0ch]
L3f9605:
    mov dword ptr [esi + 0ch], 0
L3f960c:
    jne NEAR PTR L3f973c
L3f9612:
    test edi, edi
L3f9614:
    je NEAR PTR L3f96e3
L3f961a:
    cmp byte ptr [edi + 044h], 0
L3f961e:
    mov eax, dword ptr [edi + 0ch]
L3f9621:
    mov ebx, dword ptr [edi]
L3f9623:
    mov dword ptr [ebp + 8], eax
L3f9626:
    jne SHORT L3f966c
L3f9628:
    mov eax, dword ptr [esi + 4]
L3f962b:
    cmp eax, 1
L3f962e:
    jge SHORT L3f963f
L3f9630:
    mov ecx, 1
L3f9635:
    sub ecx, eax
L3f9637:
    push ecx
L3f9638:
    mov ecx, esi
L3f963a:
    call time_vector_grow
L3f963f:
    inc dword ptr [esi + 0ch]
L3f9642:
    mov ecx, dword ptr [esi + 0ch]
L3f9645:
    mov eax, dword ptr [esi]
L3f9647:
    dec ecx
L3f9648:
    mov dword ptr [esi + 010h], eax
L3f964b:
    test ecx, ecx
L3f964d:
    jle SHORT L3f9664
L3f964f:
    lea edx, [ecx*4]
L3f9656:
    push edx
L3f9657:
    push eax
L3f9658:
    add eax, 4
L3f965b:
    push eax
L3f965c:
    call memory_move
L3f9661:
    add esp, 0ch
L3f9664:
    mov eax, dword ptr [esi]
L3f9666:
    test eax, eax
L3f9668:
    je SHORT L3f966c
L3f966a:
    mov dword ptr [eax], ebx
L3f966c:
    cmp byte ptr [edi + 045h], 0
L3f9670:
    jne SHORT L3f96c6
L3f9672:
    cmp ebx, dword ptr [ebp + 8]
L3f9675:
    je SHORT L3f96c6
L3f9677:
    mov edi, dword ptr [esi + 0ch]
L3f967a:
    mov eax, dword ptr [esi + 4]
L3f967d:
    lea ecx, [edi + 1]
L3f9680:
    cmp ecx, eax
L3f9682:
    jle SHORT L3f9691
L3f9684:
    mov edx, edi
L3f9686:
    sub edx, eax
L3f9688:
    inc edx
L3f9689:
    push edx
L3f968a:
    mov ecx, esi
L3f968c:
    call time_vector_grow
L3f9691:
    inc dword ptr [esi + 0ch]
L3f9694:
    mov eax, dword ptr [esi + 0ch]
L3f9697:
    mov ecx, dword ptr [esi]
L3f9699:
    sub eax, edi
L3f969b:
    dec eax
L3f969c:
    mov dword ptr [esi + 010h], ecx
L3f969f:
    test eax, eax
L3f96a1:
    jle SHORT L3f96b8
L3f96a3:
    add eax, eax
L3f96a5:
    add eax, eax
L3f96a7:
    lea ecx, [ecx + edi*4]
L3f96aa:
    push eax
L3f96ab:
    push ecx
L3f96ac:
    add ecx, 4
L3f96af:
    push ecx
L3f96b0:
    call memory_move
L3f96b5:
    add esp, 0ch
L3f96b8:
    mov ecx, dword ptr [esi]
L3f96ba:
    lea edi, [ecx + edi*4]
L3f96bd:
    test edi, edi
L3f96bf:
    je SHORT L3f96c6
L3f96c1:
    mov edx, dword ptr [ebp + 8]
L3f96c4:
    mov dword ptr [edi], edx
L3f96c6:
    cmp dword ptr [esi + 0ch], 0
L3f96ca:
    jle SHORT L3f96e3
L3f96cc:
    lea ecx, [ebp - 04ch]
L3f96cf:
    call tree_destruct
L3f96d4:
    lea ecx, [ebp - 028h]
L3f96d7:
    call undo_release
L3f96dc:
    pop edi
L3f96dd:
    pop esi
L3f96de:
    pop ebx
L3f96df:
    mov esp, ebp
L3f96e1:
    pop ebp
L3f96e2:
    ret
L3f96e3:
    mov edi, dword ptr [esi + 0ch]
L3f96e6:
    mov eax, dword ptr [esi + 4]
L3f96e9:
    lea ecx, [edi + 1]
L3f96ec:
    cmp ecx, eax
L3f96ee:
    jle SHORT L3f96fd
L3f96f0:
    mov edx, edi
L3f96f2:
    sub edx, eax
L3f96f4:
    inc edx
L3f96f5:
    push edx
L3f96f6:
    mov ecx, esi
L3f96f8:
    call time_vector_grow
L3f96fd:
    inc dword ptr [esi + 0ch]
L3f9700:
    mov eax, dword ptr [esi + 0ch]
L3f9703:
    mov ecx, dword ptr [esi]
L3f9705:
    sub eax, edi
L3f9707:
    dec eax
L3f9708:
    mov dword ptr [esi + 010h], ecx
L3f970b:
    test eax, eax
L3f970d:
    jle SHORT L3f9724
L3f970f:
    add eax, eax
L3f9711:
    add eax, eax
L3f9713:
    lea ecx, [ecx + edi*4]
L3f9716:
    push eax
L3f9717:
    push ecx
L3f9718:
    add ecx, 4
L3f971b:
    push ecx
L3f971c:
    call memory_move
L3f9721:
    add esp, 0ch
L3f9724:
    mov ecx, dword ptr [esi]
L3f9726:
    lea edi, [ecx + edi*4]
L3f9729:
    test edi, edi
L3f972b:
    je NEAR PTR L3f99e2
L3f9731:
    mov dword ptr [edi], 0
L3f9737:
    jmp NEAR PTR L3f99e2
L3f973c:
    lea ecx, [ebp - 04ch]
L3f973f:
    call tree_first
L3f9744:
    mov ecx, dword ptr [ebp - 048h]
L3f9747:
    lea eax, [eax + eax*4]
L3f974a:
    mov ebx, dword ptr [ecx + eax*4 + 010h]
L3f974e:
    lea ecx, [ebp - 04ch]
L3f9751:
    call tree_last
L3f9756:
    lea edx, [eax + eax*4]
L3f9759:
    mov eax, dword ptr [ebp - 048h]
L3f975c:
    mov eax, dword ptr [eax + edx*4 + 010h]
L3f9760:
    mov dword ptr [ebp + 010h], eax
L3f9763:
    mov dword ptr [ebp + 8], ebx
L3f9766:
    mov dword ptr [ebp - 8], eax
L3f9769:
    test edi, edi
L3f976b:
    je SHORT L3f9784
L3f976d:
    cmp byte ptr [edi + 044h], 0
L3f9771:
    jne SHORT L3f9778
L3f9773:
    mov ecx, dword ptr [edi]
L3f9775:
    mov dword ptr [ebp + 8], ecx
L3f9778:
    cmp byte ptr [edi + 045h], 0
L3f977c:
    jne SHORT L3f9784
L3f977e:
    mov edx, dword ptr [edi + 0ch]
L3f9781:
    mov dword ptr [ebp - 8], edx
L3f9784:
    mov ecx, 01f4h
L3f9789:
    mov dword ptr [ebp + 0ch], ecx
L3f978c:
    test edi, edi
L3f978e:
    je SHORT L3f97a7
L3f9790:
    add edi, 018h
L3f9793:
    cmp dword ptr [edi], 1
L3f9796:
    jg SHORT L3f97a2
L3f9798:
    mov dword ptr [ebp + 0ch], 1
L3f979f:
    lea edi, [ebp + 0ch]
L3f97a2:
    mov ecx, dword ptr [edi]
L3f97a4:
    mov dword ptr [ebp + 0ch], ecx
L3f97a7:
    test ebx, ebx
L3f97a9:
    jns SHORT L3f97b3
L3f97ab:
    lea eax, [ebx + 1]
L3f97ae:
    cdq
L3f97af:
    idiv ecx
L3f97b1:
    jmp SHORT L3f97b9
L3f97b3:
    mov eax, ebx
L3f97b5:
    cdq
L3f97b6:
    idiv ecx
L3f97b8:
    inc eax
L3f97b9:
    imul eax, ecx
L3f97bc:
    mov dword ptr [ebp - 010h], eax
L3f97bf:
    mov eax, dword ptr [ebp + 010h]
L3f97c2:
    sub eax, ebx
L3f97c4:
    cdq
L3f97c5:
    idiv ecx
L3f97c7:
    mov ecx, dword ptr [ebp - 038h]
L3f97ca:
    lea eax, [ecx*1 + eax + 8]
L3f97ce:
    cmp dword ptr [esi + 4], eax
L3f97d1:
    jge SHORT L3f9802
L3f97d3:
    cmp dword ptr [esi + 8], 0
L3f97d7:
    jl SHORT L3f9802
L3f97d9:
    mov edx, dword ptr [esi]
L3f97db:
    mov dword ptr [esi + 4], eax
L3f97de:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L3f97e4:
    mov ecx, dword ptr [ecx]
L3f97e6:
    add eax, eax
L3f97e8:
    add eax, eax
L3f97ea:
    push eax
L3f97eb:
    test edx, edx
L3f97ed:
    je SHORT L3f97f9
L3f97ef:
    mov edi, dword ptr [ecx]
L3f97f1:
    push edx
L3f97f2:
    mov edx, dword ptr [edi + 0ch]
L3f97f5:
    call edx
L3f97f7:
    jmp SHORT L3f9800
L3f97f9:
    mov edx, dword ptr [ecx]
L3f97fb:
    mov eax, dword ptr [edx + 4]
L3f97fe:
    call eax
L3f9800:
    mov dword ptr [esi], eax
L3f9802:
    mov ecx, dword ptr [esi]
L3f9804:
    mov edx, dword ptr [ebp + 010h]
L3f9807:
    mov dword ptr [esi + 010h], ecx
L3f980a:
    lea ecx, [ebp - 04ch]
L3f980d:
    mov dword ptr [ebp - 0ch], edx
L3f9810:
    call tree_first
L3f9815:
    mov dword ptr [ebp - 4], eax
L3f9818:
    cmp eax, -1
L3f981b:
    je SHORT L3f982a
L3f981d:
    mov ecx, dword ptr [ebp - 048h]
L3f9820:
    lea eax, [eax + eax*4]
L3f9823:
    mov edx, dword ptr [ecx + eax*4 + 010h]
L3f9827:
    mov dword ptr [ebp - 0ch], edx
L3f982a:
    cmp dword ptr [ebp + 8], ebx
L3f982d:
    je SHORT L3f987e
L3f982f:
    mov edi, dword ptr [esi + 0ch]
L3f9832:
    mov eax, dword ptr [esi + 4]
L3f9835:
    lea ecx, [edi + 1]
L3f9838:
    cmp ecx, eax
L3f983a:
    jle SHORT L3f9849
L3f983c:
    mov edx, edi
L3f983e:
    sub edx, eax
L3f9840:
    inc edx
L3f9841:
    push edx
L3f9842:
    mov ecx, esi
L3f9844:
    call time_vector_grow
L3f9849:
    inc dword ptr [esi + 0ch]
L3f984c:
    mov eax, dword ptr [esi + 0ch]
L3f984f:
    mov ecx, dword ptr [esi]
L3f9851:
    sub eax, edi
L3f9853:
    dec eax
L3f9854:
    mov dword ptr [esi + 010h], ecx
L3f9857:
    test eax, eax
L3f9859:
    jle SHORT L3f9870
L3f985b:
    add eax, eax
L3f985d:
    add eax, eax
L3f985f:
    lea ecx, [ecx + edi*4]
L3f9862:
    push eax
L3f9863:
    push ecx
L3f9864:
    add ecx, 4
L3f9867:
    push ecx
L3f9868:
    call memory_move
L3f986d:
    add esp, 0ch
L3f9870:
    mov ecx, dword ptr [esi]
L3f9872:
    lea edi, [ecx + edi*4]
L3f9875:
    test edi, edi
L3f9877:
    je SHORT L3f987e
L3f9879:
    mov edx, dword ptr [ebp + 8]
L3f987c:
    mov dword ptr [edi], edx
L3f987e:
    mov edx, dword ptr [ebp - 010h]
L3f9881:
    mov ebx, dword ptr [ebp - 0ch]
L3f9884:
    mov dword ptr [ebp + 8], edx
L3f9887:
    cmp edx, ebx
L3f9889:
    jge SHORT L3f98ec
L3f988b:
    jmp SHORT L3f9890
L3f988d:
    db 08dh, 049h, 0 ; alignment nop
L3f9890:
    mov edi, dword ptr [esi + 0ch]
L3f9893:
    mov eax, dword ptr [esi + 4]
L3f9896:
    lea ecx, [edi + 1]
L3f9899:
    cmp ecx, eax
L3f989b:
    jle SHORT L3f98ad
L3f989d:
    mov edx, edi
L3f989f:
    sub edx, eax
L3f98a1:
    inc edx
L3f98a2:
    push edx
L3f98a3:
    mov ecx, esi
L3f98a5:
    call time_vector_grow
L3f98aa:
    mov edx, dword ptr [ebp + 8]
L3f98ad:
    inc dword ptr [esi + 0ch]
L3f98b0:
    mov eax, dword ptr [esi + 0ch]
L3f98b3:
    mov ecx, dword ptr [esi]
L3f98b5:
    sub eax, edi
L3f98b7:
    dec eax
L3f98b8:
    mov dword ptr [esi + 010h], ecx
L3f98bb:
    test eax, eax
L3f98bd:
    jle SHORT L3f98d7
L3f98bf:
    add eax, eax
L3f98c1:
    add eax, eax
L3f98c3:
    lea ecx, [ecx + edi*4]
L3f98c6:
    push eax
L3f98c7:
    push ecx
L3f98c8:
    add ecx, 4
L3f98cb:
    push ecx
L3f98cc:
    call memory_move
L3f98d1:
    mov edx, dword ptr [ebp + 8]
L3f98d4:
    add esp, 0ch
L3f98d7:
    mov ecx, dword ptr [esi]
L3f98d9:
    lea eax, [ecx + edi*4]
L3f98dc:
    test eax, eax
L3f98de:
    je SHORT L3f98e2
L3f98e0:
    mov dword ptr [eax], edx
L3f98e2:
    add edx, dword ptr [ebp + 0ch]
L3f98e5:
    mov dword ptr [ebp + 8], edx
L3f98e8:
    cmp edx, ebx
L3f98ea:
    jl SHORT L3f9890
L3f98ec:
    jne SHORT L3f98f4
L3f98ee:
    add edx, dword ptr [ebp + 0ch]
L3f98f1:
    mov dword ptr [ebp + 8], edx
L3f98f4:
    cmp ebx, edx
L3f98f6:
    jge NEAR PTR L3f9982
L3f98fc:
    mov edi, dword ptr [esi + 0ch]
L3f98ff:
    mov eax, dword ptr [esi + 4]
L3f9902:
    lea edx, [edi + 1]
L3f9905:
    cmp edx, eax
L3f9907:
    jle SHORT L3f9916
L3f9909:
    mov ecx, edi
L3f990b:
    sub ecx, eax
L3f990d:
    inc ecx
L3f990e:
    push ecx
L3f990f:
    mov ecx, esi
L3f9911:
    call time_vector_grow
L3f9916:
    inc dword ptr [esi + 0ch]
L3f9919:
    mov eax, dword ptr [esi + 0ch]
L3f991c:
    mov ecx, dword ptr [esi]
L3f991e:
    sub eax, edi
L3f9920:
    dec eax
L3f9921:
    mov dword ptr [esi + 010h], ecx
L3f9924:
    test eax, eax
L3f9926:
    jle SHORT L3f9940
L3f9928:
    lea edx, [eax*4]
L3f992f:
    lea ecx, [ecx + edi*4]
L3f9932:
    push edx
L3f9933:
    push ecx
L3f9934:
    add ecx, 4
L3f9937:
    push ecx
L3f9938:
    call memory_move
L3f993d:
    add esp, 0ch
L3f9940:
    mov eax, dword ptr [esi]
L3f9942:
    lea eax, [eax + edi*4]
L3f9945:
    test eax, eax
L3f9947:
    je SHORT L3f994b
L3f9949:
    mov dword ptr [eax], ebx
L3f994b:
    cmp dword ptr [ebp - 4], -1
L3f994f:
    je SHORT L3f9982
L3f9951:
    mov ecx, dword ptr [ebp - 4]
L3f9954:
    push ecx
L3f9955:
    lea ecx, [ebp - 04ch]
L3f9958:
    call tree_next
L3f995d:
    mov dword ptr [ebp - 4], eax
L3f9960:
    cmp eax, -1
L3f9963:
    jne SHORT L3f996f
L3f9965:
    cmp dword ptr [ebp + 010h], ebx
L3f9968:
    je SHORT L3f9982
L3f996a:
    mov ebx, dword ptr [ebp + 010h]
L3f996d:
    jmp SHORT L3f9979
L3f996f:
    lea edx, [eax + eax*4]
L3f9972:
    mov eax, dword ptr [ebp - 048h]
L3f9975:
    mov ebx, dword ptr [eax + edx*4 + 010h]
L3f9979:
    cmp ebx, dword ptr [ebp + 8]
L3f997c:
    jl NEAR PTR L3f98fc
L3f9982:
    mov edx, dword ptr [ebp + 8]
L3f9985:
    cmp edx, dword ptr [ebp + 010h]
L3f9988:
    jle NEAR PTR L3f9887
L3f998e:
    mov ebx, dword ptr [ebp - 8]
L3f9991:
    cmp ebx, dword ptr [ebp + 010h]
L3f9994:
    je SHORT L3f99e2
L3f9996:
    mov edi, dword ptr [esi + 0ch]
L3f9999:
    mov eax, dword ptr [esi + 4]
L3f999c:
    lea ecx, [edi + 1]
L3f999f:
    cmp ecx, eax
L3f99a1:
    jle SHORT L3f99b0
L3f99a3:
    mov edx, edi
L3f99a5:
    sub edx, eax
L3f99a7:
    inc edx
L3f99a8:
    push edx
L3f99a9:
    mov ecx, esi
L3f99ab:
    call time_vector_grow
L3f99b0:
    inc dword ptr [esi + 0ch]
L3f99b3:
    mov eax, dword ptr [esi + 0ch]
L3f99b6:
    mov ecx, dword ptr [esi]
L3f99b8:
    sub eax, edi
L3f99ba:
    dec eax
L3f99bb:
    mov dword ptr [esi + 010h], ecx
L3f99be:
    test eax, eax
L3f99c0:
    jle SHORT L3f99d7
L3f99c2:
    add eax, eax
L3f99c4:
    add eax, eax
L3f99c6:
    lea ecx, [ecx + edi*4]
L3f99c9:
    push eax
L3f99ca:
    push ecx
L3f99cb:
    add ecx, 4
L3f99ce:
    push ecx
L3f99cf:
    call memory_move
L3f99d4:
    add esp, 0ch
L3f99d7:
    mov ecx, dword ptr [esi]
L3f99d9:
    lea edi, [ecx + edi*4]
L3f99dc:
    test edi, edi
L3f99de:
    je SHORT L3f99e2
L3f99e0:
    mov dword ptr [edi], ebx
L3f99e2:
    lea ecx, [ebp - 04ch]
L3f99e5:
    call tree_remove_all
L3f99ea:
    cmp dword ptr [ebp - 040h], 0
L3f99ee:
    jl SHORT L3f9a1d
L3f99f0:
    mov eax, dword ptr [ebp - 048h]
L3f99f3:
    test eax, eax
L3f99f5:
    je SHORT L3f9a1d
L3f99f7:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L3f99fd:
    mov ecx, dword ptr [edx]
L3f99ff:
    mov edx, dword ptr [ecx]
L3f9a01:
    push eax
L3f9a02:
    mov eax, dword ptr [edx + 014h]
L3f9a05:
    call eax
L3f9a07:
    xor eax, eax
L3f9a09:
    test eax, eax
L3f9a0b:
    je SHORT L3f9a1d
L3f9a0d:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L3f9a13:
    mov ecx, dword ptr [ecx]
L3f9a15:
    mov edx, dword ptr [ecx]
L3f9a17:
    push eax
L3f9a18:
    mov eax, dword ptr [edx + 014h]
L3f9a1b:
    call eax
L3f9a1d:
    mov ecx, dword ptr [data_model]
L3f9a23:
    mov eax, dword ptr [ebp - 024h]
L3f9a26:
    mov edx, dword ptr [ecx]
L3f9a28:
    mov edx, dword ptr [edx + 0f0h]
L3f9a2e:
    push eax
L3f9a2f:
    call edx
L3f9a31:
    pop edi
L3f9a32:
    pop esi
L3f9a33:
    pop ebx
L3f9a34:
    mov esp, ebp
L3f9a36:
    pop ebp
L3f9a37:
    ret
?CompileKeyTimeList@CDmAnimUtils@@CAXABV?$CUtlVector@PAVCDmeOperator@@V?$CUtlMemory@PAVCDmeOperator@@H@@@@AAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@PBVDmeLog_TimeSelection_t@@VDmeTime_t@@PAVCDmeClip@@4@Z ENDP
END





