.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_17ee80:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN fn_36c4b0:NEAR
EXTERN fn_384460:NEAR
EXTERN fn_38b870:NEAR
EXTERN fn_38c440:NEAR
EXTERN fn_38cd00:NEAR
EXTERN fn_974fe0:NEAR
EXTERN fn_97a7a0:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN ref_e9a51c:DWORD
.code
PUBLIC copy_reverse_qangle
copy_reverse_qangle PROC
L588230:
    push ebp
L588231:
    mov ebp, esp
L588233:
    sub esp, 058h
L588236:
    push ebx
L588237:
    xor ebx, ebx
L588239:
    push esi
L58823a:
    mov esi, dword ptr [ebp + 8]
L58823d:
    push edi
L58823e:
    mov edi, dword ptr [esi + 074h]
L588241:
    push edi
L588242:
    mov dword ptr [ebp - 8], ecx
L588245:
    push ebx
L588246:
    lea ecx, [ebp - 044h]
L588249:
    mov dword ptr [ebp - 058h], ebx
L58824c:
    mov dword ptr [ebp - 054h], ebx
L58824f:
    mov dword ptr [ebp - 050h], ebx
L588252:
    mov dword ptr [ebp - 048h], ebx
L588255:
    mov dword ptr [ebp - 044h], ebx
L588258:
    mov dword ptr [ebp - 040h], ebx
L58825b:
    mov dword ptr [ebp - 03ch], ebx
L58825e:
    mov dword ptr [ebp - 034h], ebx
L588261:
    mov dword ptr [ebp - 030h], ebx
L588264:
    mov dword ptr [ebp - 02ch], ebx
L588267:
    mov dword ptr [ebp - 028h], ebx
L58826a:
    mov dword ptr [ebp - 024h], ebx
L58826d:
    mov dword ptr [ebp - 020h], ebx
L588270:
    mov dword ptr [ebp - 0ch], edi
L588273:
    mov dword ptr [ebp - 038h], ebx
L588276:
    call fn_17ee80
L58827b:
    push edi
L58827c:
    push ebx
L58827d:
    lea ecx, [ebp - 058h]
L588280:
    mov dword ptr [ebp - 04ch], ebx
L588283:
    call fn_36c4b0
L588288:
    mov eax, dword ptr [esi]
L58828a:
    mov edx, dword ptr [eax + 0d0h]
L588290:
    mov ecx, esi
L588292:
    call edx
L588294:
    test al, al
L588296:
    je short L5882ca
L588298:
    xor eax, eax
L58829a:
    cmp edi, ebx
L58829c:
    jle near ptr L588467
L5882a2:
    mov ecx, dword ptr [ebp - 044h]
L5882a5:
    lea ecx, [ecx + edi*4 - 4]
L5882a9:
    db 08dh,0a4h,024h,0,0,0,0 ; alignment nop
L5882b0:
    mov edx, dword ptr [esi + 068h]
L5882b3:
    mov ebx, dword ptr [ebp + 0ch]
L5882b6:
    sub ebx, dword ptr [edx + eax*4]
L5882b9:
    inc eax
L5882ba:
    mov dword ptr [ecx], ebx
L5882bc:
    sub ecx, 4
L5882bf:
    cmp eax, edi
L5882c1:
    jl short L5882b0
L5882c3:
    xor ebx, ebx
L5882c5:
    jmp near ptr L588467
L5882ca:
    xor ecx, ecx
L5882cc:
    cmp edi, 4
L5882cf:
    jl near ptr L5883c3
L5882d5:
    mov eax, dword ptr [ebp - 044h]
L5882d8:
    lea edx, [eax + edi*4 - 8]
L5882dc:
    mov dword ptr [ebp + 8], edx
L5882df:
    mov edx, dword ptr [ebp - 058h]
L5882e2:
    lea eax, [edi + edi*2]
L5882e5:
    mov dword ptr [ebp - 4], ebx
L5882e8:
    lea eax, [edx + eax*4 - 4]
L5882ec:
    db 08dh,064h,024h,0 ; alignment nop
L5882f0:
    mov edx, dword ptr [esi + 068h]
L5882f3:
    mov edi, dword ptr [ebp + 0ch]
L5882f6:
    sub edi, dword ptr [edx + ecx*4]
L5882f9:
    mov edx, dword ptr [ebp + 8]
L5882fc:
    mov dword ptr [edx + 4], edi
L5882ff:
    mov edx, dword ptr [esi + 098h]
L588305:
    fld dword ptr [ebx + edx]
L588308:
    add ecx, 4
L58830b:
    fstp dword ptr [eax - 8]
L58830e:
    sub eax, 030h
L588311:
    fld dword ptr [ebx + edx + 4]
L588315:
    fstp dword ptr [eax + 02ch]
L588318:
    fld dword ptr [ebx + edx + 8]
L58831c:
    fstp dword ptr [eax + 030h]
L58831f:
    mov edx, dword ptr [esi + 068h]
L588322:
    mov edi, dword ptr [ebp + 0ch]
L588325:
    sub edi, dword ptr [edx + ecx*4 - 0ch]
L588329:
    mov edx, dword ptr [ebp + 8]
L58832c:
    mov dword ptr [edx], edi
L58832e:
    mov edx, dword ptr [esi + 098h]
L588334:
    fld dword ptr [ebx + edx + 0ch]
L588338:
    lea ebx, [ebx + edx + 0ch]
L58833c:
    fstp dword ptr [eax + 01ch]
L58833f:
    fld dword ptr [ebx + 4]
L588342:
    fstp dword ptr [eax + 020h]
L588345:
    fld dword ptr [ebx + 8]
L588348:
    mov ebx, dword ptr [ebp - 4]
L58834b:
    fstp dword ptr [eax + 024h]
L58834e:
    mov edx, dword ptr [esi + 068h]
L588351:
    mov edi, dword ptr [ebp + 0ch]
L588354:
    sub edi, dword ptr [edx + ecx*4 - 8]
L588358:
    mov edx, dword ptr [ebp + 8]
L58835b:
    mov dword ptr [edx - 4], edi
L58835e:
    mov edi, dword ptr [esi + 098h]
L588364:
    mov edx, dword ptr [ebp - 4]
L588367:
    fld dword ptr [edx + edi + 018h]
L58836b:
    lea edx, [edx + edi + 018h]
L58836f:
    fstp dword ptr [eax + 010h]
L588372:
    add ebx, 030h
L588375:
    fld dword ptr [edx + 4]
L588378:
    mov dword ptr [ebp - 4], ebx
L58837b:
    fstp dword ptr [eax + 014h]
L58837e:
    fld dword ptr [edx + 8]
L588381:
    fstp dword ptr [eax + 018h]
L588384:
    mov edx, dword ptr [esi + 068h]
L588387:
    mov edi, dword ptr [ebp + 0ch]
L58838a:
    sub edi, dword ptr [edx + ecx*4 - 4]
L58838e:
    mov edx, dword ptr [ebp + 8]
L588391:
    sub dword ptr [ebp + 8], 010h
L588395:
    mov dword ptr [edx - 8], edi
L588398:
    mov edx, dword ptr [esi + 098h]
L58839e:
    fld dword ptr [ebx + edx - 0ch]
L5883a2:
    mov edi, dword ptr [ebp - 0ch]
L5883a5:
    fstp dword ptr [eax + 4]
L5883a8:
    fld dword ptr [ebx + edx - 8]
L5883ac:
    fstp dword ptr [eax + 8]
L5883af:
    fld dword ptr [ebx + edx - 4]
L5883b3:
    lea edx, [edi - 3]
L5883b6:
    fstp dword ptr [eax + 0ch]
L5883b9:
    cmp ecx, edx
L5883bb:
    jl near ptr L5882f0
L5883c1:
    xor ebx, ebx
L5883c3:
    cmp ecx, edi
L5883c5:
    jge short L58842f
L5883c7:
    mov edx, dword ptr [ebp - 044h]
L5883ca:
    lea eax, [ecx + ecx*2]
L5883cd:
    add eax, eax
L5883cf:
    add eax, eax
L5883d1:
    mov dword ptr [ebp - 4], eax
L5883d4:
    mov eax, edi
L5883d6:
    sub eax, ecx
L5883d8:
    lea edx, [edx + eax*4 - 4]
L5883dc:
    mov dword ptr [ebp + 8], edx
L5883df:
    mov edx, dword ptr [ebp - 058h]
L5883e2:
    lea eax, [eax + eax*2]
L5883e5:
    lea edx, [edx + eax*4 - 4]
L5883e9:
    db 08dh,0a4h,024h,0,0,0,0 ; alignment nop
L5883f0:
    mov eax, dword ptr [esi + 068h]
L5883f3:
    mov ebx, dword ptr [ebp + 0ch]
L5883f6:
    sub ebx, dword ptr [eax + ecx*4]
L5883f9:
    mov eax, dword ptr [ebp + 8]
L5883fc:
    sub dword ptr [ebp + 8], 4
L588400:
    mov dword ptr [eax], ebx
L588402:
    mov eax, dword ptr [esi + 098h]
L588408:
    mov ebx, dword ptr [ebp - 4]
L58840b:
    fld dword ptr [ebx + eax]
L58840e:
    inc ecx
L58840f:
    fstp dword ptr [edx - 8]
L588412:
    add ebx, 0ch
L588415:
    fld dword ptr [ebx + eax - 8]
L588419:
    sub edx, 0ch
L58841c:
    fstp dword ptr [edx + 8]
L58841f:
    mov dword ptr [ebp - 4], ebx
L588422:
    fld dword ptr [ebx + eax - 4]
L588426:
    fstp dword ptr [edx + 0ch]
L588429:
    cmp ecx, edi
L58842b:
    jl short L5883f0
L58842d:
    xor ebx, ebx
L58842f:
    push ebx
L588430:
    push ebx
L588431:
    lea ecx, [ebp - 01ch]
L588434:
    call fn_97a7a0
L588439:
    mov edx, dword ptr [ebp - 8]
L58843c:
    lea ecx, [ebp - 01ch]
L58843f:
    push ecx
L588440:
    mov ecx, dword ptr [edx + 0c0h]
L588446:
    call fn_384460
L58844b:
    cmp dword ptr [ebp - 014h], ebx
L58844e:
    jl short L588467
L588450:
    mov eax, dword ptr [ebp - 01ch]
L588453:
    cmp eax, ebx
L588455:
    je short L588467
L588457:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L58845d:
    mov ecx, dword ptr [ecx]
L58845f:
    mov edx, dword ptr [ecx]
L588461:
    push eax
L588462:
    mov eax, dword ptr [edx + 014h]
L588465:
    call eax
L588467:
    mov eax, dword ptr [esi + 05ch]
L58846a:
    cmp eax, ebx
L58846c:
    je near ptr L5884f3
L588472:
    mov ecx, dword ptr [ref_e9a51c]
L588478:
    mov edx, dword ptr [ecx]
L58847a:
    mov eax, dword ptr [eax + 078h]
L58847d:
    mov edx, dword ptr [edx + 048h]
L588480:
    push eax
L588481:
    call edx
L588483:
    test eax, eax
L588485:
    setne al
L588488:
    cmp al, bl
L58848a:
    je short L5884f3
L58848c:
    cmp dword ptr [esi + 08ch], edi
L588492:
    jne short L5884f3
L588494:
    mov dword ptr [ebp - 024h], ebx
L588497:
    cmp edi, ebx
L588499:
    je short L5884cd
L58849b:
    jle short L5884a6
L58849d:
    push edi
L58849e:
    lea ecx, [ebp - 030h]
L5884a1:
    call fn_2bdbd0
L5884a6:
    mov eax, dword ptr [ebp - 024h]
L5884a9:
    add eax, edi
L5884ab:
    mov dword ptr [ebp - 024h], eax
L5884ae:
    sub eax, edi
L5884b0:
    cmp eax, ebx
L5884b2:
    jle short L5884cd
L5884b4:
    cmp edi, ebx
L5884b6:
    jle short L5884cd
L5884b8:
    add eax, eax
L5884ba:
    add eax, eax
L5884bc:
    push eax
L5884bd:
    mov eax, dword ptr [ebp - 030h]
L5884c0:
    push eax
L5884c1:
    lea ecx, [eax + edi*4]
L5884c4:
    push ecx
L5884c5:
    call fn_974fe0
L5884ca:
    add esp, 0ch
L5884cd:
    xor eax, eax
L5884cf:
    cmp edi, ebx
L5884d1:
    jle short L5884f3
L5884d3:
    mov edx, dword ptr [ebp - 030h]
L5884d6:
    lea ecx, [edx + edi*4 - 4]
L5884da:
    db 08dh,09bh,0,0,0,0 ; alignment nop
L5884e0:
    mov edx, dword ptr [esi + 080h]
L5884e6:
    mov edx, dword ptr [edx + eax*4]
L5884e9:
    mov dword ptr [ecx], edx
L5884eb:
    inc eax
L5884ec:
    sub ecx, 4
L5884ef:
    cmp eax, edi
L5884f1:
    jl short L5884e0
L5884f3:
    mov eax, dword ptr [ebp - 038h]
L5884f6:
    mov ecx, dword ptr [ebp - 044h]
L5884f9:
    mov edi, dword ptr [ebp - 8]
L5884fc:
    push eax
L5884fd:
    push ecx
L5884fe:
    lea ecx, [edi + 068h]
L588501:
    call fn_38cd00
L588506:
    mov edx, dword ptr [ebp - 04ch]
L588509:
    mov eax, dword ptr [ebp - 058h]
L58850c:
    push edx
L58850d:
    push eax
L58850e:
    lea ecx, [edi + 098h]
L588514:
    call fn_38c440
L588519:
    mov ecx, dword ptr [ebp - 024h]
L58851c:
    mov edx, dword ptr [ebp - 030h]
L58851f:
    push ecx
L588520:
    push edx
L588521:
    lea ecx, [edi + 080h]
L588527:
    call fn_38b870
L58852c:
    mov eax, dword ptr [esi + 060h]
L58852f:
    mov dword ptr [edi + 060h], eax
L588532:
    mov cl, byte ptr [esi + 064h]
L588535:
    mov byte ptr [edi + 064h], cl
L588538:
    mov dl, byte ptr [esi + 065h]
L58853b:
    mov byte ptr [edi + 065h], dl
L58853e:
    mov eax, dword ptr [esi]
L588540:
    mov edx, dword ptr [eax + 0d0h]
L588546:
    mov ecx, esi
L588548:
    call edx
L58854a:
    test al, al
L58854c:
    je short L58855a
L58854e:
    mov eax, dword ptr [edi]
L588550:
    mov edx, dword ptr [eax + 0c8h]
L588556:
    mov ecx, edi
L588558:
    call edx
L58855a:
    cmp dword ptr [ebp - 028h], ebx
L58855d:
    jl short L588576
L58855f:
    mov eax, dword ptr [ebp - 030h]
L588562:
    cmp eax, ebx
L588564:
    je short L588576
L588566:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L58856c:
    mov ecx, dword ptr [ecx]
L58856e:
    mov edx, dword ptr [ecx]
L588570:
    push eax
L588571:
    mov eax, dword ptr [edx + 014h]
L588574:
    call eax
L588576:
    cmp dword ptr [ebp - 03ch], ebx
L588579:
    jl short L588592
L58857b:
    mov eax, dword ptr [ebp - 044h]
L58857e:
    cmp eax, ebx
L588580:
    je short L588592
L588582:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L588588:
    mov ecx, dword ptr [ecx]
L58858a:
    mov edx, dword ptr [ecx]
L58858c:
    push eax
L58858d:
    mov eax, dword ptr [edx + 014h]
L588590:
    call eax
L588592:
    cmp dword ptr [ebp - 050h], ebx
L588595:
    jl short L5885ae
L588597:
    mov eax, dword ptr [ebp - 058h]
L58859a:
    cmp eax, ebx
L58859c:
    je short L5885ae
L58859e:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L5885a4:
    mov ecx, dword ptr [ecx]
L5885a6:
    mov edx, dword ptr [ecx]
L5885a8:
    push eax
L5885a9:
    mov eax, dword ptr [edx + 014h]
L5885ac:
    call eax
L5885ae:
    pop edi
L5885af:
    pop esi
L5885b0:
    pop ebx
L5885b1:
    mov esp, ebp
L5885b3:
    pop ebp
L5885b4:
    ret 8
copy_reverse_qangle ENDP
END
