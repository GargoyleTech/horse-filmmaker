; DmeTime round filter, RVA 58a270; recovered instruction mnemonics.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
SecurityCookie TEXTEQU <___security_cookie>
EXTERN SecurityCookie:DWORD
Allocator TEXTEQU <__imp__g_pMemAlloc>
EXTERN Allocator:DWORD
GetTimeValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VDmeTime_t@@@@QBEABVDmeTime_t@@V2@@Z>
EXTERN GetTimeValue:NEAR
MultiplyTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
EXTERN MultiplyTime:NEAR
TimeBezierSample TEXTEQU <_MovieObjectsTimeBezierSample>
EXTERN TimeBezierSample:NEAR
GrowTime TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTime:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
FractionTime TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN FractionTime:NEAR
SetTime TEXTEQU <?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z>
EXTERN SetTime:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
FloatThree SEGMENT DWORD READONLY 'DATA'
FloatThree_value DD 040400000h
FloatThree ENDS
ThirdA SEGMENT DWORD READONLY 'DATA'
ThirdA_value DQ 03fd5555560000000h
ThirdA ENDS
TwoThirdA SEGMENT DWORD READONLY 'DATA'
TwoThirdA_value DQ 03fe5555550000000h
TwoThirdA ENDS
Epsilon SEGMENT DWORD READONLY 'DATA'
Epsilon_value DD 038d1b717h
Epsilon ENDS
TwoThirdB SEGMENT DWORD READONLY 'DATA'
TwoThirdB_value DQ 03fe5555560000000h
TwoThirdB ENDS
ThirdB SEGMENT DWORD READONLY 'DATA'
ThirdB_value DQ 03fd5555540000000h
ThirdB ENDS
DoubleHalf SEGMENT DWORD READONLY 'DATA'
DoubleHalf_value DQ 03fe0000000000000h
DoubleHalf ENDS
FloatOne SEGMENT DWORD READONLY 'DATA'
FloatOne_value DD 03f800000h
FloatOne ENDS
.code
PUBLIC _MovieObjectsTimeRoundFilter
_MovieObjectsTimeRoundFilter PROC
L1058A270:
    push ebp
L1058A271:
    mov ebp, esp
L1058A273:
    sub esp, 08ch
L1058A279:
    mov eax, dword ptr [SecurityCookie]
L1058A27E:
    xor eax, ebp
L1058A280:
    mov dword ptr [ebp - 4], eax
L1058A283:
    mov eax, dword ptr [ebp + 0ch]
L1058A286:
    sub eax, dword ptr [ebp + 8]
L1058A289:
    movss xmm0, dword ptr [ebp + 018h]
L1058A28E:
    push esi
L1058A28F:
    mov esi, dword ptr [ebp + 014h]
L1058A292:
    inc eax
L1058A293:
    push edi
L1058A294:
    mov edi, ecx
L1058A296:
    movss dword ptr [ebp - 08ch], xmm0
L1058A29E:
    mov dword ptr [ebp - 060h], eax
L1058A2A1:
    cmp eax, 2
L1058A2A4:
    jle near ptr L1058AA0D
L1058A2AA:
    cmp dword ptr [esi], 080000001h
L1058A2B0:
    lea ecx, [esi + 0ch]
L1058A2B3:
    sete al
L1058A2B6:
    cmp dword ptr [ecx], 07fffffffh
L1058A2BC:
    mov dword ptr [ebp - 044h], ecx
L1058A2BF:
    sete cl
L1058A2C2:
    mov byte ptr [ebp - 049h], al
L1058A2C5:
    mov byte ptr [ebp - 04ah], cl
L1058A2C8:
    test al, al
L1058A2CA:
    je short L1058A2D4
L1058A2CC:
    test cl, cl
L1058A2CE:
    jne near ptr L1058AA0D
L1058A2D4:
    mov eax, dword ptr [esi]
L1058A2D6:
    push ebx
L1058A2D7:
    push eax
L1058A2D8:
    mov ecx, edi
L1058A2DA:
    call GetTimeValue
L1058A2DF:
    mov ecx, dword ptr [eax]
L1058A2E1:
    mov edx, dword ptr [esi + 4]
L1058A2E4:
    lea eax, [esi + 4]
L1058A2E7:
    mov dword ptr [ebp - 014h], ecx
L1058A2EA:
    push edx
L1058A2EB:
    mov ecx, edi
L1058A2ED:
    mov dword ptr [ebp - 05ch], eax
L1058A2F0:
    call GetTimeValue
L1058A2F5:
    mov eax, dword ptr [eax]
L1058A2F7:
    mov ecx, dword ptr [esi + 8]
L1058A2FA:
    mov dword ptr [ebp - 010h], eax
L1058A2FD:
    lea eax, [esi + 8]
L1058A300:
    push ecx
L1058A301:
    mov ecx, edi
L1058A303:
    mov dword ptr [ebp - 058h], eax
L1058A306:
    call GetTimeValue
L1058A30B:
    mov edx, dword ptr [eax]
L1058A30D:
    mov eax, dword ptr [ebp - 044h]
L1058A310:
    mov ecx, dword ptr [eax]
L1058A312:
    push ecx
L1058A313:
    mov ecx, edi
L1058A315:
    mov dword ptr [ebp - 0ch], edx
L1058A318:
    call GetTimeValue
L1058A31D:
    mov edx, dword ptr [eax]
L1058A31F:
    mov eax, dword ptr [Allocator]
L1058A324:
    mov ecx, dword ptr [eax]
L1058A326:
    mov dword ptr [ebp - 8], edx
L1058A329:
    mov edx, dword ptr [ecx]
L1058A32B:
    mov eax, dword ptr [edx + 4]
L1058A32E:
    push 020h
L1058A330:
    mov dword ptr [ebp - 084h], 8
L1058A33A:
    mov dword ptr [ebp - 080h], 0
L1058A341:
    call eax
L1058A343:
    mov ecx, dword ptr [Allocator]
L1058A349:
    mov ecx, dword ptr [ecx]
L1058A34B:
    mov edx, dword ptr [ecx]
L1058A34D:
    mov ebx, eax
L1058A34F:
    xor eax, eax
L1058A351:
    mov dword ptr [ebp - 07ch], eax
L1058A354:
    mov dword ptr [ebp - 06ch], eax
L1058A357:
    mov eax, dword ptr [edx + 4]
L1058A35A:
    push 020h
L1058A35C:
    mov dword ptr [ebp - 088h], ebx
L1058A362:
    mov dword ptr [ebp - 078h], ebx
L1058A365:
    mov dword ptr [ebp - 070h], 8
L1058A36C:
    call eax
L1058A36E:
    mov ecx, dword ptr [ebp + 010h]
L1058A371:
    movss xmm0, dword ptr [FloatThree_value]
L1058A379:
    push ecx
L1058A37A:
    lea edx, [ebp - 03ch]
L1058A37D:
    mov dword ptr [ebp - 048h], ecx
L1058A380:
    movss dword ptr [esp], xmm0
L1058A385:
    push edx
L1058A386:
    lea ecx, [ebp - 048h]
L1058A389:
    mov dword ptr [ebp - 074h], eax
L1058A38C:
    mov dword ptr [ebp - 068h], 0
L1058A393:
    mov dword ptr [ebp - 064h], eax
L1058A396:
    call MultiplyTime
L1058A39B:
    mov eax, dword ptr [esi]
L1058A39D:
    mov ecx, dword ptr [ebp - 05ch]
L1058A3A0:
    cmp dword ptr [ecx], eax
L1058A3A2:
    jle near ptr L1058A583
L1058A3A8:
    mov edx, dword ptr [ebp + 010h]
L1058A3AB:
    lea ecx, [eax + 1]
L1058A3AE:
    mov dword ptr [ebp - 050h], ecx
L1058A3B1:
    lea eax, [edx + eax - 1]
L1058A3B5:
    inc ecx
L1058A3B6:
    mov dword ptr [ebp - 040h], eax
L1058A3B9:
    cmp eax, ecx
L1058A3BB:
    jg short L1058A3C0
L1058A3BD:
    mov dword ptr [ebp - 040h], ecx
L1058A3C0:
    lea eax, [ebp - 040h]
L1058A3C3:
    mov ebx, dword ptr [eax]
L1058A3C5:
    mov eax, dword ptr [ebp - 050h]
L1058A3C8:
    push eax
L1058A3C9:
    mov ecx, edi
L1058A3CB:
    call GetTimeValue
L1058A3D0:
    mov ecx, dword ptr [eax]
L1058A3D2:
    mov dword ptr [ebp - 03ch], ecx
L1058A3D5:
    push ebx
L1058A3D6:
    mov ecx, edi
L1058A3D8:
    call GetTimeValue
L1058A3DD:
    mov edx, dword ptr [ebp - 05ch]
L1058A3E0:
    movd xmm0, dword ptr [edx]
L1058A3E4:
    mov ecx, dword ptr [eax]
L1058A3E6:
    mov eax, dword ptr [esi]
L1058A3E8:
    xorps xmm1, xmm1
L1058A3EB:
    cvtdq2pd xmm0, xmm0
L1058A3EF:
    mulsd xmm0, qword ptr [ThirdA_value]
L1058A3F7:
    cvtsi2sd xmm1, eax
L1058A3FB:
    mulsd xmm1, qword ptr [TwoThirdA_value]
L1058A403:
    addsd xmm0, xmm1
L1058A407:
    cvttsd2si edx, xmm0
L1058A40B:
    mov dword ptr [ebp - 040h], edx
L1058A40E:
    mov edx, dword ptr [ebp - 048h]
L1058A411:
    add edx, eax
L1058A413:
    cmp dword ptr [ebp - 040h], edx
L1058A416:
    jge short L1058A41D
L1058A418:
    lea edx, [ebp - 040h]
L1058A41B:
    jmp short L1058A423
L1058A41D:
    mov dword ptr [ebp - 054h], edx
L1058A420:
    lea edx, [ebp - 054h]
L1058A423:
    sub ecx, dword ptr [ebp - 03ch]
L1058A426:
    sub ebx, dword ptr [ebp - 050h]
L1058A429:
    movss xmm0, dword ptr [Epsilon_value]
L1058A431:
    mov edx, dword ptr [edx]
L1058A433:
    xorps xmm2, xmm2
L1058A436:
    cvtsi2ss xmm2, ebx
L1058A43A:
    xorps xmm1, xmm1
L1058A43D:
    cvtsi2ss xmm1, ecx
L1058A441:
    mulss xmm2, xmm0
L1058A445:
    divss xmm1, xmm2
L1058A449:
    cvttss2si ecx, xmm1
L1058A44D:
    xorps xmm1, xmm1
L1058A450:
    cvtsi2ss xmm1, ecx
L1058A454:
    mov ecx, edx
L1058A456:
    sub ecx, eax
L1058A458:
    mov eax, dword ptr [ebp - 040h]
L1058A45B:
    xorps xmm2, xmm2
L1058A45E:
    cvtsi2ss xmm2, ecx
L1058A462:
    mulss xmm2, xmm0
L1058A466:
    mulss xmm1, xmm2
L1058A46A:
    cvttss2si ebx, xmm1
L1058A46E:
    add ebx, dword ptr [ebp - 014h]
L1058A471:
    mov dword ptr [ebp - 054h], edx
L1058A474:
    cmp edx, eax
L1058A476:
    jge short L1058A499
L1058A478:
    mov ecx, dword ptr [ebp + 010h]
L1058A47B:
    add ecx, edx
L1058A47D:
    cmp eax, ecx
L1058A47F:
    jge short L1058A486
L1058A481:
    lea eax, [ebp - 040h]
L1058A484:
    jmp short L1058A48C
L1058A486:
    mov dword ptr [ebp - 03ch], ecx
L1058A489:
    lea eax, [ebp - 03ch]
L1058A48C:
    mov eax, dword ptr [eax]
L1058A48E:
    push eax
L1058A48F:
    mov ecx, edi
L1058A491:
    call GetTimeValue
L1058A496:
    mov edx, dword ptr [ebp - 054h]
L1058A499:
    mov esi, dword ptr [esi]
L1058A49B:
    mov eax, dword ptr [ebp - 05ch]
L1058A49E:
    mov dword ptr [ebp - 020h], edx
L1058A4A1:
    mov dl, byte ptr [ebp - 04ah]
L1058A4A4:
    mov dword ptr [ebp - 024h], esi
L1058A4A7:
    test dl, dl
L1058A4A9:
    je short L1058A4DA
L1058A4AB:
    movd xmm0, dword ptr [eax]
L1058A4AF:
    xorps xmm1, xmm1
L1058A4B2:
    cvtdq2pd xmm0, xmm0
L1058A4B6:
    mulsd xmm0, qword ptr [TwoThirdB_value]
L1058A4BE:
    cvtsi2sd xmm1, esi
L1058A4C2:
    mulsd xmm1, qword ptr [ThirdB_value]
L1058A4CA:
    addsd xmm0, xmm1
L1058A4CE:
    cvttsd2si ecx, xmm0
L1058A4D2:
    mov dword ptr [ebp - 03ch], ecx
L1058A4D5:
    lea ecx, [ebp - 03ch]
L1058A4D8:
    jmp short L1058A4DC
L1058A4DA:
    mov ecx, eax
L1058A4DC:
    mov ecx, dword ptr [ecx]
L1058A4DE:
    mov dword ptr [ebp - 01ch], ecx
L1058A4E1:
    test dl, dl
L1058A4E3:
    jne short L1058A50E
L1058A4E5:
    movd xmm0, dword ptr [eax]
L1058A4E9:
    mov eax, dword ptr [ebp - 058h]
L1058A4EC:
    movd xmm1, dword ptr [eax]
L1058A4F0:
    cvtdq2pd xmm0, xmm0
L1058A4F4:
    cvtdq2pd xmm1, xmm1
L1058A4F8:
    addsd xmm0, xmm1
L1058A4FC:
    mulsd xmm0, qword ptr [DoubleHalf_value]
L1058A504:
    cvttsd2si ecx, xmm0
L1058A508:
    mov dword ptr [ebp - 03ch], ecx
L1058A50B:
    lea eax, [ebp - 03ch]
L1058A50E:
    mov eax, dword ptr [eax]
L1058A510:
    mov ecx, dword ptr [ebp - 014h]
L1058A513:
    mov dword ptr [ebp - 018h], eax
L1058A516:
    mov eax, dword ptr [ebp - 010h]
L1058A519:
    mov dword ptr [ebp - 038h], ecx
L1058A51C:
    mov dword ptr [ebp - 034h], ebx
L1058A51F:
    mov dword ptr [ebp - 030h], eax
L1058A522:
    test dl, dl
L1058A524:
    je short L1058A52B
L1058A526:
    lea eax, [ebp - 010h]
L1058A529:
    jmp short L1058A551
L1058A52B:
    movd xmm0, dword ptr [ebp - 0ch]
L1058A530:
    cvtdq2pd xmm0, xmm0
L1058A534:
    xorps xmm1, xmm1
L1058A537:
    cvtsi2sd xmm1, eax
L1058A53B:
    addsd xmm0, xmm1
L1058A53F:
    mulsd xmm0, qword ptr [DoubleHalf_value]
L1058A547:
    cvttsd2si edx, xmm0
L1058A54B:
    mov dword ptr [ebp - 03ch], edx
L1058A54E:
    lea eax, [ebp - 03ch]
L1058A551:
    mov eax, dword ptr [eax]
L1058A553:
    lea ecx, [ebp - 074h]
L1058A556:
    push ecx
L1058A557:
    lea edx, [ebp - 088h]
L1058A55D:
    push edx
L1058A55E:
    mov edx, dword ptr [ebp + 010h]
L1058A561:
    mov dword ptr [ebp - 02ch], eax
L1058A564:
    lea eax, [ebp - 038h]
L1058A567:
    push eax
L1058A568:
    lea ecx, [ebp - 024h]
L1058A56B:
    push ecx
L1058A56C:
    push edx
L1058A56D:
    call TimeBezierSample
L1058A572:
    mov ebx, dword ptr [ebp - 088h]
L1058A578:
    mov esi, dword ptr [ebp - 068h]
L1058A57B:
    mov ecx, dword ptr [ebp - 07ch]
L1058A57E:
    add esp, 014h
L1058A581:
    jmp short L1058A5B3
L1058A583:
    mov ecx, 1
L1058A588:
    mov dword ptr [ebp - 07ch], ecx
L1058A58B:
    mov dword ptr [ebp - 078h], ebx
L1058A58E:
    test ebx, ebx
L1058A590:
    je short L1058A594
L1058A592:
    mov dword ptr [ebx], eax
L1058A594:
    cmp byte ptr [ebp - 049h], 0
L1058A598:
    lea edx, [ebp - 0ch]
L1058A59B:
    jne short L1058A5A0
L1058A59D:
    lea edx, [ebp - 014h]
L1058A5A0:
    mov eax, dword ptr [ebp - 074h]
L1058A5A3:
    mov esi, ecx
L1058A5A5:
    mov dword ptr [ebp - 068h], esi
L1058A5A8:
    mov dword ptr [ebp - 064h], eax
L1058A5AB:
    test eax, eax
L1058A5AD:
    je short L1058A5B3
L1058A5AF:
    mov edx, dword ptr [edx]
L1058A5B1:
    mov dword ptr [eax], edx
L1058A5B3:
    mov eax, dword ptr [ebp - 044h]
L1058A5B6:
    mov eax, dword ptr [eax]
L1058A5B8:
    mov edx, dword ptr [ebp - 058h]
L1058A5BB:
    cmp eax, dword ptr [edx]
L1058A5BD:
    jle near ptr L1058A7A0
L1058A5C3:
    lea esi, [eax - 1]
L1058A5C6:
    sub eax, dword ptr [ebp + 010h]
L1058A5C9:
    lea ecx, [esi - 1]
L1058A5CC:
    inc eax
L1058A5CD:
    mov dword ptr [ebp - 03ch], eax
L1058A5D0:
    cmp eax, ecx
L1058A5D2:
    jl short L1058A5D7
L1058A5D4:
    mov dword ptr [ebp - 03ch], ecx
L1058A5D7:
    lea eax, [ebp - 03ch]
L1058A5DA:
    mov ebx, dword ptr [eax]
L1058A5DC:
    push esi
L1058A5DD:
    mov ecx, edi
L1058A5DF:
    call GetTimeValue
L1058A5E4:
    mov eax, dword ptr [eax]
L1058A5E6:
    push ebx
L1058A5E7:
    mov ecx, edi
L1058A5E9:
    mov dword ptr [ebp - 054h], eax
L1058A5EC:
    call GetTimeValue
L1058A5F1:
    mov ecx, dword ptr [ebp - 044h]
L1058A5F4:
    mov edx, dword ptr [eax]
L1058A5F6:
    mov eax, dword ptr [ecx]
L1058A5F8:
    mov ecx, dword ptr [ebp - 058h]
L1058A5FB:
    movd xmm1, dword ptr [ecx]
L1058A5FF:
    xorps xmm0, xmm0
L1058A602:
    cvtsi2sd xmm0, eax
L1058A606:
    mulsd xmm0, qword ptr [TwoThirdA_value]
L1058A60E:
    cvtdq2pd xmm1, xmm1
L1058A612:
    mulsd xmm1, qword ptr [ThirdA_value]
L1058A61A:
    addsd xmm0, xmm1
L1058A61E:
    cvttsd2si ecx, xmm0
L1058A622:
    mov dword ptr [ebp - 040h], ecx
L1058A625:
    mov ecx, eax
L1058A627:
    sub ecx, dword ptr [ebp - 048h]
L1058A62A:
    cmp dword ptr [ebp - 040h], ecx
L1058A62D:
    jle short L1058A634
L1058A62F:
    lea ecx, [ebp - 040h]
L1058A632:
    jmp short L1058A63A
L1058A634:
    mov dword ptr [ebp - 03ch], ecx
L1058A637:
    lea ecx, [ebp - 03ch]
L1058A63A:
    sub edx, dword ptr [ebp - 054h]
L1058A63D:
    movss xmm0, dword ptr [Epsilon_value]
L1058A645:
    mov ecx, dword ptr [ecx]
L1058A647:
    sub ebx, esi
L1058A649:
    xorps xmm2, xmm2
L1058A64C:
    xorps xmm1, xmm1
L1058A64F:
    cvtsi2ss xmm1, edx
L1058A653:
    cvtsi2ss xmm2, ebx
L1058A657:
    mulss xmm2, xmm0
L1058A65B:
    divss xmm1, xmm2
L1058A65F:
    cvttss2si edx, xmm1
L1058A663:
    xorps xmm1, xmm1
L1058A666:
    cvtsi2ss xmm1, edx
L1058A66A:
    mov edx, ecx
L1058A66C:
    sub edx, eax
L1058A66E:
    mov eax, dword ptr [ebp - 040h]
L1058A671:
    xorps xmm2, xmm2
L1058A674:
    cvtsi2ss xmm2, edx
L1058A678:
    mulss xmm2, xmm0
L1058A67C:
    mulss xmm1, xmm2
L1058A680:
    cvttss2si esi, xmm1
L1058A684:
    add esi, dword ptr [ebp - 8]
L1058A687:
    mov dword ptr [ebp - 050h], ecx
L1058A68A:
    cmp ecx, eax
L1058A68C:
    jle short L1058A6AD
L1058A68E:
    sub ecx, dword ptr [ebp + 010h]
L1058A691:
    cmp eax, ecx
L1058A693:
    jle short L1058A69A
L1058A695:
    lea eax, [ebp - 040h]
L1058A698:
    jmp short L1058A6A0
L1058A69A:
    mov dword ptr [ebp - 03ch], ecx
L1058A69D:
    lea eax, [ebp - 03ch]
L1058A6A0:
    mov eax, dword ptr [eax]
L1058A6A2:
    push eax
L1058A6A3:
    mov ecx, edi
L1058A6A5:
    call GetTimeValue
L1058A6AA:
    mov ecx, dword ptr [ebp - 050h]
L1058A6AD:
    mov bl, byte ptr [ebp - 049h]
L1058A6B0:
    test bl, bl
L1058A6B2:
    je short L1058A6BB
L1058A6B4:
    mov eax, dword ptr [ebp - 058h]
L1058A6B7:
    mov edx, eax
L1058A6B9:
    jmp short L1058A6E7
L1058A6BB:
    mov eax, dword ptr [ebp - 05ch]
L1058A6BE:
    movd xmm0, dword ptr [eax]
L1058A6C2:
    mov eax, dword ptr [ebp - 058h]
L1058A6C5:
    movd xmm1, dword ptr [eax]
L1058A6C9:
    cvtdq2pd xmm0, xmm0
L1058A6CD:
    cvtdq2pd xmm1, xmm1
L1058A6D1:
    addsd xmm0, xmm1
L1058A6D5:
    mulsd xmm0, qword ptr [DoubleHalf_value]
L1058A6DD:
    cvttsd2si edx, xmm0
L1058A6E1:
    mov dword ptr [ebp - 03ch], edx
L1058A6E4:
    lea edx, [ebp - 03ch]
L1058A6E7:
    mov edx, dword ptr [edx]
L1058A6E9:
    mov dword ptr [ebp - 038h], edx
L1058A6EC:
    test bl, bl
L1058A6EE:
    je short L1058A721
L1058A6F0:
    mov edx, dword ptr [ebp - 044h]
L1058A6F3:
    movd xmm1, dword ptr [eax]
L1058A6F7:
    movd xmm0, dword ptr [edx]
L1058A6FB:
    cvtdq2pd xmm0, xmm0
L1058A6FF:
    mulsd xmm0, qword ptr [ThirdA_value]
L1058A707:
    cvtdq2pd xmm1, xmm1
L1058A70B:
    mulsd xmm1, qword ptr [TwoThirdA_value]
L1058A713:
    addsd xmm0, xmm1
L1058A717:
    cvttsd2si eax, xmm0
L1058A71B:
    mov dword ptr [ebp - 03ch], eax
L1058A71E:
    lea eax, [ebp - 03ch]
L1058A721:
    mov edx, dword ptr [eax]
L1058A723:
    mov eax, dword ptr [ebp - 044h]
L1058A726:
    mov dword ptr [ebp - 030h], ecx
L1058A729:
    mov ecx, dword ptr [eax]
L1058A72B:
    mov dword ptr [ebp - 034h], edx
L1058A72E:
    mov dword ptr [ebp - 02ch], ecx
L1058A731:
    test bl, bl
L1058A733:
    je short L1058A73A
L1058A735:
    lea eax, [ebp - 0ch]
L1058A738:
    jmp short L1058A762
L1058A73A:
    movd xmm0, dword ptr [ebp - 0ch]
L1058A73F:
    movd xmm1, dword ptr [ebp - 010h]
L1058A744:
    cvtdq2pd xmm0, xmm0
L1058A748:
    cvtdq2pd xmm1, xmm1
L1058A74C:
    addsd xmm0, xmm1
L1058A750:
    mulsd xmm0, qword ptr [DoubleHalf_value]
L1058A758:
    cvttsd2si edx, xmm0
L1058A75C:
    mov dword ptr [ebp - 03ch], edx
L1058A75F:
    lea eax, [ebp - 03ch]
L1058A762:
    mov eax, dword ptr [eax]
L1058A764:
    mov ecx, dword ptr [ebp - 0ch]
L1058A767:
    mov edx, dword ptr [ebp - 8]
L1058A76A:
    mov dword ptr [ebp - 024h], eax
L1058A76D:
    mov dword ptr [ebp - 020h], ecx
L1058A770:
    lea eax, [ebp - 074h]
L1058A773:
    push eax
L1058A774:
    lea ecx, [ebp - 088h]
L1058A77A:
    push ecx
L1058A77B:
    mov ecx, dword ptr [ebp + 010h]
L1058A77E:
    mov dword ptr [ebp - 018h], edx
L1058A781:
    lea edx, [ebp - 024h]
L1058A784:
    push edx
L1058A785:
    lea eax, [ebp - 038h]
L1058A788:
    push eax
L1058A789:
    push ecx
L1058A78A:
    mov dword ptr [ebp - 01ch], esi
L1058A78D:
    call TimeBezierSample
L1058A792:
    mov ebx, dword ptr [ebp - 088h]
L1058A798:
    add esp, 014h
L1058A79B:
    jmp near ptr L1058A86D
L1058A7A0:
    mov eax, dword ptr [ebp - 084h]
L1058A7A6:
    lea edx, [ecx + 1]
L1058A7A9:
    mov dword ptr [ebp - 048h], ecx
L1058A7AC:
    cmp edx, eax
L1058A7AE:
    jle short L1058A7C8
L1058A7B0:
    sub ecx, eax
L1058A7B2:
    inc ecx
L1058A7B3:
    push ecx
L1058A7B4:
    lea ecx, [ebp - 088h]
L1058A7BA:
    call GrowTime
L1058A7BF:
    mov ecx, dword ptr [ebp - 07ch]
L1058A7C2:
    mov ebx, dword ptr [ebp - 088h]
L1058A7C8:
    inc ecx
L1058A7C9:
    mov eax, ecx
L1058A7CB:
    sub eax, dword ptr [ebp - 048h]
L1058A7CE:
    mov dword ptr [ebp - 07ch], ecx
L1058A7D1:
    dec eax
L1058A7D2:
    test eax, eax
L1058A7D4:
    jle short L1058A7F1
L1058A7D6:
    mov ecx, dword ptr [ebp - 048h]
L1058A7D9:
    lea edx, [eax*4]
L1058A7E0:
    lea ecx, [ebx + ecx*4]
L1058A7E3:
    push edx
L1058A7E4:
    push ecx
L1058A7E5:
    add ecx, 4
L1058A7E8:
    push ecx
L1058A7E9:
    call MoveBytes
L1058A7EE:
    add esp, 0ch
L1058A7F1:
    mov eax, dword ptr [ebp - 048h]
L1058A7F4:
    lea eax, [ebx + eax*4]
L1058A7F7:
    test eax, eax
L1058A7F9:
    je short L1058A802
L1058A7FB:
    mov ecx, dword ptr [ebp - 044h]
L1058A7FE:
    mov edx, dword ptr [ecx]
L1058A800:
    mov dword ptr [eax], edx
L1058A802:
    cmp byte ptr [ebp - 04ah], 0
L1058A806:
    je short L1058A810
L1058A808:
    lea eax, [ebp - 010h]
L1058A80B:
    mov dword ptr [ebp - 050h], eax
L1058A80E:
    jmp short L1058A816
L1058A810:
    lea ecx, [ebp - 8]
L1058A813:
    mov dword ptr [ebp - 050h], ecx
L1058A816:
    mov eax, dword ptr [ebp - 070h]
L1058A819:
    lea edx, [esi + 1]
L1058A81C:
    mov dword ptr [ebp - 048h], esi
L1058A81F:
    cmp edx, eax
L1058A821:
    jle short L1058A832
L1058A823:
    sub esi, eax
L1058A825:
    inc esi
L1058A826:
    push esi
L1058A827:
    lea ecx, [ebp - 074h]
L1058A82A:
    call GrowTime
L1058A82F:
    mov esi, dword ptr [ebp - 068h]
L1058A832:
    inc esi
L1058A833:
    sub esi, dword ptr [ebp - 048h]
L1058A836:
    dec esi
L1058A837:
    test esi, esi
L1058A839:
    jle short L1058A859
L1058A83B:
    mov ecx, dword ptr [ebp - 048h]
L1058A83E:
    mov eax, dword ptr [ebp - 074h]
L1058A841:
    lea edx, [esi*4]
L1058A848:
    lea eax, [eax + ecx*4]
L1058A84B:
    push edx
L1058A84C:
    push eax
L1058A84D:
    add eax, 4
L1058A850:
    push eax
L1058A851:
    call MoveBytes
L1058A856:
    add esp, 0ch
L1058A859:
    mov eax, dword ptr [ebp - 074h]
L1058A85C:
    mov ecx, dword ptr [ebp - 048h]
L1058A85F:
    lea eax, [eax + ecx*4]
L1058A862:
    test eax, eax
L1058A864:
    je short L1058A86D
L1058A866:
    mov edx, dword ptr [ebp - 050h]
L1058A869:
    mov ecx, dword ptr [edx]
L1058A86B:
    mov dword ptr [eax], ecx
L1058A86D:
    xor esi, esi
L1058A86F:
    mov dword ptr [ebp - 028h], esi
L1058A872:
    cmp dword ptr [ebp - 060h], esi
L1058A875:
    je short L1058A891
L1058A877:
    mov edx, dword ptr [Allocator]
L1058A87D:
    mov ecx, dword ptr [edx]
L1058A87F:
    mov edx, dword ptr [ebp - 060h]
L1058A882:
    mov eax, dword ptr [ecx]
L1058A884:
    mov eax, dword ptr [eax + 4]
L1058A887:
    add edx, edx
L1058A889:
    add edx, edx
L1058A88B:
    push edx
L1058A88C:
    call eax
L1058A88E:
    mov dword ptr [ebp - 028h], eax
L1058A891:
    mov ecx, dword ptr [ebp + 8]
L1058A894:
    mov dword ptr [ebp - 044h], ecx
L1058A897:
    cmp ecx, dword ptr [ebp + 0ch]
L1058A89A:
    jg near ptr L1058A9BC
L1058A8A0:
    mov edx, dword ptr [edi + 068h]
L1058A8A3:
    mov eax, dword ptr [edx + ecx*4]
L1058A8A6:
    mov edx, dword ptr [ebp - 07ch]
L1058A8A9:
    cmp eax, dword ptr [ebx]
L1058A8AB:
    jle short L1058A8BB
L1058A8AD:
    cmp esi, edx
L1058A8AF:
    jge short L1058A8BB
L1058A8B1:
    cmp eax, dword ptr [ebx + esi*4]
L1058A8B4:
    jle short L1058A8BB
L1058A8B6:
    inc esi
L1058A8B7:
    cmp esi, edx
L1058A8B9:
    jl short L1058A8B1
L1058A8BB:
    test esi, esi
L1058A8BD:
    jle near ptr L1058A977
L1058A8C3:
    cmp esi, edx
L1058A8C5:
    jge near ptr L1058A975
L1058A8CB:
    mov ecx, dword ptr [ebx + esi*4]
L1058A8CE:
    mov edx, dword ptr [ebx + esi*4 - 4]
L1058A8D2:
    push 1
L1058A8D4:
    push ecx
L1058A8D5:
    push edx
L1058A8D6:
    push eax
L1058A8D7:
    call FractionTime
L1058A8DC:
    fstp dword ptr [ebp - 03ch]
L1058A8DF:
    mov eax, dword ptr [ebp - 074h]
L1058A8E2:
    movd xmm2, dword ptr [eax + esi*4 - 4]
L1058A8E8:
    movss xmm1, dword ptr [FloatOne_value]
L1058A8F0:
    movss xmm0, dword ptr [ebp - 03ch]
L1058A8F5:
    lea eax, [eax + esi*4]
L1058A8F8:
    cvtdq2pd xmm2, xmm2
L1058A8FC:
    movaps xmm3, xmm1
L1058A8FF:
    subss xmm3, xmm0
L1058A903:
    cvtss2sd xmm3, xmm3
L1058A907:
    mulsd xmm2, xmm3
L1058A90B:
    movd xmm3, dword ptr [eax]
L1058A90F:
    mov eax, dword ptr [ebp - 044h]
L1058A912:
    cvtdq2pd xmm3, xmm3
L1058A916:
    cvtps2pd xmm0, xmm0
L1058A919:
    mulsd xmm3, xmm0
L1058A91D:
    movss xmm0, dword ptr [ebp - 08ch]
L1058A925:
    addsd xmm2, xmm3
L1058A929:
    cvttsd2si edx, xmm2
L1058A92D:
    xorps xmm2, xmm2
L1058A930:
    cvtsi2sd xmm2, edx
L1058A934:
    mov edx, dword ptr [edi + 098h]
L1058A93A:
    cvtps2pd xmm3, xmm0
L1058A93D:
    add eax, eax
L1058A93F:
    lea ecx, [edi + 098h]
L1058A945:
    mulsd xmm2, xmm3
L1058A949:
    add esp, 010h
L1058A94C:
    add eax, eax
L1058A94E:
    movd xmm3, dword ptr [edx + eax]
L1058A953:
    subss xmm1, xmm0
L1058A957:
    xorps xmm0, xmm0
L1058A95A:
    cvtdq2pd xmm3, xmm3
L1058A95E:
    cvtps2pd xmm0, xmm1
L1058A961:
    mulsd xmm3, xmm0
L1058A965:
    addsd xmm2, xmm3
L1058A969:
    cvttsd2si eax, xmm2
L1058A96D:
    mov dword ptr [ebp - 054h], eax
L1058A970:
    lea edx, [ebp - 054h]
L1058A973:
    jmp short L1058A9A2
L1058A975:
    test esi, esi
L1058A977:
    jne short L1058A9AF
L1058A979:
    cmp eax, dword ptr [ebx]
L1058A97B:
    jne short L1058A9AF
L1058A97D:
    cmp dword ptr [ebp + 01ch], 0
L1058A981:
    jne short L1058A991
L1058A983:
    mov eax, dword ptr [edi + 098h]
L1058A989:
    add ecx, ecx
L1058A98B:
    add ecx, ecx
L1058A98D:
    add eax, ecx
L1058A98F:
    jmp short L1058A994
L1058A991:
    mov eax, dword ptr [ebp - 074h]
L1058A994:
    mov ecx, dword ptr [eax]
L1058A996:
    mov dword ptr [ebp - 060h], ecx
L1058A999:
    lea edx, [ebp - 060h]
L1058A99C:
    lea ecx, [edi + 098h]
L1058A9A2:
    mov eax, dword ptr [ebp - 044h]
L1058A9A5:
    push edx
L1058A9A6:
    push eax
L1058A9A7:
    call SetTime
L1058A9AC:
    mov ecx, dword ptr [ebp - 044h]
L1058A9AF:
    inc ecx
L1058A9B0:
    mov dword ptr [ebp - 044h], ecx
L1058A9B3:
    cmp ecx, dword ptr [ebp + 0ch]
L1058A9B6:
    jle near ptr L1058A8A0
L1058A9BC:
    cmp dword ptr [ebp - 028h], 0
L1058A9C0:
    je short L1058A9D5
L1058A9C2:
    mov ecx, dword ptr [Allocator]
L1058A9C8:
    mov ecx, dword ptr [ecx]
L1058A9CA:
    mov edx, dword ptr [ecx]
L1058A9CC:
    mov eax, dword ptr [ebp - 028h]
L1058A9CF:
    mov edx, dword ptr [edx + 014h]
L1058A9D2:
    push eax
L1058A9D3:
    call edx
L1058A9D5:
    cmp dword ptr [ebp - 06ch], 0
L1058A9D9:
    jl short L1058A9F3
L1058A9DB:
    cmp dword ptr [ebp - 074h], 0
L1058A9DF:
    je short L1058A9F3
L1058A9E1:
    mov eax, dword ptr [Allocator]
L1058A9E6:
    mov ecx, dword ptr [eax]
L1058A9E8:
    mov edx, dword ptr [ecx]
L1058A9EA:
    mov eax, dword ptr [ebp - 074h]
L1058A9ED:
    mov edx, dword ptr [edx + 014h]
L1058A9F0:
    push eax
L1058A9F1:
    call edx
L1058A9F3:
    cmp dword ptr [ebp - 080h], 0
L1058A9F7:
    jl short L1058AA0C
L1058A9F9:
    test ebx, ebx
L1058A9FB:
    je short L1058AA0C
L1058A9FD:
    mov eax, dword ptr [Allocator]
L1058AA02:
    mov ecx, dword ptr [eax]
L1058AA04:
    mov edx, dword ptr [ecx]
L1058AA06:
    mov eax, dword ptr [edx + 014h]
L1058AA09:
    push ebx
L1058AA0A:
    call eax
L1058AA0C:
    pop ebx
L1058AA0D:
    mov ecx, dword ptr [ebp - 4]
L1058AA10:
    pop edi
L1058AA11:
    xor ecx, ebp
L1058AA13:
    pop esi
L1058AA14:
    call CheckCookie
L1058AA19:
    mov esp, ebp
L1058AA1B:
    pop ebp
L1058AA1C:
    ret 018h
_MovieObjectsTimeRoundFilter ENDP
END

