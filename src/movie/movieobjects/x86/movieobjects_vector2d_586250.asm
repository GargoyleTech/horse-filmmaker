; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
InsertVec2 TEXTEQU <?InsertBefore@?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@QAEHHABVVector2D@@@Z>
EXTERN InsertVec2:NEAR
GrowTime TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTime:NEAR
SetVec2 TEXTEQU <?Set@?$CDmaArrayBase@VVector2D@@V?$CDmaDataInternal@V?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@@@@@QAEXHABVVector2D@@@Z>
EXTERN SetVec2:NEAR
GetVec2 TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@VDmeTime_t@@@Z>
EXTERN GetVec2:NEAR
BezierVec2 TEXTEQU <_MovieObjectsSampleVector2DBezier>
EXTERN BezierVec2:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
MulTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
EXTERN MulTime:NEAR
Fraction TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN Fraction:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
SecurityCookie TEXTEQU <___security_cookie>
EXTERN SecurityCookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
literal_a8a56c SEGMENT DWORD READONLY 'DATA'
__real@3f800000 DD 03F800000h
literal_a8a56c ENDS
literal_a8a87c SEGMENT DWORD READONLY 'DATA'
__real@3f000000 DD 03F000000h
literal_a8a87c ENDS
literal_a8bba0 SEGMENT DWORD READONLY 'DATA'
__real@3fe0000000000000 DQ 03FE0000000000000h
literal_a8bba0 ENDS
literal_a8c508 SEGMENT DWORD READONLY 'DATA'
__real@40400000 DD 040400000h
literal_a8c508 ENDS
literal_a8dfd4 SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 DD 038D1B717h
literal_a8dfd4 ENDS
literal_aa53a0 SEGMENT DWORD READONLY 'DATA'
__real@3fd5555560000000 DQ 03FD5555560000000h
literal_aa53a0 ENDS
literal_b916f8 SEGMENT DWORD READONLY 'DATA'
__real@3fe5555560000000 DQ 03FE5555560000000h
literal_b916f8 ENDS
literal_b91700 SEGMENT DWORD READONLY 'DATA'
__real@3fd5555540000000 DQ 03FD5555540000000h
literal_b91700 ENDS
literal_b91708 SEGMENT DWORD READONLY 'DATA'
__real@3fe5555550000000 DQ 03FE5555550000000h
literal_b91708 ENDS
.code
PUBLIC _MovieObjectsVector2DRoundFilter
_MovieObjectsVector2DRoundFilter PROC
L10586250:
    push ebp
L10586251:
    mov ebp, esp
L10586253:
    sub esp, 0b4h
L10586259:
    mov eax, dword ptr [SecurityCookie]
L1058625E:
    xor eax, ebp
L10586260:
    mov dword ptr [ebp - 4], eax
L10586263:
    mov eax, dword ptr [ebp + 0ch]
L10586266:
    sub eax, dword ptr [ebp + 8]
L10586269:
    movss xmm0, dword ptr [ebp + 018h]
L1058626E:
    push ebx
L1058626F:
    push esi
L10586270:
    mov esi, dword ptr [ebp + 014h]
L10586273:
    inc eax
L10586274:
    push edi
L10586275:
    mov edi, ecx
L10586277:
    movss dword ptr [ebp - 0b4h], xmm0
L1058627F:
    mov dword ptr [ebp - 088h], eax
L10586285:
    cmp eax, 2
L10586288:
    jle near ptr L10586B4C
L1058628E:
    cmp dword ptr [esi], 080000001h
L10586294:
    lea ebx, [esi + 0ch]
L10586297:
    sete al
L1058629A:
    cmp dword ptr [ebx], 07fffffffh
L105862A0:
    mov byte ptr [ebp - 069h], al
L105862A3:
    sete cl
L105862A6:
    mov dword ptr [ebp - 080h], ebx
L105862A9:
    mov byte ptr [ebp - 06ah], cl
L105862AC:
    test al, al
L105862AE:
    je short L105862B8
L105862B0:
    test cl, cl
L105862B2:
    jne near ptr L10586B4C
L105862B8:
    mov eax, dword ptr [esi]
L105862BA:
    push eax
L105862BB:
    mov ecx, edi
L105862BD:
    call GetVec2
L105862C2:
    movss xmm0, dword ptr [eax]
L105862C6:
    mov ecx, dword ptr [esi + 4]
L105862C9:
    movss dword ptr [ebp - 024h], xmm0
L105862CE:
    movss xmm0, dword ptr [eax + 4]
L105862D3:
    lea eax, [esi + 4]
L105862D6:
    push ecx
L105862D7:
    mov ecx, edi
L105862D9:
    movss dword ptr [ebp - 020h], xmm0
L105862DE:
    mov dword ptr [ebp - 074h], eax
L105862E1:
    call GetVec2
L105862E6:
    movss xmm0, dword ptr [eax]
L105862EA:
    mov edx, dword ptr [esi + 8]
L105862ED:
    movss dword ptr [ebp - 01ch], xmm0
L105862F2:
    movss xmm0, dword ptr [eax + 4]
L105862F7:
    lea eax, [esi + 8]
L105862FA:
    push edx
L105862FB:
    mov ecx, edi
L105862FD:
    movss dword ptr [ebp - 018h], xmm0
L10586302:
    mov dword ptr [ebp - 078h], eax
L10586305:
    call GetVec2
L1058630A:
    movss xmm0, dword ptr [eax]
L1058630E:
    movss dword ptr [ebp - 014h], xmm0
L10586313:
    movss xmm0, dword ptr [eax + 4]
L10586318:
    mov eax, dword ptr [ebx]
L1058631A:
    push eax
L1058631B:
    mov ecx, edi
L1058631D:
    movss dword ptr [ebp - 010h], xmm0
L10586322:
    call GetVec2
L10586327:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1058632D:
    movss xmm0, dword ptr [eax]
L10586331:
    mov ecx, dword ptr [ecx]
L10586333:
    mov edx, dword ptr [ecx]
L10586335:
    movss dword ptr [ebp - 0ch], xmm0
L1058633A:
    movss xmm0, dword ptr [eax + 4]
L1058633F:
    mov eax, dword ptr [edx + 4]
L10586342:
    push 020h
L10586344:
    movss dword ptr [ebp - 8], xmm0
L10586349:
    mov dword ptr [ebp - 098h], 8
L10586353:
    mov dword ptr [ebp - 094h], 0
L1058635D:
    call eax
L1058635F:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L10586365:
    mov ecx, dword ptr [ecx]
L10586367:
    mov edx, dword ptr [ecx]
L10586369:
    mov ebx, eax
L1058636B:
    xor eax, eax
L1058636D:
    mov dword ptr [ebp - 090h], eax
L10586373:
    mov dword ptr [ebp - 0a8h], eax
L10586379:
    mov eax, dword ptr [edx + 4]
L1058637C:
    push 040h
L1058637E:
    mov dword ptr [ebp - 09ch], ebx
L10586384:
    mov dword ptr [ebp - 08ch], ebx
L1058638A:
    mov dword ptr [ebp - 0ach], 8
L10586394:
    call eax
L10586396:
    mov ecx, dword ptr [ebp + 010h]
L10586399:
    movss xmm0, dword ptr [__real@40400000]
L105863A1:
    push ecx
L105863A2:
    lea edx, [ebp - 064h]
L105863A5:
    mov dword ptr [ebp - 07ch], ecx
L105863A8:
    movss dword ptr [esp], xmm0
L105863AD:
    push edx
L105863AE:
    lea ecx, [ebp - 07ch]
L105863B1:
    mov dword ptr [ebp - 0b0h], eax
L105863B7:
    mov dword ptr [ebp - 0a4h], 0
L105863C1:
    mov dword ptr [ebp - 0a0h], eax
L105863C7:
    call MulTime
L105863CC:
    mov eax, dword ptr [esi]
L105863CE:
    mov ecx, dword ptr [ebp - 074h]
L105863D1:
    cmp dword ptr [ecx], eax
L105863D3:
    jle near ptr L10586641
L105863D9:
    mov edx, dword ptr [ebp + 010h]
L105863DC:
    lea ecx, [eax + 1]
L105863DF:
    lea eax, [edx + eax - 1]
L105863E3:
    lea edx, [ecx + 1]
L105863E6:
    mov dword ptr [ebp - 064h], ecx
L105863E9:
    mov dword ptr [ebp - 070h], eax
L105863EC:
    cmp eax, edx
L105863EE:
    jg short L105863F3
L105863F0:
    mov dword ptr [ebp - 070h], edx
L105863F3:
    lea eax, [ebp - 070h]
L105863F6:
    mov ebx, dword ptr [eax]
L105863F8:
    push ecx
L105863F9:
    mov ecx, edi
L105863FB:
    call GetVec2
L10586400:
    movss xmm0, dword ptr [eax]
L10586404:
    movss dword ptr [ebp - 060h], xmm0
L10586409:
    movss xmm0, dword ptr [eax + 4]
L1058640E:
    push ebx
L1058640F:
    mov ecx, edi
L10586411:
    movss dword ptr [ebp - 05ch], xmm0
L10586416:
    call GetVec2
L1058641B:
    movss xmm1, dword ptr [eax]
L1058641F:
    movss xmm2, dword ptr [eax + 4]
L10586424:
    mov eax, dword ptr [esi]
L10586426:
    mov edx, dword ptr [ebp - 074h]
L10586429:
    movd xmm3, dword ptr [edx]
L1058642D:
    xorps xmm0, xmm0
L10586430:
    cvtsi2sd xmm0, eax
L10586434:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L1058643C:
    cvtdq2pd xmm3, xmm3
L10586440:
    mulsd xmm3, qword ptr [__real@3fd5555560000000]
L10586448:
    addsd xmm0, xmm3
L1058644C:
    cvttsd2si ecx, xmm0
L10586450:
    mov dword ptr [ebp - 070h], ecx
L10586453:
    mov ecx, dword ptr [ebp - 07ch]
L10586456:
    add ecx, eax
L10586458:
    cmp dword ptr [ebp - 070h], ecx
L1058645B:
    jge short L10586462
L1058645D:
    lea ecx, [ebp - 070h]
L10586460:
    jmp short L1058646E
L10586462:
    mov dword ptr [ebp - 084h], ecx
L10586468:
    lea ecx, [ebp - 084h]
L1058646E:
    sub ebx, dword ptr [ebp - 064h]
L10586471:
    mov ecx, dword ptr [ecx]
L10586473:
    subss xmm1, dword ptr [ebp - 060h]
L10586478:
    subss xmm2, dword ptr [ebp - 05ch]
L1058647D:
    movss xmm3, dword ptr [__real@38d1b717]
L10586485:
    movss xmm0, dword ptr [__real@3f800000]
L1058648D:
    xorps xmm4, xmm4
L10586490:
    cvtsi2ss xmm4, ebx
L10586494:
    mulss xmm4, xmm3
L10586498:
    divss xmm0, xmm4
L1058649C:
    mulss xmm1, xmm0
L105864A0:
    mulss xmm2, xmm0
L105864A4:
    mov ebx, ecx
L105864A6:
    sub ebx, eax
L105864A8:
    xorps xmm0, xmm0
L105864AB:
    cvtsi2ss xmm0, ebx
L105864AF:
    mov ebx, dword ptr [ebp - 070h]
L105864B2:
    mulss xmm0, xmm3
L105864B6:
    mulss xmm1, xmm0
L105864BA:
    addss xmm1, dword ptr [ebp - 024h]
L105864BF:
    mulss xmm2, xmm0
L105864C3:
    addss xmm2, dword ptr [ebp - 020h]
L105864C8:
    mov dword ptr [ebp - 084h], ecx
L105864CE:
    movss dword ptr [ebp - 060h], xmm1
L105864D3:
    movss dword ptr [ebp - 05ch], xmm2
L105864D8:
    cmp ecx, ebx
L105864DA:
    jge short L10586504
L105864DC:
    mov edx, dword ptr [ebp + 010h]
L105864DF:
    lea eax, [edx + ecx]
L105864E2:
    cmp ebx, eax
L105864E4:
    jge short L105864EB
L105864E6:
    lea eax, [ebp - 070h]
L105864E9:
    jmp short L105864F1
L105864EB:
    mov dword ptr [ebp - 064h], eax
L105864EE:
    lea eax, [ebp - 064h]
L105864F1:
    mov eax, dword ptr [eax]
L105864F3:
    push eax
L105864F4:
    mov ecx, edi
L105864F6:
    call GetVec2
L105864FB:
    mov edx, dword ptr [ebp - 074h]
L105864FE:
    mov ecx, dword ptr [ebp - 084h]
L10586504:
    mov esi, dword ptr [esi]
L10586506:
    mov dword ptr [ebp - 030h], ecx
L10586509:
    mov cl, byte ptr [ebp - 06ah]
L1058650C:
    mov dword ptr [ebp - 034h], esi
L1058650F:
    test cl, cl
L10586511:
    je short L10586542
L10586513:
    movd xmm1, dword ptr [edx]
L10586517:
    xorps xmm0, xmm0
L1058651A:
    cvtsi2sd xmm0, esi
L1058651E:
    mulsd xmm0, qword ptr [__real@3fd5555540000000]
L10586526:
    cvtdq2pd xmm1, xmm1
L1058652A:
    mulsd xmm1, qword ptr [__real@3fe5555560000000]
L10586532:
    addsd xmm0, xmm1
L10586536:
    cvttsd2si eax, xmm0
L1058653A:
    mov dword ptr [ebp - 064h], eax
L1058653D:
    lea eax, [ebp - 064h]
L10586540:
    jmp short L10586544
L10586542:
    mov eax, edx
L10586544:
    mov eax, dword ptr [eax]
L10586546:
    mov dword ptr [ebp - 02ch], eax
L10586549:
    test cl, cl
L1058654B:
    jne short L10586576
L1058654D:
    mov eax, dword ptr [ebp - 078h]
L10586550:
    movd xmm1, dword ptr [edx]
L10586554:
    movd xmm0, dword ptr [eax]
L10586558:
    cvtdq2pd xmm0, xmm0
L1058655C:
    cvtdq2pd xmm1, xmm1
L10586560:
    addsd xmm0, xmm1
L10586564:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L1058656C:
    cvttsd2si edx, xmm0
L10586570:
    mov dword ptr [ebp - 064h], edx
L10586573:
    lea edx, [ebp - 064h]
L10586576:
    movss xmm0, dword ptr [ebp - 024h]
L1058657B:
    mov eax, dword ptr [edx]
L1058657D:
    movss xmm2, dword ptr [ebp - 01ch]
L10586582:
    movss xmm3, dword ptr [ebp - 018h]
L10586587:
    movss dword ptr [ebp - 058h], xmm0
L1058658C:
    movss xmm0, dword ptr [ebp - 020h]
L10586591:
    movss dword ptr [ebp - 054h], xmm0
L10586596:
    movss xmm0, dword ptr [ebp - 060h]
L1058659B:
    movss dword ptr [ebp - 050h], xmm0
L105865A0:
    movss xmm0, dword ptr [ebp - 05ch]
L105865A5:
    mov dword ptr [ebp - 028h], eax
L105865A8:
    movss dword ptr [ebp - 04ch], xmm0
L105865AD:
    movss dword ptr [ebp - 048h], xmm2
L105865B2:
    movss dword ptr [ebp - 044h], xmm3
L105865B7:
    lea eax, [ebp - 060h]
L105865BA:
    test cl, cl
L105865BC:
    je short L105865CA
L105865BE:
    movss dword ptr [ebp - 060h], xmm2
L105865C3:
    movss dword ptr [ebp - 05ch], xmm3
L105865C8:
    jmp short L105865FE
L105865CA:
    movss xmm4, dword ptr [__real@3f000000]
L105865D2:
    movss xmm0, dword ptr [ebp - 014h]
L105865D7:
    movss xmm1, dword ptr [ebp - 010h]
L105865DC:
    mulss xmm2, xmm4
L105865E0:
    mulss xmm3, xmm4
L105865E4:
    mulss xmm0, xmm4
L105865E8:
    mulss xmm1, xmm4
L105865EC:
    addss xmm0, xmm2
L105865F0:
    addss xmm1, xmm3
L105865F4:
    movss dword ptr [ebp - 060h], xmm0
L105865F9:
    movss dword ptr [ebp - 05ch], xmm1
L105865FE:
    movss xmm0, dword ptr [eax]
L10586602:
    lea ecx, [ebp - 0b0h]
L10586608:
    push ecx
L10586609:
    movss dword ptr [ebp - 040h], xmm0
L1058660E:
    movss xmm0, dword ptr [eax + 4]
L10586613:
    lea edx, [ebp - 09ch]
L10586619:
    push edx
L1058661A:
    mov edx, dword ptr [ebp + 010h]
L1058661D:
    lea eax, [ebp - 058h]
L10586620:
    push eax
L10586621:
    lea ecx, [ebp - 034h]
L10586624:
    push ecx
L10586625:
    push edx
L10586626:
    movss dword ptr [ebp - 03ch], xmm0
L1058662B:
    call BezierVec2
L10586630:
    mov ebx, dword ptr [ebp - 09ch]
L10586636:
    mov esi, dword ptr [ebp - 090h]
L1058663C:
    add esp, 014h
L1058663F:
    jmp short L10586672
L10586641:
    mov esi, 1
L10586646:
    mov dword ptr [ebp - 090h], esi
L1058664C:
    mov dword ptr [ebp - 08ch], ebx
L10586652:
    test ebx, ebx
L10586654:
    je short L10586658
L10586656:
    mov dword ptr [ebx], eax
L10586658:
    cmp byte ptr [ebp - 069h], 0
L1058665C:
    lea eax, [ebp - 014h]
L1058665F:
    jne short L10586664
L10586661:
    lea eax, [ebp - 024h]
L10586664:
    push eax
L10586665:
    push 0
L10586667:
    lea ecx, [ebp - 0b0h]
L1058666D:
    call InsertVec2
L10586672:
    mov eax, dword ptr [ebp - 080h]
L10586675:
    mov eax, dword ptr [eax]
L10586677:
    mov ecx, dword ptr [ebp - 078h]
L1058667A:
    cmp eax, dword ptr [ecx]
L1058667C:
    jle near ptr L105868FE
L10586682:
    lea esi, [eax - 1]
L10586685:
    sub eax, dword ptr [ebp + 010h]
L10586688:
    lea ecx, [esi - 1]
L1058668B:
    inc eax
L1058668C:
    mov dword ptr [ebp - 064h], eax
L1058668F:
    cmp eax, ecx
L10586691:
    jl short L10586696
L10586693:
    mov dword ptr [ebp - 064h], ecx
L10586696:
    lea eax, [ebp - 064h]
L10586699:
    mov ebx, dword ptr [eax]
L1058669B:
    push esi
L1058669C:
    mov ecx, edi
L1058669E:
    call GetVec2
L105866A3:
    movss xmm0, dword ptr [eax]
L105866A7:
    movss dword ptr [ebp - 060h], xmm0
L105866AC:
    movss xmm0, dword ptr [eax + 4]
L105866B1:
    push ebx
L105866B2:
    mov ecx, edi
L105866B4:
    movss dword ptr [ebp - 05ch], xmm0
L105866B9:
    call GetVec2
L105866BE:
    mov edx, dword ptr [ebp - 080h]
L105866C1:
    mov ecx, dword ptr [ebp - 078h]
L105866C4:
    movss xmm1, dword ptr [eax]
L105866C8:
    movss xmm2, dword ptr [eax + 4]
L105866CD:
    mov eax, dword ptr [edx]
L105866CF:
    movd xmm3, dword ptr [ecx]
L105866D3:
    xorps xmm0, xmm0
L105866D6:
    cvtsi2sd xmm0, eax
L105866DA:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L105866E2:
    mov ecx, eax
L105866E4:
    sub ecx, dword ptr [ebp - 07ch]
L105866E7:
    cvtdq2pd xmm3, xmm3
L105866EB:
    mulsd xmm3, qword ptr [__real@3fd5555560000000]
L105866F3:
    addsd xmm0, xmm3
L105866F7:
    cvttsd2si edx, xmm0
L105866FB:
    mov dword ptr [ebp - 070h], edx
L105866FE:
    cmp edx, ecx
L10586700:
    jle short L10586707
L10586702:
    lea ecx, [ebp - 070h]
L10586705:
    jmp short L1058670D
L10586707:
    mov dword ptr [ebp - 064h], ecx
L1058670A:
    lea ecx, [ebp - 064h]
L1058670D:
    mov ecx, dword ptr [ecx]
L1058670F:
    subss xmm1, dword ptr [ebp - 060h]
L10586714:
    subss xmm2, dword ptr [ebp - 05ch]
L10586719:
    movss xmm0, dword ptr [__real@3f800000]
L10586721:
    movss xmm3, dword ptr [ebp - 0ch]
L10586726:
    sub ebx, esi
L10586728:
    xorps xmm4, xmm4
L1058672B:
    cvtsi2ss xmm4, ebx
L1058672F:
    mulss xmm4, dword ptr [__real@38d1b717]
L10586737:
    divss xmm0, xmm4
L1058673B:
    movss xmm4, dword ptr [ebp - 8]
L10586740:
    mulss xmm1, xmm0
L10586744:
    mulss xmm2, xmm0
L10586748:
    mov esi, ecx
L1058674A:
    sub esi, eax
L1058674C:
    xorps xmm0, xmm0
L1058674F:
    cvtsi2ss xmm0, esi
L10586753:
    mulss xmm0, dword ptr [__real@38d1b717]
L1058675B:
    mulss xmm1, xmm0
L1058675F:
    mulss xmm2, xmm0
L10586763:
    addss xmm3, xmm1
L10586767:
    addss xmm4, xmm2
L1058676B:
    mov dword ptr [ebp - 084h], ecx
L10586771:
    movss dword ptr [ebp - 060h], xmm3
L10586776:
    movss dword ptr [ebp - 05ch], xmm4
L1058677B:
    cmp ecx, edx
L1058677D:
    jle short L105867AB
L1058677F:
    sub ecx, dword ptr [ebp + 010h]
L10586782:
    cmp edx, ecx
L10586784:
    jle short L1058678B
L10586786:
    lea eax, [ebp - 070h]
L10586789:
    jmp short L10586791
L1058678B:
    mov dword ptr [ebp - 064h], ecx
L1058678E:
    lea eax, [ebp - 064h]
L10586791:
    mov eax, dword ptr [eax]
L10586793:
    push eax
L10586794:
    mov ecx, edi
L10586796:
    call GetVec2
L1058679B:
    movss xmm3, dword ptr [ebp - 060h]
L105867A0:
    movss xmm4, dword ptr [ebp - 05ch]
L105867A5:
    mov ecx, dword ptr [ebp - 084h]
L105867AB:
    mov bl, byte ptr [ebp - 069h]
L105867AE:
    test bl, bl
L105867B0:
    je short L105867B9
L105867B2:
    mov eax, dword ptr [ebp - 078h]
L105867B5:
    mov edx, eax
L105867B7:
    jmp short L105867E8
L105867B9:
    mov edx, dword ptr [ebp - 078h]
L105867BC:
    mov eax, dword ptr [ebp - 074h]
L105867BF:
    movd xmm0, dword ptr [edx]
L105867C3:
    movd xmm1, dword ptr [eax]
L105867C7:
    mov eax, dword ptr [ebp - 078h]
L105867CA:
    cvtdq2pd xmm0, xmm0
L105867CE:
    cvtdq2pd xmm1, xmm1
L105867D2:
    addsd xmm0, xmm1
L105867D6:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L105867DE:
    cvttsd2si edx, xmm0
L105867E2:
    mov dword ptr [ebp - 064h], edx
L105867E5:
    lea edx, [ebp - 064h]
L105867E8:
    mov edx, dword ptr [edx]
L105867EA:
    mov dword ptr [ebp - 034h], edx
L105867ED:
    test bl, bl
L105867EF:
    je short L10586822
L105867F1:
    mov edx, dword ptr [ebp - 080h]
L105867F4:
    movd xmm1, dword ptr [eax]
L105867F8:
    movd xmm0, dword ptr [edx]
L105867FC:
    cvtdq2pd xmm0, xmm0
L10586800:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L10586808:
    cvtdq2pd xmm1, xmm1
L1058680C:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L10586814:
    addsd xmm0, xmm1
L10586818:
    cvttsd2si eax, xmm0
L1058681C:
    mov dword ptr [ebp - 064h], eax
L1058681F:
    lea eax, [ebp - 064h]
L10586822:
    mov edx, dword ptr [eax]
L10586824:
    mov eax, dword ptr [ebp - 080h]
L10586827:
    movss xmm7, dword ptr [ebp - 014h]
L1058682C:
    mov dword ptr [ebp - 02ch], ecx
L1058682F:
    mov ecx, dword ptr [eax]
L10586831:
    mov dword ptr [ebp - 030h], edx
L10586834:
    mov dword ptr [ebp - 028h], ecx
L10586837:
    lea eax, [ebp - 060h]
L1058683A:
    test bl, bl
L1058683C:
    je short L1058684F
L1058683E:
    movss xmm0, dword ptr [ebp - 010h]
L10586843:
    movss dword ptr [ebp - 060h], xmm7
L10586848:
    movss dword ptr [ebp - 05ch], xmm0
L1058684D:
    jmp short L10586891
L1058684F:
    movss xmm2, dword ptr [__real@3f000000]
L10586857:
    movss xmm0, dword ptr [ebp - 01ch]
L1058685C:
    movss xmm1, dword ptr [ebp - 010h]
L10586861:
    mulss xmm0, xmm2
L10586865:
    movaps xmm5, xmm0
L10586868:
    movss xmm0, dword ptr [ebp - 018h]
L1058686D:
    mulss xmm0, xmm2
L10586871:
    movaps xmm6, xmm0
L10586874:
    movaps xmm0, xmm7
L10586877:
    mulss xmm0, xmm2
L1058687B:
    mulss xmm1, xmm2
L1058687F:
    addss xmm0, xmm5
L10586883:
    addss xmm1, xmm6
L10586887:
    movss dword ptr [ebp - 060h], xmm0
L1058688C:
    movss dword ptr [ebp - 05ch], xmm1
L10586891:
    movss xmm0, dword ptr [eax]
L10586895:
    movss dword ptr [ebp - 058h], xmm0
L1058689A:
    movss xmm0, dword ptr [eax + 4]
L1058689F:
    lea edx, [ebp - 0b0h]
L105868A5:
    push edx
L105868A6:
    lea eax, [ebp - 09ch]
L105868AC:
    push eax
L105868AD:
    mov eax, dword ptr [ebp + 010h]
L105868B0:
    movss dword ptr [ebp - 054h], xmm0
L105868B5:
    movss xmm0, dword ptr [ebp - 010h]
L105868BA:
    lea ecx, [ebp - 058h]
L105868BD:
    push ecx
L105868BE:
    movss dword ptr [ebp - 04ch], xmm0
L105868C3:
    movss xmm0, dword ptr [ebp - 0ch]
L105868C8:
    lea edx, [ebp - 034h]
L105868CB:
    push edx
L105868CC:
    movss dword ptr [ebp - 040h], xmm0
L105868D1:
    movss xmm0, dword ptr [ebp - 8]
L105868D6:
    push eax
L105868D7:
    movss dword ptr [ebp - 050h], xmm7
L105868DC:
    movss dword ptr [ebp - 048h], xmm3
L105868E1:
    movss dword ptr [ebp - 044h], xmm4
L105868E6:
    movss dword ptr [ebp - 03ch], xmm0
L105868EB:
    call BezierVec2
L105868F0:
    mov ebx, dword ptr [ebp - 09ch]
L105868F6:
    add esp, 014h
L105868F9:
    jmp near ptr L10586983
L105868FE:
    mov eax, dword ptr [ebp - 098h]
L10586904:
    lea edx, [esi + 1]
L10586907:
    mov ecx, esi
L10586909:
    mov dword ptr [ebp - 07ch], ecx
L1058690C:
    cmp edx, eax
L1058690E:
    jle short L1058692E
L10586910:
    sub esi, eax
L10586912:
    inc esi
L10586913:
    push esi
L10586914:
    lea ecx, [ebp - 09ch]
L1058691A:
    call GrowTime
L1058691F:
    mov esi, dword ptr [ebp - 090h]
L10586925:
    mov ebx, dword ptr [ebp - 09ch]
L1058692B:
    mov ecx, dword ptr [ebp - 07ch]
L1058692E:
    inc esi
L1058692F:
    mov eax, esi
L10586931:
    sub eax, ecx
L10586933:
    dec eax
L10586934:
    mov dword ptr [ebp - 090h], esi
L1058693A:
    test eax, eax
L1058693C:
    jle short L10586956
L1058693E:
    add eax, eax
L10586940:
    add eax, eax
L10586942:
    lea ecx, [ebx + ecx*4]
L10586945:
    push eax
L10586946:
    push ecx
L10586947:
    add ecx, 4
L1058694A:
    push ecx
L1058694B:
    call MoveBytes
L10586950:
    mov ecx, dword ptr [ebp - 07ch]
L10586953:
    add esp, 0ch
L10586956:
    lea ecx, [ebx + ecx*4]
L10586959:
    test ecx, ecx
L1058695B:
    je short L10586964
L1058695D:
    mov edx, dword ptr [ebp - 080h]
L10586960:
    mov eax, dword ptr [edx]
L10586962:
    mov dword ptr [ecx], eax
L10586964:
    cmp byte ptr [ebp - 06ah], 0
L10586968:
    lea eax, [ebp - 01ch]
L1058696B:
    jne short L10586970
L1058696D:
    lea eax, [ebp - 0ch]
L10586970:
    mov ecx, dword ptr [ebp - 0a4h]
L10586976:
    push eax
L10586977:
    push ecx
L10586978:
    lea ecx, [ebp - 0b0h]
L1058697E:
    call InsertVec2
L10586983:
    mov eax, dword ptr [ebp - 088h]
L10586989:
    xor esi, esi
L1058698B:
    mov dword ptr [ebp - 038h], esi
L1058698E:
    test eax, eax
L10586990:
    je short L105869AB
L10586992:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L10586998:
    mov ecx, dword ptr [edx]
L1058699A:
    mov edx, dword ptr [ecx]
L1058699C:
    mov edx, dword ptr [edx + 4]
L1058699F:
    add eax, eax
L105869A1:
    add eax, eax
L105869A3:
    add eax, eax
L105869A5:
    push eax
L105869A6:
    call edx
L105869A8:
    mov dword ptr [ebp - 038h], eax
L105869AB:
    mov ecx, dword ptr [ebp + 8]
L105869AE:
    mov dword ptr [ebp - 074h], ecx
L105869B1:
    cmp ecx, dword ptr [ebp + 0ch]
L105869B4:
    jg near ptr L10586AF5
L105869BA:
    lea ebx, [ebx + (L10586B5C - $ - 01a2h)]
L105869C0:
    mov eax, dword ptr [edi + 068h]
L105869C3:
    mov eax, dword ptr [eax + ecx*4]
L105869C6:
    mov edx, dword ptr [ebp - 090h]
L105869CC:
    cmp eax, dword ptr [ebx]
L105869CE:
    jle short L105869DE
L105869D0:
    cmp esi, edx
L105869D2:
    jge short L105869DE
L105869D4:
    cmp eax, dword ptr [ebx + esi*4]
L105869D7:
    jle short L105869DE
L105869D9:
    inc esi
L105869DA:
    cmp esi, edx
L105869DC:
    jl short L105869D4
L105869DE:
    test esi, esi
L105869E0:
    jle near ptr L10586AA5
L105869E6:
    cmp esi, edx
L105869E8:
    jge near ptr L10586AA3
L105869EE:
    mov ecx, dword ptr [ebx + esi*4]
L105869F1:
    mov edx, dword ptr [ebx + esi*4 - 4]
L105869F5:
    push 1
L105869F7:
    push ecx
L105869F8:
    push edx
L105869F9:
    push eax
L105869FA:
    call Fraction
L105869FF:
    fstp dword ptr [ebp - 088h]
L10586A05:
    mov eax, dword ptr [ebp - 0b0h]
L10586A0B:
    movss xmm5, dword ptr [ebp - 088h]
L10586A13:
    movss xmm2, dword ptr [__real@3f800000]
L10586A1B:
    movss xmm4, dword ptr [eax + esi*8 - 4]
L10586A21:
    movss xmm1, dword ptr [eax + esi*8 + 4]
L10586A27:
    mov edx, dword ptr [ebp - 074h]
L10586A2A:
    movaps xmm0, xmm2
L10586A2D:
    subss xmm0, xmm5
L10586A31:
    mulss xmm4, xmm0
L10586A35:
    movaps xmm3, xmm0
L10586A38:
    mulss xmm3, dword ptr [eax + esi*8 - 8]
L10586A3E:
    movss xmm0, dword ptr [eax + esi*8]
L10586A43:
    mov eax, dword ptr [edi + 098h]
L10586A49:
    mulss xmm0, xmm5
L10586A4D:
    mulss xmm1, xmm5
L10586A51:
    movss xmm5, dword ptr [ebp - 0b4h]
L10586A59:
    lea ecx, [edi + 098h]
L10586A5F:
    addss xmm0, xmm3
L10586A63:
    addss xmm1, xmm4
L10586A67:
    movss xmm4, dword ptr [eax + edx*8 + 4]
L10586A6D:
    lea eax, [eax + edx*8]
L10586A70:
    subss xmm2, xmm5
L10586A74:
    movaps xmm3, xmm2
L10586A77:
    mulss xmm3, dword ptr [eax]
L10586A7B:
    add esp, 010h
L10586A7E:
    lea eax, [ebp - 060h]
L10586A81:
    mulss xmm4, xmm2
L10586A85:
    mulss xmm0, xmm5
L10586A89:
    mulss xmm1, xmm5
L10586A8D:
    push eax
L10586A8E:
    addss xmm0, xmm3
L10586A92:
    addss xmm1, xmm4
L10586A96:
    movss dword ptr [ebp - 060h], xmm0
L10586A9B:
    movss dword ptr [ebp - 05ch], xmm1
L10586AA0:
    push edx
L10586AA1:
    jmp short L10586AE0
L10586AA3:
    test esi, esi
L10586AA5:
    jne short L10586AE8
L10586AA7:
    cmp eax, dword ptr [ebx]
L10586AA9:
    jne short L10586AE8
L10586AAB:
    cmp dword ptr [ebp + 01ch], 0
L10586AAF:
    jne short L10586ABC
L10586AB1:
    mov edx, dword ptr [edi + 098h]
L10586AB7:
    lea eax, [edx + ecx*8]
L10586ABA:
    jmp short L10586AC2
L10586ABC:
    mov eax, dword ptr [ebp - 0b0h]
L10586AC2:
    movss xmm0, dword ptr [eax]
L10586AC6:
    movss dword ptr [ebp - 068h], xmm0
L10586ACB:
    movss xmm0, dword ptr [eax + 4]
L10586AD0:
    lea eax, [ebp - 068h]
L10586AD3:
    push eax
L10586AD4:
    push ecx
L10586AD5:
    movss dword ptr [ebp - 064h], xmm0
L10586ADA:
    lea ecx, [edi + 098h]
L10586AE0:
    call SetVec2
L10586AE5:
    mov ecx, dword ptr [ebp - 074h]
L10586AE8:
    inc ecx
L10586AE9:
    mov dword ptr [ebp - 074h], ecx
L10586AEC:
    cmp ecx, dword ptr [ebp + 0ch]
L10586AEF:
    jle near ptr L105869C0
L10586AF5:
    mov eax, dword ptr [ebp - 038h]
L10586AF8:
    test eax, eax
L10586AFA:
    je short L10586B0C
L10586AFC:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L10586B02:
    mov ecx, dword ptr [ecx]
L10586B04:
    mov edx, dword ptr [ecx]
L10586B06:
    push eax
L10586B07:
    mov eax, dword ptr [edx + 014h]
L10586B0A:
    call eax
L10586B0C:
    cmp dword ptr [ebp - 0a8h], 0
L10586B13:
    jl short L10586B2F
L10586B15:
    mov eax, dword ptr [ebp - 0b0h]
L10586B1B:
    test eax, eax
L10586B1D:
    je short L10586B2F
L10586B1F:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L10586B25:
    mov ecx, dword ptr [ecx]
L10586B27:
    mov edx, dword ptr [ecx]
L10586B29:
    push eax
L10586B2A:
    mov eax, dword ptr [edx + 014h]
L10586B2D:
    call eax
L10586B2F:
    cmp dword ptr [ebp - 094h], 0
L10586B36:
    jl short L10586B4C
L10586B38:
    test ebx, ebx
L10586B3A:
    je short L10586B4C
L10586B3C:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L10586B42:
    mov ecx, dword ptr [ecx]
L10586B44:
    mov edx, dword ptr [ecx]
L10586B46:
    mov eax, dword ptr [edx + 014h]
L10586B49:
    push ebx
L10586B4A:
    call eax
L10586B4C:
    mov ecx, dword ptr [ebp - 4]
L10586B4F:
    pop edi
L10586B50:
    pop esi
L10586B51:
    xor ecx, ebp
L10586B53:
    pop ebx
L10586B54:
    call CheckCookie
L10586B59:
    mov esp, ebp
L10586B5B:
    pop ebp
L10586B5C:
    ret 018h
_MovieObjectsVector2DRoundFilter ENDP
END
