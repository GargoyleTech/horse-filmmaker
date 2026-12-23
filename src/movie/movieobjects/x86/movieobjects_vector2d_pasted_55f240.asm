.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __imp__g_pMemAlloc :DWORD
EXTERN ext_0 :NEAR
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
EXTERN ext_11 :DWORD
EXTERN ext_4 :NEAR
EXTERN ext_5 :NEAR
EXTERN ext_6 :NEAR
EXTERN ext_7 :NEAR
EXTERN ext_8 :NEAR
EXTERN ext_9 :NEAR
.code
PUBLIC vector2d_pasted
vector2d_pasted PROC
L1055F240:
    push ebp
L1055F241:
    mov ebp, esp
L1055F243:
    sub esp, 074h
L1055F246:
    push ebx
L1055F247:
    push esi
L1055F248:
    mov esi, ecx
L1055F24A:
    mov eax, dword ptr [esi + 074h]
L1055F24D:
    xor ebx, ebx
L1055F24F:
    mov dword ptr [ebp - 010h], esi
L1055F252:
    mov dword ptr [ebp - 024h], eax
L1055F255:
    cmp eax, ebx
L1055F257:
    je near ptr L1055F51D
L1055F25D:
    mov eax, dword ptr [ebp + 0ch]
L1055F260:
    push edi
L1055F261:
    mov edi, dword ptr [eax + 0ch]
L1055F264:
    mov dword ptr [ebp - 01ch], edi
L1055F267:
    cmp edi, ebx
L1055F269:
    je near ptr L1055F51C
L1055F26F:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1055F275:
    mov ecx, dword ptr [ecx]
L1055F277:
    mov edx, dword ptr [ecx]
L1055F279:
    mov edx, dword ptr [edx + 4]
L1055F27C:
    lea eax, [edi*4]
L1055F283:
    push eax
L1055F284:
    mov dword ptr [ebp - 05ch], edi
L1055F287:
    mov dword ptr [ebp - 058h], ebx
L1055F28A:
    call edx
L1055F28C:
    mov dword ptr [ebp - 060h], eax
L1055F28F:
    mov dword ptr [ebp - 050h], eax
L1055F292:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L1055F297:
    mov ecx, dword ptr [eax]
L1055F299:
    mov edx, dword ptr [ecx]
L1055F29B:
    mov edx, dword ptr [edx + 4]
L1055F29E:
    lea eax, [edi*8]
L1055F2A5:
    push eax
L1055F2A6:
    mov dword ptr [ebp - 054h], ebx
L1055F2A9:
    mov dword ptr [ebp - 070h], edi
L1055F2AC:
    mov dword ptr [ebp - 06ch], ebx
L1055F2AF:
    call edx
L1055F2B1:
    mov dword ptr [ebp - 074h], eax
L1055F2B4:
    mov dword ptr [ebp - 064h], eax
L1055F2B7:
    mov eax, dword ptr [ebp + 8]
L1055F2BA:
    mov ecx, dword ptr [eax]
L1055F2BC:
    push ecx
L1055F2BD:
    mov ecx, esi
L1055F2BF:
    mov dword ptr [ebp - 068h], ebx
L1055F2C2:
    call ext_0
L1055F2C7:
    mov edi, eax
L1055F2C9:
    mov dword ptr [ebp - 014h], eax
L1055F2CC:
    test edi, edi
L1055F2CE:
    js short L1055F2DD
L1055F2D0:
    mov edx, dword ptr [esi + 068h]
L1055F2D3:
    mov eax, dword ptr [edx + edi*4]
L1055F2D6:
    mov ecx, dword ptr [ebp + 8]
L1055F2D9:
    cmp eax, dword ptr [ecx]
L1055F2DB:
    jge short L1055F2E1
L1055F2DD:
    inc edi
L1055F2DE:
    mov dword ptr [ebp - 014h], edi
L1055F2E1:
    xor ecx, ecx
L1055F2E3:
    mov dword ptr [ebp - 0ch], edi
L1055F2E6:
    mov dword ptr [ebp - 8], ecx
L1055F2E9:
    jmp short L1055F2F6
L1055F2EB:
    jmp short L1055F2F0
L1055F2ED:
    db 08dh, 049h, 000h ; lea ecx, [ecx] padding
L1055F2F0:
    mov esi, dword ptr [ebp - 010h]
L1055F2F3:
    mov edi, dword ptr [ebp - 014h]
L1055F2F6:
    mov eax, dword ptr [ebp - 0ch]
L1055F2F9:
    cmp eax, dword ptr [ebp - 024h]
L1055F2FC:
    jl short L1055F325
L1055F2FE:
    cmp ecx, dword ptr [ebp - 01ch]
L1055F301:
    jge near ptr L1055F4CD
L1055F307:
    mov dword ptr [ebp - 028h], 07fffffffh
L1055F30E:
    lea eax, [ebp - 028h]
L1055F311:
    mov edx, dword ptr [eax]
L1055F313:
    mov dword ptr [ebp - 4], edx
L1055F316:
    cmp ecx, dword ptr [ebp - 01ch]
L1055F319:
    jge short L1055F32D
L1055F31B:
    mov eax, dword ptr [ebp + 0ch]
L1055F31E:
    mov eax, dword ptr [eax]
L1055F320:
    lea eax, [eax + ecx*4]
L1055F323:
    jmp short L1055F337
L1055F325:
    mov edx, dword ptr [esi + 068h]
L1055F328:
    lea eax, [edx + eax*4]
L1055F32B:
    jmp short L1055F311
L1055F32D:
    mov dword ptr [ebp - 02ch], 07fffffffh
L1055F334:
    lea eax, [ebp - 02ch]
L1055F337:
    mov esi, dword ptr [eax]
L1055F339:
    mov dword ptr [ebp - 020h], esi
L1055F33C:
    lea eax, [ebp - 4]
L1055F33F:
    cmp edx, esi
L1055F341:
    jl short L1055F346
L1055F343:
    lea eax, [ebp - 020h]
L1055F346:
    mov edi, dword ptr [eax]
L1055F348:
    mov eax, dword ptr [ebp + 8]
L1055F34B:
    cmp edi, dword ptr [eax]
L1055F34D:
    jl near ptr L1055F4B2
L1055F353:
    cmp edi, dword ptr [eax + 0ch]
L1055F356:
    jg near ptr L1055F4CA
L1055F35C:
    movss xmm0, dword ptr [ebp + 014h]
L1055F361:
    movss dword ptr [ebp - 018h], xmm0
L1055F366:
    cmp edi, dword ptr [eax + 4]
L1055F369:
    jge short L1055F372
L1055F36B:
    mov ecx, dword ptr [eax + 4]
L1055F36E:
    mov edx, dword ptr [eax]
L1055F370:
    jmp short L1055F37D
L1055F372:
    cmp edi, dword ptr [eax + 8]
L1055F375:
    jle short L1055F396
L1055F377:
    mov ecx, dword ptr [eax + 8]
L1055F37A:
    mov edx, dword ptr [eax + 0ch]
L1055F37D:
    push 0
L1055F37F:
    push ecx
L1055F380:
    push edx
L1055F381:
    push edi
L1055F382:
    call ext_1
L1055F387:
    fmul dword ptr [ebp + 014h]
L1055F38A:
    mov edx, dword ptr [ebp - 4]
L1055F38D:
    mov ecx, dword ptr [ebp - 8]
L1055F390:
    fstp dword ptr [ebp - 018h]
L1055F393:
    add esp, 010h
L1055F396:
    cmp edx, esi
L1055F398:
    jg short L1055F3AB
L1055F39A:
    mov eax, dword ptr [ebp - 010h]
L1055F39D:
    mov edx, dword ptr [eax + 098h]
L1055F3A3:
    mov eax, dword ptr [ebp - 0ch]
L1055F3A6:
    lea eax, [edx + eax*8]
L1055F3A9:
    jmp short L1055F3B7
L1055F3AB:
    mov ecx, dword ptr [ebp - 010h]
L1055F3AE:
    push edi
L1055F3AF:
    call ext_2
L1055F3B4:
    mov ecx, dword ptr [ebp - 8]
L1055F3B7:
    movss xmm0, dword ptr [eax]
L1055F3BB:
    movss xmm4, dword ptr [eax + 4]
L1055F3C0:
    mov edx, dword ptr [ebp + 010h]
L1055F3C3:
    movss dword ptr [ebp - 034h], xmm0
L1055F3C8:
    movss dword ptr [ebp - 030h], xmm4
L1055F3CD:
    cmp esi, dword ptr [ebp - 4]
L1055F3D0:
    jg short L1055F3F0
L1055F3D2:
    mov eax, dword ptr [edx]
L1055F3D4:
    movss xmm0, dword ptr [eax + ecx*8]
L1055F3D9:
    lea eax, [eax + ecx*8]
L1055F3DC:
    movss dword ptr [ebp - 03ch], xmm0
L1055F3E1:
    movss xmm0, dword ptr [eax + 4]
L1055F3E6:
    movss dword ptr [ebp - 038h], xmm0
L1055F3EB:
    lea eax, [ebp - 03ch]
L1055F3EE:
    jmp short L1055F40A
L1055F3F0:
    mov eax, dword ptr [ebp + 0ch]
L1055F3F3:
    push edx
L1055F3F4:
    push eax
L1055F3F5:
    push ecx
L1055F3F6:
    dec ecx
L1055F3F7:
    push ecx
L1055F3F8:
    lea ecx, [ebp - 04ch]
L1055F3FB:
    push edi
L1055F3FC:
    push ecx
L1055F3FD:
    call ext_3
L1055F402:
    movss xmm4, dword ptr [ebp - 030h]
L1055F407:
    add esp, 018h
L1055F40A:
    movss xmm5, dword ptr [ebp - 018h]
L1055F40F:
    movss xmm1, dword ptr [eax]
L1055F413:
    movss xmm2, dword ptr [eax + 4]
L1055F418:
    movss xmm0, dword ptr [ext_11]
L1055F420:
    mov eax, dword ptr [ebp - 05ch]
L1055F423:
    subss xmm0, xmm5
L1055F427:
    movaps xmm3, xmm0
L1055F42A:
    mulss xmm3, dword ptr [ebp - 034h]
L1055F42F:
    lea edx, [ebx + 1]
L1055F432:
    mulss xmm4, xmm0
L1055F436:
    mulss xmm1, xmm5
L1055F43A:
    mulss xmm2, xmm5
L1055F43E:
    addss xmm1, xmm3
L1055F442:
    addss xmm2, xmm4
L1055F446:
    movss dword ptr [ebp - 044h], xmm1
L1055F44B:
    movss dword ptr [ebp - 040h], xmm2
L1055F450:
    mov esi, ebx
L1055F452:
    cmp edx, eax
L1055F454:
    jle short L1055F465
L1055F456:
    sub ebx, eax
L1055F458:
    inc ebx
L1055F459:
    push ebx
L1055F45A:
    lea ecx, [ebp - 060h]
L1055F45D:
    call ext_4
L1055F462:
    mov ebx, dword ptr [ebp - 054h]
L1055F465:
    mov ecx, dword ptr [ebp - 060h]
L1055F468:
    inc ebx
L1055F469:
    mov eax, ebx
L1055F46B:
    sub eax, esi
L1055F46D:
    dec eax
L1055F46E:
    mov dword ptr [ebp - 054h], ebx
L1055F471:
    mov dword ptr [ebp - 050h], ecx
L1055F474:
    test eax, eax
L1055F476:
    jle short L1055F490
L1055F478:
    add eax, eax
L1055F47A:
    add eax, eax
L1055F47C:
    lea ecx, [ecx + esi*4]
L1055F47F:
    push eax
L1055F480:
    push ecx
L1055F481:
    add ecx, 4
L1055F484:
    push ecx
L1055F485:
    call ext_5
L1055F48A:
    mov ecx, dword ptr [ebp - 060h]
L1055F48D:
    add esp, 0ch
L1055F490:
    lea eax, [ecx + esi*4]
L1055F493:
    test eax, eax
L1055F495:
    je short L1055F499
L1055F497:
    mov dword ptr [eax], edi
L1055F499:
    mov edx, dword ptr [ebp - 068h]
L1055F49C:
    lea ecx, [ebp - 044h]
L1055F49F:
    push ecx
L1055F4A0:
    push edx
L1055F4A1:
    lea ecx, [ebp - 074h]
L1055F4A4:
    call ext_6
L1055F4A9:
    mov esi, dword ptr [ebp - 020h]
L1055F4AC:
    mov ecx, dword ptr [ebp - 8]
L1055F4AF:
    mov edx, dword ptr [ebp - 4]
L1055F4B2:
    cmp esi, edx
L1055F4B4:
    jl short L1055F4C1
L1055F4B6:
    inc dword ptr [ebp - 0ch]
L1055F4B9:
    cmp esi, edx
L1055F4BB:
    jg near ptr L1055F2F0
L1055F4C1:
    inc ecx
L1055F4C2:
    mov dword ptr [ebp - 8], ecx
L1055F4C5:
    jmp near ptr L1055F2F0
L1055F4CA:
    mov edi, dword ptr [ebp - 014h]
L1055F4CD:
    mov eax, dword ptr [ebp - 0ch]
L1055F4D0:
    mov edx, dword ptr [ebp - 060h]
L1055F4D3:
    dec eax
L1055F4D4:
    xor ecx, ecx
L1055F4D6:
    test eax, eax
L1055F4D8:
    setle cl
L1055F4DB:
    push ebx
L1055F4DC:
    mov ebx, dword ptr [ebp - 010h]
L1055F4DF:
    push edx
L1055F4E0:
    lea esi, [ecx - 1]
L1055F4E3:
    and esi, eax
L1055F4E5:
    sub esi, edi
L1055F4E7:
    inc esi
L1055F4E8:
    push esi
L1055F4E9:
    lea eax, [ebx + 068h]
L1055F4EC:
    push edi
L1055F4ED:
    push eax
L1055F4EE:
    call ext_7
L1055F4F3:
    mov ecx, dword ptr [ebp - 068h]
L1055F4F6:
    mov edx, dword ptr [ebp - 074h]
L1055F4F9:
    push ecx
L1055F4FA:
    push edx
L1055F4FB:
    push esi
L1055F4FC:
    push edi
L1055F4FD:
    add ebx, 098h
L1055F503:
    push ebx
L1055F504:
    call ext_8
L1055F509:
    add esp, 028h
L1055F50C:
    lea ecx, [ebp - 074h]
L1055F50F:
    call ext_9
L1055F514:
    lea ecx, [ebp - 060h]
L1055F517:
    call ext_9
L1055F51C:
    pop edi
L1055F51D:
    pop esi
L1055F51E:
    pop ebx
L1055F51F:
    mov esp, ebp
L1055F521:
    pop ebp
L1055F522:
    ret 014h
vector2d_pasted ENDP
END
