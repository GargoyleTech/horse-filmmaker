.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ext_0 :DWORD
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
EXTERN ext_4 :DWORD
EXTERN ext_5 :NEAR
EXTERN ext_6 :NEAR
EXTERN ext_7 :NEAR
EXTERN ext_8 :NEAR
EXTERN ext_9 :NEAR
EXTERN ext_10 :DWORD
EXTERN ext_11 :NEAR
EXTERN ext_12 :NEAR
EXTERN ext_13 :NEAR
.code
PUBLIC rotate_vector_4fd210
rotate_vector_4fd210 PROC
L104FD210:
    push ebp
L104FD211:
    mov ebp, esp
L104FD213:
    sub esp, 0154h
L104FD219:
    mov eax, dword ptr [ext_0]
L104FD21E:
    xor eax, ebp
L104FD220:
    mov dword ptr [ebp - 4], eax
L104FD223:
    mov eax, dword ptr [ebp + 014h]
L104FD226:
    mov ecx, dword ptr [ebp + 018h]
L104FD229:
    push ebx
L104FD22A:
    mov ebx, dword ptr [ebp + 8]
L104FD22D:
    push esi
L104FD22E:
    mov esi, dword ptr [ebp + 0ch]
L104FD231:
    movq xmm0, qword ptr [esi]
L104FD235:
    push edi
L104FD236:
    mov edi, dword ptr [ebp + 010h]
L104FD239:
    lea edx, [ebp - 0c4h]
L104FD23F:
    push edx
L104FD240:
    push eax
L104FD241:
    movq qword ptr [ebp - 0154h], xmm0
L104FD249:
    movq xmm0, qword ptr [esi + 8]
L104FD24E:
    push ecx
L104FD24F:
    movq qword ptr [ebp - 014ch], xmm0
L104FD257:
    call ext_1
L104FD25C:
    add esp, 0ch
L104FD25F:
    cmp byte ptr [ebp + 01ch], 0
L104FD263:
    jne near ptr L104FD3FC
L104FD269:
    lea eax, [ebp - 034h]
L104FD26C:
    push eax
L104FD26D:
    lea ecx, [ebp - 0c4h]
L104FD273:
    push ecx
L104FD274:
    call ext_2
L104FD279:
    lea edx, [ebp - 034h]
L104FD27C:
    push edx
L104FD27D:
    call ext_3
L104FD282:
    fstp dword ptr [ebp - 0128h]
L104FD288:
    movss xmm0, dword ptr [ebp - 0128h]
L104FD290:
    mulss xmm0, xmm0
L104FD294:
    movss dword ptr [ebp - 0128h], xmm0
L104FD29C:
    movss xmm0, dword ptr [ext_4]
L104FD2A4:
    divss xmm0, dword ptr [ebp - 0128h]
L104FD2AC:
    add esp, 0ch
L104FD2AF:
    ucomiss xmm0, dword ptr [ext_4]
L104FD2B6:
    lahf
L104FD2B7:
    test ah, 044h
L104FD2BA:
    jnp short L104FD33A
L104FD2BC:
    movss xmm1, dword ptr [ebp - 034h]
L104FD2C1:
    mulss xmm1, xmm0
L104FD2C5:
    movss dword ptr [ebp - 034h], xmm1
L104FD2CA:
    movss xmm1, dword ptr [ebp - 030h]
L104FD2CF:
    mulss xmm1, xmm0
L104FD2D3:
    movss dword ptr [ebp - 030h], xmm1
L104FD2D8:
    movss xmm1, dword ptr [ebp - 02ch]
L104FD2DD:
    mulss xmm1, xmm0
L104FD2E1:
    movss dword ptr [ebp - 02ch], xmm1
L104FD2E6:
    movss xmm1, dword ptr [ebp - 024h]
L104FD2EB:
    mulss xmm1, xmm0
L104FD2EF:
    movss dword ptr [ebp - 024h], xmm1
L104FD2F4:
    movss xmm1, dword ptr [ebp - 020h]
L104FD2F9:
    mulss xmm1, xmm0
L104FD2FD:
    movss dword ptr [ebp - 020h], xmm1
L104FD302:
    movss xmm1, dword ptr [ebp - 01ch]
L104FD307:
    mulss xmm1, xmm0
L104FD30B:
    movss dword ptr [ebp - 01ch], xmm1
L104FD310:
    movss xmm1, dword ptr [ebp - 014h]
L104FD315:
    mulss xmm1, xmm0
L104FD319:
    movss dword ptr [ebp - 014h], xmm1
L104FD31E:
    movss xmm1, dword ptr [ebp - 010h]
L104FD323:
    mulss xmm1, xmm0
L104FD327:
    movss dword ptr [ebp - 010h], xmm1
L104FD32C:
    movss xmm1, dword ptr [ebp - 0ch]
L104FD331:
    mulss xmm1, xmm0
L104FD335:
    movss dword ptr [ebp - 0ch], xmm1
L104FD33A:
    lea eax, [ebp - 0124h]
L104FD340:
    push eax
L104FD341:
    lea ecx, [ebp - 034h]
L104FD344:
    push ecx
L104FD345:
    call ext_5
L104FD34A:
    movss xmm0, dword ptr [esi]
L104FD34E:
    movss dword ptr [ebp - 0134h], xmm0
L104FD356:
    movss xmm0, dword ptr [esi + 4]
L104FD35B:
    lea edx, [ebp - 0134h]
L104FD361:
    movss dword ptr [ebp - 0130h], xmm0
L104FD369:
    movss xmm0, dword ptr [esi + 8]
L104FD36E:
    push edx
L104FD36F:
    movss dword ptr [ebp - 012ch], xmm0
L104FD377:
    call ext_6
L104FD37C:
    fstp dword ptr [ebp - 0128h]
L104FD382:
    lea eax, [ebp - 0144h]
L104FD388:
    push eax
L104FD389:
    lea ecx, [ebp - 0124h]
L104FD38F:
    push ecx
L104FD390:
    lea edx, [ebp - 0134h]
L104FD396:
    push edx
L104FD397:
    call ext_7
L104FD39C:
    fld dword ptr [ebp - 0144h]
L104FD3A2:
    fld dword ptr [ebp - 0128h]
L104FD3A8:
    movss xmm0, dword ptr [esi + 0ch]
L104FD3AD:
    fmul st(1), st(0)
L104FD3AF:
    movss dword ptr [ebp - 012ch], xmm0
L104FD3B7:
    fxch st(1)
L104FD3B9:
    add esp, 018h
L104FD3BC:
    fstp dword ptr [ebp - 0138h]
L104FD3C2:
    fld dword ptr [ebp - 0140h]
L104FD3C8:
    fmul st(0), st(1)
L104FD3CA:
    fstp dword ptr [ebp - 0134h]
L104FD3D0:
    movq xmm0, qword ptr [ebp - 0138h]
L104FD3D8:
    movq qword ptr [ebp - 0154h], xmm0
L104FD3E0:
    fmul dword ptr [ebp - 013ch]
L104FD3E6:
    fstp dword ptr [ebp - 0130h]
L104FD3EC:
    movq xmm0, qword ptr [ebp - 0130h]
L104FD3F4:
    movq qword ptr [ebp - 014ch], xmm0
L104FD3FC:
    lea eax, [ebp - 064h]
L104FD3FF:
    push eax
L104FD400:
    lea ecx, [ebp - 0154h]
L104FD406:
    push ecx
L104FD407:
    call ext_8
L104FD40C:
    movq xmm0, qword ptr [ebp - 064h]
L104FD411:
    movq qword ptr [ebp - 094h], xmm0
L104FD419:
    movq xmm0, qword ptr [ebp - 05ch]
L104FD41E:
    movq qword ptr [ebp - 08ch], xmm0
L104FD426:
    movq xmm0, qword ptr [ebp - 054h]
L104FD42B:
    movq qword ptr [ebp - 084h], xmm0
L104FD433:
    movq xmm0, qword ptr [ebp - 04ch]
L104FD438:
    movq qword ptr [ebp - 07ch], xmm0
L104FD43D:
    movq xmm0, qword ptr [ebp - 044h]
L104FD442:
    movq qword ptr [ebp - 074h], xmm0
L104FD447:
    movq xmm0, qword ptr [ebp - 03ch]
L104FD44C:
    movq qword ptr [ebp - 06ch], xmm0
L104FD451:
    movss xmm0, dword ptr [edi]
L104FD455:
    addss xmm0, dword ptr [ebp - 058h]
L104FD45A:
    movss dword ptr [ebp - 088h], xmm0
L104FD462:
    movss xmm0, dword ptr [edi + 4]
L104FD467:
    addss xmm0, dword ptr [ebp - 078h]
L104FD46C:
    movss dword ptr [ebp - 078h], xmm0
L104FD471:
    movss xmm0, dword ptr [ebp - 068h]
L104FD476:
    addss xmm0, dword ptr [edi + 8]
L104FD47B:
    lea edx, [ebp - 0f4h]
L104FD481:
    push edx
L104FD482:
    movss dword ptr [ebp - 068h], xmm0
L104FD487:
    call ext_9
L104FD48C:
    movss xmm0, dword ptr [ext_10]
L104FD494:
    movss xmm1, dword ptr [edi]
L104FD498:
    xorps xmm1, xmm0
L104FD49B:
    movss dword ptr [ebp - 0144h], xmm1
L104FD4A3:
    movss xmm1, dword ptr [edi + 4]
L104FD4A8:
    lea eax, [ebp - 0f4h]
L104FD4AE:
    xorps xmm1, xmm0
L104FD4B1:
    push eax
L104FD4B2:
    movss dword ptr [ebp - 0140h], xmm1
L104FD4BA:
    movss xmm1, dword ptr [edi + 8]
L104FD4BF:
    lea ecx, [ebp - 0144h]
L104FD4C5:
    push 3
L104FD4C7:
    xorps xmm1, xmm0
L104FD4CA:
    push ecx
L104FD4CB:
    movss dword ptr [ebp - 013ch], xmm1
L104FD4D3:
    call ext_11
L104FD4D8:
    lea edx, [ebp - 064h]
L104FD4DB:
    push edx
L104FD4DC:
    lea eax, [ebp - 0f4h]
L104FD4E2:
    push eax
L104FD4E3:
    lea ecx, [ebp - 094h]
L104FD4E9:
    push ecx
L104FD4EA:
    call ext_12
L104FD4EF:
    lea edx, [ebp - 064h]
L104FD4F2:
    push edx
L104FD4F3:
    mov eax, edx
L104FD4F5:
    push eax
L104FD4F6:
    lea ecx, [ebp - 0c4h]
L104FD4FC:
    push ecx
L104FD4FD:
    call ext_12
L104FD502:
    movss xmm0, dword ptr [ebp - 058h]
L104FD507:
    mov ecx, dword ptr [ebp - 4]
L104FD50A:
    add esp, 030h
L104FD50D:
    movss dword ptr [ebx], xmm0
L104FD511:
    movss xmm0, dword ptr [ebp - 048h]
L104FD516:
    pop edi
L104FD517:
    movss dword ptr [ebx + 4], xmm0
L104FD51C:
    movss xmm0, dword ptr [ebp - 038h]
L104FD521:
    pop esi
L104FD522:
    movss dword ptr [ebx + 8], xmm0
L104FD527:
    mov eax, ebx
L104FD529:
    xor ecx, ebp
L104FD52B:
    pop ebx
L104FD52C:
    call ext_13
L104FD531:
    mov esp, ebp
L104FD533:
    pop ebp
L104FD534:
    ret
rotate_vector_4fd210 ENDP
END
