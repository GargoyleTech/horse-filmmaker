.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@VVector4D@@H@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VVector4D@@V?$CDmaDataInternal@V?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@@@@@QAEXHABVVector4D@@@Z:NEAR
EXTERN movieobjects_generate_binomial_kernel:NEAR
EXTERN ?_V_memset@@YAXPAXHH@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __alloca_probe_16:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN movieobjects_binomial_kernel_table:DWORD
EXTERN movieobjects_binomial_kernel_table_end:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@VVector4D@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@VVector4D@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L563090:
    push ebp
L563091:
    mov ebp, esp
L563093:
    sub esp, 050h
L563096:
    mov eax, dword ptr [___security_cookie]
L56309b:
    xor eax, ebp
L56309d:
    mov dword ptr [ebp - 4], eax
L5630a0:
    mov eax, dword ptr [ecx]
L5630a2:
    mov edx, dword ptr [eax + 0cch]
L5630a8:
    push ebx
L5630a9:
    push esi
L5630aa:
    push edi
L5630ab:
    mov dword ptr [ebp - 04ch], ecx
L5630ae:
    call edx
L5630b0:
    mov ebx, dword ptr [ebp + 010h]
L5630b3:
    mov eax, ebx
L5630b5:
    imul eax, ebx
L5630b8:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L5630bf:
    mov dword ptr [ebp - 018h], eax
L5630c2:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L5630c7:
    jb short L5630eb
L5630c9:
    lea esi, [ebx + ebx + 1]
L5630cd:
    lea eax, [esi*4 + 0fh]
L5630d4:
    and eax, 0fffffff0h
L5630d7:
    call __alloca_probe_16
L5630dc:
    mov eax, esp
L5630de:
    push esi
L5630df:
    push eax
L5630e0:
    mov dword ptr [ebp - 018h], eax
L5630e3:
    call movieobjects_generate_binomial_kernel
L5630e8:
    add esp, 8
L5630eb:
    mov eax, dword ptr [ebp + 0ch]
L5630ee:
    mov edi, dword ptr [ebp + 8]
L5630f1:
    sub eax, edi
L5630f3:
    xor esi, esi
L5630f5:
    inc eax
L5630f6:
    mov dword ptr [ebp - 030h], esi
L5630f9:
    mov dword ptr [ebp - 014h], eax
L5630fc:
    mov dword ptr [ebp - 02ch], eax
L5630ff:
    mov dword ptr [ebp - 028h], esi
L563102:
    cmp eax, esi
L563104:
    je short L56311c
L563106:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L56310c:
    mov ecx, dword ptr [ecx]
L56310e:
    mov edx, dword ptr [ecx]
L563110:
    shl eax, 4
L563113:
    push eax
L563114:
    mov eax, dword ptr [edx + 4]
L563117:
    call eax
L563119:
    mov dword ptr [ebp - 030h], eax
L56311c:
    mov ecx, dword ptr [ebp - 030h]
L56311f:
    lea eax, [ebx + ebx + 1]
L563123:
    mov dword ptr [ebp - 050h], eax
L563126:
    lea eax, [eax*4 + 0fh]
L56312d:
    and eax, 0fffffff0h
L563130:
    mov dword ptr [ebp - 024h], esi
L563133:
    mov dword ptr [ebp - 020h], ecx
L563136:
    call __alloca_probe_16
L56313b:
    mov esi, esp
L56313d:
    cmp edi, dword ptr [ebp + 0ch]
L563140:
    jg near ptr L56339d
L563146:
    mov edx, dword ptr [ebp - 014h]
L563149:
    mov eax, edi
L56314b:
    sub eax, dword ptr [ebp + 010h]
L56314e:
    add ebx, edi
L563150:
    mov ecx, eax
L563152:
    shl eax, 4
L563155:
    mov dword ptr [ebp - 048h], ebx
L563158:
    mov dword ptr [ebp - 8], ecx
L56315b:
    mov dword ptr [ebp - 01ch], eax
L56315e:
    mov dword ptr [ebp - 014h], edx
L563161:
    jmp short L563166
L563163:
    mov ecx, dword ptr [ebp - 8]
L563166:
    mov eax, dword ptr [ebp - 04ch]
L563169:
    mov edx, dword ptr [eax + 098h]
L56316f:
    mov eax, dword ptr [ebp - 01ch]
L563172:
    add eax, edx
L563174:
    mov dword ptr [ebp - 010h], eax
L563177:
    mov eax, dword ptr [ebp - 050h]
L56317a:
    mov dword ptr [ebp - 044h], eax
L56317d:
    mov eax, dword ptr [ebp + 0ch]
L563180:
    cmp ecx, edi
L563182:
    jl short L56318c
L563184:
    cmp ebx, eax
L563186:
    jle near ptr L5632d8
L56318c:
    cmp ecx, eax
L56318e:
    jle short L563194
L563190:
    mov edi, eax
L563192:
    jmp short L56319a
L563194:
    cmp ecx, edi
L563196:
    jl short L56319a
L563198:
    mov edi, ecx
L56319a:
    mov eax, dword ptr [ebp + 0ch]
L56319d:
    cmp ebx, eax
L56319f:
    jg short L5631aa
L5631a1:
    mov eax, dword ptr [ebp + 8]
L5631a4:
    cmp ebx, eax
L5631a6:
    jl short L5631aa
L5631a8:
    mov eax, ebx
L5631aa:
    mov ecx, edi
L5631ac:
    shl ecx, 4
L5631af:
    sub eax, edi
L5631b1:
    add ecx, edx
L5631b3:
    inc eax
L5631b4:
    mov dword ptr [ebp - 010h], ecx
L5631b7:
    lea ecx, [eax*4]
L5631be:
    push ecx
L5631bf:
    push 0
L5631c1:
    push esi
L5631c2:
    mov dword ptr [ebp - 044h], eax
L5631c5:
    call ?_V_memset@@YAXPAXHH@Z
L5631ca:
    mov eax, dword ptr [ebp - 8]
L5631cd:
    add esp, 0ch
L5631d0:
    mov edx, eax
L5631d2:
    cmp eax, ebx
L5631d4:
    jg near ptr L5632d8
L5631da:
    mov ecx, ebx
L5631dc:
    sub ecx, eax
L5631de:
    inc ecx
L5631df:
    cmp ecx, 4
L5631e2:
    jl near ptr L56329d
L5631e8:
    mov ecx, dword ptr [ebp - 018h]
L5631eb:
    add eax, 2
L5631ee:
    mov dword ptr [ebp - 0ch], eax
L5631f1:
    add ecx, 8
L5631f4:
    mov ebx, dword ptr [ebp + 0ch]
L5631f7:
    cmp edx, ebx
L5631f9:
    jle short L5631ff
L5631fb:
    mov eax, ebx
L5631fd:
    jmp short L563208
L5631ff:
    mov eax, dword ptr [ebp + 8]
L563202:
    cmp edx, eax
L563204:
    jl short L563208
L563206:
    mov eax, edx
L563208:
    movss xmm0, dword ptr [ecx - 8]
L56320d:
    sub eax, edi
L56320f:
    addss xmm0, dword ptr [esi + eax*4]
L563214:
    movss dword ptr [esi + eax*4], xmm0
L563219:
    mov eax, dword ptr [ebp - 0ch]
L56321c:
    dec eax
L56321d:
    cmp eax, ebx
L56321f:
    jg short L563228
L563221:
    mov ebx, dword ptr [ebp + 8]
L563224:
    cmp eax, ebx
L563226:
    jge short L56322a
L563228:
    mov eax, ebx
L56322a:
    movss xmm0, dword ptr [ecx - 4]
L56322f:
    mov ebx, dword ptr [ebp - 0ch]
L563232:
    sub eax, edi
L563234:
    addss xmm0, dword ptr [esi + eax*4]
L563239:
    movss dword ptr [esi + eax*4], xmm0
L56323e:
    mov eax, dword ptr [ebp + 0ch]
L563241:
    cmp ebx, eax
L563243:
    jg short L56324e
L563245:
    mov eax, dword ptr [ebp + 8]
L563248:
    cmp ebx, eax
L56324a:
    jl short L56324e
L56324c:
    mov eax, ebx
L56324e:
    movss xmm0, dword ptr [ecx]
L563252:
    sub eax, edi
L563254:
    addss xmm0, dword ptr [esi + eax*4]
L563259:
    movss dword ptr [esi + eax*4], xmm0
L56325e:
    lea eax, [ebx + 1]
L563261:
    mov ebx, dword ptr [ebp + 0ch]
L563264:
    cmp eax, ebx
L563266:
    jg short L56326f
L563268:
    mov ebx, dword ptr [ebp + 8]
L56326b:
    cmp eax, ebx
L56326d:
    jge short L563271
L56326f:
    mov eax, ebx
L563271:
    movss xmm0, dword ptr [ecx + 4]
L563276:
    mov ebx, dword ptr [ebp - 048h]
L563279:
    add dword ptr [ebp - 0ch], 4
L56327d:
    sub eax, edi
L56327f:
    addss xmm0, dword ptr [esi + eax*4]
L563284:
    movss dword ptr [esi + eax*4], xmm0
L563289:
    add edx, 4
L56328c:
    lea eax, [ebx - 3]
L56328f:
    add ecx, 010h
L563292:
    cmp edx, eax
L563294:
    jle near ptr L5631f4
L56329a:
    mov eax, dword ptr [ebp - 8]
L56329d:
    cmp edx, ebx
L56329f:
    jg short L5632d8
L5632a1:
    mov ecx, edx
L5632a3:
    sub ecx, eax
L5632a5:
    mov eax, dword ptr [ebp - 018h]
L5632a8:
    lea ecx, [eax + ecx*4]
L5632ab:
    jmp short L5632b0
L5632ad:
    db 08dh, 049h, 000h
L5632b0:
    mov eax, dword ptr [ebp + 0ch]
L5632b3:
    cmp edx, eax
L5632b5:
    jg short L5632c0
L5632b7:
    mov eax, dword ptr [ebp + 8]
L5632ba:
    cmp edx, eax
L5632bc:
    jl short L5632c0
L5632be:
    mov eax, edx
L5632c0:
    movss xmm0, dword ptr [ecx]
L5632c4:
    sub eax, edi
L5632c6:
    addss xmm0, dword ptr [esi + eax*4]
L5632cb:
    inc edx
L5632cc:
    add ecx, 4
L5632cf:
    movss dword ptr [esi + eax*4], xmm0
L5632d4:
    cmp edx, ebx
L5632d6:
    jle short L5632b0
L5632d8:
    cmp dword ptr [ebp - 044h], 0
L5632dc:
    mov eax, dword ptr [ebp - 010h]
L5632df:
    jle short L563308
L5632e1:
    movss xmm0, dword ptr [eax]
L5632e5:
    movss dword ptr [ebp - 040h], xmm0
L5632ea:
    movss xmm0, dword ptr [eax + 4]
L5632ef:
    movss dword ptr [ebp - 03ch], xmm0
L5632f4:
    movss xmm0, dword ptr [eax + 8]
L5632f9:
    movss dword ptr [ebp - 038h], xmm0
L5632fe:
    movss xmm0, dword ptr [eax + 0ch]
L563303:
    movss dword ptr [ebp - 034h], xmm0
L563308:
    mov edi, dword ptr [ebp - 024h]
L56330b:
    mov ecx, dword ptr [ebp - 02ch]
L56330e:
    mov eax, edi
L563310:
    lea edx, [eax + 1]
L563313:
    cmp edx, ecx
L563315:
    jle short L563326
L563317:
    sub eax, ecx
L563319:
    inc eax
L56331a:
    push eax
L56331b:
    lea ecx, [ebp - 030h]
L56331e:
    call ?Grow@?$CUtlMemory@VVector4D@@H@@QAEXH@Z
L563323:
    mov eax, dword ptr [ebp - 024h]
L563326:
    mov ecx, dword ptr [ebp - 030h]
L563329:
    inc eax
L56332a:
    mov dword ptr [ebp - 024h], eax
L56332d:
    sub eax, edi
L56332f:
    dec eax
L563330:
    mov dword ptr [ebp - 020h], ecx
L563333:
    test eax, eax
L563335:
    jle short L563352
L563337:
    mov edx, edi
L563339:
    shl edx, 4
L56333c:
    shl eax, 4
L56333f:
    add ecx, edx
L563341:
    push eax
L563342:
    push ecx
L563343:
    add ecx, 010h
L563346:
    push ecx
L563347:
    call ?_V_memmove@@YAXPAXPBXH@Z
L56334c:
    mov ecx, dword ptr [ebp - 030h]
L56334f:
    add esp, 0ch
L563352:
    shl edi, 4
L563355:
    add edi, ecx
L563357:
    je short L563380
L563359:
    movss xmm0, dword ptr [ebp - 040h]
L56335e:
    movss dword ptr [edi], xmm0
L563362:
    movss xmm0, dword ptr [ebp - 03ch]
L563367:
    movss dword ptr [edi + 4], xmm0
L56336c:
    movss xmm0, dword ptr [ebp - 038h]
L563371:
    movss dword ptr [edi + 8], xmm0
L563376:
    movss xmm0, dword ptr [ebp - 034h]
L56337b:
    movss dword ptr [edi + 0ch], xmm0
L563380:
    add dword ptr [ebp - 01ch], 010h
L563384:
    mov edi, dword ptr [ebp + 8]
L563387:
    mov eax, 1
L56338c:
    add dword ptr [ebp - 8], eax
L56338f:
    add ebx, eax
L563391:
    sub dword ptr [ebp - 014h], eax
L563394:
    mov dword ptr [ebp - 048h], ebx
L563397:
    jne near ptr L563163
L56339d:
    mov esi, edi
L56339f:
    cmp edi, dword ptr [ebp + 0ch]
L5633a2:
    jg short L56340b
L5633a4:
    mov ebx, dword ptr [ebp + 014h]
L5633a7:
    shl edi, 4
L5633aa:
    db 08dh, 09bh, 000h, 000h, 000h, 000h
L5633b0:
    mov ecx, dword ptr [ebp - 04ch]
L5633b3:
    mov eax, dword ptr [ecx + 068h]
L5633b6:
    mov eax, dword ptr [eax + esi*4]
L5633b9:
    cmp eax, dword ptr [ebx]
L5633bb:
    jl short L563402
L5633bd:
    cmp eax, dword ptr [ebx + 0ch]
L5633c0:
    jg short L563402
L5633c2:
    mov eax, dword ptr [ecx + 098h]
L5633c8:
    db 0f3h, 00fh, 010h, 004h, 038h
L5633cd:
    add ecx, 098h
L5633d3:
    add eax, edi
L5633d5:
    movss dword ptr [ebp - 040h], xmm0
L5633da:
    movss xmm0, dword ptr [eax + 4]
L5633df:
    movss dword ptr [ebp - 03ch], xmm0
L5633e4:
    movss xmm0, dword ptr [eax + 8]
L5633e9:
    lea edx, [ebp - 040h]
L5633ec:
    push edx
L5633ed:
    movss dword ptr [ebp - 038h], xmm0
L5633f2:
    movss xmm0, dword ptr [eax + 0ch]
L5633f7:
    push esi
L5633f8:
    movss dword ptr [ebp - 034h], xmm0
L5633fd:
    call ?Set@?$CDmaArrayBase@VVector4D@@V?$CDmaDataInternal@V?$CUtlVector@VVector4D@@V?$CUtlMemory@VVector4D@@H@@@@@@@@QAEXHABVVector4D@@@Z
L563402:
    inc esi
L563403:
    add edi, 010h
L563406:
    cmp esi, dword ptr [ebp + 0ch]
L563409:
    jle short L5633b0
L56340b:
    cmp dword ptr [ebp - 028h], 0
L56340f:
    jl short L563428
L563411:
    mov eax, dword ptr [ebp - 030h]
L563414:
    test eax, eax
L563416:
    je short L563428
L563418:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L56341e:
    mov ecx, dword ptr [ecx]
L563420:
    mov edx, dword ptr [ecx]
L563422:
    push eax
L563423:
    mov eax, dword ptr [edx + 014h]
L563426:
    call eax
L563428:
    lea esp, [ebp - 05ch]
L56342b:
    pop edi
L56342c:
    pop esi
L56342d:
    pop ebx
L56342e:
    mov ecx, dword ptr [ebp - 4]
L563431:
    xor ecx, ebp
L563433:
    call @__security_check_cookie@4
L563438:
    mov esp, ebp
L56343a:
    pop ebp
L56343b:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@VVector4D@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END
