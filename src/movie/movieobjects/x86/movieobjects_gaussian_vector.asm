.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@VVector@@H@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VVector@@V?$CDmaDataInternal@V?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@@@@QAEXHABVVector@@@Z:NEAR
EXTERN movieobjects_weighted_vector_sum:NEAR
EXTERN movieobjects_generate_binomial_kernel:NEAR
EXTERN ?_V_memset@@YAXPAXHH@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __alloca_probe_16:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN __real@3f800000:DWORD
EXTERN movieobjects_binomial_kernel_table:DWORD
EXTERN movieobjects_binomial_kernel_table_end:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@VVector@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@VVector@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L5505e0:
    push ebp
L5505e1:
    mov ebp, esp
L5505e3:
    sub esp, 050h
L5505e6:
    mov eax, dword ptr [___security_cookie]
L5505eb:
    xor eax, ebp
L5505ed:
    mov dword ptr [ebp - 4], eax
L5505f0:
    mov eax, dword ptr [ecx]
L5505f2:
    mov edx, dword ptr [eax + 0cch]
L5505f8:
    push ebx
L5505f9:
    push esi
L5505fa:
    push edi
L5505fb:
    mov dword ptr [ebp - 038h], ecx
L5505fe:
    call edx
L550600:
    mov ebx, dword ptr [ebp + 010h]
L550603:
    mov eax, ebx
L550605:
    imul eax, ebx
L550608:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L55060f:
    mov dword ptr [ebp - 8], eax
L550612:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L550617:
    jb short L55063b
L550619:
    lea esi, [ebx + ebx + 1]
L55061d:
    lea eax, [esi*4 + 0fh]
L550624:
    and eax, 0fffffff0h
L550627:
    call __alloca_probe_16
L55062c:
    mov eax, esp
L55062e:
    push esi
L55062f:
    push eax
L550630:
    mov dword ptr [ebp - 8], eax
L550633:
    call movieobjects_generate_binomial_kernel
L550638:
    add esp, 8
L55063b:
    mov eax, dword ptr [ebp + 0ch]
L55063e:
    mov edi, dword ptr [ebp + 8]
L550641:
    sub eax, edi
L550643:
    xor esi, esi
L550645:
    inc eax
L550646:
    mov dword ptr [ebp - 030h], esi
L550649:
    mov dword ptr [ebp - 01ch], eax
L55064c:
    mov dword ptr [ebp - 02ch], eax
L55064f:
    mov dword ptr [ebp - 028h], esi
L550652:
    cmp eax, esi
L550654:
    je short L550670
L550656:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L55065c:
    mov ecx, dword ptr [ecx]
L55065e:
    mov edx, dword ptr [ecx]
L550660:
    mov edx, dword ptr [edx + 4]
L550663:
    lea eax, [eax + eax*2]
L550666:
    add eax, eax
L550668:
    add eax, eax
L55066a:
    push eax
L55066b:
    call edx
L55066d:
    mov dword ptr [ebp - 030h], eax
L550670:
    mov eax, dword ptr [ebp - 030h]
L550673:
    mov dword ptr [ebp - 020h], eax
L550676:
    lea eax, [ebx + ebx + 1]
L55067a:
    mov dword ptr [ebp - 050h], eax
L55067d:
    lea eax, [eax*4 + 0fh]
L550684:
    and eax, 0fffffff0h
L550687:
    mov dword ptr [ebp - 024h], esi
L55068a:
    call __alloca_probe_16
L55068f:
    mov esi, esp
L550691:
    cmp edi, dword ptr [ebp + 0ch]
L550694:
    jg near ptr L5508d8
L55069a:
    mov edx, dword ptr [ebp - 01ch]
L55069d:
    mov ecx, edi
L55069f:
    sub ecx, dword ptr [ebp + 010h]
L5506a2:
    add ebx, edi
L5506a4:
    lea eax, [ecx + ecx*2]
L5506a7:
    add eax, eax
L5506a9:
    add eax, eax
L5506ab:
    mov dword ptr [ebp - 018h], ebx
L5506ae:
    mov dword ptr [ebp - 010h], ecx
L5506b1:
    mov dword ptr [ebp - 0ch], eax
L5506b4:
    mov dword ptr [ebp - 01ch], edx
L5506b7:
    jmp short L5506c6
L5506b9:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L5506c0:
    mov ecx, dword ptr [ebp - 010h]
L5506c3:
    mov eax, dword ptr [ebp - 0ch]
L5506c6:
    mov edx, dword ptr [ebp - 8]
L5506c9:
    mov dword ptr [ebp - 040h], edx
L5506cc:
    mov edx, dword ptr [ebp - 038h]
L5506cf:
    mov edx, dword ptr [edx + 098h]
L5506d5:
    add eax, edx
L5506d7:
    mov dword ptr [ebp - 034h], eax
L5506da:
    mov eax, dword ptr [ebp - 050h]
L5506dd:
    mov dword ptr [ebp - 03ch], eax
L5506e0:
    mov eax, dword ptr [ebp + 0ch]
L5506e3:
    cmp ecx, edi
L5506e5:
    jl short L5506ef
L5506e7:
    cmp ebx, eax
L5506e9:
    jle near ptr L550838
L5506ef:
    mov dword ptr [ebp - 040h], esi
L5506f2:
    cmp ecx, eax
L5506f4:
    jle short L5506fa
L5506f6:
    mov edi, eax
L5506f8:
    jmp short L550700
L5506fa:
    cmp ecx, edi
L5506fc:
    jl short L550700
L5506fe:
    mov edi, ecx
L550700:
    mov eax, dword ptr [ebp + 0ch]
L550703:
    cmp ebx, eax
L550705:
    jg short L550710
L550707:
    mov eax, dword ptr [ebp + 8]
L55070a:
    cmp ebx, eax
L55070c:
    jl short L550710
L55070e:
    mov eax, ebx
L550710:
    sub eax, edi
L550712:
    inc eax
L550713:
    mov dword ptr [ebp - 03ch], eax
L550716:
    add eax, eax
L550718:
    add eax, eax
L55071a:
    push eax
L55071b:
    lea ecx, [edi + edi*2]
L55071e:
    lea edx, [edx + ecx*4]
L550721:
    push 0
L550723:
    push esi
L550724:
    mov dword ptr [ebp - 034h], edx
L550727:
    call ?_V_memset@@YAXPAXHH@Z
L55072c:
    mov edx, dword ptr [ebp - 010h]
L55072f:
    add esp, 0ch
L550732:
    cmp edx, ebx
L550734:
    jg near ptr L550838
L55073a:
    mov ecx, ebx
L55073c:
    mov eax, edx
L55073e:
    sub ecx, eax
L550740:
    inc ecx
L550741:
    cmp ecx, 4
L550744:
    jl near ptr L5507fc
L55074a:
    mov ecx, dword ptr [ebp - 8]
L55074d:
    add eax, 2
L550750:
    mov dword ptr [ebp - 014h], eax
L550753:
    add ecx, 8
L550756:
    mov ebx, dword ptr [ebp + 0ch]
L550759:
    cmp edx, ebx
L55075b:
    jle short L550761
L55075d:
    mov eax, ebx
L55075f:
    jmp short L55076a
L550761:
    mov eax, dword ptr [ebp + 8]
L550764:
    cmp edx, eax
L550766:
    jl short L55076a
L550768:
    mov eax, edx
L55076a:
    movss xmm0, dword ptr [ecx - 8]
L55076f:
    sub eax, edi
L550771:
    addss xmm0, dword ptr [esi + eax*4]
L550776:
    movss dword ptr [esi + eax*4], xmm0
L55077b:
    mov eax, dword ptr [ebp - 014h]
L55077e:
    dec eax
L55077f:
    cmp eax, ebx
L550781:
    jg short L55078a
L550783:
    mov ebx, dword ptr [ebp + 8]
L550786:
    cmp eax, ebx
L550788:
    jge short L55078c
L55078a:
    mov eax, ebx
L55078c:
    movss xmm0, dword ptr [ecx - 4]
L550791:
    mov ebx, dword ptr [ebp - 014h]
L550794:
    sub eax, edi
L550796:
    addss xmm0, dword ptr [esi + eax*4]
L55079b:
    movss dword ptr [esi + eax*4], xmm0
L5507a0:
    mov eax, dword ptr [ebp + 0ch]
L5507a3:
    cmp ebx, eax
L5507a5:
    jg short L5507b0
L5507a7:
    mov eax, dword ptr [ebp + 8]
L5507aa:
    cmp ebx, eax
L5507ac:
    jl short L5507b0
L5507ae:
    mov eax, ebx
L5507b0:
    movss xmm0, dword ptr [ecx]
L5507b4:
    sub eax, edi
L5507b6:
    addss xmm0, dword ptr [esi + eax*4]
L5507bb:
    movss dword ptr [esi + eax*4], xmm0
L5507c0:
    lea eax, [ebx + 1]
L5507c3:
    mov ebx, dword ptr [ebp + 0ch]
L5507c6:
    cmp eax, ebx
L5507c8:
    jg short L5507d1
L5507ca:
    mov ebx, dword ptr [ebp + 8]
L5507cd:
    cmp eax, ebx
L5507cf:
    jge short L5507d3
L5507d1:
    mov eax, ebx
L5507d3:
    movss xmm0, dword ptr [ecx + 4]
L5507d8:
    mov ebx, dword ptr [ebp - 018h]
L5507db:
    add dword ptr [ebp - 014h], 4
L5507df:
    sub eax, edi
L5507e1:
    addss xmm0, dword ptr [esi + eax*4]
L5507e6:
    movss dword ptr [esi + eax*4], xmm0
L5507eb:
    add edx, 4
L5507ee:
    lea eax, [ebx - 3]
L5507f1:
    add ecx, 010h
L5507f4:
    cmp edx, eax
L5507f6:
    jle near ptr L550756
L5507fc:
    cmp edx, ebx
L5507fe:
    jg short L550838
L550800:
    mov ecx, dword ptr [ebp - 8]
L550803:
    mov eax, edx
L550805:
    sub eax, dword ptr [ebp - 010h]
L550808:
    lea ecx, [ecx + eax*4]
L55080b:
    jmp short L550810
L55080d:
    db 08dh, 049h, 000h
L550810:
    mov eax, dword ptr [ebp + 0ch]
L550813:
    cmp edx, eax
L550815:
    jg short L550820
L550817:
    mov eax, dword ptr [ebp + 8]
L55081a:
    cmp edx, eax
L55081c:
    jl short L550820
L55081e:
    mov eax, edx
L550820:
    movss xmm0, dword ptr [ecx]
L550824:
    sub eax, edi
L550826:
    addss xmm0, dword ptr [esi + eax*4]
L55082b:
    inc edx
L55082c:
    add ecx, 4
L55082f:
    movss dword ptr [esi + eax*4], xmm0
L550834:
    cmp edx, ebx
L550836:
    jle short L550810
L550838:
    mov edx, dword ptr [ebp - 03ch]
L55083b:
    mov eax, dword ptr [ebp - 040h]
L55083e:
    mov ecx, dword ptr [ebp - 034h]
L550841:
    push edx
L550842:
    push eax
L550843:
    push ecx
L550844:
    lea edx, [ebp - 04ch]
L550847:
    push edx
L550848:
    call movieobjects_weighted_vector_sum
L55084d:
    mov edi, dword ptr [ebp - 024h]
L550850:
    mov ecx, dword ptr [ebp - 02ch]
L550853:
    mov dword ptr [ebp - 018h], eax
L550856:
    mov eax, edi
L550858:
    lea edx, [eax + 1]
L55085b:
    add esp, 010h
L55085e:
    cmp edx, ecx
L550860:
    jle short L550871
L550862:
    sub eax, ecx
L550864:
    inc eax
L550865:
    push eax
L550866:
    lea ecx, [ebp - 030h]
L550869:
    call ?Grow@?$CUtlMemory@VVector@@H@@QAEXH@Z
L55086e:
    mov eax, dword ptr [ebp - 024h]
L550871:
    mov ecx, dword ptr [ebp - 030h]
L550874:
    inc eax
L550875:
    mov dword ptr [ebp - 024h], eax
L550878:
    sub eax, edi
L55087a:
    dec eax
L55087b:
    mov dword ptr [ebp - 020h], ecx
L55087e:
    test eax, eax
L550880:
    jle short L5508a0
L550882:
    lea eax, [eax + eax*2]
L550885:
    add eax, eax
L550887:
    lea edx, [edi + edi*2]
L55088a:
    add eax, eax
L55088c:
    lea ecx, [ecx + edx*4]
L55088f:
    push eax
L550890:
    push ecx
L550891:
    add ecx, 0ch
L550894:
    push ecx
L550895:
    call ?_V_memmove@@YAXPAXPBXH@Z
L55089a:
    mov ecx, dword ptr [ebp - 030h]
L55089d:
    add esp, 0ch
L5508a0:
    lea edx, [edi + edi*2]
L5508a3:
    lea eax, [ecx + edx*4]
L5508a6:
    test eax, eax
L5508a8:
    je short L5508bb
L5508aa:
    mov ecx, dword ptr [ebp - 018h]
L5508ad:
    movq xmm0, qword ptr [ecx]
L5508b1:
    movq qword ptr [eax], xmm0
L5508b5:
    mov ecx, dword ptr [ecx + 8]
L5508b8:
    mov dword ptr [eax + 8], ecx
L5508bb:
    add dword ptr [ebp - 0ch], 0ch
L5508bf:
    mov edi, dword ptr [ebp + 8]
L5508c2:
    mov eax, 1
L5508c7:
    add dword ptr [ebp - 010h], eax
L5508ca:
    add ebx, eax
L5508cc:
    sub dword ptr [ebp - 01ch], eax
L5508cf:
    mov dword ptr [ebp - 018h], ebx
L5508d2:
    jne near ptr L5506c0
L5508d8:
    mov ecx, edi
L5508da:
    mov dword ptr [ebp - 0ch], ecx
L5508dd:
    cmp edi, dword ptr [ebp + 0ch]
L5508e0:
    jg near ptr L550a2b
L5508e6:
    mov esi, dword ptr [ebp - 030h]
L5508e9:
    movss xmm0, dword ptr [ebp + 018h]
L5508ee:
    lea edi, [edi + edi*2]
L5508f1:
    add edi, edi
L5508f3:
    add edi, edi
L5508f5:
    mov dword ptr [ebp - 8], edi
L5508f8:
    add esi, 8
L5508fb:
    jmp short L550900
L5508fd:
    db 08dh, 049h, 000h
L550900:
    mov ebx, dword ptr [ebp - 038h]
L550903:
    mov edx, dword ptr [ebx + 068h]
L550906:
    mov eax, dword ptr [edx + ecx*4]
L550909:
    mov edi, dword ptr [ebp + 014h]
L55090c:
    mov edx, dword ptr [edi]
L55090e:
    cmp eax, edx
L550910:
    jl near ptr L550a17
L550916:
    mov edi, dword ptr [edi + 0ch]
L550919:
    cmp eax, edi
L55091b:
    jg near ptr L550a17
L550921:
    mov ecx, dword ptr [ebp + 014h]
L550924:
    mov ecx, dword ptr [ecx + 4]
L550927:
    movaps xmm3, xmm0
L55092a:
    cmp eax, ecx
L55092c:
    jge short L550934
L55092e:
    sub eax, edx
L550930:
    sub ecx, edx
L550932:
    jmp short L550942
L550934:
    mov edx, dword ptr [ebp + 014h]
L550937:
    mov ecx, dword ptr [edx + 8]
L55093a:
    cmp eax, ecx
L55093c:
    jle short L55095f
L55093e:
    sub eax, edi
L550940:
    sub ecx, edi
L550942:
    xorps xmm1, xmm1
L550945:
    xorps xmm2, xmm2
L550948:
    cvtsi2sd xmm2, ecx
L55094c:
    cvtsi2sd xmm1, eax
L550950:
    xorps xmm3, xmm3
L550953:
    divsd xmm1, xmm2
L550957:
    cvtpd2ps xmm3, xmm1
L55095b:
    mulss xmm3, xmm0
L55095f:
    mov eax, dword ptr [ebx + 098h]
L550965:
    add eax, dword ptr [ebp - 8]
L550968:
    mov edx, dword ptr [ebp + 01ch]
L55096b:
    movss xmm4, dword ptr [eax]
L55096f:
    movss xmm5, dword ptr [eax + 4]
L550974:
    movss xmm6, dword ptr [eax + 8]
L550979:
    movss xmm0, dword ptr [__real@3f800000]
L550981:
    movss xmm1, dword ptr [esi - 4]
L550986:
    movss xmm2, dword ptr [esi]
L55098a:
    lea ecx, [ebx + 098h]
L550990:
    subss xmm0, xmm3
L550994:
    mulss xmm5, xmm0
L550998:
    mulss xmm6, xmm0
L55099c:
    mulss xmm4, xmm0
L5509a0:
    movss xmm0, dword ptr [esi - 8]
L5509a5:
    mov ebx, edx
L5509a7:
    and ebx, 7
L5509aa:
    mulss xmm0, xmm3
L5509ae:
    mulss xmm1, xmm3
L5509b2:
    mulss xmm2, xmm3
L5509b6:
    addss xmm0, xmm4
L5509ba:
    addss xmm1, xmm5
L5509be:
    addss xmm2, xmm6
L5509c2:
    movss dword ptr [ebp - 04ch], xmm0
L5509c7:
    movss dword ptr [ebp - 048h], xmm1
L5509cc:
    movss dword ptr [ebp - 044h], xmm2
L5509d1:
    cmp bl, 7
L5509d4:
    je short L550a02
L5509d6:
    test dl, 1
L5509d9:
    jne short L5509e4
L5509db:
    movss xmm0, dword ptr [eax]
L5509df:
    movss dword ptr [ebp - 04ch], xmm0
L5509e4:
    test dl, 2
L5509e7:
    jne short L5509f3
L5509e9:
    movss xmm0, dword ptr [eax + 4]
L5509ee:
    movss dword ptr [ebp - 048h], xmm0
L5509f3:
    test dl, 4
L5509f6:
    jne short L550a02
L5509f8:
    movss xmm0, dword ptr [eax + 8]
L5509fd:
    movss dword ptr [ebp - 044h], xmm0
L550a02:
    mov edx, dword ptr [ebp - 0ch]
L550a05:
    lea eax, [ebp - 04ch]
L550a08:
    push eax
L550a09:
    push edx
L550a0a:
    call ?Set@?$CDmaArrayBase@VVector@@V?$CDmaDataInternal@V?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@@@@QAEXHABVVector@@@Z
L550a0f:
    movss xmm0, dword ptr [ebp + 018h]
L550a14:
    mov ecx, dword ptr [ebp - 0ch]
L550a17:
    add dword ptr [ebp - 8], 0ch
L550a1b:
    inc ecx
L550a1c:
    add esi, 0ch
L550a1f:
    mov dword ptr [ebp - 0ch], ecx
L550a22:
    cmp ecx, dword ptr [ebp + 0ch]
L550a25:
    jle near ptr L550900
L550a2b:
    cmp dword ptr [ebp - 028h], 0
L550a2f:
    jl short L550a48
L550a31:
    mov eax, dword ptr [ebp - 030h]
L550a34:
    test eax, eax
L550a36:
    je short L550a48
L550a38:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L550a3e:
    mov ecx, dword ptr [ecx]
L550a40:
    mov edx, dword ptr [ecx]
L550a42:
    push eax
L550a43:
    mov eax, dword ptr [edx + 014h]
L550a46:
    call eax
L550a48:
    lea esp, [ebp - 05ch]
L550a4b:
    pop edi
L550a4c:
    pop esi
L550a4d:
    pop ebx
L550a4e:
    mov ecx, dword ptr [ebp - 4]
L550a51:
    xor ecx, ebp
L550a53:
    call @__security_check_cookie@4
L550a58:
    mov esp, ebp
L550a5a:
    pop ebp
L550a5b:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@VVector@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
