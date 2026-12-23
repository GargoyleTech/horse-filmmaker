.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9d3d4:DWORD
EXTERN Vtable_b9d474:DWORD
EXTERN Vtable_b9d514:DWORD
EXTERN Vtable_b9d5b4:DWORD
EXTERN Vtable_b9d654:DWORD
EXTERN Vtable_b9d6f4:DWORD
EXTERN Vtable_b9d794:DWORD
.code
PUBLIC CreateVelocityRandom
CreateVelocityRandom PROC
loc_106301a0:
    push ebp
loc_106301a1:
    mov ebp, esp
loc_106301a3:
    push esi
loc_106301a4:
    push edi
loc_106301a5:
    push 098h
loc_106301aa:
    mov edi, ecx
loc_106301ac:
    call ParticleAlloc
loc_106301b1:
    mov esi, eax
loc_106301b3:
    add esp, 4
loc_106301b6:
    test esi, esi
loc_106301b8:
    je loc_106301d0
loc_106301ba:
    lea ecx, [esi + 048h]
loc_106301bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106301c3:
    call StringCtor
loc_106301c8:
    mov dword ptr [esi], OFFSET Vtable_b9d3d4
loc_106301ce:
    jmp loc_106301d2
loc_106301d0:
    xor esi, esi
loc_106301d2:
    mov ecx, dword ptr [ebp + 8]
loc_106301d5:
    lea eax, [esi + 05ch]
loc_106301d8:
    push eax
loc_106301d9:
    push ecx
loc_106301da:
    mov dword ptr [esi + 058h], edi
loc_106301dd:
    call CopyUniqueId
loc_106301e2:
    add esp, 8
loc_106301e5:
    pop edi
loc_106301e6:
    mov eax, esi
loc_106301e8:
    pop esi
loc_106301e9:
    pop ebp
loc_106301ea:
    ret 4
CreateVelocityRandom ENDP
PUBLIC CreateInitialVelocityNoise
CreateInitialVelocityNoise PROC
loc_10630270:
    push ebp
loc_10630271:
    mov ebp, esp
loc_10630273:
    push esi
loc_10630274:
    push edi
loc_10630275:
    push 0c4h
loc_1063027a:
    mov edi, ecx
loc_1063027c:
    call ParticleAlloc
loc_10630281:
    mov esi, eax
loc_10630283:
    add esp, 4
loc_10630286:
    test esi, esi
loc_10630288:
    je loc_106302a0
loc_1063028a:
    lea ecx, [esi + 048h]
loc_1063028d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630293:
    call StringCtor
loc_10630298:
    mov dword ptr [esi], OFFSET Vtable_b9d474
loc_1063029e:
    jmp loc_106302a2
loc_106302a0:
    xor esi, esi
loc_106302a2:
    mov ecx, dword ptr [ebp + 8]
loc_106302a5:
    lea eax, [esi + 05ch]
loc_106302a8:
    push eax
loc_106302a9:
    push ecx
loc_106302aa:
    mov dword ptr [esi + 058h], edi
loc_106302ad:
    call CopyUniqueId
loc_106302b2:
    add esp, 8
loc_106302b5:
    pop edi
loc_106302b6:
    mov eax, esi
loc_106302b8:
    pop esi
loc_106302b9:
    pop ebp
loc_106302ba:
    ret 4
CreateInitialVelocityNoise ENDP
PUBLIC CreateRandomLifeTime
CreateRandomLifeTime PROC
loc_10630340:
    push ebp
loc_10630341:
    mov ebp, esp
loc_10630343:
    push esi
loc_10630344:
    push edi
loc_10630345:
    push 07ch
loc_1063034a:
    mov edi, ecx
loc_1063034c:
    call ParticleAlloc
loc_10630351:
    mov esi, eax
loc_10630353:
    add esp, 4
loc_10630356:
    test esi, esi
loc_10630358:
    je loc_10630370
loc_1063035a:
    lea ecx, [esi + 048h]
loc_1063035d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630363:
    call StringCtor
loc_10630368:
    mov dword ptr [esi], OFFSET Vtable_b9d514
loc_1063036e:
    jmp loc_10630372
loc_10630370:
    xor esi, esi
loc_10630372:
    mov ecx, dword ptr [ebp + 8]
loc_10630375:
    lea eax, [esi + 05ch]
loc_10630378:
    push eax
loc_10630379:
    push ecx
loc_1063037a:
    mov dword ptr [esi + 058h], edi
loc_1063037d:
    call CopyUniqueId
loc_10630382:
    add esp, 8
loc_10630385:
    pop edi
loc_10630386:
    mov eax, esi
loc_10630388:
    pop esi
loc_10630389:
    pop ebp
loc_1063038a:
    ret 4
CreateRandomLifeTime ENDP
PUBLIC CreateRandomScalar
CreateRandomScalar PROC
loc_10630400:
    push ebp
loc_10630401:
    mov ebp, esp
loc_10630403:
    push esi
loc_10630404:
    push edi
loc_10630405:
    push 080h
loc_1063040a:
    mov edi, ecx
loc_1063040c:
    call ParticleAlloc
loc_10630411:
    mov esi, eax
loc_10630413:
    add esp, 4
loc_10630416:
    test esi, esi
loc_10630418:
    je loc_10630430
loc_1063041a:
    lea ecx, [esi + 048h]
loc_1063041d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630423:
    call StringCtor
loc_10630428:
    mov dword ptr [esi], OFFSET Vtable_b9d5b4
loc_1063042e:
    jmp loc_10630432
loc_10630430:
    xor esi, esi
loc_10630432:
    mov ecx, dword ptr [ebp + 8]
loc_10630435:
    lea eax, [esi + 05ch]
loc_10630438:
    push eax
loc_10630439:
    push ecx
loc_1063043a:
    mov dword ptr [esi + 058h], edi
loc_1063043d:
    call CopyUniqueId
loc_10630442:
    add esp, 8
loc_10630445:
    pop edi
loc_10630446:
    mov eax, esi
loc_10630448:
    pop esi
loc_10630449:
    pop ebp
loc_1063044a:
    ret 4
CreateRandomScalar ENDP
PUBLIC CreateRandomVector
CreateRandomVector PROC
loc_106304d0:
    push ebp
loc_106304d1:
    mov ebp, esp
loc_106304d3:
    push esi
loc_106304d4:
    push edi
loc_106304d5:
    push 08ch
loc_106304da:
    mov edi, ecx
loc_106304dc:
    call ParticleAlloc
loc_106304e1:
    mov esi, eax
loc_106304e3:
    add esp, 4
loc_106304e6:
    test esi, esi
loc_106304e8:
    je loc_10630500
loc_106304ea:
    lea ecx, [esi + 048h]
loc_106304ed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106304f3:
    call StringCtor
loc_106304f8:
    mov dword ptr [esi], OFFSET Vtable_b9d654
loc_106304fe:
    jmp loc_10630502
loc_10630500:
    xor esi, esi
loc_10630502:
    mov ecx, dword ptr [ebp + 8]
loc_10630505:
    lea eax, [esi + 05ch]
loc_10630508:
    push eax
loc_10630509:
    push ecx
loc_1063050a:
    mov dword ptr [esi + 058h], edi
loc_1063050d:
    call CopyUniqueId
loc_10630512:
    add esp, 8
loc_10630515:
    pop edi
loc_10630516:
    mov eax, esi
loc_10630518:
    pop esi
loc_10630519:
    pop ebp
loc_1063051a:
    ret 4
CreateRandomVector ENDP
PUBLIC CreateRandomVectorComponent
CreateRandomVectorComponent PROC
loc_106305a0:
    push ebp
loc_106305a1:
    mov ebp, esp
loc_106305a3:
    push esi
loc_106305a4:
    push edi
loc_106305a5:
    push 080h
loc_106305aa:
    mov edi, ecx
loc_106305ac:
    call ParticleAlloc
loc_106305b1:
    mov esi, eax
loc_106305b3:
    add esp, 4
loc_106305b6:
    test esi, esi
loc_106305b8:
    je loc_106305d0
loc_106305ba:
    lea ecx, [esi + 048h]
loc_106305bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106305c3:
    call StringCtor
loc_106305c8:
    mov dword ptr [esi], OFFSET Vtable_b9d6f4
loc_106305ce:
    jmp loc_106305d2
loc_106305d0:
    xor esi, esi
loc_106305d2:
    mov ecx, dword ptr [ebp + 8]
loc_106305d5:
    lea eax, [esi + 05ch]
loc_106305d8:
    push eax
loc_106305d9:
    push ecx
loc_106305da:
    mov dword ptr [esi + 058h], edi
loc_106305dd:
    call CopyUniqueId
loc_106305e2:
    add esp, 8
loc_106305e5:
    pop edi
loc_106305e6:
    mov eax, esi
loc_106305e8:
    pop esi
loc_106305e9:
    pop ebp
loc_106305ea:
    ret 4
CreateRandomVectorComponent ENDP
PUBLIC CreateAddVectorToVector
CreateAddVectorToVector PROC
loc_10630670:
    push ebp
loc_10630671:
    mov ebp, esp
loc_10630673:
    push esi
loc_10630674:
    push edi
loc_10630675:
    push 084h
loc_1063067a:
    mov edi, ecx
loc_1063067c:
    call ParticleAlloc
loc_10630681:
    mov esi, eax
loc_10630683:
    add esp, 4
loc_10630686:
    test esi, esi
loc_10630688:
    je loc_106306a0
loc_1063068a:
    lea ecx, [esi + 048h]
loc_1063068d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630693:
    call StringCtor
loc_10630698:
    mov dword ptr [esi], OFFSET Vtable_b9d794
loc_1063069e:
    jmp loc_106306a2
loc_106306a0:
    xor esi, esi
loc_106306a2:
    mov ecx, dword ptr [ebp + 8]
loc_106306a5:
    lea eax, [esi + 05ch]
loc_106306a8:
    push eax
loc_106306a9:
    push ecx
loc_106306aa:
    mov dword ptr [esi + 058h], edi
loc_106306ad:
    call CopyUniqueId
loc_106306b2:
    add esp, 8
loc_106306b5:
    pop edi
loc_106306b6:
    mov eax, esi
loc_106306b8:
    pop esi
loc_106306b9:
    pop ebp
loc_106306ba:
    ret 4
CreateAddVectorToVector ENDP
END
