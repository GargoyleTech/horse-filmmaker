.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN GetControlPointTransform:NEAR
EXTERN VectorRotate:NEAR
EXTERN CheckCookie:NEAR
.code
PUBLIC ParticlePositionOffsetCP
ParticlePositionOffsetCP PROC
loc_10603270:
    push ebp
loc_10603271:
    mov ebp, esp
loc_10603273:
    sub esp, 044h
loc_10603276:
    mov eax, dword ptr [SecurityCookie]
loc_1060327b:
    xor eax, ebp
loc_1060327d:
    mov dword ptr [ebp - 4], eax
loc_10603280:
    push ebx
loc_10603281:
    push esi
loc_10603282:
    mov esi, dword ptr [ebp + 8]
loc_10603285:
    mov ebx, ecx
loc_10603287:
    mov ecx, dword ptr [esi + 07ch]
loc_1060328a:
    mov eax, dword ptr [ebx + 070h]
loc_1060328d:
    dec ecx
loc_1060328e:
    push edi
loc_1060328f:
    mov edi, dword ptr [ebp + 0ch]
loc_10603292:
    cmp eax, ecx
loc_10603294:
    jl loc_10603298
loc_10603296:
    mov eax, ecx
loc_10603298:
    mov edx, dword ptr [ebx + 074h]
loc_1060329b:
    cmp edx, ecx
loc_1060329d:
    jge loc_106032a1
loc_1060329f:
    mov ecx, edx
loc_106032a1:
    mov edx, dword ptr [esi + 080h]
loc_106032a7:
    lea ecx, [ecx + ecx*4]
loc_106032aa:
    shl ecx, 5
loc_106032ad:
    movss xmm0, dword ptr [edx + ecx]
loc_106032b2:
    add ecx, edx
loc_106032b4:
    lea eax, [eax + eax*4]
loc_106032b7:
    shl eax, 5
loc_106032ba:
    cmp byte ptr [ebx + 078h], 0
loc_106032be:
    subss xmm0, dword ptr [edx + eax]
loc_106032c3:
    movss dword ptr [ebp - 040h], xmm0
loc_106032c8:
    movss xmm1, dword ptr [ecx + 4]
loc_106032cd:
    subss xmm1, dword ptr [edx + eax + 4]
loc_106032d3:
    movss dword ptr [ebp - 03ch], xmm1
loc_106032d8:
    movss xmm1, dword ptr [ecx + 8]
loc_106032dd:
    subss xmm1, dword ptr [edx + eax + 8]
loc_106032e3:
    movss dword ptr [ebp - 038h], xmm1
loc_106032e8:
    je loc_1060331c
loc_106032ea:
    movss xmm0, dword ptr [esi + 034h]
loc_106032ef:
    lea eax, [ebp - 034h]
loc_106032f2:
    push eax
loc_106032f3:
    push ecx
loc_106032f4:
    mov ecx, dword ptr [ebx + 074h]
loc_106032f7:
    movss dword ptr [esp], xmm0
loc_106032fc:
    push ecx
loc_106032fd:
    mov ecx, esi
loc_106032ff:
    call GetControlPointTransform
loc_10603304:
    lea edx, [ebp - 040h]
loc_10603307:
    push edx
loc_10603308:
    lea eax, [ebp - 034h]
loc_1060330b:
    push eax
loc_1060330c:
    mov ecx, edx
loc_1060330e:
    push ecx
loc_1060330f:
    call VectorRotate
loc_10603314:
    movss xmm0, dword ptr [ebp - 040h]
loc_10603319:
    add esp, 0ch
loc_1060331c:
    cmp dword ptr [ebp + 010h], 0
loc_10603320:
    je loc_106033d2
loc_10603326:
    jmp loc_10603335
loc_10603328:
    jmp loc_10603330
loc_1060332a:
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; six-byte alignment nop
loc_10603330:
    movss xmm0, dword ptr [ebp - 040h]
loc_10603335:
    mov ecx, dword ptr [esi + 0158h]
loc_1060333b:
    mov ebx, dword ptr [esi + 0f8h]
loc_10603341:
    mov eax, edi
loc_10603343:
    cdq 
loc_10603344:
    and edx, 3
loc_10603347:
    add eax, edx
loc_10603349:
    sar eax, 2
loc_1060334c:
    imul ecx, eax
loc_1060334f:
    mov edx, edi
loc_10603351:
    and edx, 3
loc_10603354:
    dec dword ptr [ebp + 010h]
loc_10603357:
    add ecx, edx
loc_10603359:
    movss xmm1, dword ptr [ebx + ecx*4]
loc_1060335e:
    lea ecx, [ebx + ecx*4]
loc_10603361:
    mov ebx, dword ptr [esi + 0160h]
loc_10603367:
    imul ebx, eax
loc_1060336a:
    addss xmm1, xmm0
loc_1060336e:
    add ebx, edx
loc_10603370:
    mov edx, dword ptr [esi + 0100h]
loc_10603376:
    movss dword ptr [ecx], xmm1
loc_1060337a:
    movss xmm0, dword ptr [ebp - 03ch]
loc_1060337f:
    addss xmm0, dword ptr [ecx + 010h]
loc_10603384:
    movss dword ptr [ecx + 010h], xmm0
loc_10603389:
    movss xmm0, dword ptr [ebp - 038h]
loc_1060338e:
    addss xmm0, dword ptr [ecx + 020h]
loc_10603393:
    movss dword ptr [ecx + 020h], xmm0
loc_10603398:
    movss xmm0, dword ptr [edx + ebx*4]
loc_1060339d:
    addss xmm0, dword ptr [ebp - 040h]
loc_106033a2:
    lea eax, [edx + ebx*4]
loc_106033a5:
    movss dword ptr [eax], xmm0
loc_106033a9:
    movss xmm0, dword ptr [eax + 010h]
loc_106033ae:
    addss xmm0, dword ptr [ebp - 03ch]
loc_106033b3:
    movss dword ptr [eax + 010h], xmm0
loc_106033b8:
    movss xmm0, dword ptr [eax + 020h]
loc_106033bd:
    addss xmm0, dword ptr [ebp - 038h]
loc_106033c2:
    inc edi
loc_106033c3:
    cmp dword ptr [ebp + 010h], 0
loc_106033c7:
    movss dword ptr [eax + 020h], xmm0
loc_106033cc:
    jne loc_10603330
loc_106033d2:
    mov ecx, dword ptr [ebp - 4]
loc_106033d5:
    pop edi
loc_106033d6:
    pop esi
loc_106033d7:
    xor ecx, ebp
loc_106033d9:
    pop ebx
loc_106033da:
    call CheckCookie
loc_106033df:
    mov esp, ebp
loc_106033e1:
    pop ebp
loc_106033e2:
    ret 014h
ParticlePositionOffsetCP ENDP
END


