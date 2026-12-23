.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9a064:DWORD
EXTERN Vtable_b9a104:DWORD
EXTERN Vtable_b9a1a4:DWORD
EXTERN Vtable_b9a244:DWORD
EXTERN Vtable_b9a2e4:DWORD
EXTERN Vtable_b9a384:DWORD
EXTERN Vtable_b9a424:DWORD
.code
PUBLIC CreateRandomForce
CreateRandomForce PROC
loc_105f71d0:
    push ebp
loc_105f71d1:
    mov ebp, esp
loc_105f71d3:
    push esi
loc_105f71d4:
    push edi
loc_105f71d5:
    push 084h
loc_105f71da:
    mov edi, ecx
loc_105f71dc:
    call ParticleAlloc
loc_105f71e1:
    mov esi, eax
loc_105f71e3:
    add esp, 4
loc_105f71e6:
    test esi, esi
loc_105f71e8:
    je loc_105f7200
loc_105f71ea:
    lea ecx, [esi + 048h]
loc_105f71ed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f71f3:
    call StringCtor
loc_105f71f8:
    mov dword ptr [esi], OFFSET Vtable_b9a064
loc_105f71fe:
    jmp loc_105f7202
loc_105f7200:
    xor esi, esi
loc_105f7202:
    mov ecx, dword ptr [ebp + 8]
loc_105f7205:
    lea eax, [esi + 05ch]
loc_105f7208:
    push eax
loc_105f7209:
    push ecx
loc_105f720a:
    mov dword ptr [esi + 058h], edi
loc_105f720d:
    call CopyUniqueId
loc_105f7212:
    add esp, 8
loc_105f7215:
    pop edi
loc_105f7216:
    mov eax, esi
loc_105f7218:
    pop esi
loc_105f7219:
    pop ebp
loc_105f721a:
    ret 4
CreateRandomForce ENDP
PUBLIC CreateParentVortices
CreateParentVortices PROC
loc_105f72a0:
    push ebp
loc_105f72a1:
    mov ebp, esp
loc_105f72a3:
    push esi
loc_105f72a4:
    push edi
loc_105f72a5:
    push 080h
loc_105f72aa:
    mov edi, ecx
loc_105f72ac:
    call ParticleAlloc
loc_105f72b1:
    mov esi, eax
loc_105f72b3:
    add esp, 4
loc_105f72b6:
    test esi, esi
loc_105f72b8:
    je loc_105f72d0
loc_105f72ba:
    lea ecx, [esi + 048h]
loc_105f72bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f72c3:
    call StringCtor
loc_105f72c8:
    mov dword ptr [esi], OFFSET Vtable_b9a104
loc_105f72ce:
    jmp loc_105f72d2
loc_105f72d0:
    xor esi, esi
loc_105f72d2:
    mov ecx, dword ptr [ebp + 8]
loc_105f72d5:
    lea eax, [esi + 05ch]
loc_105f72d8:
    push eax
loc_105f72d9:
    push ecx
loc_105f72da:
    mov dword ptr [esi + 058h], edi
loc_105f72dd:
    call CopyUniqueId
loc_105f72e2:
    add esp, 8
loc_105f72e5:
    pop edi
loc_105f72e6:
    mov eax, esi
loc_105f72e8:
    pop esi
loc_105f72e9:
    pop ebp
loc_105f72ea:
    ret 4
CreateParentVortices ENDP
PUBLIC CreateTwistAxis
CreateTwistAxis PROC
loc_105f7370:
    push ebp
loc_105f7371:
    mov ebp, esp
loc_105f7373:
    push esi
loc_105f7374:
    push edi
loc_105f7375:
    push 084h
loc_105f737a:
    mov edi, ecx
loc_105f737c:
    call ParticleAlloc
loc_105f7381:
    mov esi, eax
loc_105f7383:
    add esp, 4
loc_105f7386:
    test esi, esi
loc_105f7388:
    je loc_105f73a0
loc_105f738a:
    lea ecx, [esi + 048h]
loc_105f738d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f7393:
    call StringCtor
loc_105f7398:
    mov dword ptr [esi], OFFSET Vtable_b9a1a4
loc_105f739e:
    jmp loc_105f73a2
loc_105f73a0:
    xor esi, esi
loc_105f73a2:
    mov ecx, dword ptr [ebp + 8]
loc_105f73a5:
    lea eax, [esi + 05ch]
loc_105f73a8:
    push eax
loc_105f73a9:
    push ecx
loc_105f73aa:
    mov dword ptr [esi + 058h], edi
loc_105f73ad:
    call CopyUniqueId
loc_105f73b2:
    add esp, 8
loc_105f73b5:
    pop edi
loc_105f73b6:
    mov eax, esi
loc_105f73b8:
    pop esi
loc_105f73b9:
    pop ebp
loc_105f73ba:
    ret 4
CreateTwistAxis ENDP
PUBLIC CreateAttractCP
CreateAttractCP PROC
loc_105f7440:
    push ebp
loc_105f7441:
    mov ebp, esp
loc_105f7443:
    push esi
loc_105f7444:
    push edi
loc_105f7445:
    push 090h
loc_105f744a:
    mov edi, ecx
loc_105f744c:
    call ParticleAlloc
loc_105f7451:
    mov esi, eax
loc_105f7453:
    add esp, 4
loc_105f7456:
    test esi, esi
loc_105f7458:
    je loc_105f7470
loc_105f745a:
    lea ecx, [esi + 048h]
loc_105f745d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f7463:
    call StringCtor
loc_105f7468:
    mov dword ptr [esi], OFFSET Vtable_b9a244
loc_105f746e:
    jmp loc_105f7472
loc_105f7470:
    xor esi, esi
loc_105f7472:
    mov ecx, dword ptr [ebp + 8]
loc_105f7475:
    lea eax, [esi + 05ch]
loc_105f7478:
    push eax
loc_105f7479:
    push ecx
loc_105f747a:
    mov dword ptr [esi + 058h], edi
loc_105f747d:
    call CopyUniqueId
loc_105f7482:
    add esp, 8
loc_105f7485:
    pop edi
loc_105f7486:
    mov eax, esi
loc_105f7488:
    pop esi
loc_105f7489:
    pop ebp
loc_105f748a:
    ret 4
CreateAttractCP ENDP
PUBLIC CreateForcePlane
CreateForcePlane PROC
loc_105f7510:
    push ebp
loc_105f7511:
    mov ebp, esp
loc_105f7513:
    push esi
loc_105f7514:
    push edi
loc_105f7515:
    push 0a0h
loc_105f751a:
    mov edi, ecx
loc_105f751c:
    call ParticleAlloc
loc_105f7521:
    mov esi, eax
loc_105f7523:
    add esp, 4
loc_105f7526:
    test esi, esi
loc_105f7528:
    je loc_105f7540
loc_105f752a:
    lea ecx, [esi + 048h]
loc_105f752d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f7533:
    call StringCtor
loc_105f7538:
    mov dword ptr [esi], OFFSET Vtable_b9a2e4
loc_105f753e:
    jmp loc_105f7542
loc_105f7540:
    xor esi, esi
loc_105f7542:
    mov ecx, dword ptr [ebp + 8]
loc_105f7545:
    lea eax, [esi + 05ch]
loc_105f7548:
    push eax
loc_105f7549:
    push ecx
loc_105f754a:
    mov dword ptr [esi + 058h], edi
loc_105f754d:
    call CopyUniqueId
loc_105f7552:
    add esp, 8
loc_105f7555:
    pop edi
loc_105f7556:
    mov eax, esi
loc_105f7558:
    pop esi
loc_105f7559:
    pop ebp
loc_105f755a:
    ret 4
CreateForcePlane ENDP
PUBLIC CreateTimeForce
CreateTimeForce PROC
loc_105f75e0:
    push ebp
loc_105f75e1:
    mov ebp, esp
loc_105f75e3:
    push esi
loc_105f75e4:
    push edi
loc_105f75e5:
    push 08ch
loc_105f75ea:
    mov edi, ecx
loc_105f75ec:
    call ParticleAlloc
loc_105f75f1:
    mov esi, eax
loc_105f75f3:
    add esp, 4
loc_105f75f6:
    test esi, esi
loc_105f75f8:
    je loc_105f7610
loc_105f75fa:
    lea ecx, [esi + 048h]
loc_105f75fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f7603:
    call StringCtor
loc_105f7608:
    mov dword ptr [esi], OFFSET Vtable_b9a384
loc_105f760e:
    jmp loc_105f7612
loc_105f7610:
    xor esi, esi
loc_105f7612:
    mov ecx, dword ptr [ebp + 8]
loc_105f7615:
    lea eax, [esi + 05ch]
loc_105f7618:
    push eax
loc_105f7619:
    push ecx
loc_105f761a:
    mov dword ptr [esi + 058h], edi
loc_105f761d:
    call CopyUniqueId
loc_105f7622:
    add esp, 8
loc_105f7625:
    pop edi
loc_105f7626:
    mov eax, esi
loc_105f7628:
    pop esi
loc_105f7629:
    pop ebp
loc_105f762a:
    ret 4
CreateTimeForce ENDP
PUBLIC CreateTurbulence
CreateTurbulence PROC
loc_105f76b0:
    push ebp
loc_105f76b1:
    mov ebp, esp
loc_105f76b3:
    push esi
loc_105f76b4:
    push edi
loc_105f76b5:
    push 0ach
loc_105f76ba:
    mov edi, ecx
loc_105f76bc:
    call ParticleAlloc
loc_105f76c1:
    mov esi, eax
loc_105f76c3:
    add esp, 4
loc_105f76c6:
    test esi, esi
loc_105f76c8:
    je loc_105f76e0
loc_105f76ca:
    lea ecx, [esi + 048h]
loc_105f76cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105f76d3:
    call StringCtor
loc_105f76d8:
    mov dword ptr [esi], OFFSET Vtable_b9a424
loc_105f76de:
    jmp loc_105f76e2
loc_105f76e0:
    xor esi, esi
loc_105f76e2:
    mov ecx, dword ptr [ebp + 8]
loc_105f76e5:
    lea eax, [esi + 05ch]
loc_105f76e8:
    push eax
loc_105f76e9:
    push ecx
loc_105f76ea:
    mov dword ptr [esi + 058h], edi
loc_105f76ed:
    call CopyUniqueId
loc_105f76f2:
    add esp, 8
loc_105f76f5:
    pop edi
loc_105f76f6:
    mov eax, esi
loc_105f76f8:
    pop esi
loc_105f76f9:
    pop ebp
loc_105f76fa:
    ret 4
CreateTurbulence ENDP
END
