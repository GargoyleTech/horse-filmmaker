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
.code
PUBLIC time_get_keys_range
time_get_keys_range PROC
L105681F0:
    push ebp
L105681F1:
    mov ebp, esp
L105681F3:
    sub esp, 8
L105681F6:
    push ebx
L105681F7:
    mov ebx, dword ptr [ebp + 014h]
L105681FA:
    push esi
L105681FB:
    mov esi, dword ptr [ebp + 010h]
L105681FE:
    xor eax, eax
L10568200:
    push edi
L10568201:
    mov dword ptr [esi + 0ch], eax
L10568204:
    mov edi, ecx
L10568206:
    mov dword ptr [ebx + 0ch], eax
L10568209:
    cmp dword ptr [edi + 074h], eax
L1056820C:
    je near ptr L10568401
L10568212:
    mov edx, dword ptr [ebp + 0ch]
L10568215:
    lea eax, [ebp + 010h]
L10568218:
    push eax
L10568219:
    mov eax, dword ptr [ebp + 8]
L1056821C:
    lea ecx, [ebp - 4]
L1056821F:
    push ecx
L10568220:
    push edx
L10568221:
    push eax
L10568222:
    mov ecx, edi
L10568224:
    call ext_0
L10568229:
    cmp byte ptr [ebp + 018h], 0
L1056822D:
    je near ptr L105682B8
L10568233:
    mov eax, dword ptr [ebp + 8]
L10568236:
    cmp eax, 080000001h
L1056823B:
    je short L105682B8
L1056823D:
    cmp dword ptr [ebp + 010h], 0
L10568241:
    je short L1056824E
L10568243:
    mov ecx, dword ptr [edi + 068h]
L10568246:
    mov edx, dword ptr [ebp - 4]
L10568249:
    cmp eax, dword ptr [ecx + edx*4]
L1056824C:
    jge short L105682B8
L1056824E:
    push eax
L1056824F:
    mov ecx, edi
L10568251:
    call ext_1
L10568256:
    push eax
L10568257:
    mov eax, dword ptr [ebx + 0ch]
L1056825A:
    push eax
L1056825B:
    mov ecx, ebx
L1056825D:
    call ext_2
L10568262:
    mov ecx, dword ptr [esi + 0ch]
L10568265:
    mov eax, dword ptr [esi + 4]
L10568268:
    lea edx, [ecx + 1]
L1056826B:
    mov dword ptr [ebp - 8], ecx
L1056826E:
    cmp edx, eax
L10568270:
    jle short L10568280
L10568272:
    sub ecx, eax
L10568274:
    inc ecx
L10568275:
    push ecx
L10568276:
    mov ecx, esi
L10568278:
    call ext_3
L1056827D:
    mov ecx, dword ptr [ebp - 8]
L10568280:
    inc dword ptr [esi + 0ch]
L10568283:
    mov eax, dword ptr [esi + 0ch]
L10568286:
    mov edx, dword ptr [esi]
L10568288:
    sub eax, ecx
L1056828A:
    dec eax
L1056828B:
    mov dword ptr [esi + 010h], edx
L1056828E:
    test eax, eax
L10568290:
    jle short L105682AA
L10568292:
    add eax, eax
L10568294:
    add eax, eax
L10568296:
    lea ecx, [edx + ecx*4]
L10568299:
    push eax
L1056829A:
    push ecx
L1056829B:
    add ecx, 4
L1056829E:
    push ecx
L1056829F:
    call ext_4
L105682A4:
    mov ecx, dword ptr [ebp - 8]
L105682A7:
    add esp, 0ch
L105682AA:
    mov edx, dword ptr [esi]
L105682AC:
    lea ecx, [edx + ecx*4]
L105682AF:
    test ecx, ecx
L105682B1:
    je short L105682B8
L105682B3:
    mov eax, dword ptr [ebp + 8]
L105682B6:
    mov dword ptr [ecx], eax
L105682B8:
    mov eax, dword ptr [ebp - 4]
L105682BB:
    mov ecx, dword ptr [edi + 098h]
L105682C1:
    mov edx, dword ptr [ebp + 010h]
L105682C4:
    add eax, eax
L105682C6:
    add eax, eax
L105682C8:
    add ecx, eax
L105682CA:
    mov eax, dword ptr [ebx + 0ch]
L105682CD:
    push ecx
L105682CE:
    push edx
L105682CF:
    push eax
L105682D0:
    mov ecx, ebx
L105682D2:
    call ext_5
L105682D7:
    mov eax, dword ptr [ebp - 4]
L105682DA:
    mov ecx, dword ptr [edi + 068h]
L105682DD:
    mov edx, dword ptr [ebp + 010h]
L105682E0:
    add eax, eax
L105682E2:
    add eax, eax
L105682E4:
    add ecx, eax
L105682E6:
    mov eax, dword ptr [esi + 0ch]
L105682E9:
    push ecx
L105682EA:
    push edx
L105682EB:
    push eax
L105682EC:
    mov ecx, esi
L105682EE:
    call ext_5
L105682F3:
    cmp byte ptr [ebp + 018h], 0
L105682F7:
    je near ptr L10568401
L105682FD:
    mov eax, dword ptr [ebp + 0ch]
L10568300:
    cmp eax, 07fffffffh
L10568305:
    je short L10568385
L10568307:
    mov ecx, dword ptr [ebp + 010h]
L1056830A:
    test ecx, ecx
L1056830C:
    je short L1056831C
L1056830E:
    mov edx, dword ptr [ebp - 4]
L10568311:
    add edx, ecx
L10568313:
    mov ecx, dword ptr [edi + 068h]
L10568316:
    cmp eax, dword ptr [ecx + edx*4 - 4]
L1056831A:
    jle short L10568385
L1056831C:
    push eax
L1056831D:
    mov ecx, edi
L1056831F:
    call ext_1
L10568324:
    mov edx, dword ptr [ebx + 0ch]
L10568327:
    push eax
L10568328:
    push edx
L10568329:
    mov ecx, ebx
L1056832B:
    call ext_2
L10568330:
    mov ebx, dword ptr [esi + 0ch]
L10568333:
    mov eax, dword ptr [esi + 4]
L10568336:
    lea ecx, [ebx + 1]
L10568339:
    cmp ecx, eax
L1056833B:
    jle short L1056834A
L1056833D:
    mov edx, ebx
L1056833F:
    sub edx, eax
L10568341:
    inc edx
L10568342:
    push edx
L10568343:
    mov ecx, esi
L10568345:
    call ext_3
L1056834A:
    inc dword ptr [esi + 0ch]
L1056834D:
    mov eax, dword ptr [esi + 0ch]
L10568350:
    mov ecx, dword ptr [esi]
L10568352:
    sub eax, ebx
L10568354:
    dec eax
L10568355:
    mov dword ptr [esi + 010h], ecx
L10568358:
    test eax, eax
L1056835A:
    jle short L10568371
L1056835C:
    add eax, eax
L1056835E:
    add eax, eax
L10568360:
    lea ecx, [ecx + ebx*4]
L10568363:
    push eax
L10568364:
    push ecx
L10568365:
    add ecx, 4
L10568368:
    push ecx
L10568369:
    call ext_4
L1056836E:
    add esp, 0ch
L10568371:
    mov ecx, dword ptr [esi]
L10568373:
    lea ebx, [ecx + ebx*4]
L10568376:
    test ebx, ebx
L10568378:
    je short L1056837F
L1056837A:
    mov edx, dword ptr [ebp + 0ch]
L1056837D:
    mov dword ptr [ebx], edx
L1056837F:
    mov ebx, dword ptr [ebp + 014h]
L10568382:
    mov eax, dword ptr [ebp + 0ch]
L10568385:
    cmp dword ptr [ebp + 010h], 0
L10568389:
    jne short L10568401
L1056838B:
    cmp dword ptr [ebp + 8], 080000001h
L10568392:
    jne short L10568401
L10568394:
    cmp eax, 07fffffffh
L10568399:
    jne short L10568401
L1056839B:
    xor eax, eax
L1056839D:
    push eax
L1056839E:
    mov ecx, edi
L105683A0:
    call ext_1
L105683A5:
    push eax
L105683A6:
    mov eax, dword ptr [ebx + 0ch]
L105683A9:
    push eax
L105683AA:
    mov ecx, ebx
L105683AC:
    call ext_2
L105683B1:
    mov edi, dword ptr [esi + 0ch]
L105683B4:
    mov eax, dword ptr [esi + 4]
L105683B7:
    lea ecx, [edi + 1]
L105683BA:
    cmp ecx, eax
L105683BC:
    jle short L105683CB
L105683BE:
    mov edx, edi
L105683C0:
    sub edx, eax
L105683C2:
    inc edx
L105683C3:
    push edx
L105683C4:
    mov ecx, esi
L105683C6:
    call ext_3
L105683CB:
    inc dword ptr [esi + 0ch]
L105683CE:
    mov eax, dword ptr [esi + 0ch]
L105683D1:
    mov ecx, dword ptr [esi]
L105683D3:
    sub eax, edi
L105683D5:
    dec eax
L105683D6:
    mov dword ptr [esi + 010h], ecx
L105683D9:
    test eax, eax
L105683DB:
    jle short L105683F2
L105683DD:
    add eax, eax
L105683DF:
    add eax, eax
L105683E1:
    lea ecx, [ecx + edi*4]
L105683E4:
    push eax
L105683E5:
    push ecx
L105683E6:
    add ecx, 4
L105683E9:
    push ecx
L105683EA:
    call ext_4
L105683EF:
    add esp, 0ch
L105683F2:
    mov ecx, dword ptr [esi]
L105683F4:
    lea edi, [ecx + edi*4]
L105683F7:
    test edi, edi
L105683F9:
    je short L10568401
L105683FB:
    mov dword ptr [edi], 0
L10568401:
    pop edi
L10568402:
    pop esi
L10568403:
    pop ebx
L10568404:
    mov esp, ebp
L10568406:
    pop ebp
L10568407:
    ret 014h
time_get_keys_range ENDP
END
