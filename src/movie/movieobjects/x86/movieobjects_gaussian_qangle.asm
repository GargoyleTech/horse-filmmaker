.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@VVector@@H@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VQAngle@@V?$CDmaDataInternal@V?$CUtlVector@VQAngle@@V?$CUtlMemory@VQAngle@@H@@@@@@@@QAEXHABVQAngle@@@Z:NEAR
EXTERN ?AngleQuaternion@@YAXABVQAngle@@AAVQuaternion@@@Z:NEAR
EXTERN ?QuaternionSlerp@@YAXABVQuaternion@@0MAAV1@@Z:NEAR
EXTERN ?QuaternionAngles@@YAXABVQuaternion@@AAVQAngle@@@Z:NEAR
EXTERN movieobjects_weighted_qangle_sum:NEAR
EXTERN movieobjects_generate_binomial_kernel:NEAR
EXTERN ?_V_memset@@YAXPAXHH@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __alloca_probe_16:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN movieobjects_binomial_kernel_table:DWORD
EXTERN movieobjects_binomial_kernel_table_end:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@VQAngle@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@VQAngle@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L565500:
    push ebp
L565501:
    mov ebp, esp
L565503:
    sub esp, 080h
L565509:
    mov eax, dword ptr [___security_cookie]
L56550e:
    xor eax, ebp
L565510:
    mov dword ptr [ebp - 4], eax
L565513:
    mov eax, dword ptr [ecx]
L565515:
    mov edx, dword ptr [eax + 0cch]
L56551b:
    push ebx
L56551c:
    push esi
L56551d:
    push edi
L56551e:
    mov dword ptr [ebp - 020h], ecx
L565521:
    call edx
L565523:
    mov ebx, dword ptr [ebp + 010h]
L565526:
    mov eax, ebx
L565528:
    imul eax, ebx
L56552b:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L565532:
    mov dword ptr [ebp - 8], eax
L565535:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L56553a:
    jb short L56555e
L56553c:
    lea esi, [ebx + ebx + 1]
L565540:
    lea eax, [esi*4 + 0fh]
L565547:
    and eax, 0fffffff0h
L56554a:
    call __alloca_probe_16
L56554f:
    mov eax, esp
L565551:
    push esi
L565552:
    push eax
L565553:
    mov dword ptr [ebp - 8], eax
L565556:
    call movieobjects_generate_binomial_kernel
L56555b:
    add esp, 8
L56555e:
    mov eax, dword ptr [ebp + 0ch]
L565561:
    mov edi, dword ptr [ebp + 8]
L565564:
    sub eax, edi
L565566:
    xor esi, esi
L565568:
    inc eax
L565569:
    mov dword ptr [ebp - 034h], esi
L56556c:
    mov dword ptr [ebp - 018h], eax
L56556f:
    mov dword ptr [ebp - 030h], eax
L565572:
    mov dword ptr [ebp - 02ch], esi
L565575:
    cmp eax, esi
L565577:
    je short L565593
L565579:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L56557f:
    mov ecx, dword ptr [ecx]
L565581:
    mov edx, dword ptr [ecx]
L565583:
    mov edx, dword ptr [edx + 4]
L565586:
    lea eax, [eax + eax*2]
L565589:
    add eax, eax
L56558b:
    add eax, eax
L56558d:
    push eax
L56558e:
    call edx
L565590:
    mov dword ptr [ebp - 034h], eax
L565593:
    mov eax, dword ptr [ebp - 034h]
L565596:
    mov dword ptr [ebp - 024h], eax
L565599:
    lea eax, [ebx + ebx + 1]
L56559d:
    mov dword ptr [ebp - 044h], eax
L5655a0:
    lea eax, [eax*4 + 0fh]
L5655a7:
    and eax, 0fffffff0h
L5655aa:
    mov dword ptr [ebp - 028h], esi
L5655ad:
    call __alloca_probe_16
L5655b2:
    mov esi, esp
L5655b4:
    cmp edi, dword ptr [ebp + 0ch]
L5655b7:
    jg near ptr L5658ea
L5655bd:
    mov edx, dword ptr [ebp - 018h]
L5655c0:
    mov ecx, edi
L5655c2:
    sub ecx, dword ptr [ebp + 010h]
L5655c5:
    add ebx, edi
L5655c7:
    lea eax, [ecx + ecx*2]
L5655ca:
    add eax, eax
L5655cc:
    add eax, eax
L5655ce:
    mov dword ptr [ebp - 01ch], ebx
L5655d1:
    mov dword ptr [ebp - 010h], ecx
L5655d4:
    mov dword ptr [ebp - 0ch], eax
L5655d7:
    mov dword ptr [ebp - 018h], edx
L5655da:
    jmp short L5655e6
L5655dc:
    db 08dh, 064h, 024h, 000h
L5655e0:
    mov ecx, dword ptr [ebp - 010h]
L5655e3:
    mov eax, dword ptr [ebp - 0ch]
L5655e6:
    mov edx, dword ptr [ebp - 8]
L5655e9:
    mov dword ptr [ebp - 040h], edx
L5655ec:
    mov edx, dword ptr [ebp - 020h]
L5655ef:
    mov edx, dword ptr [edx + 098h]
L5655f5:
    add eax, edx
L5655f7:
    mov dword ptr [ebp - 038h], eax
L5655fa:
    mov eax, dword ptr [ebp - 044h]
L5655fd:
    mov dword ptr [ebp - 03ch], eax
L565600:
    mov eax, dword ptr [ebp + 0ch]
L565603:
    cmp ecx, edi
L565605:
    jl short L56560f
L565607:
    cmp ebx, eax
L565609:
    jle near ptr L565758
L56560f:
    mov dword ptr [ebp - 040h], esi
L565612:
    cmp ecx, eax
L565614:
    jle short L56561a
L565616:
    mov edi, eax
L565618:
    jmp short L565620
L56561a:
    cmp ecx, edi
L56561c:
    jl short L565620
L56561e:
    mov edi, ecx
L565620:
    mov eax, dword ptr [ebp + 0ch]
L565623:
    cmp ebx, eax
L565625:
    jg short L565630
L565627:
    mov eax, dword ptr [ebp + 8]
L56562a:
    cmp ebx, eax
L56562c:
    jl short L565630
L56562e:
    mov eax, ebx
L565630:
    sub eax, edi
L565632:
    inc eax
L565633:
    mov dword ptr [ebp - 03ch], eax
L565636:
    add eax, eax
L565638:
    add eax, eax
L56563a:
    push eax
L56563b:
    lea ecx, [edi + edi*2]
L56563e:
    lea edx, [edx + ecx*4]
L565641:
    push 0
L565643:
    push esi
L565644:
    mov dword ptr [ebp - 038h], edx
L565647:
    call ?_V_memset@@YAXPAXHH@Z
L56564c:
    mov edx, dword ptr [ebp - 010h]
L56564f:
    add esp, 0ch
L565652:
    cmp edx, ebx
L565654:
    jg near ptr L565758
L56565a:
    mov ecx, ebx
L56565c:
    mov eax, edx
L56565e:
    sub ecx, eax
L565660:
    inc ecx
L565661:
    cmp ecx, 4
L565664:
    jl near ptr L56571c
L56566a:
    mov ecx, dword ptr [ebp - 8]
L56566d:
    add eax, 2
L565670:
    mov dword ptr [ebp - 014h], eax
L565673:
    add ecx, 8
L565676:
    mov ebx, dword ptr [ebp + 0ch]
L565679:
    cmp edx, ebx
L56567b:
    jle short L565681
L56567d:
    mov eax, ebx
L56567f:
    jmp short L56568a
L565681:
    mov eax, dword ptr [ebp + 8]
L565684:
    cmp edx, eax
L565686:
    jl short L56568a
L565688:
    mov eax, edx
L56568a:
    movss xmm0, dword ptr [ecx - 8]
L56568f:
    sub eax, edi
L565691:
    addss xmm0, dword ptr [esi + eax*4]
L565696:
    movss dword ptr [esi + eax*4], xmm0
L56569b:
    mov eax, dword ptr [ebp - 014h]
L56569e:
    dec eax
L56569f:
    cmp eax, ebx
L5656a1:
    jg short L5656aa
L5656a3:
    mov ebx, dword ptr [ebp + 8]
L5656a6:
    cmp eax, ebx
L5656a8:
    jge short L5656ac
L5656aa:
    mov eax, ebx
L5656ac:
    movss xmm0, dword ptr [ecx - 4]
L5656b1:
    mov ebx, dword ptr [ebp - 014h]
L5656b4:
    sub eax, edi
L5656b6:
    addss xmm0, dword ptr [esi + eax*4]
L5656bb:
    movss dword ptr [esi + eax*4], xmm0
L5656c0:
    mov eax, dword ptr [ebp + 0ch]
L5656c3:
    cmp ebx, eax
L5656c5:
    jg short L5656d0
L5656c7:
    mov eax, dword ptr [ebp + 8]
L5656ca:
    cmp ebx, eax
L5656cc:
    jl short L5656d0
L5656ce:
    mov eax, ebx
L5656d0:
    movss xmm0, dword ptr [ecx]
L5656d4:
    sub eax, edi
L5656d6:
    addss xmm0, dword ptr [esi + eax*4]
L5656db:
    movss dword ptr [esi + eax*4], xmm0
L5656e0:
    lea eax, [ebx + 1]
L5656e3:
    mov ebx, dword ptr [ebp + 0ch]
L5656e6:
    cmp eax, ebx
L5656e8:
    jg short L5656f1
L5656ea:
    mov ebx, dword ptr [ebp + 8]
L5656ed:
    cmp eax, ebx
L5656ef:
    jge short L5656f3
L5656f1:
    mov eax, ebx
L5656f3:
    movss xmm0, dword ptr [ecx + 4]
L5656f8:
    mov ebx, dword ptr [ebp - 01ch]
L5656fb:
    add dword ptr [ebp - 014h], 4
L5656ff:
    sub eax, edi
L565701:
    addss xmm0, dword ptr [esi + eax*4]
L565706:
    movss dword ptr [esi + eax*4], xmm0
L56570b:
    add edx, 4
L56570e:
    lea eax, [ebx - 3]
L565711:
    add ecx, 010h
L565714:
    cmp edx, eax
L565716:
    jle near ptr L565676
L56571c:
    cmp edx, ebx
L56571e:
    jg short L565758
L565720:
    mov ecx, dword ptr [ebp - 8]
L565723:
    mov eax, edx
L565725:
    sub eax, dword ptr [ebp - 010h]
L565728:
    lea ecx, [ecx + eax*4]
L56572b:
    jmp short L565730
L56572d:
    db 08dh, 049h, 000h
L565730:
    mov eax, dword ptr [ebp + 0ch]
L565733:
    cmp edx, eax
L565735:
    jg short L565740
L565737:
    mov eax, dword ptr [ebp + 8]
L56573a:
    cmp edx, eax
L56573c:
    jl short L565740
L56573e:
    mov eax, edx
L565740:
    movss xmm0, dword ptr [ecx]
L565744:
    sub eax, edi
L565746:
    addss xmm0, dword ptr [esi + eax*4]
L56574b:
    inc edx
L56574c:
    add ecx, 4
L56574f:
    movss dword ptr [esi + eax*4], xmm0
L565754:
    cmp edx, ebx
L565756:
    jle short L565730
L565758:
    mov edx, dword ptr [ebp - 03ch]
L56575b:
    mov eax, dword ptr [ebp - 040h]
L56575e:
    mov ecx, dword ptr [ebp - 038h]
L565761:
    push edx
L565762:
    push eax
L565763:
    push ecx
L565764:
    lea edx, [ebp - 050h]
L565767:
    push edx
L565768:
    call movieobjects_weighted_qangle_sum
L56576d:
    mov edi, dword ptr [ebp - 028h]
L565770:
    mov ecx, dword ptr [ebp - 030h]
L565773:
    mov dword ptr [ebp - 01ch], eax
L565776:
    mov eax, edi
L565778:
    lea edx, [eax + 1]
L56577b:
    add esp, 010h
L56577e:
    cmp edx, ecx
L565780:
    jle short L565791
L565782:
    sub eax, ecx
L565784:
    inc eax
L565785:
    push eax
L565786:
    lea ecx, [ebp - 034h]
L565789:
    call ?Grow@?$CUtlMemory@VVector@@H@@QAEXH@Z
L56578e:
    mov eax, dword ptr [ebp - 028h]
L565791:
    mov ecx, dword ptr [ebp - 034h]
L565794:
    inc eax
L565795:
    mov dword ptr [ebp - 028h], eax
L565798:
    sub eax, edi
L56579a:
    dec eax
L56579b:
    mov dword ptr [ebp - 024h], ecx
L56579e:
    test eax, eax
L5657a0:
    jle short L5657c0
L5657a2:
    lea eax, [eax + eax*2]
L5657a5:
    add eax, eax
L5657a7:
    lea edx, [edi + edi*2]
L5657aa:
    add eax, eax
L5657ac:
    lea ecx, [ecx + edx*4]
L5657af:
    push eax
L5657b0:
    push ecx
L5657b1:
    add ecx, 0ch
L5657b4:
    push ecx
L5657b5:
    call ?_V_memmove@@YAXPAXPBXH@Z
L5657ba:
    mov ecx, dword ptr [ebp - 034h]
L5657bd:
    add esp, 0ch
L5657c0:
    lea edx, [edi + edi*2]
L5657c3:
    lea eax, [ecx + edx*4]
L5657c6:
    test eax, eax
L5657c8:
    je short L5657db
L5657ca:
    mov ecx, dword ptr [ebp - 01ch]
L5657cd:
    movq xmm0, qword ptr [ecx]
L5657d1:
    movq qword ptr [eax], xmm0
L5657d5:
    mov ecx, dword ptr [ecx + 8]
L5657d8:
    mov dword ptr [eax + 8], ecx
L5657db:
    add dword ptr [ebp - 0ch], 0ch
L5657df:
    mov edi, dword ptr [ebp + 8]
L5657e2:
    mov eax, 1
L5657e7:
    add dword ptr [ebp - 010h], eax
L5657ea:
    add ebx, eax
L5657ec:
    sub dword ptr [ebp - 018h], eax
L5657ef:
    mov dword ptr [ebp - 01ch], ebx
L5657f2:
    jne near ptr L5655e0
L5657f8:
    cmp edi, dword ptr [ebp + 0ch]
L5657fb:
    jg near ptr L5658ea
L565801:
    mov edx, dword ptr [ebp - 034h]
L565804:
    movss xmm1, dword ptr [ebp + 018h]
L565809:
    lea ebx, [edi + edi*2]
L56580c:
    add ebx, ebx
L56580e:
    add ebx, ebx
L565810:
    mov dword ptr [ebp - 8], edx
L565813:
    mov eax, dword ptr [ebp - 020h]
L565816:
    mov ecx, dword ptr [eax + 068h]
L565819:
    mov eax, dword ptr [ecx + edi*4]
L56581c:
    mov ecx, dword ptr [ebp + 014h]
L56581f:
    mov edx, dword ptr [ecx]
L565821:
    cmp eax, edx
L565823:
    jl near ptr L5658d9
L565829:
    mov esi, dword ptr [ecx + 0ch]
L56582c:
    cmp eax, esi
L56582e:
    jg near ptr L5658d9
L565834:
    mov ecx, dword ptr [ecx + 4]
L565837:
    movss dword ptr [ebp - 0ch], xmm1
L56583c:
    cmp eax, ecx
L56583e:
    jge short L565846
L565840:
    sub eax, edx
L565842:
    sub ecx, edx
L565844:
    jmp short L565854
L565846:
    mov edx, dword ptr [ebp + 014h]
L565849:
    mov ecx, dword ptr [edx + 8]
L56584c:
    cmp eax, ecx
L56584e:
    jle short L565873
L565850:
    sub eax, esi
L565852:
    sub ecx, esi
L565854:
    xorps xmm0, xmm0
L565857:
    cvtsi2sd xmm0, eax
L56585b:
    xorps xmm2, xmm2
L56585e:
    cvtsi2sd xmm2, ecx
L565862:
    divsd xmm0, xmm2
L565866:
    cvtpd2ps xmm0, xmm0
L56586a:
    mulss xmm0, xmm1
L56586e:
    movss dword ptr [ebp - 0ch], xmm0
L565873:
    mov esi, dword ptr [ebp - 020h]
L565876:
    mov ecx, dword ptr [esi + 098h]
L56587c:
    lea eax, [ebp - 080h]
L56587f:
    push eax
L565880:
    add ecx, ebx
L565882:
    push ecx
L565883:
    call ?AngleQuaternion@@YAXABVQAngle@@AAVQuaternion@@@Z
L565888:
    mov eax, dword ptr [ebp - 8]
L56588b:
    lea edx, [ebp - 060h]
L56588e:
    push edx
L56588f:
    push eax
L565890:
    call ?AngleQuaternion@@YAXABVQAngle@@AAVQuaternion@@@Z
L565895:
    movss xmm0, dword ptr [ebp - 0ch]
L56589a:
    add esp, 010h
L56589d:
    lea ecx, [ebp - 070h]
L5658a0:
    push ecx
L5658a1:
    push ecx
L5658a2:
    movss dword ptr [esp], xmm0
L5658a7:
    lea edx, [ebp - 060h]
L5658aa:
    push edx
L5658ab:
    lea eax, [ebp - 080h]
L5658ae:
    push eax
L5658af:
    call ?QuaternionSlerp@@YAXABVQuaternion@@0MAAV1@@Z
L5658b4:
    lea ecx, [ebp - 050h]
L5658b7:
    push ecx
L5658b8:
    lea edx, [ebp - 070h]
L5658bb:
    push edx
L5658bc:
    call ?QuaternionAngles@@YAXABVQuaternion@@AAVQAngle@@@Z
L5658c1:
    add esp, 018h
L5658c4:
    lea eax, [ebp - 050h]
L5658c7:
    push eax
L5658c8:
    push edi
L5658c9:
    lea ecx, [esi + 098h]
L5658cf:
    call ?Set@?$CDmaArrayBase@VQAngle@@V?$CDmaDataInternal@V?$CUtlVector@VQAngle@@V?$CUtlMemory@VQAngle@@H@@@@@@@@QAEXHABVQAngle@@@Z
L5658d4:
    movss xmm1, dword ptr [ebp + 018h]
L5658d9:
    add dword ptr [ebp - 8], 0ch
L5658dd:
    inc edi
L5658de:
    add ebx, 0ch
L5658e1:
    cmp edi, dword ptr [ebp + 0ch]
L5658e4:
    jle near ptr L565813
L5658ea:
    cmp dword ptr [ebp - 02ch], 0
L5658ee:
    jl short L565907
L5658f0:
    mov eax, dword ptr [ebp - 034h]
L5658f3:
    test eax, eax
L5658f5:
    je short L565907
L5658f7:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L5658fd:
    mov ecx, dword ptr [ecx]
L5658ff:
    mov edx, dword ptr [ecx]
L565901:
    push eax
L565902:
    mov eax, dword ptr [edx + 014h]
L565905:
    call eax
L565907:
    lea esp, [ebp - 08ch]
L56590d:
    pop edi
L56590e:
    pop esi
L56590f:
    pop ebx
L565910:
    mov ecx, dword ptr [ebp - 4]
L565913:
    xor ecx, ebp
L565915:
    call @__security_check_cookie@4
L56591a:
    mov esp, ebp
L56591c:
    pop ebp
L56591d:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@VQAngle@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
