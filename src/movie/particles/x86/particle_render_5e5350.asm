.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ParticleManager :DWORD
EXTERN CheckOperator :NEAR
EXTERN Float100 :DWORD
EXTERN FloatNeg100 :DWORD
EXTERN ProfileFlag :DWORD
EXTERN ProfileCounter :DWORD
EXTERN __imp__g_VProfCurrentProfile :DWORD
EXTERN ProfileName :DWORD
EXTERN __imp_?FindOrCreateCounter@CVProfile@@QAEPAHPBDW4CounterGroup_t@@@Z :DWORD
EXTERN ProfileCleanup :NEAR
EXTERN _atexit :NEAR
.code
PUBLIC _IfmParticleRender
_IfmParticleRender PROC
loc_105e5350:
    push ebp
loc_105e5351:
    mov ebp, esp
loc_105e5353:
    sub esp, 018h
loc_105e5356:
    push edi
loc_105e5357:
    mov edi, ecx
loc_105e5359:
    mov eax, dword ptr [edi + 060h]
loc_105e535c:
    test eax, eax
loc_105e535e:
    je loc_105e5602
loc_105e5364:
    mov ecx, dword ptr [ParticleManager]
loc_105e536a:
    movss xmm0, dword ptr [eax + 03fch]
loc_105e5372:
    movss xmm1, dword ptr [edi + 050h]
loc_105e5377:
    addss xmm0, dword ptr [ecx + 0158h]
loc_105e537f:
    comiss xmm1, xmm0
loc_105e5382:
    jbe loc_105e5387
loc_105e5384:
    movaps xmm0, xmm1
loc_105e5387:
    cmp dword ptr [edi + 044h], 0
loc_105e538b:
    push ebx
loc_105e538c:
    push esi
loc_105e538d:
    mov esi, dword ptr [ebp + 8]
loc_105e5390:
    movss dword ptr [edi + 050h], xmm0
loc_105e5395:
    je loc_105e557e
loc_105e539b:
    movss xmm0, dword ptr [eax + 0250h]
loc_105e53a3:
    mov ecx, dword ptr [ebp + 0ch]
loc_105e53a6:
    mulss xmm0, dword ptr [ecx]
loc_105e53aa:
    movss dword ptr [ebp - 018h], xmm0
loc_105e53af:
    movss xmm0, dword ptr [eax + 0254h]
loc_105e53b7:
    mulss xmm0, dword ptr [ecx + 4]
loc_105e53bc:
    movss dword ptr [ebp - 014h], xmm0
loc_105e53c1:
    movss xmm0, dword ptr [eax + 0258h]
loc_105e53c9:
    mulss xmm0, dword ptr [ecx + 8]
loc_105e53ce:
    movss dword ptr [ebp - 010h], xmm0
loc_105e53d3:
    movss xmm0, dword ptr [eax + 025ch]
loc_105e53db:
    mulss xmm0, dword ptr [ecx + 0ch]
loc_105e53e0:
    movss dword ptr [ebp - 0ch], xmm0
loc_105e53e5:
    test byte ptr [eax + 053eh], 1
loc_105e53ec:
    jne loc_105e53f2
loc_105e53ee:
    xor eax, eax
loc_105e53f0:
    jmp loc_105e53f8
loc_105e53f2:
    mov eax, dword ptr [eax + 024ch]
loc_105e53f8:
    mov edx, dword ptr [eax]
loc_105e53fa:
    mov ecx, eax
loc_105e53fc:
    mov eax, dword ptr [edx + 044h]
loc_105e53ff:
    call eax
loc_105e5401:
    mov cl, 1
loc_105e5403:
    cmp byte ptr [ebp + 010h], cl
loc_105e5406:
    jne loc_105e540e
loc_105e5408:
    test al, al
loc_105e540a:
    jne loc_105e540e
loc_105e540c:
    xor cl, cl
loc_105e540e:
    cmp byte ptr [ebp + 014h], 1
loc_105e5412:
    jne loc_105e541c
loc_105e5414:
    cmp al, 1
loc_105e5416:
    je loc_105e557e
loc_105e541c:
    cmp cl, 1
loc_105e541f:
    jne loc_105e557e
loc_105e5425:
    mov ecx, dword ptr [edi + 060h]
loc_105e5428:
    mov eax, dword ptr [ecx + 0448h]
loc_105e542e:
    mov dword ptr [ebp - 4], eax
loc_105e5431:
    mov dword ptr [ebp + 8], 0
loc_105e5438:
    test eax, eax
loc_105e543a:
    jle loc_105e557e
loc_105e5440:
    mov ebx, dword ptr [ebp + 8]
loc_105e5443:
    mov edx, dword ptr [edi + 060h]
loc_105e5446:
    mov eax, dword ptr [edx + 043ch]
loc_105e544c:
    add ebx, ebx
loc_105e544e:
    push 0
loc_105e5450:
    lea ecx, [ebp - 8]
loc_105e5453:
    add ebx, ebx
loc_105e5455:
    mov edx, dword ptr [ebx + eax]
loc_105e5458:
    push ecx
loc_105e5459:
    push edx
loc_105e545a:
    mov ecx, edi
loc_105e545c:
    call CheckOperator
loc_105e5461:
    test al, al
loc_105e5463:
    je loc_105e556e
loc_105e5469:
    mov eax, dword ptr [edi + 060h]
loc_105e546c:
    cmp byte ptr [eax + 03d9h], 0
loc_105e5473:
    je loc_105e5548
loc_105e5479:
    mov eax, dword ptr [esi]
loc_105e547b:
    mov edx, dword ptr [eax + 050h]
loc_105e547e:
    push 0
loc_105e5480:
    mov ecx, esi
loc_105e5482:
    call edx
loc_105e5484:
    mov eax, dword ptr [esi]
loc_105e5486:
    mov edx, dword ptr [eax + 054h]
loc_105e5489:
    mov ecx, esi
loc_105e548b:
    call edx
loc_105e548d:
    mov eax, dword ptr [esi]
loc_105e548f:
    mov edx, dword ptr [eax + 07ch]
loc_105e5492:
    mov ecx, esi
loc_105e5494:
    call edx
loc_105e5496:
    mov eax, dword ptr [esi]
loc_105e5498:
    mov edx, dword ptr [eax + 050h]
loc_105e549b:
    push 1
loc_105e549d:
    mov ecx, esi
loc_105e549f:
    call edx
loc_105e54a1:
    mov eax, dword ptr [esi]
loc_105e54a3:
    mov edx, dword ptr [eax + 054h]
loc_105e54a6:
    mov ecx, esi
loc_105e54a8:
    call edx
loc_105e54aa:
    mov eax, dword ptr [esi]
loc_105e54ac:
    mov edx, dword ptr [eax + 07ch]
loc_105e54af:
    mov ecx, esi
loc_105e54b1:
    call edx
loc_105e54b3:
    movsd xmm0, qword ptr [Float100]
loc_105e54bb:
    movsd xmm1, qword ptr [FloatNeg100]
loc_105e54c3:
    mov eax, dword ptr [esi]
loc_105e54c5:
    mov edx, dword ptr [eax + 080h]
loc_105e54cb:
    sub esp, 030h
loc_105e54ce:
    movsd qword ptr [esp + 028h], xmm0
loc_105e54d4:
    movsd qword ptr [esp + 020h], xmm1
loc_105e54da:
    movsd qword ptr [esp + 018h], xmm0
loc_105e54e0:
    movsd qword ptr [esp + 010h], xmm0
loc_105e54e6:
    movsd qword ptr [esp + 8], xmm1
loc_105e54ec:
    mov ecx, esi
loc_105e54ee:
    movsd qword ptr [esp], xmm1
loc_105e54f3:
    call edx
loc_105e54f5:
    mov eax, dword ptr [edi + 060h]
loc_105e54f8:
    mov ecx, dword ptr [eax + 043ch]
loc_105e54fe:
    mov eax, dword ptr [eax + 04c8h]
loc_105e5504:
    mov eax, dword ptr [ebx + eax]
loc_105e5507:
    add eax, dword ptr [edi + 084h]
loc_105e550d:
    mov ecx, dword ptr [ecx + ebx]
loc_105e5510:
    mov edx, dword ptr [ecx]
loc_105e5512:
    mov edx, dword ptr [edx + 034h]
loc_105e5515:
    push eax
loc_105e5516:
    lea eax, [ebp - 018h]
loc_105e5519:
    push eax
loc_105e551a:
    push edi
loc_105e551b:
    push esi
loc_105e551c:
    call edx
loc_105e551e:
    mov eax, dword ptr [esi]
loc_105e5520:
    mov edx, dword ptr [eax + 050h]
loc_105e5523:
    push 0
loc_105e5525:
    mov ecx, esi
loc_105e5527:
    call edx
loc_105e5529:
    mov eax, dword ptr [esi]
loc_105e552b:
    mov edx, dword ptr [eax + 058h]
loc_105e552e:
    mov ecx, esi
loc_105e5530:
    call edx
loc_105e5532:
    mov eax, dword ptr [esi]
loc_105e5534:
    mov edx, dword ptr [eax + 050h]
loc_105e5537:
    push 1
loc_105e5539:
    mov ecx, esi
loc_105e553b:
    call edx
loc_105e553d:
    mov eax, dword ptr [esi]
loc_105e553f:
    mov edx, dword ptr [eax + 058h]
loc_105e5542:
    mov ecx, esi
loc_105e5544:
    call edx
loc_105e5546:
    jmp loc_105e556e
loc_105e5548:
    mov ecx, dword ptr [eax + 043ch]
loc_105e554e:
    mov eax, dword ptr [eax + 04c8h]
loc_105e5554:
    mov eax, dword ptr [ebx + eax]
loc_105e5557:
    add eax, dword ptr [edi + 084h]
loc_105e555d:
    mov ecx, dword ptr [ecx + ebx]
loc_105e5560:
    mov edx, dword ptr [ecx]
loc_105e5562:
    mov edx, dword ptr [edx + 034h]
loc_105e5565:
    push eax
loc_105e5566:
    lea eax, [ebp - 018h]
loc_105e5569:
    push eax
loc_105e556a:
    push edi
loc_105e556b:
    push esi
loc_105e556c:
    call edx
loc_105e556e:
    mov eax, dword ptr [ebp + 8]
loc_105e5571:
    inc eax
loc_105e5572:
    mov dword ptr [ebp + 8], eax
loc_105e5575:
    cmp eax, dword ptr [ebp - 4]
loc_105e5578:
    jl loc_105e5440
loc_105e557e:
    mov ebx, dword ptr [edi + 0a4h]
loc_105e5584:
    test ebx, ebx
loc_105e5586:
    je loc_105e55ee
loc_105e5588:
    jmp loc_105e5590
loc_105e558a:
    db 08dh, 09bh, 0, 0, 0, 0 ; six-byte alignment nop
loc_105e5590:
    test byte ptr [ProfileFlag], 1
loc_105e5597:
    jne loc_105e55c5
loc_105e5599:
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
loc_105e559f:
    or dword ptr [ProfileFlag], 1
loc_105e55a6:
    push 0
loc_105e55a8:
    push OFFSET ProfileName
loc_105e55ad:
    call dword ptr [__imp_?FindOrCreateCounter@CVProfile@@QAEPAHPBDW4CounterGroup_t@@@Z]
loc_105e55b3:
    push OFFSET ProfileCleanup
loc_105e55b8:
    mov dword ptr [ProfileCounter], eax
loc_105e55bd:
    call _atexit
loc_105e55c2:
    add esp, 4
loc_105e55c5:
    mov eax, dword ptr [ProfileCounter]
loc_105e55ca:
    inc dword ptr [eax]
loc_105e55cc:
    mov eax, dword ptr [ebp + 018h]
loc_105e55cf:
    mov ecx, dword ptr [ebp + 014h]
loc_105e55d2:
    mov edx, dword ptr [ebp + 010h]
loc_105e55d5:
    push eax
loc_105e55d6:
    mov eax, dword ptr [ebp + 0ch]
loc_105e55d9:
    push ecx
loc_105e55da:
    push edx
loc_105e55db:
    push eax
loc_105e55dc:
    push esi
loc_105e55dd:
    mov ecx, ebx
loc_105e55df:
    call _IfmParticleRender
loc_105e55e4:
    mov ebx, dword ptr [ebx + 088h]
loc_105e55ea:
    test ebx, ebx
loc_105e55ec:
    jne loc_105e5590
loc_105e55ee:
    mov ecx, dword ptr [edi + 03a0h]
loc_105e55f4:
    pop esi
loc_105e55f5:
    pop ebx
loc_105e55f6:
    test ecx, ecx
loc_105e55f8:
    je loc_105e5602
loc_105e55fa:
    mov edx, dword ptr [ecx]
loc_105e55fc:
    mov eax, dword ptr [edx + 030h]
loc_105e55ff:
    push edi
loc_105e5600:
    call eax
loc_105e5602:
    pop edi
loc_105e5603:
    mov esp, ebp
loc_105e5605:
    pop ebp
loc_105e5606:
    ret 014h
_IfmParticleRender ENDP
END


