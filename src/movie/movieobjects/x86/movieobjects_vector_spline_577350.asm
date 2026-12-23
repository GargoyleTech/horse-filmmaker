.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_372f60:NEAR
EXTERN fn_4fce60:NEAR
EXTERN fn_54f560:NEAR
EXTERN fn_97b780:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN ref_a8a56c:DWORD
EXTERN ref_aadbf4:DWORD
EXTERN ref_aae558:DWORD
EXTERN ref_f21548:DWORD
.code
PUBLIC vector_spline
vector_spline PROC
L577350:
    push ebp
L577351:
    mov ebp, esp
L577353:
    sub esp, 090h
L577359:
    mov eax, dword ptr [ref_f21548]
L57735e:
    xor eax, ebp
L577360:
    mov dword ptr [ebp - 4], eax
L577363:
    mov eax, dword ptr [ebp + 010h]
L577366:
    push ebx
L577367:
    mov ebx, dword ptr [ebp + 014h]
L57736a:
    mov dword ptr [ebp - 05ch], eax
L57736d:
    mov eax, dword ptr [eax + 0ch]
L577370:
    push esi
L577371:
    mov esi, ecx
L577373:
    mov dword ptr [ebp - 070h], ebx
L577376:
    mov dword ptr [ebp - 058h], eax
L577379:
    test eax, eax
L57737b:
    je near ptr L57764b
L577381:
    mov eax, dword ptr [ebp + 8]
L577384:
    mov ecx, eax
L577386:
    mov dword ptr [ebp - 050h], ecx
L577389:
    cmp eax, dword ptr [ebp + 0ch]
L57738c:
    jge near ptr L57764b
L577392:
    lea eax, [eax + eax*2]
L577395:
    add eax, eax
L577397:
    add eax, eax
L577399:
    mov dword ptr [ebp - 048h], eax
L57739c:
    push edi
L57739d:
    db 08dh,049h,0 ; alignment nop
L5773a0:
    mov eax, dword ptr [esi + 068h]
L5773a3:
    mov edi, dword ptr [eax + ecx*4]
L5773a6:
    mov dword ptr [ebp - 054h], edi
L5773a9:
    cmp edi, dword ptr [ebx]
L5773ab:
    jle near ptr L577636
L5773b1:
    cmp edi, dword ptr [ebx + 0ch]
L5773b4:
    jge near ptr L577636
L5773ba:
    movss xmm0, dword ptr [ebp + 018h]
L5773bf:
    movss dword ptr [ebp - 04ch], xmm0
L5773c4:
    cmp edi, dword ptr [ebx + 4]
L5773c7:
    jge short L5773d4
L5773c9:
    mov ecx, dword ptr [ebx + 4]
L5773cc:
    mov edx, dword ptr [ebx]
L5773ce:
    push 0
L5773d0:
    push ecx
L5773d1:
    push edx
L5773d2:
    jmp short L5773e3
L5773d4:
    cmp edi, dword ptr [ebx + 8]
L5773d7:
    jle short L5773f2
L5773d9:
    mov eax, dword ptr [ebx + 8]
L5773dc:
    mov ecx, dword ptr [ebx + 0ch]
L5773df:
    push 0
L5773e1:
    push eax
L5773e2:
    push ecx
L5773e3:
    push edi
L5773e4:
    call fn_97b780
L5773e9:
    fmul dword ptr [ebp + 018h]
L5773ec:
    add esp, 010h
L5773ef:
    fstp dword ptr [ebp - 04ch]
L5773f2:
    mov edx, dword ptr [ebp - 05ch]
L5773f5:
    mov ecx, dword ptr [edx + 0ch]
L5773f8:
    xor eax, eax
L5773fa:
    test ecx, ecx
L5773fc:
    jle short L57740c
L5773fe:
    mov edx, dword ptr [edx]
L577400:
    cmp dword ptr [edx], edi
L577402:
    jge short L57744a
L577404:
    inc eax
L577405:
    add edx, 4
L577408:
    cmp eax, ecx
L57740a:
    jl short L577400
L57740c:
    lea eax, [ecx - 1]
L57740f:
    test eax, eax
L577411:
    js near ptr L577636
L577417:
    mov edx, dword ptr [ebp - 058h]
L57741a:
    add edx, -2
L57741d:
    cmp eax, edx
L57741f:
    jg near ptr L577636
L577425:
    mov ecx, dword ptr [ebp - 05ch]
L577428:
    mov ecx, dword ptr [ecx]
L57742a:
    mov edi, dword ptr [ecx + eax*4]
L57742d:
    mov ebx, dword ptr [ecx + eax*4 + 4]
L577431:
    mov dword ptr [ebp - 010h], edi
L577434:
    mov dword ptr [ebp - 0ch], ebx
L577437:
    cmp eax, 1
L57743a:
    jge short L57744d
L57743c:
    lea edx, [edi + 07fffffffh]
L577442:
    mov dword ptr [ebp - 074h], edx
L577445:
    lea edx, [ebp - 074h]
L577448:
    jmp short L577451
L57744a:
    dec eax
L57744b:
    jmp short L57740f
L57744d:
    lea edx, [ecx + eax*4 - 4]
L577451:
    mov edx, dword ptr [edx]
L577453:
    mov dword ptr [ebp - 014h], edx
L577456:
    mov edx, dword ptr [ebp - 058h]
L577459:
    add edx, -3
L57745c:
    cmp eax, edx
L57745e:
    jle short L57746e
L577460:
    lea eax, [ebx - 07fffffffh]
L577466:
    mov dword ptr [ebp - 06ch], eax
L577469:
    lea eax, [ebp - 06ch]
L57746c:
    jmp short L577472
L57746e:
    lea eax, [ecx + eax*4 + 8]
L577472:
    mov ecx, dword ptr [eax]
L577474:
    mov edx, dword ptr [ebp - 014h]
L577477:
    mov dword ptr [ebp - 8], ecx
L57747a:
    push edx
L57747b:
    mov ecx, esi
L57747d:
    call fn_54f560
L577482:
    movss xmm0, dword ptr [eax]
L577486:
    movss dword ptr [ebp - 044h], xmm0
L57748b:
    movss xmm0, dword ptr [eax + 4]
L577490:
    movss dword ptr [ebp - 040h], xmm0
L577495:
    movss xmm0, dword ptr [eax + 8]
L57749a:
    push edi
L57749b:
    mov ecx, esi
L57749d:
    movss dword ptr [ebp - 03ch], xmm0
L5774a2:
    call fn_54f560
L5774a7:
    movss xmm0, dword ptr [eax]
L5774ab:
    movss dword ptr [ebp - 038h], xmm0
L5774b0:
    movss xmm0, dword ptr [eax + 4]
L5774b5:
    movss dword ptr [ebp - 034h], xmm0
L5774ba:
    movss xmm0, dword ptr [eax + 8]
L5774bf:
    push ebx
L5774c0:
    mov ecx, esi
L5774c2:
    movss dword ptr [ebp - 030h], xmm0
L5774c7:
    call fn_54f560
L5774cc:
    movss xmm0, dword ptr [eax]
L5774d0:
    movss dword ptr [ebp - 02ch], xmm0
L5774d5:
    movss xmm0, dword ptr [eax + 4]
L5774da:
    movss dword ptr [ebp - 028h], xmm0
L5774df:
    movss xmm0, dword ptr [eax + 8]
L5774e4:
    mov eax, dword ptr [ebp - 8]
L5774e7:
    push eax
L5774e8:
    mov ecx, esi
L5774ea:
    movss dword ptr [ebp - 024h], xmm0
L5774ef:
    call fn_54f560
L5774f4:
    movss xmm0, dword ptr [eax]
L5774f8:
    mov ecx, dword ptr [ebp - 054h]
L5774fb:
    push 0
L5774fd:
    movss dword ptr [ebp - 020h], xmm0
L577502:
    movss xmm0, dword ptr [eax + 4]
L577507:
    push ebx
L577508:
    movss dword ptr [ebp - 01ch], xmm0
L57750d:
    movss xmm0, dword ptr [eax + 8]
L577512:
    mov eax, 0101h
L577517:
    push edi
L577518:
    push ecx
L577519:
    movss dword ptr [ebp - 018h], xmm0
L57751e:
    mov dword ptr [ebp - 090h], eax
L577524:
    mov dword ptr [ebp - 08ch], eax
L57752a:
    mov dword ptr [ebp - 088h], eax
L577530:
    mov dword ptr [ebp - 084h], eax
L577536:
    call fn_97b780
L57753b:
    fstp dword ptr [ebp - 054h]
L57753e:
    movss xmm0, dword ptr [ref_aadbf4]
L577546:
    movss dword ptr [esp + 0ch], xmm0
L57754c:
    movss xmm0, dword ptr [ref_aae558]
L577554:
    add esp, 8
L577557:
    movss dword ptr [esp], xmm0
L57755c:
    movss xmm0, dword ptr [ebp - 054h]
L577561:
    lea edx, [ebp - 090h]
L577567:
    push edx
L577568:
    lea eax, [ebp - 044h]
L57756b:
    push eax
L57756c:
    lea ecx, [ebp - 014h]
L57756f:
    push ecx
L577570:
    push ecx
L577571:
    lea edx, [ebp - 080h]
L577574:
    movss dword ptr [esp], xmm0
L577579:
    push edx
L57757a:
    call fn_4fce60
L57757f:
    mov eax, dword ptr [esi + 098h]
L577585:
    movss xmm0, dword ptr [ref_a8a56c]
L57758d:
    movss xmm6, dword ptr [ebp - 04ch]
L577592:
    lea ecx, [esi + 098h]
L577598:
    add esp, 01ch
L57759b:
    add eax, dword ptr [ebp - 048h]
L57759e:
    subss xmm0, xmm6
L5775a2:
    movss xmm4, dword ptr [eax]
L5775a6:
    movaps xmm5, xmm0
L5775a9:
    mulss xmm5, dword ptr [eax + 4]
L5775ae:
    mulss xmm4, xmm0
L5775b2:
    mulss xmm0, dword ptr [eax + 8]
L5775b7:
    mov edx, dword ptr [ebp + 01ch]
L5775ba:
    movss xmm1, dword ptr [ebp - 080h]
L5775bf:
    movss xmm2, dword ptr [ebp - 07ch]
L5775c4:
    movss xmm3, dword ptr [ebp - 078h]
L5775c9:
    mov ebx, edx
L5775cb:
    and ebx, 7
L5775ce:
    mulss xmm1, xmm6
L5775d2:
    mulss xmm2, xmm6
L5775d6:
    mulss xmm3, xmm6
L5775da:
    addss xmm1, xmm4
L5775de:
    addss xmm2, xmm5
L5775e2:
    addss xmm3, xmm0
L5775e6:
    movss dword ptr [ebp - 068h], xmm1
L5775eb:
    movss dword ptr [ebp - 064h], xmm2
L5775f0:
    movss dword ptr [ebp - 060h], xmm3
L5775f5:
    cmp bl, 7
L5775f8:
    je short L577626
L5775fa:
    test dl, 1
L5775fd:
    jne short L577608
L5775ff:
    movss xmm0, dword ptr [eax]
L577603:
    movss dword ptr [ebp - 068h], xmm0
L577608:
    test dl, 2
L57760b:
    jne short L577617
L57760d:
    movss xmm0, dword ptr [eax + 4]
L577612:
    movss dword ptr [ebp - 064h], xmm0
L577617:
    test dl, 4
L57761a:
    jne short L577626
L57761c:
    movss xmm0, dword ptr [eax + 8]
L577621:
    movss dword ptr [ebp - 060h], xmm0
L577626:
    mov edx, dword ptr [ebp - 050h]
L577629:
    lea eax, [ebp - 068h]
L57762c:
    push eax
L57762d:
    push edx
L57762e:
    call fn_372f60
L577633:
    mov ebx, dword ptr [ebp - 070h]
L577636:
    mov ecx, dword ptr [ebp - 050h]
L577639:
    add dword ptr [ebp - 048h], 0ch
L57763d:
    inc ecx
L57763e:
    mov dword ptr [ebp - 050h], ecx
L577641:
    cmp ecx, dword ptr [ebp + 0ch]
L577644:
    jl near ptr L5773a0
L57764a:
    pop edi
L57764b:
    mov ecx, dword ptr [ebp - 4]
L57764e:
    pop esi
L57764f:
    xor ecx, ebp
L577651:
    pop ebx
L577652:
    call @__security_check_cookie@4
L577657:
    mov esp, ebp
L577659:
    pop ebp
L57765a:
    ret 018h
vector_spline ENDP
END
