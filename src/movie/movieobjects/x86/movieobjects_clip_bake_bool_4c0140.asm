.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_8c0e0:NEAR
EXTERN fn_366370:NEAR
EXTERN fn_4d31c0:NEAR
EXTERN fn_97adb0:NEAR
EXTERN ref_e9a51c:DWORD
EXTERN ref_eb195c:DWORD
EXTERN ref_eb30fc:DWORD
.code
PUBLIC clip_bake_bool
clip_bake_bool PROC
L4c0140:
    push ebp
L4c0141:
    mov ebp, esp
L4c0143:
    sub esp, 030h
L4c0146:
    push ebx
L4c0147:
    push esi
L4c0148:
    push edi
L4c0149:
    mov edi, ecx
L4c014b:
    mov ecx, dword ptr [ref_e9a51c]
L4c0151:
    mov eax, dword ptr [ecx]
L4c0153:
    mov edx, dword ptr [edi + 078h]
L4c0156:
    mov eax, dword ptr [eax + 048h]
L4c0159:
    push edx
L4c015a:
    mov dword ptr [ebp - 8], edi
L4c015d:
    call eax
L4c015f:
    xor ebx, ebx
L4c0161:
    cmp eax, ebx
L4c0163:
    je short L4c016c
L4c0165:
    movss xmm0, dword ptr [eax + 074h]
L4c016a:
    jmp short L4c016f
L4c016c:
    xorps xmm0, xmm0
L4c016f:
    mov ecx, dword ptr [ref_e9a51c]
L4c0175:
    mov edx, dword ptr [ecx]
L4c0177:
    mov eax, dword ptr [edi + 078h]
L4c017a:
    mov edx, dword ptr [edx + 048h]
L4c017d:
    push eax
L4c017e:
    movss dword ptr [ebp - 0ch], xmm0
L4c0183:
    call edx
L4c0185:
    cmp eax, ebx
L4c0187:
    je short L4c0191
L4c0189:
    mov eax, dword ptr [eax + 06ch]
L4c018c:
    mov dword ptr [ebp - 014h], eax
L4c018f:
    jmp short L4c0194
L4c0191:
    mov dword ptr [ebp - 014h], ebx
L4c0194:
    movss xmm0, dword ptr [ebp - 0ch]
L4c0199:
    lea eax, [ebp - 014h]
L4c019c:
    mov ecx, dword ptr [eax]
L4c019e:
    push ecx
L4c019f:
    lea edx, [ebp - 030h]
L4c01a2:
    mov dword ptr [ebp - 4], ecx
L4c01a5:
    movss dword ptr [esp], xmm0
L4c01aa:
    push edx
L4c01ab:
    lea ecx, [ebp - 4]
L4c01ae:
    call fn_97adb0
L4c01b3:
    mov eax, dword ptr [edi + 068h]
L4c01b6:
    mov dword ptr [ebp - 030h], eax
L4c01b9:
    mov dword ptr [ebp - 014h], ebx
L4c01bc:
    cmp eax, ebx
L4c01be:
    jle near ptr L4c032b
L4c01c4:
    test ebx, ebx
L4c01c6:
    js near ptr L4c031e
L4c01cc:
    cmp ebx, dword ptr [edi + 068h]
L4c01cf:
    jge near ptr L4c031e
L4c01d5:
    mov eax, dword ptr [edi + 05ch]
L4c01d8:
    mov eax, dword ptr [eax + ebx*4]
L4c01db:
    mov ecx, dword ptr [ref_e9a51c]
L4c01e1:
    mov edx, dword ptr [ecx]
L4c01e3:
    push eax
L4c01e4:
    mov eax, dword ptr [edx + 048h]
L4c01e7:
    call eax
L4c01e9:
    mov esi, eax
L4c01eb:
    mov dword ptr [ebp - 028h], esi
L4c01ee:
    test esi, esi
L4c01f0:
    je near ptr L4c031e
L4c01f6:
    push ecx
L4c01f7:
    mov ecx, dword ptr [ref_eb30fc]
L4c01fd:
    mov eax, esp
L4c01ff:
    mov dword ptr [eax], ecx
L4c0201:
    mov edx, dword ptr [esi]
L4c0203:
    mov eax, dword ptr [edx + 010h]
L4c0206:
    mov ecx, esi
L4c0208:
    call eax
L4c020a:
    test al, al
L4c020c:
    je near ptr L4c031e
L4c0212:
    mov eax, dword ptr [esi + 068h]
L4c0215:
    xor edi, edi
L4c0217:
    mov dword ptr [ebp - 02ch], eax
L4c021a:
    mov dword ptr [ebp - 010h], edi
L4c021d:
    test eax, eax
L4c021f:
    jle near ptr L4c031b
L4c0225:
    test edi, edi
L4c0227:
    js near ptr L4c030b
L4c022d:
    cmp edi, dword ptr [esi + 068h]
L4c0230:
    jge near ptr L4c030b
L4c0236:
    mov ecx, dword ptr [esi + 05ch]
L4c0239:
    mov eax, dword ptr [ecx + edi*4]
L4c023c:
    mov ecx, dword ptr [ref_e9a51c]
L4c0242:
    mov edx, dword ptr [ecx]
L4c0244:
    push eax
L4c0245:
    mov eax, dword ptr [edx + 048h]
L4c0248:
    call eax
L4c024a:
    mov ebx, eax
L4c024c:
    test ebx, ebx
L4c024e:
    je near ptr L4c030b
L4c0254:
    push ecx
L4c0255:
    mov ecx, dword ptr [ref_eb195c]
L4c025b:
    mov eax, esp
L4c025d:
    mov dword ptr [eax], ecx
L4c025f:
    mov edx, dword ptr [ebx]
L4c0261:
    mov eax, dword ptr [edx + 010h]
L4c0264:
    mov ecx, ebx
L4c0266:
    call eax
L4c0268:
    test al, al
L4c026a:
    je near ptr L4c030b
L4c0270:
    mov ecx, ebx
L4c0272:
    call fn_8c0e0
L4c0277:
    xor ecx, ecx
L4c0279:
    mov dword ptr [ebp - 024h], eax
L4c027c:
    mov dword ptr [ebp - 0ch], ecx
L4c027f:
    test eax, eax
L4c0281:
    jle near ptr L4c030b
L4c0287:
    push ecx
L4c0288:
    mov ecx, ebx
L4c028a:
    call fn_4d31c0
L4c028f:
    mov esi, eax
L4c0291:
    test esi, esi
L4c0293:
    je short L4c02f9
L4c0295:
    mov ecx, dword ptr [ref_e9a51c]
L4c029b:
    mov edx, dword ptr [ecx]
L4c029d:
    mov eax, dword ptr [esi + 078h]
L4c02a0:
    mov edx, dword ptr [edx + 048h]
L4c02a3:
    push eax
L4c02a4:
    call edx
L4c02a6:
    test eax, eax
L4c02a8:
    je short L4c02b5
L4c02aa:
    mov eax, dword ptr [eax + 05ch]
L4c02ad:
    mov dword ptr [ebp - 018h], eax
L4c02b0:
    lea eax, [ebp - 018h]
L4c02b3:
    jmp short L4c02bf
L4c02b5:
    mov dword ptr [ebp - 01ch], 0
L4c02bc:
    lea eax, [ebp - 01ch]
L4c02bf:
    mov edi, dword ptr [eax]
L4c02c1:
    mov ecx, dword ptr [ref_e9a51c]
L4c02c7:
    mov edx, dword ptr [ecx]
L4c02c9:
    mov eax, dword ptr [esi + 078h]
L4c02cc:
    mov edx, dword ptr [edx + 048h]
L4c02cf:
    sub edi, dword ptr [ebp - 4]
L4c02d2:
    push eax
L4c02d3:
    call edx
L4c02d5:
    test eax, eax
L4c02d7:
    je short L4c02e8
L4c02d9:
    lea ecx, [ebp - 020h]
L4c02dc:
    push ecx
L4c02dd:
    mov ecx, dword ptr [eax + 060h]
L4c02e0:
    mov dword ptr [ebp - 020h], edi
L4c02e3:
    call fn_366370
L4c02e8:
    mov eax, dword ptr [ebp + 8]
L4c02eb:
    test al, al
L4c02ed:
    je short L4c02f9
L4c02ef:
    mov edx, dword ptr [esi]
L4c02f1:
    push eax
L4c02f2:
    mov eax, dword ptr [edx + 040h]
L4c02f5:
    mov ecx, esi
L4c02f7:
    call eax
L4c02f9:
    mov ecx, dword ptr [ebp - 0ch]
L4c02fc:
    inc ecx
L4c02fd:
    mov dword ptr [ebp - 0ch], ecx
L4c0300:
    cmp ecx, dword ptr [ebp - 024h]
L4c0303:
    jl short L4c0287
L4c0305:
    mov esi, dword ptr [ebp - 028h]
L4c0308:
    mov edi, dword ptr [ebp - 010h]
L4c030b:
    inc edi
L4c030c:
    mov dword ptr [ebp - 010h], edi
L4c030f:
    cmp edi, dword ptr [ebp - 02ch]
L4c0312:
    jl near ptr L4c0225
L4c0318:
    mov ebx, dword ptr [ebp - 014h]
L4c031b:
    mov edi, dword ptr [ebp - 8]
L4c031e:
    inc ebx
L4c031f:
    mov dword ptr [ebp - 014h], ebx
L4c0322:
    cmp ebx, dword ptr [ebp - 030h]
L4c0325:
    jl near ptr L4c01c4
L4c032b:
    mov edx, dword ptr [edi]
L4c032d:
    mov eax, dword ptr [edx + 05ch]
L4c0330:
    mov ecx, edi
L4c0332:
    call eax
L4c0334:
    mov esi, eax
L4c0336:
    mov dword ptr [ebp - 030h], esi
L4c0339:
    test esi, esi
L4c033b:
    je near ptr L4c03d5
L4c0341:
    mov ecx, esi
L4c0343:
    call fn_8c0e0
L4c0348:
    xor ebx, ebx
L4c034a:
    mov dword ptr [ebp - 020h], eax
L4c034d:
    test eax, eax
L4c034f:
    jle near ptr L4c03d5
L4c0355:
    jmp short L4c035a
L4c0357:
    mov esi, dword ptr [ebp - 030h]
L4c035a:
    push ebx
L4c035b:
    mov ecx, esi
L4c035d:
    call fn_4d31c0
L4c0362:
    mov esi, eax
L4c0364:
    test esi, esi
L4c0366:
    je short L4c03cc
L4c0368:
    mov ecx, dword ptr [ref_e9a51c]
L4c036e:
    mov edx, dword ptr [ecx]
L4c0370:
    mov eax, dword ptr [esi + 078h]
L4c0373:
    mov edx, dword ptr [edx + 048h]
L4c0376:
    push eax
L4c0377:
    call edx
L4c0379:
    test eax, eax
L4c037b:
    je short L4c0388
L4c037d:
    mov eax, dword ptr [eax + 05ch]
L4c0380:
    mov dword ptr [ebp - 02ch], eax
L4c0383:
    lea eax, [ebp - 02ch]
L4c0386:
    jmp short L4c0392
L4c0388:
    mov dword ptr [ebp - 028h], 0
L4c038f:
    lea eax, [ebp - 028h]
L4c0392:
    mov edi, dword ptr [eax]
L4c0394:
    mov ecx, dword ptr [ref_e9a51c]
L4c039a:
    mov edx, dword ptr [ecx]
L4c039c:
    mov eax, dword ptr [esi + 078h]
L4c039f:
    mov edx, dword ptr [edx + 048h]
L4c03a2:
    sub edi, dword ptr [ebp - 4]
L4c03a5:
    push eax
L4c03a6:
    call edx
L4c03a8:
    test eax, eax
L4c03aa:
    je short L4c03bb
L4c03ac:
    lea ecx, [ebp - 024h]
L4c03af:
    push ecx
L4c03b0:
    mov ecx, dword ptr [eax + 060h]
L4c03b3:
    mov dword ptr [ebp - 024h], edi
L4c03b6:
    call fn_366370
L4c03bb:
    mov eax, dword ptr [ebp + 8]
L4c03be:
    test al, al
L4c03c0:
    je short L4c03cc
L4c03c2:
    mov edx, dword ptr [esi]
L4c03c4:
    push eax
L4c03c5:
    mov eax, dword ptr [edx + 040h]
L4c03c8:
    mov ecx, esi
L4c03ca:
    call eax
L4c03cc:
    inc ebx
L4c03cd:
    cmp ebx, dword ptr [ebp - 020h]
L4c03d0:
    jl short L4c0357
L4c03d2:
    mov edi, dword ptr [ebp - 8]
L4c03d5:
    mov ecx, dword ptr [ref_e9a51c]
L4c03db:
    mov edx, dword ptr [ecx]
L4c03dd:
    mov eax, dword ptr [edi + 078h]
L4c03e0:
    mov edx, dword ptr [edx + 048h]
L4c03e3:
    push eax
L4c03e4:
    call edx
L4c03e6:
    test eax, eax
L4c03e8:
    je short L4c03fd
L4c03ea:
    lea ecx, [ebp + 8]
L4c03ed:
    push ecx
L4c03ee:
    mov ecx, dword ptr [eax + 070h]
L4c03f1:
    mov dword ptr [ebp + 8], 0
L4c03f8:
    call fn_366370
L4c03fd:
    pop edi
L4c03fe:
    pop esi
L4c03ff:
    pop ebx
L4c0400:
    mov esp, ebp
L4c0402:
    pop ebp
L4c0403:
    ret 4
clip_bake_bool ENDP
END
