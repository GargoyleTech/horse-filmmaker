.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __real@3f800000:DWORD
EXTERN __real@3f000000:DWORD
.code
PUBLIC movieobjects_generate_binomial_kernel
movieobjects_generate_binomial_kernel PROC
L500280:
    push ebp
L500281:
    mov ebp, esp
L500283:
    movss xmm3, dword ptr [__real@3f800000]
L50028b:
    push esi
L50028c:
    mov esi, dword ptr [ebp + 8]
L50028f:
    push edi
L500290:
    mov edi, 1
L500295:
    movss dword ptr [esi], xmm3
L500299:
    cmp dword ptr [ebp + 0ch], edi
L50029c:
    jle near ptr L500390
L5002a2:
    movss xmm1, dword ptr [__real@3f000000]
L5002aa:
    push ebx
L5002ab:
    jmp short L5002b0
L5002ad:
    db 08dh, 049h, 000h
L5002b0:
    movaps xmm2, xmm1
L5002b3:
    mov eax, edi
L5002b5:
    test edi, edi
L5002b7:
    jns short L5002bb
L5002b9:
    neg eax
L5002bb:
    movaps xmm0, xmm3
L5002be:
    mov edi, edi
L5002c0:
    test al, 1
L5002c2:
    je short L5002c8
L5002c4:
    mulss xmm0, xmm2
L5002c8:
    shr eax, 1
L5002ca:
    je short L5002d2
L5002cc:
    mulss xmm2, xmm2
L5002d0:
    jmp short L5002c0
L5002d2:
    test edi, edi
L5002d4:
    jns short L5002df
L5002d6:
    movaps xmm2, xmm3
L5002d9:
    divss xmm2, xmm0
L5002dd:
    jmp short L5002e2
L5002df:
    movaps xmm2, xmm0
L5002e2:
    lea ecx, [edi - 1]
L5002e5:
    movss dword ptr [esi + edi*4], xmm2
L5002ea:
    cmp ecx, 4
L5002ed:
    jl short L500352
L5002ef:
    lea edx, [edi - 5]
L5002f2:
    shr edx, 2
L5002f5:
    inc edx
L5002f6:
    lea ebx, [edx*4]
L5002fd:
    lea eax, [esi + edi*4 - 0ch]
L500301:
    sub ecx, ebx
L500303:
    movss xmm0, dword ptr [eax + 4]
L500308:
    movaps xmm2, xmm0
L50030b:
    addss xmm2, dword ptr [eax + 8]
L500310:
    addss xmm0, dword ptr [eax]
L500314:
    mulss xmm2, xmm1
L500318:
    movss dword ptr [eax + 8], xmm2
L50031d:
    movss xmm2, dword ptr [eax - 8]
L500322:
    mulss xmm0, xmm1
L500326:
    movss dword ptr [eax + 4], xmm0
L50032b:
    movss xmm0, dword ptr [eax - 4]
L500330:
    movaps xmm4, xmm0
L500333:
    addss xmm4, dword ptr [eax]
L500337:
    addss xmm2, xmm0
L50033b:
    mulss xmm4, xmm1
L50033f:
    mulss xmm2, xmm1
L500343:
    movss dword ptr [eax], xmm4
L500347:
    movss dword ptr [eax - 4], xmm2
L50034c:
    sub eax, 010h
L50034f:
    dec edx
L500350:
    jne short L500303
L500352:
    test ecx, ecx
L500354:
    jle short L500379
L500356:
    jmp short L500360
L500358:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L50035f:
    nop 
L500360:
    movss xmm0, dword ptr [esi + ecx*4 - 4]
L500366:
    addss xmm0, dword ptr [esi + ecx*4]
L50036b:
    mulss xmm0, xmm1
L50036f:
    movss dword ptr [esi + ecx*4], xmm0
L500374:
    dec ecx
L500375:
    test ecx, ecx
L500377:
    jg short L500360
L500379:
    movss xmm0, dword ptr [esi]
L50037d:
    inc edi
L50037e:
    mulss xmm0, xmm1
L500382:
    movss dword ptr [esi], xmm0
L500386:
    cmp edi, dword ptr [ebp + 0ch]
L500389:
    jl near ptr L5002b0
L50038f:
    pop ebx
L500390:
    pop edi
L500391:
    pop esi
L500392:
    pop ebp
L500393:
    ret 
movieobjects_generate_binomial_kernel ENDP
END
