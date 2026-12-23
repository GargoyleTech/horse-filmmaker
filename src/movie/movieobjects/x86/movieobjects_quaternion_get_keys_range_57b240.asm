.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ext_0 :NEAR
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
EXTERN ext_4 :NEAR
EXTERN ext_5 :NEAR
EXTERN ext_6 :NEAR
.code
PUBLIC quaternion_get_keys_range
quaternion_get_keys_range PROC
L1057B240:
    push ebp
L1057B241:
    mov ebp, esp
L1057B243:
    push ecx
L1057B244:
    push ebx
L1057B245:
    push esi
L1057B246:
    mov esi, dword ptr [ebp + 010h]
L1057B249:
    xor eax, eax
L1057B24B:
    push edi
L1057B24C:
    mov edi, dword ptr [ebp + 014h]
L1057B24F:
    mov dword ptr [esi + 0ch], eax
L1057B252:
    mov ebx, ecx
L1057B254:
    mov dword ptr [edi + 0ch], eax
L1057B257:
    cmp dword ptr [ebx + 074h], eax
L1057B25A:
    je near ptr L1057B445
L1057B260:
    mov edx, dword ptr [ebp + 0ch]
L1057B263:
    lea eax, [ebp + 010h]
L1057B266:
    push eax
L1057B267:
    mov eax, dword ptr [ebp + 8]
L1057B26A:
    lea ecx, [ebp - 4]
L1057B26D:
    push ecx
L1057B26E:
    push edx
L1057B26F:
    push eax
L1057B270:
    mov ecx, ebx
L1057B272:
    call ext_0
L1057B277:
    cmp byte ptr [ebp + 018h], 0
L1057B27B:
    je near ptr L1057B302
L1057B281:
    mov eax, dword ptr [ebp + 8]
L1057B284:
    cmp eax, 080000001h
L1057B289:
    je short L1057B302
L1057B28B:
    cmp dword ptr [ebp + 010h], 0
L1057B28F:
    je short L1057B29C
L1057B291:
    mov ecx, dword ptr [ebx + 068h]
L1057B294:
    mov edx, dword ptr [ebp - 4]
L1057B297:
    cmp eax, dword ptr [ecx + edx*4]
L1057B29A:
    jge short L1057B302
L1057B29C:
    push eax
L1057B29D:
    mov ecx, ebx
L1057B29F:
    call ext_1
L1057B2A4:
    push eax
L1057B2A5:
    mov eax, dword ptr [edi + 0ch]
L1057B2A8:
    push eax
L1057B2A9:
    mov ecx, edi
L1057B2AB:
    call ext_2
L1057B2B0:
    mov edi, dword ptr [esi + 0ch]
L1057B2B3:
    mov eax, dword ptr [esi + 4]
L1057B2B6:
    lea ecx, [edi + 1]
L1057B2B9:
    cmp ecx, eax
L1057B2BB:
    jle short L1057B2CA
L1057B2BD:
    mov edx, edi
L1057B2BF:
    sub edx, eax
L1057B2C1:
    inc edx
L1057B2C2:
    push edx
L1057B2C3:
    mov ecx, esi
L1057B2C5:
    call ext_3
L1057B2CA:
    inc dword ptr [esi + 0ch]
L1057B2CD:
    mov eax, dword ptr [esi + 0ch]
L1057B2D0:
    mov ecx, dword ptr [esi]
L1057B2D2:
    sub eax, edi
L1057B2D4:
    dec eax
L1057B2D5:
    mov dword ptr [esi + 010h], ecx
L1057B2D8:
    test eax, eax
L1057B2DA:
    jle short L1057B2F1
L1057B2DC:
    add eax, eax
L1057B2DE:
    add eax, eax
L1057B2E0:
    lea ecx, [ecx + edi*4]
L1057B2E3:
    push eax
L1057B2E4:
    push ecx
L1057B2E5:
    add ecx, 4
L1057B2E8:
    push ecx
L1057B2E9:
    call ext_4
L1057B2EE:
    add esp, 0ch
L1057B2F1:
    mov ecx, dword ptr [esi]
L1057B2F3:
    lea edi, [ecx + edi*4]
L1057B2F6:
    test edi, edi
L1057B2F8:
    je short L1057B2FF
L1057B2FA:
    mov edx, dword ptr [ebp + 8]
L1057B2FD:
    mov dword ptr [edi], edx
L1057B2FF:
    mov edi, dword ptr [ebp + 014h]
L1057B302:
    mov eax, dword ptr [ebp - 4]
L1057B305:
    mov ecx, dword ptr [ebp + 010h]
L1057B308:
    mov edx, dword ptr [edi + 0ch]
L1057B30B:
    shl eax, 4
L1057B30E:
    add eax, dword ptr [ebx + 098h]
L1057B314:
    push eax
L1057B315:
    push ecx
L1057B316:
    push edx
L1057B317:
    mov ecx, edi
L1057B319:
    call ext_5
L1057B31E:
    mov eax, dword ptr [ebx + 068h]
L1057B321:
    mov ecx, dword ptr [ebp - 4]
L1057B324:
    lea edx, [eax + ecx*4]
L1057B327:
    mov eax, dword ptr [ebp + 010h]
L1057B32A:
    mov ecx, dword ptr [esi + 0ch]
L1057B32D:
    push edx
L1057B32E:
    push eax
L1057B32F:
    push ecx
L1057B330:
    mov ecx, esi
L1057B332:
    call ext_6
L1057B337:
    cmp byte ptr [ebp + 018h], 0
L1057B33B:
    je near ptr L1057B445
L1057B341:
    mov eax, dword ptr [ebp + 0ch]
L1057B344:
    cmp eax, 07fffffffh
L1057B349:
    je short L1057B3C9
L1057B34B:
    mov ecx, dword ptr [ebp + 010h]
L1057B34E:
    test ecx, ecx
L1057B350:
    je short L1057B360
L1057B352:
    mov edx, dword ptr [ebp - 4]
L1057B355:
    add edx, ecx
L1057B357:
    mov ecx, dword ptr [ebx + 068h]
L1057B35A:
    cmp eax, dword ptr [ecx + edx*4 - 4]
L1057B35E:
    jle short L1057B3C9
L1057B360:
    push eax
L1057B361:
    mov ecx, ebx
L1057B363:
    call ext_1
L1057B368:
    mov edx, dword ptr [edi + 0ch]
L1057B36B:
    push eax
L1057B36C:
    push edx
L1057B36D:
    mov ecx, edi
L1057B36F:
    call ext_2
L1057B374:
    mov edi, dword ptr [esi + 0ch]
L1057B377:
    mov eax, dword ptr [esi + 4]
L1057B37A:
    lea ecx, [edi + 1]
L1057B37D:
    cmp ecx, eax
L1057B37F:
    jle short L1057B38E
L1057B381:
    mov edx, edi
L1057B383:
    sub edx, eax
L1057B385:
    inc edx
L1057B386:
    push edx
L1057B387:
    mov ecx, esi
L1057B389:
    call ext_3
L1057B38E:
    inc dword ptr [esi + 0ch]
L1057B391:
    mov eax, dword ptr [esi + 0ch]
L1057B394:
    mov ecx, dword ptr [esi]
L1057B396:
    sub eax, edi
L1057B398:
    dec eax
L1057B399:
    mov dword ptr [esi + 010h], ecx
L1057B39C:
    test eax, eax
L1057B39E:
    jle short L1057B3B5
L1057B3A0:
    add eax, eax
L1057B3A2:
    add eax, eax
L1057B3A4:
    lea ecx, [ecx + edi*4]
L1057B3A7:
    push eax
L1057B3A8:
    push ecx
L1057B3A9:
    add ecx, 4
L1057B3AC:
    push ecx
L1057B3AD:
    call ext_4
L1057B3B2:
    add esp, 0ch
L1057B3B5:
    mov ecx, dword ptr [esi]
L1057B3B7:
    lea edi, [ecx + edi*4]
L1057B3BA:
    test edi, edi
L1057B3BC:
    je short L1057B3C3
L1057B3BE:
    mov edx, dword ptr [ebp + 0ch]
L1057B3C1:
    mov dword ptr [edi], edx
L1057B3C3:
    mov edi, dword ptr [ebp + 014h]
L1057B3C6:
    mov eax, dword ptr [ebp + 0ch]
L1057B3C9:
    cmp dword ptr [ebp + 010h], 0
L1057B3CD:
    jne short L1057B445
L1057B3CF:
    cmp dword ptr [ebp + 8], 080000001h
L1057B3D6:
    jne short L1057B445
L1057B3D8:
    cmp eax, 07fffffffh
L1057B3DD:
    jne short L1057B445
L1057B3DF:
    xor eax, eax
L1057B3E1:
    push eax
L1057B3E2:
    mov ecx, ebx
L1057B3E4:
    call ext_1
L1057B3E9:
    push eax
L1057B3EA:
    mov eax, dword ptr [edi + 0ch]
L1057B3ED:
    push eax
L1057B3EE:
    mov ecx, edi
L1057B3F0:
    call ext_2
L1057B3F5:
    mov edi, dword ptr [esi + 0ch]
L1057B3F8:
    mov eax, dword ptr [esi + 4]
L1057B3FB:
    lea ecx, [edi + 1]
L1057B3FE:
    cmp ecx, eax
L1057B400:
    jle short L1057B40F
L1057B402:
    mov edx, edi
L1057B404:
    sub edx, eax
L1057B406:
    inc edx
L1057B407:
    push edx
L1057B408:
    mov ecx, esi
L1057B40A:
    call ext_3
L1057B40F:
    inc dword ptr [esi + 0ch]
L1057B412:
    mov eax, dword ptr [esi + 0ch]
L1057B415:
    mov ecx, dword ptr [esi]
L1057B417:
    sub eax, edi
L1057B419:
    dec eax
L1057B41A:
    mov dword ptr [esi + 010h], ecx
L1057B41D:
    test eax, eax
L1057B41F:
    jle short L1057B436
L1057B421:
    add eax, eax
L1057B423:
    add eax, eax
L1057B425:
    lea ecx, [ecx + edi*4]
L1057B428:
    push eax
L1057B429:
    push ecx
L1057B42A:
    add ecx, 4
L1057B42D:
    push ecx
L1057B42E:
    call ext_4
L1057B433:
    add esp, 0ch
L1057B436:
    mov ecx, dword ptr [esi]
L1057B438:
    lea edi, [ecx + edi*4]
L1057B43B:
    test edi, edi
L1057B43D:
    je short L1057B445
L1057B43F:
    mov dword ptr [edi], 0
L1057B445:
    pop edi
L1057B446:
    pop esi
L1057B447:
    pop ebx
L1057B448:
    mov esp, ebp
L1057B44A:
    pop ebp
L1057B44B:
    ret 014h
quaternion_get_keys_range ENDP
END
