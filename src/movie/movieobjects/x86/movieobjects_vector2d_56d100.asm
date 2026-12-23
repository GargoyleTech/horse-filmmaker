; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
InsertTime TEXTEQU <?InsertBefore@?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAEHHABVDmeTime_t@@@Z>
EXTERN InsertTime:NEAR
InsertVec2 TEXTEQU <?InsertBefore@?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@QAEHHABVVector2D@@@Z>
EXTERN InsertVec2:NEAR
GrowTime TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTime:NEAR
GrowVec2 TEXTEQU <?Grow@?$CUtlMemory@VVector2D@@H@@QAEXH@Z>
EXTERN GrowVec2:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
literal_a8a56c SEGMENT DWORD READONLY 'DATA'
__real@3f800000 DD 03F800000h
literal_a8a56c ENDS
literal_a8c9e8 SEGMENT DWORD READONLY 'DATA'
__real@40800000 DD 040800000h
literal_a8c9e8 ENDS
.code
PUBLIC _MovieObjectsSampleVector2DBezier
_MovieObjectsSampleVector2DBezier PROC
L1056D100:
    push ebp
L1056D101:
    mov ebp, esp
L1056D103:
    sub esp, 038h
L1056D106:
    movd xmm1, dword ptr [ebp + 8]
L1056D10B:
    push ebx
L1056D10C:
    mov ebx, dword ptr [ebp + 0ch]
L1056D10F:
    lea eax, [ebx + 0ch]
L1056D112:
    mov dword ptr [ebp - 8], eax
L1056D115:
    mov eax, dword ptr [eax]
L1056D117:
    sub eax, dword ptr [ebx]
L1056D119:
    xorps xmm0, xmm0
L1056D11C:
    cvtsi2sd xmm0, eax
L1056D120:
    push esi
L1056D121:
    mov esi, dword ptr [ebp + 014h]
L1056D124:
    mov eax, dword ptr [esi + 0ch]
L1056D127:
    cvtdq2pd xmm1, xmm1
L1056D12B:
    divsd xmm0, xmm1
L1056D12F:
    cvtpd2ps xmm0, xmm0
L1056D133:
    mulss xmm0, dword ptr [__real@40800000]
L1056D13B:
    cvttss2si ecx, xmm0
L1056D13F:
    lea eax, [ecx + eax + 2]
L1056D143:
    push edi
L1056D144:
    mov dword ptr [ebp - 4], ecx
L1056D147:
    cmp dword ptr [esi + 4], eax
L1056D14A:
    jge short L1056D17E
L1056D14C:
    cmp dword ptr [esi + 8], 0
L1056D150:
    jl short L1056D17E
L1056D152:
    mov edx, dword ptr [esi]
L1056D154:
    mov dword ptr [esi + 4], eax
L1056D157:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1056D15D:
    mov ecx, dword ptr [ecx]
L1056D15F:
    add eax, eax
L1056D161:
    add eax, eax
L1056D163:
    push eax
L1056D164:
    test edx, edx
L1056D166:
    je short L1056D172
L1056D168:
    mov edi, dword ptr [ecx]
L1056D16A:
    push edx
L1056D16B:
    mov edx, dword ptr [edi + 0ch]
L1056D16E:
    call edx
L1056D170:
    jmp short L1056D179
L1056D172:
    mov edx, dword ptr [ecx]
L1056D174:
    mov eax, dword ptr [edx + 4]
L1056D177:
    call eax
L1056D179:
    mov ecx, dword ptr [ebp - 4]
L1056D17C:
    mov dword ptr [esi], eax
L1056D17E:
    mov edx, dword ptr [esi]
L1056D180:
    mov edi, dword ptr [ebp + 018h]
L1056D183:
    mov dword ptr [esi + 010h], edx
L1056D186:
    mov eax, dword ptr [edi + 0ch]
L1056D189:
    lea eax, [eax + ecx + 2]
L1056D18D:
    cmp dword ptr [edi + 4], eax
L1056D190:
    jge short L1056D1C5
L1056D192:
    cmp dword ptr [edi + 8], 0
L1056D196:
    jl short L1056D1C5
L1056D198:
    mov dword ptr [edi + 4], eax
L1056D19B:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1056D1A1:
    mov ecx, dword ptr [ecx]
L1056D1A3:
    mov edx, dword ptr [ecx]
L1056D1A5:
    add eax, eax
L1056D1A7:
    add eax, eax
L1056D1A9:
    add eax, eax
L1056D1AB:
    cmp dword ptr [edi], 0
L1056D1AE:
    push eax
L1056D1AF:
    je short L1056D1BB
L1056D1B1:
    mov eax, dword ptr [edi]
L1056D1B3:
    mov edx, dword ptr [edx + 0ch]
L1056D1B6:
    push eax
L1056D1B7:
    call edx
L1056D1B9:
    jmp short L1056D1C0
L1056D1BB:
    mov eax, dword ptr [edx + 4]
L1056D1BE:
    call eax
L1056D1C0:
    mov ecx, dword ptr [ebp - 4]
L1056D1C3:
    mov dword ptr [edi], eax
L1056D1C5:
    mov edx, dword ptr [edi]
L1056D1C7:
    mov dword ptr [edi + 010h], edx
L1056D1CA:
    mov edx, dword ptr [esi + 0ch]
L1056D1CD:
    test edx, edx
L1056D1CF:
    jle short L1056D1D9
L1056D1D1:
    mov eax, dword ptr [esi]
L1056D1D3:
    lea eax, [eax + edx*4 - 4]
L1056D1D7:
    jmp short L1056D1E3
L1056D1D9:
    mov dword ptr [ebp + 014h], 080000001h
L1056D1E0:
    lea eax, [ebp + 014h]
L1056D1E3:
    mov eax, dword ptr [eax]
L1056D1E5:
    mov dword ptr [ebp + 014h], eax
L1056D1E8:
    cmp ecx, 2
L1056D1EB:
    jge short L1056D23C
L1056D1ED:
    cmp dword ptr [ebx], eax
L1056D1EF:
    jle short L1056D20C
L1056D1F1:
    push ebx
L1056D1F2:
    push edx
L1056D1F3:
    mov ecx, esi
L1056D1F5:
    call InsertTime
L1056D1FA:
    mov ecx, dword ptr [ebp - 8]
L1056D1FD:
    mov edx, dword ptr [esi + 0ch]
L1056D200:
    push ecx
L1056D201:
    push edx
L1056D202:
    mov ecx, esi
L1056D204:
    call InsertTime
L1056D209:
    mov eax, dword ptr [ebp + 014h]
L1056D20C:
    mov ecx, dword ptr [ebp - 8]
L1056D20F:
    cmp dword ptr [ecx], eax
L1056D211:
    jle near ptr L1056D5AC
L1056D217:
    mov esi, dword ptr [ebp + 010h]
L1056D21A:
    mov edx, dword ptr [edi + 0ch]
L1056D21D:
    push esi
L1056D21E:
    push edx
L1056D21F:
    mov ecx, edi
L1056D221:
    call InsertVec2
L1056D226:
    lea eax, [esi + 018h]
L1056D229:
    push eax
L1056D22A:
    mov eax, dword ptr [edi + 0ch]
L1056D22D:
    push eax
L1056D22E:
    mov ecx, edi
L1056D230:
    call InsertVec2
L1056D235:
    pop edi
L1056D236:
    pop esi
L1056D237:
    pop ebx
L1056D238:
    mov esp, ebp
L1056D23A:
    pop ebp
L1056D23B:
    ret 
L1056D23C:
    movss xmm1, dword ptr [__real@3f800000]
L1056D244:
    lea edx, [ecx - 1]
L1056D247:
    xorps xmm0, xmm0
L1056D24A:
    cvtsi2ss xmm0, edx
L1056D24E:
    mov edx, 1
L1056D253:
    divss xmm1, xmm0
L1056D257:
    movss dword ptr [ebp - 010h], xmm1
L1056D25C:
    mov dword ptr [ebp + 018h], eax
L1056D25F:
    mov dword ptr [ebp - 0ch], edx
L1056D262:
    cmp ecx, edx
L1056D264:
    jle near ptr L1056D542
L1056D26A:
    jmp short L1056D275
L1056D26C:
    ALIGN 16
L1056D270:
    movss xmm1, dword ptr [ebp - 010h]
L1056D275:
    movd xmm2, dword ptr [ebx + 4]
L1056D27A:
    movd xmm3, dword ptr [ebx + 8]
L1056D27F:
    cvtdq2pd xmm3, xmm3
L1056D283:
    cvtdq2pd xmm2, xmm2
L1056D287:
    xorps xmm0, xmm0
L1056D28A:
    cvtsi2ss xmm0, edx
L1056D28E:
    mulss xmm0, xmm1
L1056D292:
    movss xmm1, dword ptr [__real@3f800000]
L1056D29A:
    cvtps2pd xmm4, xmm0
L1056D29D:
    mulsd xmm4, xmm3
L1056D2A1:
    subss xmm1, xmm0
L1056D2A5:
    cvtps2pd xmm5, xmm1
L1056D2A8:
    mulsd xmm5, xmm2
L1056D2AC:
    addsd xmm4, xmm5
L1056D2B0:
    movd xmm5, dword ptr [ebx]
L1056D2B4:
    cvtdq2pd xmm5, xmm5
L1056D2B8:
    cvttsd2si eax, xmm4
L1056D2BC:
    cvtps2pd xmm6, xmm0
L1056D2BF:
    cvtps2pd xmm4, xmm1
L1056D2C2:
    mulsd xmm4, xmm5
L1056D2C6:
    cvtps2pd xmm5, xmm0
L1056D2C9:
    mulsd xmm2, xmm5
L1056D2CD:
    addsd xmm4, xmm2
L1056D2D1:
    cvttsd2si edx, xmm4
L1056D2D5:
    xorps xmm2, xmm2
L1056D2D8:
    cvtsi2sd xmm2, edx
L1056D2DC:
    mov edx, dword ptr [ebp - 8]
L1056D2DF:
    cvtps2pd xmm5, xmm1
L1056D2E2:
    mulsd xmm5, xmm2
L1056D2E6:
    xorps xmm4, xmm4
L1056D2E9:
    cvtsi2sd xmm4, eax
L1056D2ED:
    movapd xmm2, xmm4
L1056D2F1:
    mulsd xmm2, xmm6
L1056D2F5:
    addsd xmm5, xmm2
L1056D2F9:
    cvttsd2si eax, xmm5
L1056D2FD:
    xorps xmm5, xmm5
L1056D300:
    cvtsi2sd xmm5, eax
L1056D304:
    cvtps2pd xmm6, xmm0
L1056D307:
    cvtps2pd xmm2, xmm1
L1056D30A:
    mulsd xmm2, xmm5
L1056D30E:
    movd xmm5, dword ptr [edx]
L1056D312:
    cvtdq2pd xmm5, xmm5
L1056D316:
    mulsd xmm5, xmm6
L1056D31A:
    cvtps2pd xmm6, xmm1
L1056D31D:
    mulsd xmm6, xmm3
L1056D321:
    addsd xmm5, xmm6
L1056D325:
    cvttsd2si eax, xmm5
L1056D329:
    xorps xmm3, xmm3
L1056D32C:
    cvtsi2sd xmm3, eax
L1056D330:
    mov eax, dword ptr [ebp + 018h]
L1056D333:
    cvtps2pd xmm5, xmm0
L1056D336:
    mulsd xmm3, xmm5
L1056D33A:
    cvtps2pd xmm5, xmm1
L1056D33D:
    mulsd xmm5, xmm4
L1056D341:
    addsd xmm5, xmm3
L1056D345:
    xorps xmm3, xmm3
L1056D348:
    cvttsd2si edx, xmm5
L1056D34C:
    cvtsi2sd xmm3, edx
L1056D350:
    cvtps2pd xmm4, xmm0
L1056D353:
    mulsd xmm3, xmm4
L1056D357:
    addsd xmm3, xmm2
L1056D35B:
    cvttsd2si edx, xmm3
L1056D35F:
    mov dword ptr [ebp + 014h], edx
L1056D362:
    cmp edx, eax
L1056D364:
    jle near ptr L1056D531
L1056D36A:
    mov eax, dword ptr [ebp + 010h]
L1056D36D:
    movss xmm5, dword ptr [eax + 4]
L1056D372:
    movss xmm2, dword ptr [eax + 8]
L1056D377:
    movss xmm3, dword ptr [eax + 0ch]
L1056D37C:
    movss xmm7, dword ptr [eax + 01ch]
L1056D381:
    mov ebx, dword ptr [esi + 0ch]
L1056D384:
    mulss xmm2, xmm0
L1056D388:
    mulss xmm3, xmm0
L1056D38C:
    mulss xmm5, xmm1
L1056D390:
    addss xmm3, xmm5
L1056D394:
    movss dword ptr [ebp - 014h], xmm3
L1056D399:
    movaps xmm4, xmm1
L1056D39C:
    mulss xmm4, dword ptr [eax]
L1056D3A0:
    addss xmm2, xmm4
L1056D3A4:
    movss dword ptr [ebp - 018h], xmm2
L1056D3A9:
    movss xmm2, dword ptr [eax + 014h]
L1056D3AE:
    movaps xmm5, xmm2
L1056D3B1:
    movaps xmm4, xmm1
L1056D3B4:
    movaps xmm3, xmm4
L1056D3B7:
    mulss xmm3, dword ptr [eax + 8]
L1056D3BC:
    mulss xmm4, dword ptr [eax + 0ch]
L1056D3C1:
    movaps xmm6, xmm4
L1056D3C4:
    movss xmm4, dword ptr [eax + 010h]
L1056D3C9:
    mulss xmm5, xmm0
L1056D3CD:
    addss xmm5, xmm6
L1056D3D1:
    movaps xmm6, xmm1
L1056D3D4:
    mulss xmm2, xmm6
L1056D3D8:
    mulss xmm4, xmm0
L1056D3DC:
    addss xmm4, xmm3
L1056D3E0:
    movaps xmm3, xmm6
L1056D3E3:
    mulss xmm3, dword ptr [eax + 010h]
L1056D3E8:
    movss xmm6, dword ptr [eax + 018h]
L1056D3ED:
    mov eax, dword ptr [esi + 4]
L1056D3F0:
    mulss xmm6, xmm0
L1056D3F4:
    addss xmm6, xmm3
L1056D3F8:
    movss dword ptr [ebp - 024h], xmm5
L1056D3FD:
    mulss xmm7, xmm0
L1056D401:
    addss xmm7, xmm2
L1056D405:
    movaps xmm3, xmm1
L1056D408:
    movaps xmm5, xmm3
L1056D40B:
    mulss xmm5, dword ptr [ebp - 018h]
L1056D410:
    mulss xmm3, dword ptr [ebp - 014h]
L1056D415:
    movaps xmm2, xmm4
L1056D418:
    mulss xmm2, xmm0
L1056D41C:
    addss xmm2, xmm5
L1056D420:
    movss dword ptr [ebp - 038h], xmm2
L1056D425:
    movaps xmm2, xmm1
L1056D428:
    movaps xmm5, xmm2
L1056D42B:
    mulss xmm2, dword ptr [ebp - 024h]
L1056D430:
    movss dword ptr [ebp - 02ch], xmm3
L1056D435:
    movss xmm3, dword ptr [ebp - 024h]
L1056D43A:
    mulss xmm7, xmm0
L1056D43E:
    addss xmm7, xmm2
L1056D442:
    mulss xmm6, xmm0
L1056D446:
    mulss xmm3, xmm0
L1056D44A:
    addss xmm3, dword ptr [ebp - 02ch]
L1056D44F:
    mulss xmm5, xmm4
L1056D453:
    addss xmm6, xmm5
L1056D457:
    movaps xmm2, xmm1
L1056D45A:
    mulss xmm2, dword ptr [ebp - 038h]
L1056D45F:
    lea ecx, [ebx + 1]
L1056D462:
    mulss xmm1, xmm3
L1056D466:
    mulss xmm6, xmm0
L1056D46A:
    mulss xmm7, xmm0
L1056D46E:
    addss xmm6, xmm2
L1056D472:
    addss xmm7, xmm1
L1056D476:
    movss dword ptr [ebp - 020h], xmm6
L1056D47B:
    movss dword ptr [ebp - 01ch], xmm7
L1056D480:
    cmp ecx, eax
L1056D482:
    jle short L1056D491
L1056D484:
    mov edx, ebx
L1056D486:
    sub edx, eax
L1056D488:
    inc edx
L1056D489:
    push edx
L1056D48A:
    mov ecx, esi
L1056D48C:
    call GrowTime
L1056D491:
    inc dword ptr [esi + 0ch]
L1056D494:
    mov eax, dword ptr [esi + 0ch]
L1056D497:
    mov ecx, dword ptr [esi]
L1056D499:
    sub eax, ebx
L1056D49B:
    dec eax
L1056D49C:
    mov dword ptr [esi + 010h], ecx
L1056D49F:
    test eax, eax
L1056D4A1:
    jle short L1056D4B8
L1056D4A3:
    add eax, eax
L1056D4A5:
    add eax, eax
L1056D4A7:
    lea ecx, [ecx + ebx*4]
L1056D4AA:
    push eax
L1056D4AB:
    push ecx
L1056D4AC:
    add ecx, 4
L1056D4AF:
    push ecx
L1056D4B0:
    call MoveBytes
L1056D4B5:
    add esp, 0ch
L1056D4B8:
    mov ecx, dword ptr [esi]
L1056D4BA:
    lea ebx, [ecx + ebx*4]
L1056D4BD:
    test ebx, ebx
L1056D4BF:
    je short L1056D4C6
L1056D4C1:
    mov edx, dword ptr [ebp + 014h]
L1056D4C4:
    mov dword ptr [ebx], edx
L1056D4C6:
    mov ebx, dword ptr [edi + 0ch]
L1056D4C9:
    mov eax, dword ptr [edi + 4]
L1056D4CC:
    lea ecx, [ebx + 1]
L1056D4CF:
    cmp ecx, eax
L1056D4D1:
    jle short L1056D4E0
L1056D4D3:
    mov edx, ebx
L1056D4D5:
    sub edx, eax
L1056D4D7:
    inc edx
L1056D4D8:
    push edx
L1056D4D9:
    mov ecx, edi
L1056D4DB:
    call GrowVec2
L1056D4E0:
    inc dword ptr [edi + 0ch]
L1056D4E3:
    mov eax, dword ptr [edi + 0ch]
L1056D4E6:
    mov ecx, dword ptr [edi]
L1056D4E8:
    sub eax, ebx
L1056D4EA:
    dec eax
L1056D4EB:
    mov dword ptr [edi + 010h], ecx
L1056D4EE:
    test eax, eax
L1056D4F0:
    jle short L1056D509
L1056D4F2:
    add eax, eax
L1056D4F4:
    add eax, eax
L1056D4F6:
    add eax, eax
L1056D4F8:
    lea ecx, [ecx + ebx*8]
L1056D4FB:
    push eax
L1056D4FC:
    push ecx
L1056D4FD:
    add ecx, 8
L1056D500:
    push ecx
L1056D501:
    call MoveBytes
L1056D506:
    add esp, 0ch
L1056D509:
    mov ecx, dword ptr [edi]
L1056D50B:
    lea ebx, [ecx + ebx*8]
L1056D50E:
    test ebx, ebx
L1056D510:
    je short L1056D525
L1056D512:
    movss xmm0, dword ptr [ebp - 020h]
L1056D517:
    movss dword ptr [ebx], xmm0
L1056D51B:
    movss xmm0, dword ptr [ebp - 01ch]
L1056D520:
    movss dword ptr [ebx + 4], xmm0
L1056D525:
    mov eax, dword ptr [ebp + 014h]
L1056D528:
    mov ebx, dword ptr [ebp + 0ch]
L1056D52B:
    mov ecx, dword ptr [ebp - 4]
L1056D52E:
    mov dword ptr [ebp + 018h], eax
L1056D531:
    mov edx, dword ptr [ebp - 0ch]
L1056D534:
    add edx, 2
L1056D537:
    mov dword ptr [ebp - 0ch], edx
L1056D53A:
    cmp edx, ecx
L1056D53C:
    jl near ptr L1056D270
L1056D542:
    mov edx, dword ptr [ebp - 8]
L1056D545:
    cmp dword ptr [edx], eax
L1056D547:
    jle short L1056D5AC
L1056D549:
    mov ebx, dword ptr [esi + 0ch]
L1056D54C:
    mov eax, dword ptr [esi + 4]
L1056D54F:
    lea ecx, [ebx + 1]
L1056D552:
    cmp ecx, eax
L1056D554:
    jle short L1056D563
L1056D556:
    mov edx, ebx
L1056D558:
    sub edx, eax
L1056D55A:
    inc edx
L1056D55B:
    push edx
L1056D55C:
    mov ecx, esi
L1056D55E:
    call GrowTime
L1056D563:
    inc dword ptr [esi + 0ch]
L1056D566:
    mov eax, dword ptr [esi + 0ch]
L1056D569:
    mov ecx, dword ptr [esi]
L1056D56B:
    sub eax, ebx
L1056D56D:
    dec eax
L1056D56E:
    mov dword ptr [esi + 010h], ecx
L1056D571:
    test eax, eax
L1056D573:
    jle short L1056D58A
L1056D575:
    add eax, eax
L1056D577:
    add eax, eax
L1056D579:
    lea ecx, [ecx + ebx*4]
L1056D57C:
    push eax
L1056D57D:
    push ecx
L1056D57E:
    add ecx, 4
L1056D581:
    push ecx
L1056D582:
    call MoveBytes
L1056D587:
    add esp, 0ch
L1056D58A:
    mov ecx, dword ptr [esi]
L1056D58C:
    lea ebx, [ecx + ebx*4]
L1056D58F:
    test ebx, ebx
L1056D591:
    je short L1056D59A
L1056D593:
    mov edx, dword ptr [ebp - 8]
L1056D596:
    mov eax, dword ptr [edx]
L1056D598:
    mov dword ptr [ebx], eax
L1056D59A:
    mov eax, dword ptr [ebp + 010h]
L1056D59D:
    mov ecx, dword ptr [edi + 0ch]
L1056D5A0:
    add eax, 018h
L1056D5A3:
    push eax
L1056D5A4:
    push ecx
L1056D5A5:
    mov ecx, edi
L1056D5A7:
    call InsertVec2
L1056D5AC:
    pop edi
L1056D5AD:
    pop esi
L1056D5AE:
    pop ebx
L1056D5AF:
    mov esp, ebp
L1056D5B1:
    pop ebp
L1056D5B2:
    ret 
_MovieObjectsSampleVector2DBezier ENDP
END
