.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN BaseVtable:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN StringCtor:NEAR
EXTERN GetFilter:NEAR
EXTERN CheckCookie:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9a88c:DWORD
EXTERN Vtable_b9a92c:DWORD
EXTERN Vtable_b9a9cc:DWORD
EXTERN Vtable_b9aa6c:DWORD
.code
PUBLIC CreateInstant
CreateInstant PROC
loc_105fb240:
    push ebp
loc_105fb241:
    mov ebp, esp
loc_105fb243:
    push esi
loc_105fb244:
    push edi
loc_105fb245:
    push 08ch
loc_105fb24a:
    mov edi, ecx
loc_105fb24c:
    call ParticleAlloc
loc_105fb251:
    mov esi, eax
loc_105fb253:
    add esp, 4
loc_105fb256:
    test esi, esi
loc_105fb258:
    je loc_105fb270
loc_105fb25a:
    lea ecx, [esi + 048h]
loc_105fb25d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105fb263:
    call StringCtor
loc_105fb268:
    mov dword ptr [esi], OFFSET Vtable_b9a88c
loc_105fb26e:
    jmp loc_105fb272
loc_105fb270:
    xor esi, esi
loc_105fb272:
    mov ecx, dword ptr [ebp + 8]
loc_105fb275:
    lea eax, [esi + 05ch]
loc_105fb278:
    push eax
loc_105fb279:
    push ecx
loc_105fb27a:
    mov dword ptr [esi + 058h], edi
loc_105fb27d:
    call CopyUniqueId
loc_105fb282:
    add esp, 8
loc_105fb285:
    pop edi
loc_105fb286:
    mov eax, esi
loc_105fb288:
    pop esi
loc_105fb289:
    pop ebp
loc_105fb28a:
    ret 4
CreateInstant ENDP
PUBLIC FilterInstant
FilterInstant PROC
loc_105fb290:
    push ebp
loc_105fb291:
    mov ebp, esp
loc_105fb293:
    sub esp, 090h
loc_105fb299:
    mov eax, dword ptr [SecurityCookie]
loc_105fb29e:
    xor eax, ebp
loc_105fb2a0:
    mov dword ptr [ebp - 4], eax
loc_105fb2a3:
    push esi
loc_105fb2a4:
    lea ecx, [ebp - 048h]
loc_105fb2a7:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105fb2b1:
    call StringCtor
loc_105fb2b6:
    lea ecx, [ebp - 090h]
loc_105fb2bc:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9a88c
loc_105fb2c6:
    call GetFilter
loc_105fb2cb:
    cmp dword ptr [ebp - 040h], 0
loc_105fb2cf:
    mov esi, eax
loc_105fb2d1:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105fb2db:
    jl loc_105fb2f6
loc_105fb2dd:
    mov eax, dword ptr [ebp - 048h]
loc_105fb2e0:
    test eax, eax
loc_105fb2e2:
    je loc_105fb2f4
loc_105fb2e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105fb2ea:
    mov ecx, dword ptr [ecx]
loc_105fb2ec:
    mov edx, dword ptr [ecx]
loc_105fb2ee:
    push eax
loc_105fb2ef:
    mov eax, dword ptr [edx + 014h]
loc_105fb2f2:
    call eax
loc_105fb2f4:
    mov eax, esi
loc_105fb2f6:
    mov ecx, dword ptr [ebp - 4]
loc_105fb2f9:
    xor ecx, ebp
loc_105fb2fb:
    pop esi
loc_105fb2fc:
    call CheckCookie
loc_105fb301:
    mov esp, ebp
loc_105fb303:
    pop ebp
loc_105fb304:
    ret 
FilterInstant ENDP
PUBLIC CreateContinuous
CreateContinuous PROC
loc_105fb310:
    push ebp
loc_105fb311:
    mov ebp, esp
loc_105fb313:
    push esi
loc_105fb314:
    push edi
loc_105fb315:
    push 08ch
loc_105fb31a:
    mov edi, ecx
loc_105fb31c:
    call ParticleAlloc
loc_105fb321:
    mov esi, eax
loc_105fb323:
    add esp, 4
loc_105fb326:
    test esi, esi
loc_105fb328:
    je loc_105fb340
loc_105fb32a:
    lea ecx, [esi + 048h]
loc_105fb32d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105fb333:
    call StringCtor
loc_105fb338:
    mov dword ptr [esi], OFFSET Vtable_b9a92c
loc_105fb33e:
    jmp loc_105fb342
loc_105fb340:
    xor esi, esi
loc_105fb342:
    mov ecx, dword ptr [ebp + 8]
loc_105fb345:
    lea eax, [esi + 05ch]
loc_105fb348:
    push eax
loc_105fb349:
    push ecx
loc_105fb34a:
    mov dword ptr [esi + 058h], edi
loc_105fb34d:
    call CopyUniqueId
loc_105fb352:
    add esp, 8
loc_105fb355:
    pop edi
loc_105fb356:
    mov eax, esi
loc_105fb358:
    pop esi
loc_105fb359:
    pop ebp
loc_105fb35a:
    ret 4
CreateContinuous ENDP
PUBLIC FilterContinuous
FilterContinuous PROC
loc_105fb360:
    push ebp
loc_105fb361:
    mov ebp, esp
loc_105fb363:
    sub esp, 090h
loc_105fb369:
    mov eax, dword ptr [SecurityCookie]
loc_105fb36e:
    xor eax, ebp
loc_105fb370:
    mov dword ptr [ebp - 4], eax
loc_105fb373:
    push esi
loc_105fb374:
    lea ecx, [ebp - 048h]
loc_105fb377:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105fb381:
    call StringCtor
loc_105fb386:
    lea ecx, [ebp - 090h]
loc_105fb38c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9a92c
loc_105fb396:
    call GetFilter
loc_105fb39b:
    cmp dword ptr [ebp - 040h], 0
loc_105fb39f:
    mov esi, eax
loc_105fb3a1:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_105fb3ab:
    jl loc_105fb3c6
loc_105fb3ad:
    mov eax, dword ptr [ebp - 048h]
loc_105fb3b0:
    test eax, eax
loc_105fb3b2:
    je loc_105fb3c4
loc_105fb3b4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105fb3ba:
    mov ecx, dword ptr [ecx]
loc_105fb3bc:
    mov edx, dword ptr [ecx]
loc_105fb3be:
    push eax
loc_105fb3bf:
    mov eax, dword ptr [edx + 014h]
loc_105fb3c2:
    call eax
loc_105fb3c4:
    mov eax, esi
loc_105fb3c6:
    mov ecx, dword ptr [ebp - 4]
loc_105fb3c9:
    xor ecx, ebp
loc_105fb3cb:
    pop esi
loc_105fb3cc:
    call CheckCookie
loc_105fb3d1:
    mov esp, ebp
loc_105fb3d3:
    pop ebp
loc_105fb3d4:
    ret 
FilterContinuous ENDP
PUBLIC CreateNoise
CreateNoise PROC
loc_105fb3e0:
    push ebp
loc_105fb3e1:
    mov ebp, esp
loc_105fb3e3:
    push esi
loc_105fb3e4:
    push edi
loc_105fb3e5:
    push 0a4h
loc_105fb3ea:
    mov edi, ecx
loc_105fb3ec:
    call ParticleAlloc
loc_105fb3f1:
    mov esi, eax
loc_105fb3f3:
    add esp, 4
loc_105fb3f6:
    test esi, esi
loc_105fb3f8:
    je loc_105fb410
loc_105fb3fa:
    lea ecx, [esi + 048h]
loc_105fb3fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105fb403:
    call StringCtor
loc_105fb408:
    mov dword ptr [esi], OFFSET Vtable_b9a9cc
loc_105fb40e:
    jmp loc_105fb412
loc_105fb410:
    xor esi, esi
loc_105fb412:
    mov ecx, dword ptr [ebp + 8]
loc_105fb415:
    lea eax, [esi + 05ch]
loc_105fb418:
    push eax
loc_105fb419:
    push ecx
loc_105fb41a:
    mov dword ptr [esi + 058h], edi
loc_105fb41d:
    call CopyUniqueId
loc_105fb422:
    add esp, 8
loc_105fb425:
    pop edi
loc_105fb426:
    mov eax, esi
loc_105fb428:
    pop esi
loc_105fb429:
    pop ebp
loc_105fb42a:
    ret 4
CreateNoise ENDP
PUBLIC FilterNoise
FilterNoise PROC
loc_105fb430:
    push ebp
loc_105fb431:
    mov ebp, esp
loc_105fb433:
    sub esp, 0a8h
loc_105fb439:
    mov eax, dword ptr [SecurityCookie]
loc_105fb43e:
    xor eax, ebp
loc_105fb440:
    mov dword ptr [ebp - 4], eax
loc_105fb443:
    push esi
loc_105fb444:
    lea ecx, [ebp - 060h]
loc_105fb447:
    mov dword ptr [ebp - 0a8h], OFFSET BaseVtable
loc_105fb451:
    call StringCtor
loc_105fb456:
    lea ecx, [ebp - 0a8h]
loc_105fb45c:
    mov dword ptr [ebp - 0a8h], OFFSET Vtable_b9a9cc
loc_105fb466:
    call GetFilter
loc_105fb46b:
    cmp dword ptr [ebp - 058h], 0
loc_105fb46f:
    mov esi, eax
loc_105fb471:
    mov dword ptr [ebp - 0a8h], OFFSET BaseVtable
loc_105fb47b:
    jl loc_105fb496
loc_105fb47d:
    mov eax, dword ptr [ebp - 060h]
loc_105fb480:
    test eax, eax
loc_105fb482:
    je loc_105fb494
loc_105fb484:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105fb48a:
    mov ecx, dword ptr [ecx]
loc_105fb48c:
    mov edx, dword ptr [ecx]
loc_105fb48e:
    push eax
loc_105fb48f:
    mov eax, dword ptr [edx + 014h]
loc_105fb492:
    call eax
loc_105fb494:
    mov eax, esi
loc_105fb496:
    mov ecx, dword ptr [ebp - 4]
loc_105fb499:
    xor ecx, ebp
loc_105fb49b:
    pop esi
loc_105fb49c:
    call CheckCookie
loc_105fb4a1:
    mov esp, ebp
loc_105fb4a3:
    pop ebp
loc_105fb4a4:
    ret 
FilterNoise ENDP
PUBLIC CreateMaintain
CreateMaintain PROC
loc_105fb4b0:
    push ebp
loc_105fb4b1:
    mov ebp, esp
loc_105fb4b3:
    push esi
loc_105fb4b4:
    push edi
loc_105fb4b5:
    push 080h
loc_105fb4ba:
    mov edi, ecx
loc_105fb4bc:
    call ParticleAlloc
loc_105fb4c1:
    mov esi, eax
loc_105fb4c3:
    add esp, 4
loc_105fb4c6:
    test esi, esi
loc_105fb4c8:
    je loc_105fb4e0
loc_105fb4ca:
    lea ecx, [esi + 048h]
loc_105fb4cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_105fb4d3:
    call StringCtor
loc_105fb4d8:
    mov dword ptr [esi], OFFSET Vtable_b9aa6c
loc_105fb4de:
    jmp loc_105fb4e2
loc_105fb4e0:
    xor esi, esi
loc_105fb4e2:
    mov ecx, dword ptr [ebp + 8]
loc_105fb4e5:
    lea eax, [esi + 05ch]
loc_105fb4e8:
    push eax
loc_105fb4e9:
    push ecx
loc_105fb4ea:
    mov dword ptr [esi + 058h], edi
loc_105fb4ed:
    call CopyUniqueId
loc_105fb4f2:
    add esp, 8
loc_105fb4f5:
    pop edi
loc_105fb4f6:
    mov eax, esi
loc_105fb4f8:
    pop esi
loc_105fb4f9:
    pop ebp
loc_105fb4fa:
    ret 4
CreateMaintain ENDP
PUBLIC FilterMaintain
FilterMaintain PROC
loc_105fb500:
    push ebp
loc_105fb501:
    mov ebp, esp
loc_105fb503:
    sub esp, 084h
loc_105fb509:
    mov eax, dword ptr [SecurityCookie]
loc_105fb50e:
    xor eax, ebp
loc_105fb510:
    mov dword ptr [ebp - 4], eax
loc_105fb513:
    push esi
loc_105fb514:
    lea ecx, [ebp - 03ch]
loc_105fb517:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_105fb521:
    call StringCtor
loc_105fb526:
    lea ecx, [ebp - 084h]
loc_105fb52c:
    mov dword ptr [ebp - 084h], OFFSET Vtable_b9aa6c
loc_105fb536:
    call GetFilter
loc_105fb53b:
    cmp dword ptr [ebp - 034h], 0
loc_105fb53f:
    mov esi, eax
loc_105fb541:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_105fb54b:
    jl loc_105fb566
loc_105fb54d:
    mov eax, dword ptr [ebp - 03ch]
loc_105fb550:
    test eax, eax
loc_105fb552:
    je loc_105fb564
loc_105fb554:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105fb55a:
    mov ecx, dword ptr [ecx]
loc_105fb55c:
    mov edx, dword ptr [ecx]
loc_105fb55e:
    push eax
loc_105fb55f:
    mov eax, dword ptr [edx + 014h]
loc_105fb562:
    call eax
loc_105fb564:
    mov eax, esi
loc_105fb566:
    mov ecx, dword ptr [ebp - 4]
loc_105fb569:
    xor ecx, ebp
loc_105fb56b:
    pop esi
loc_105fb56c:
    call CheckCookie
loc_105fb571:
    mov esp, ebp
loc_105fb573:
    pop ebp
loc_105fb574:
    ret 
FilterMaintain ENDP
END
