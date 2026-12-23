.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN ParticleSystemManager:DWORD
EXTERN FloatHalf:DWORD
EXTERN DefaultSequenceSample:DWORD
EXTERN QuadNegative4000:DWORD
EXTERN QuadPositive4000:DWORD
EXTERN FloatOne:DWORD
EXTERN GetMaterial:NEAR
EXTERN GetSampleForSequence:NEAR
EXTERN InitializeFlashlightState:NEAR
EXTERN ResetVertexBuilder:NEAR
EXTERN GenerateIndices:NEAR
EXTERN CheckSecurityCookie:NEAR

.code
PUBLIC _IfmRenderProjected
_IfmRenderProjected PROC
loc_000:
    push ebp
loc_001:
    mov ebp, esp
loc_003:
    sub esp, 0388h
loc_009:
    mov eax, dword ptr [SecurityCookie]
loc_00e:
    xor eax, ebp
loc_010:
    mov dword ptr [ebp - 4], eax
loc_013:
    mov eax, dword ptr [ebp + 010h]
loc_016:
    mov dword ptr [ebp - 037ch], eax
loc_01c:
    mov eax, dword ptr [ebp + 014h]
loc_01f:
    mov byte ptr [eax + 010h], 1
loc_023:
    mov ecx, dword ptr [ParticleSystemManager]
loc_029:
    mov ecx, dword ptr [ecx + 013ch]
loc_02f:
    mov edx, dword ptr [ecx]
loc_031:
    mov eax, dword ptr [edx + 024h]
loc_034:
    push ebx
loc_035:
    mov ebx, dword ptr [ebp + 0ch]
loc_038:
    push edi
loc_039:
    mov edi, dword ptr [ebp + 8]
loc_03c:
    mov dword ptr [ebp - 0358h], edi
loc_042:
    call eax
loc_044:
    test al, al
loc_046:
    je near ptr loc_659
loc_04c:
    mov ecx, dword ptr [ebx + 060h]
loc_04f:
    push esi
loc_050:
    call GetMaterial
loc_055:
    mov edx, dword ptr [edi]
loc_057:
    xor esi, esi
loc_059:
    push esi
loc_05a:
    push eax
loc_05b:
    mov eax, dword ptr [edx + 024h]
loc_05e:
    mov ecx, edi
loc_060:
    call eax
loc_062:
    mov ecx, dword ptr [ebx + 8]
loc_065:
    mov dword ptr [ebp - 0354h], ecx
loc_06b:
    xor ecx, ecx
loc_06d:
    mov dword ptr [ebp - 0350h], ecx
loc_073:
    cmp dword ptr [ebx + 044h], esi
loc_076:
    jle near ptr loc_658
loc_07c:
    jmp short loc_088
loc_07e:
    mov edi, edi
loc_080:
    mov ecx, dword ptr [ebp - 0350h]
loc_086:
    xor esi, esi
loc_088:
    mov edi, dword ptr [ebx + 0f8h]
loc_08e:
    mov eax, ecx
loc_090:
    cdq 
loc_091:
    and edx, 3
loc_094:
    add eax, edx
loc_096:
    mov edx, dword ptr [ebx + 0158h]
loc_09c:
    sar eax, 2
loc_09f:
    imul edx, eax
loc_0a2:
    and ecx, 3
loc_0a5:
    add edx, ecx
loc_0a7:
    movss xmm1, dword ptr [edi + edx*4]
loc_0ac:
    lea edx, [edi + edx*4]
loc_0af:
    mov edi, dword ptr [ebx + 0114h]
loc_0b5:
    movss dword ptr [ebp - 0364h], xmm1
loc_0bd:
    movss xmm1, dword ptr [edx + 010h]
loc_0c2:
    movss dword ptr [ebp - 0360h], xmm1
loc_0ca:
    movss xmm1, dword ptr [edx + 020h]
loc_0cf:
    mov edx, dword ptr [ebx + 0174h]
loc_0d5:
    imul edx, eax
loc_0d8:
    add edx, ecx
loc_0da:
    lea edx, [edi + edx*4]
loc_0dd:
    mov dword ptr [ebp - 0384h], edx
loc_0e3:
    mov edx, dword ptr [ebx + 0198h]
loc_0e9:
    mov edi, dword ptr [ebx + 0138h]
loc_0ef:
    imul edx, eax
loc_0f2:
    add edx, ecx
loc_0f4:
    lea edx, [edi + edx*4]
loc_0f7:
    mov edi, dword ptr [ebx + 0110h]
loc_0fd:
    mov dword ptr [ebp - 0388h], edx
loc_103:
    mov edx, dword ptr [ebx + 0170h]
loc_109:
    imul edx, eax
loc_10c:
    add edx, ecx
loc_10e:
    lea edx, [edi + edx*4]
loc_111:
    mov edi, dword ptr [ebx + 0104h]
loc_117:
    mov dword ptr [ebp - 0368h], edx
loc_11d:
    mov edx, dword ptr [ebx + 0164h]
loc_123:
    imul edx, eax
loc_126:
    add edx, ecx
loc_128:
    lea edx, [edi + edx*4]
loc_12b:
    mov edi, dword ptr [ebx + 0108h]
loc_131:
    mov dword ptr [ebp - 0380h], edx
loc_137:
    mov edx, dword ptr [ebx + 0168h]
loc_13d:
    imul edx, eax
loc_140:
    xorps xmm0, xmm0
loc_143:
    movss xmm3, dword ptr [FloatHalf]
loc_14b:
    add edx, ecx
loc_14d:
    lea edx, [edi + edx*4]
loc_150:
    mov edi, dword ptr [ebx + 012ch]
loc_156:
    mov dword ptr [ebp - 034ch], edx
loc_15c:
    mov edx, dword ptr [ebx + 018ch]
loc_162:
    imul edx, eax
loc_165:
    add edx, ecx
loc_167:
    lea edi, [edi + edx*4]
loc_16a:
    movss dword ptr [ebp - 035ch], xmm1
loc_172:
    mov edx, OFFSET DefaultSequenceSample
loc_177:
    cmp dword ptr [ebp - 0354h], esi
loc_17d:
    je short loc_1b5
loc_17f:
    mov edx, dword ptr [ebx + 017ch]
loc_185:
    imul edx, eax
loc_188:
    mov eax, dword ptr [ebx + 011ch]
loc_18e:
    add edx, ecx
loc_190:
    cvttss2si ecx, dword ptr [eax + edx*4]
loc_195:
    mov edx, dword ptr [ebp - 0354h]
loc_19b:
    push ecx
loc_19c:
    sub esp, 8
loc_19f:
    movss dword ptr [esp + 4], xmm0
loc_1a5:
    movss dword ptr [esp], xmm0
loc_1aa:
    push edx
loc_1ab:
    call GetSampleForSequence
loc_1b0:
    add esp, 010h
loc_1b3:
    mov edx, eax
loc_1b5:
    movss xmm2, dword ptr [edx + 8]
loc_1ba:
    movss xmm1, dword ptr [edx]
loc_1be:
    movaps xmm0, xmm2
loc_1c1:
    subss xmm0, xmm1
loc_1c5:
    movss dword ptr [ebp - 0378h], xmm0
loc_1cd:
    movss xmm0, dword ptr [edx + 0ch]
loc_1d2:
    subss xmm0, dword ptr [edx + 4]
loc_1d7:
    or eax, -1
loc_1da:
    movss dword ptr [ebp - 0374h], xmm0
loc_1e2:
    addss xmm1, xmm2
loc_1e6:
    mulss xmm1, xmm3
loc_1ea:
    mulss xmm0, xmm3
loc_1ee:
    lea ecx, [ebp - 0348h]
loc_1f4:
    movss dword ptr [ebp - 0370h], xmm1
loc_1fc:
    movss dword ptr [ebp - 036ch], xmm0
loc_204:
    mov dword ptr [ebp - 0138h], esi
loc_20a:
    mov byte ptr [ebp - 0130h], 0
loc_211:
    mov dword ptr [ebp - 011ch], esi
loc_217:
    mov dword ptr [ebp - 0118h], esi
loc_21d:
    mov dword ptr [ebp - 0114h], esi
loc_223:
    mov dword ptr [ebp - 010ch], esi
loc_229:
    mov dword ptr [ebp - 0108h], esi
loc_22f:
    mov dword ptr [ebp - 0104h], eax
loc_235:
    mov dword ptr [ebp - 0100h], esi
loc_23b:
    mov dword ptr [ebp - 054h], esi
loc_23e:
    mov dword ptr [ebp - 010h], eax
loc_241:
    mov dword ptr [ebp - 0ch], esi
loc_244:
    mov dword ptr [ebp - 048h], esi
loc_247:
    mov dword ptr [ebp - 044h], esi
loc_24a:
    mov dword ptr [ebp - 04ch], esi
loc_24d:
    mov dword ptr [ebp - 014h], esi
loc_250:
    mov dword ptr [ebp - 0ach], eax
loc_256:
    call InitializeFlashlightState
loc_25b:
    movss xmm0, dword ptr [ebp - 0364h]
loc_263:
    mov eax, dword ptr [ebp - 0388h]
loc_269:
    mov ecx, dword ptr [ebp - 0384h]
loc_26f:
    mov edx, dword ptr [ebp - 0380h]
loc_275:
    movss dword ptr [ebp - 0348h], xmm0
loc_27d:
    movss xmm0, dword ptr [ebp - 0360h]
loc_285:
    movss dword ptr [ebp - 0344h], xmm0
loc_28d:
    movss xmm0, dword ptr [ebp - 035ch]
loc_295:
    movss dword ptr [ebp - 0340h], xmm0
loc_29d:
    movss xmm0, dword ptr [eax]
loc_2a1:
    mulss xmm0, dword ptr [ecx]
loc_2a5:
    mov eax, dword ptr [ebp - 0368h]
loc_2ab:
    movss xmm1, dword ptr [eax]
loc_2af:
    movss dword ptr [ebp - 02f8h], xmm1
loc_2b7:
    movss xmm1, dword ptr [eax + 010h]
loc_2bc:
    movss dword ptr [ebp - 02f4h], xmm1
loc_2c4:
    movss xmm1, dword ptr [eax + 020h]
loc_2c9:
    mov eax, dword ptr [ebp - 034ch]
loc_2cf:
    movss dword ptr [ebp - 02ech], xmm0
loc_2d7:
    movss dword ptr [ebp - 02f0h], xmm1
loc_2df:
    movss xmm0, dword ptr [edx]
loc_2e3:
    movss dword ptr [ebp - 0280h], xmm0
loc_2eb:
    movss xmm0, dword ptr [eax]
loc_2ef:
    movss dword ptr [ebp - 027ch], xmm0
loc_2f7:
    movss xmm0, dword ptr [ebp - 0378h]
loc_2ff:
    movss dword ptr [ebp - 0278h], xmm0
loc_307:
    movss xmm0, dword ptr [ebp - 0374h]
loc_30f:
    movss dword ptr [ebp - 0274h], xmm0
loc_317:
    movss xmm0, dword ptr [ebp - 0370h]
loc_31f:
    movss dword ptr [ebp - 0270h], xmm0
loc_327:
    movss xmm0, dword ptr [ebp - 036ch]
loc_32f:
    movss dword ptr [ebp - 026ch], xmm0
loc_337:
    movss xmm0, dword ptr [edi]
loc_33b:
    mov edi, dword ptr [ebp - 0358h]
loc_341:
    mov edx, dword ptr [edi]
loc_343:
    mov edx, dword ptr [edx + 0208h]
loc_349:
    lea eax, [ebp - 0348h]
loc_34f:
    push eax
loc_350:
    mov ecx, edi
loc_352:
    movss dword ptr [ebp - 0268h], xmm0
loc_35a:
    call edx
loc_35c:
    mov eax, dword ptr [edi]
loc_35e:
    mov edx, dword ptr [eax + 0e4h]
loc_364:
    push esi
loc_365:
    push esi
loc_366:
    push esi
loc_367:
    push 1
loc_369:
    mov ecx, edi
loc_36b:
    call edx
loc_36d:
    mov edi, eax
loc_36f:
    mov dword ptr [ebp - 0138h], edi
loc_375:
    mov byte ptr [ebp - 0130h], 1
loc_37c:
    mov dword ptr [ebp - 0134h], 7
loc_386:
    mov eax, dword ptr [edi]
loc_388:
    mov edx, dword ptr [eax + 028h]
loc_38b:
    push 2
loc_38d:
    mov ecx, edi
loc_38f:
    mov dword ptr [ebp - 034ch], edi
loc_395:
    call edx
loc_397:
    mov ecx, dword ptr [ebp - 0138h]
loc_39d:
    mov eax, dword ptr [ecx]
loc_39f:
    mov eax, dword ptr [eax + 044h]
loc_3a2:
    lea edx, [ebp - 01ech]
loc_3a8:
    push edx
loc_3a9:
    push 6
loc_3ab:
    push 4
loc_3ad:
    call eax
loc_3af:
    mov edx, dword ptr [ebp - 0150h]
loc_3b5:
    mov eax, dword ptr [ebp - 0148h]
loc_3bb:
    lea ecx, [edi + 4]
loc_3be:
    mov dword ptr [ebp - 011ch], ecx
loc_3c4:
    mov ecx, dword ptr [ebp - 013ch]
loc_3ca:
    mov dword ptr [ebp - 0114h], esi
loc_3d0:
    mov dword ptr [ebp - 0110h], edx
loc_3d6:
    mov dword ptr [ebp - 0120h], ecx
loc_3dc:
    mov dword ptr [ebp - 054h], edi
loc_3df:
    mov ecx, 029h
loc_3e4:
    lea esi, [ebp - 01ech]
loc_3ea:
    lea edi, [ebp - 0f8h]
loc_3f0:
    mov dword ptr [ebp - 0118h], 6
loc_3fa:
    mov byte ptr [ebp - 0fch], 0
loc_401:
    mov dword ptr [ebp - 012ch], eax
loc_407:
    rep movsd 
loc_409:
    mov edx, dword ptr [ebp - 019ch]
loc_40f:
    neg edx
loc_411:
    sbb edx, edx
loc_413:
    and edx, 2
loc_416:
    xor esi, esi
loc_418:
    cmp dword ptr [ebp - 010h], -1
loc_41c:
    mov dword ptr [ebp - 04ch], 4
loc_423:
    mov dword ptr [ebp - 0a8h], edx
loc_429:
    mov dword ptr [ebp - 048h], esi
loc_42c:
    mov byte ptr [ebp - 050h], 0
loc_430:
    jne short loc_447
loc_432:
    mov eax, dword ptr [ebp - 014ch]
loc_438:
    mov ecx, dword ptr [ebp - 0150h]
loc_43e:
    mov dword ptr [ebp - 014h], esi
loc_441:
    mov dword ptr [ebp - 010h], eax
loc_444:
    mov dword ptr [ebp - 0ch], ecx
loc_447:
    lea ecx, [ebp - 0f8h]
loc_44d:
    mov dword ptr [ebp - 010ch], esi
loc_453:
    call ResetVertexBuilder
loc_458:
    mov eax, dword ptr [ebp - 040h]
loc_45b:
    movss xmm3, dword ptr [QuadNegative4000]
loc_463:
    xorps xmm0, xmm0
loc_466:
    movss xmm1, dword ptr [FloatOne]
loc_46e:
    movss dword ptr [eax], xmm3
loc_472:
    movss dword ptr [eax + 4], xmm3
loc_477:
    movss dword ptr [eax + 8], xmm0
loc_47c:
    mov eax, dword ptr [ebp - 03ch]
loc_47f:
    movss dword ptr [eax], xmm0
loc_483:
    movss dword ptr [eax + 4], xmm0
loc_488:
    movss dword ptr [eax + 8], xmm1
loc_48d:
    mov eax, dword ptr [ebp - 044h]
loc_490:
    inc eax
loc_491:
    mov dword ptr [ebp - 044h], eax
loc_494:
    cmp eax, dword ptr [ebp - 048h]
loc_497:
    jle short loc_49c
loc_499:
    mov dword ptr [ebp - 048h], eax
loc_49c:
    mov eax, dword ptr [ebp - 040h]
loc_49f:
    add eax, dword ptr [ebp - 0f8h]
loc_4a5:
    movss xmm2, dword ptr [QuadPositive4000]
loc_4ad:
    mov dword ptr [ebp - 040h], eax
loc_4b0:
    movss dword ptr [eax], xmm3
loc_4b4:
    movss dword ptr [eax + 4], xmm2
loc_4b9:
    movss dword ptr [eax + 8], xmm0
loc_4be:
    mov eax, dword ptr [ebp - 03ch]
loc_4c1:
    movss dword ptr [eax], xmm0
loc_4c5:
    movss dword ptr [eax + 4], xmm0
loc_4ca:
    movss dword ptr [eax + 8], xmm1
loc_4cf:
    mov eax, dword ptr [ebp - 044h]
loc_4d2:
    inc eax
loc_4d3:
    mov dword ptr [ebp - 044h], eax
loc_4d6:
    cmp eax, dword ptr [ebp - 048h]
loc_4d9:
    jle short loc_4de
loc_4db:
    mov dword ptr [ebp - 048h], eax
loc_4de:
    mov eax, dword ptr [ebp - 040h]
loc_4e1:
    add eax, dword ptr [ebp - 0f8h]
loc_4e7:
    mov dword ptr [ebp - 040h], eax
loc_4ea:
    movss dword ptr [eax], xmm2
loc_4ee:
    movss dword ptr [eax + 4], xmm2
loc_4f3:
    movss dword ptr [eax + 8], xmm0
loc_4f8:
    mov eax, dword ptr [ebp - 03ch]
loc_4fb:
    movss dword ptr [eax], xmm0
loc_4ff:
    movss dword ptr [eax + 4], xmm0
loc_504:
    movss dword ptr [eax + 8], xmm1
loc_509:
    mov eax, dword ptr [ebp - 044h]
loc_50c:
    inc eax
loc_50d:
    mov dword ptr [ebp - 044h], eax
loc_510:
    cmp eax, dword ptr [ebp - 048h]
loc_513:
    jle short loc_518
loc_515:
    mov dword ptr [ebp - 048h], eax
loc_518:
    mov eax, dword ptr [ebp - 040h]
loc_51b:
    add eax, dword ptr [ebp - 0f8h]
loc_521:
    mov dword ptr [ebp - 040h], eax
loc_524:
    movss dword ptr [eax], xmm2
loc_528:
    movss dword ptr [eax + 4], xmm3
loc_52d:
    movss dword ptr [eax + 8], xmm0
loc_532:
    mov eax, dword ptr [ebp - 03ch]
loc_535:
    movss dword ptr [eax], xmm0
loc_539:
    movss dword ptr [eax + 4], xmm0
loc_53e:
    movss dword ptr [eax + 8], xmm1
loc_543:
    mov ecx, dword ptr [ebp - 044h]
loc_546:
    mov eax, dword ptr [ebp - 048h]
loc_549:
    inc ecx
loc_54a:
    mov dword ptr [ebp - 044h], ecx
loc_54d:
    cmp ecx, eax
loc_54f:
    jle short loc_556
loc_551:
    mov eax, ecx
loc_553:
    mov dword ptr [ebp - 048h], eax
loc_556:
    mov edx, dword ptr [ebp - 0f8h]
loc_55c:
    add dword ptr [ebp - 040h], edx
loc_55f:
    cmp byte ptr [ebp - 0130h], 0
loc_566:
    je short loc_5af
loc_568:
    mov edi, dword ptr [ebp - 0134h]
loc_56e:
    lea ecx, [edi - 4]
loc_571:
    cmp ecx, 6
loc_574:
    ja short loc_59f
loc_576:
    jmp dword ptr [ecx*4 + JumpTable]
loc_57d:
    lea eax, [eax + eax*2]
loc_580:
    add eax, eax
loc_582:
    cdq 
loc_583:
    and edx, 3
loc_586:
    add eax, edx
loc_588:
    sar eax, 2
loc_58b:
    jmp short loc_59f
loc_58d:
    xor eax, eax
loc_58f:
    jmp short loc_59f
loc_591:
    lea eax, [eax + eax*2 - 6]
loc_595:
    jmp short loc_59f
loc_597:
    lea eax, [eax + eax - 2]
loc_59b:
    jmp short loc_59f
loc_59d:
    add eax, eax
loc_59f:
    push eax
loc_5a0:
    push edi
loc_5a1:
    lea ecx, [ebp - 012ch]
loc_5a7:
    call GenerateIndices
loc_5ac:
    mov eax, dword ptr [ebp - 048h]
loc_5af:
    mov ecx, dword ptr [ebp - 0138h]
loc_5b5:
    mov edx, dword ptr [ecx]
loc_5b7:
    lea edi, [ebp - 01ech]
loc_5bd:
    push edi
loc_5be:
    mov edi, dword ptr [ebp - 0114h]
loc_5c4:
    push edi
loc_5c5:
    push eax
loc_5c6:
    mov eax, dword ptr [edx + 050h]
loc_5c9:
    call eax
loc_5cb:
    mov ecx, dword ptr [ebp - 034ch]
loc_5d1:
    mov eax, dword ptr [ebp - 037ch]
loc_5d7:
    push esi
loc_5d8:
    mov dword ptr [ebp - 011ch], esi
loc_5de:
    mov dword ptr [ebp - 0118h], esi
loc_5e4:
    mov dword ptr [ebp - 04ch], esi
loc_5e7:
    mov dword ptr [ebp - 054h], esi
loc_5ea:
    mov dword ptr [ebp - 0ach], -1
loc_5f4:
    mov dword ptr [ebp - 0138h], esi
loc_5fa:
    mov edx, dword ptr [ecx]
loc_5fc:
    mov edx, dword ptr [edx + 064h]
loc_5ff:
    push -1
loc_601:
    push eax
loc_602:
    call edx
loc_604:
    mov ecx, dword ptr [ebp - 054h]
loc_607:
    cmp ecx, esi
loc_609:
    je short loc_620
loc_60b:
    mov eax, dword ptr [ecx]
loc_60d:
    mov edx, dword ptr [eax + 8]
loc_610:
    call edx
loc_612:
    test al, al
loc_614:
    je short loc_620
loc_616:
    mov ecx, dword ptr [ebp - 054h]
loc_619:
    mov eax, dword ptr [ecx]
loc_61b:
    mov edx, dword ptr [eax + 010h]
loc_61e:
    call edx
loc_620:
    mov ecx, dword ptr [ebp - 011ch]
loc_626:
    cmp ecx, esi
loc_628:
    je short loc_642
loc_62a:
    mov eax, dword ptr [ecx]
loc_62c:
    mov edx, dword ptr [eax + 8]
loc_62f:
    call edx
loc_631:
    test al, al
loc_633:
    je short loc_642
loc_635:
    mov ecx, dword ptr [ebp - 011ch]
loc_63b:
    mov eax, dword ptr [ecx]
loc_63d:
    mov edx, dword ptr [eax + 010h]
loc_640:
    call edx
loc_642:
    mov eax, dword ptr [ebp - 0350h]
loc_648:
    inc eax
loc_649:
    mov dword ptr [ebp - 0350h], eax
loc_64f:
    cmp eax, dword ptr [ebx + 044h]
loc_652:
    jl near ptr loc_080
loc_658:
    pop esi
loc_659:
    mov ecx, dword ptr [ebp - 4]
loc_65c:
    pop edi
loc_65d:
    xor ecx, ebp
loc_65f:
    pop ebx
loc_660:
    call CheckSecurityCookie
loc_665:
    mov esp, ebp
loc_667:
    pop ebp
loc_668:
    ret 010h
loc_66b:
    nop 
JumpTable LABEL DWORD
    dd OFFSET loc_597
    dd OFFSET loc_59d
    dd OFFSET loc_591
    dd OFFSET loc_57d
    dd OFFSET loc_59f
    dd OFFSET loc_59f
    dd OFFSET loc_58d
 _IfmRenderProjected ENDP
END

