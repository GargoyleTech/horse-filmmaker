.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_ba387c:DWORD
EXTERN Vtable_ba391c:DWORD
EXTERN Vtable_ba39bc:DWORD
EXTERN Vtable_ba3a5c:DWORD
EXTERN Vtable_ba3afc:DWORD
EXTERN Vtable_ba3b9c:DWORD
EXTERN Vtable_ba3c3c:DWORD
EXTERN Vtable_ba3cdc:DWORD
EXTERN Vtable_ba3d7c:DWORD
EXTERN Vtable_ba3ebc:DWORD
EXTERN Vtable_ba3ffc:DWORD
EXTERN Vtable_ba409c:DWORD
EXTERN Vtable_ba413c:DWORD
EXTERN Vtable_ba41dc:DWORD
EXTERN Vtable_ba427c:DWORD
EXTERN Vtable_ba431c:DWORD
EXTERN Vtable_ba43bc:DWORD
EXTERN Vtable_ba445c:DWORD
EXTERN Vtable_ba44fc:DWORD
EXTERN Vtable_ba459c:DWORD
EXTERN Vtable_ba463c:DWORD
EXTERN Vtable_ba46dc:DWORD
EXTERN Vtable_ba477c:DWORD
EXTERN Vtable_ba481c:DWORD
EXTERN Vtable_ba48bc:DWORD
EXTERN Vtable_ba495c:DWORD
EXTERN Vtable_ba49fc:DWORD
EXTERN Vtable_ba4a9c:DWORD
EXTERN Vtable_ba4bdc:DWORD
EXTERN Vtable_ba4c7c:DWORD
EXTERN Vtable_ba4d1c:DWORD
EXTERN Vtable_ba4dbc:DWORD
EXTERN Vtable_ba4e5c:DWORD
EXTERN Vtable_ba4efc:DWORD
EXTERN Vtable_ba4f9c:DWORD
EXTERN Vtable_ba503c:DWORD
EXTERN Vtable_ba50dc:DWORD
EXTERN Vtable_ba517c:DWORD
EXTERN Vtable_ba521c:DWORD
EXTERN Vtable_ba52bc:DWORD
EXTERN Vtable_ba535c:DWORD
EXTERN Vtable_ba53fc:DWORD
EXTERN Vtable_ba549c:DWORD
EXTERN Vtable_ba553c:DWORD
EXTERN Vtable_ba55dc:DWORD
EXTERN Vtable_ba567c:DWORD
EXTERN Vtable_ba571c:DWORD
.code
PUBLIC CreateDecay
CreateDecay PROC
loc_1067c040:
    push ebp
loc_1067c041:
    mov ebp, esp
loc_1067c043:
    push esi
loc_1067c044:
    push edi
loc_1067c045:
    push 06ch
loc_1067c04a:
    mov edi, ecx
loc_1067c04c:
    call ParticleAlloc
loc_1067c051:
    mov esi, eax
loc_1067c053:
    add esp, 4
loc_1067c056:
    test esi, esi
loc_1067c058:
    je loc_1067c070
loc_1067c05a:
    lea ecx, [esi + 048h]
loc_1067c05d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c063:
    call StringCtor
loc_1067c068:
    mov dword ptr [esi], OFFSET Vtable_ba387c
loc_1067c06e:
    jmp loc_1067c072
loc_1067c070:
    xor esi, esi
loc_1067c072:
    mov ecx, dword ptr [ebp + 8]
loc_1067c075:
    lea eax, [esi + 05ch]
loc_1067c078:
    push eax
loc_1067c079:
    push ecx
loc_1067c07a:
    mov dword ptr [esi + 058h], edi
loc_1067c07d:
    call CopyUniqueId
loc_1067c082:
    add esp, 8
loc_1067c085:
    pop edi
loc_1067c086:
    mov eax, esi
loc_1067c088:
    pop esi
loc_1067c089:
    pop ebp
loc_1067c08a:
    ret 4
CreateDecay ENDP
PUBLIC CreateEndCapTimedDecay
CreateEndCapTimedDecay PROC
loc_1067c0f0:
    push ebp
loc_1067c0f1:
    mov ebp, esp
loc_1067c0f3:
    push esi
loc_1067c0f4:
    push edi
loc_1067c0f5:
    push 070h
loc_1067c0fa:
    mov edi, ecx
loc_1067c0fc:
    call ParticleAlloc
loc_1067c101:
    mov esi, eax
loc_1067c103:
    add esp, 4
loc_1067c106:
    test esi, esi
loc_1067c108:
    je loc_1067c120
loc_1067c10a:
    lea ecx, [esi + 048h]
loc_1067c10d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c113:
    call StringCtor
loc_1067c118:
    mov dword ptr [esi], OFFSET Vtable_ba391c
loc_1067c11e:
    jmp loc_1067c122
loc_1067c120:
    xor esi, esi
loc_1067c122:
    mov ecx, dword ptr [ebp + 8]
loc_1067c125:
    lea eax, [esi + 05ch]
loc_1067c128:
    push eax
loc_1067c129:
    push ecx
loc_1067c12a:
    mov dword ptr [esi + 058h], edi
loc_1067c12d:
    call CopyUniqueId
loc_1067c132:
    add esp, 8
loc_1067c135:
    pop edi
loc_1067c136:
    mov eax, esi
loc_1067c138:
    pop esi
loc_1067c139:
    pop ebp
loc_1067c13a:
    ret 4
CreateEndCapTimedDecay ENDP
PUBLIC CreateEndCapDecay
CreateEndCapDecay PROC
loc_1067c1a0:
    push ebp
loc_1067c1a1:
    mov ebp, esp
loc_1067c1a3:
    push esi
loc_1067c1a4:
    push edi
loc_1067c1a5:
    push 06ch
loc_1067c1aa:
    mov edi, ecx
loc_1067c1ac:
    call ParticleAlloc
loc_1067c1b1:
    mov esi, eax
loc_1067c1b3:
    add esp, 4
loc_1067c1b6:
    test esi, esi
loc_1067c1b8:
    je loc_1067c1d0
loc_1067c1ba:
    lea ecx, [esi + 048h]
loc_1067c1bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c1c3:
    call StringCtor
loc_1067c1c8:
    mov dword ptr [esi], OFFSET Vtable_ba39bc
loc_1067c1ce:
    jmp loc_1067c1d2
loc_1067c1d0:
    xor esi, esi
loc_1067c1d2:
    mov ecx, dword ptr [ebp + 8]
loc_1067c1d5:
    lea eax, [esi + 05ch]
loc_1067c1d8:
    push eax
loc_1067c1d9:
    push ecx
loc_1067c1da:
    mov dword ptr [esi + 058h], edi
loc_1067c1dd:
    call CopyUniqueId
loc_1067c1e2:
    add esp, 8
loc_1067c1e5:
    pop edi
loc_1067c1e6:
    mov eax, esi
loc_1067c1e8:
    pop esi
loc_1067c1e9:
    pop ebp
loc_1067c1ea:
    ret 4
CreateEndCapDecay ENDP
PUBLIC CreateVelocityDecay
CreateVelocityDecay PROC
loc_1067c250:
    push ebp
loc_1067c251:
    mov ebp, esp
loc_1067c253:
    push esi
loc_1067c254:
    push edi
loc_1067c255:
    push 070h
loc_1067c25a:
    mov edi, ecx
loc_1067c25c:
    call ParticleAlloc
loc_1067c261:
    mov esi, eax
loc_1067c263:
    add esp, 4
loc_1067c266:
    test esi, esi
loc_1067c268:
    je loc_1067c280
loc_1067c26a:
    lea ecx, [esi + 048h]
loc_1067c26d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c273:
    call StringCtor
loc_1067c278:
    mov dword ptr [esi], OFFSET Vtable_ba3a5c
loc_1067c27e:
    jmp loc_1067c282
loc_1067c280:
    xor esi, esi
loc_1067c282:
    mov ecx, dword ptr [ebp + 8]
loc_1067c285:
    lea eax, [esi + 05ch]
loc_1067c288:
    push eax
loc_1067c289:
    push ecx
loc_1067c28a:
    mov dword ptr [esi + 058h], edi
loc_1067c28d:
    call CopyUniqueId
loc_1067c292:
    add esp, 8
loc_1067c295:
    pop edi
loc_1067c296:
    mov eax, esi
loc_1067c298:
    pop esi
loc_1067c299:
    pop ebp
loc_1067c29a:
    ret 4
CreateVelocityDecay ENDP
PUBLIC CreateAlphaDecay
CreateAlphaDecay PROC
loc_1067c300:
    push ebp
loc_1067c301:
    mov ebp, esp
loc_1067c303:
    push esi
loc_1067c304:
    push edi
loc_1067c305:
    push 070h
loc_1067c30a:
    mov edi, ecx
loc_1067c30c:
    call ParticleAlloc
loc_1067c311:
    mov esi, eax
loc_1067c313:
    add esp, 4
loc_1067c316:
    test esi, esi
loc_1067c318:
    je loc_1067c330
loc_1067c31a:
    lea ecx, [esi + 048h]
loc_1067c31d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c323:
    call StringCtor
loc_1067c328:
    mov dword ptr [esi], OFFSET Vtable_ba3afc
loc_1067c32e:
    jmp loc_1067c332
loc_1067c330:
    xor esi, esi
loc_1067c332:
    mov ecx, dword ptr [ebp + 8]
loc_1067c335:
    lea eax, [esi + 05ch]
loc_1067c338:
    push eax
loc_1067c339:
    push ecx
loc_1067c33a:
    mov dword ptr [esi + 058h], edi
loc_1067c33d:
    call CopyUniqueId
loc_1067c342:
    add esp, 8
loc_1067c345:
    pop edi
loc_1067c346:
    mov eax, esi
loc_1067c348:
    pop esi
loc_1067c349:
    pop ebp
loc_1067c34a:
    ret 4
CreateAlphaDecay ENDP
PUBLIC CreateRadiusDecay
CreateRadiusDecay PROC
loc_1067c350:
    push ebp
loc_1067c351:
    mov ebp, esp
loc_1067c353:
    push esi
loc_1067c354:
    push edi
loc_1067c355:
    push 070h
loc_1067c35a:
    mov edi, ecx
loc_1067c35c:
    call ParticleAlloc
loc_1067c361:
    mov esi, eax
loc_1067c363:
    add esp, 4
loc_1067c366:
    test esi, esi
loc_1067c368:
    je loc_1067c380
loc_1067c36a:
    lea ecx, [esi + 048h]
loc_1067c36d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c373:
    call StringCtor
loc_1067c378:
    mov dword ptr [esi], OFFSET Vtable_ba3b9c
loc_1067c37e:
    jmp loc_1067c382
loc_1067c380:
    xor esi, esi
loc_1067c382:
    mov ecx, dword ptr [ebp + 8]
loc_1067c385:
    lea eax, [esi + 05ch]
loc_1067c388:
    push eax
loc_1067c389:
    push ecx
loc_1067c38a:
    mov dword ptr [esi + 058h], edi
loc_1067c38d:
    call CopyUniqueId
loc_1067c392:
    add esp, 8
loc_1067c395:
    pop edi
loc_1067c396:
    mov eax, esi
loc_1067c398:
    pop esi
loc_1067c399:
    pop ebp
loc_1067c39a:
    ret 4
CreateRadiusDecay ENDP
PUBLIC CreateDecayMaintainCount
CreateDecayMaintainCount PROC
loc_1067c3a0:
    push ebp
loc_1067c3a1:
    mov ebp, esp
loc_1067c3a3:
    push esi
loc_1067c3a4:
    push edi
loc_1067c3a5:
    push 07ch
loc_1067c3aa:
    mov edi, ecx
loc_1067c3ac:
    call ParticleAlloc
loc_1067c3b1:
    mov esi, eax
loc_1067c3b3:
    add esp, 4
loc_1067c3b6:
    test esi, esi
loc_1067c3b8:
    je loc_1067c3d0
loc_1067c3ba:
    lea ecx, [esi + 048h]
loc_1067c3bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c3c3:
    call StringCtor
loc_1067c3c8:
    mov dword ptr [esi], OFFSET Vtable_ba3c3c
loc_1067c3ce:
    jmp loc_1067c3d2
loc_1067c3d0:
    xor esi, esi
loc_1067c3d2:
    mov ecx, dword ptr [ebp + 8]
loc_1067c3d5:
    lea eax, [esi + 05ch]
loc_1067c3d8:
    push eax
loc_1067c3d9:
    push ecx
loc_1067c3da:
    mov dword ptr [esi + 058h], edi
loc_1067c3dd:
    call CopyUniqueId
loc_1067c3e2:
    add esp, 8
loc_1067c3e5:
    pop edi
loc_1067c3e6:
    mov eax, esi
loc_1067c3e8:
    pop esi
loc_1067c3e9:
    pop ebp
loc_1067c3ea:
    ret 4
CreateDecayMaintainCount ENDP
PUBLIC CreateCull
CreateCull PROC
loc_1067c450:
    push ebp
loc_1067c451:
    mov ebp, esp
loc_1067c453:
    push esi
loc_1067c454:
    push edi
loc_1067c455:
    push 07ch
loc_1067c45a:
    mov edi, ecx
loc_1067c45c:
    call ParticleAlloc
loc_1067c461:
    mov esi, eax
loc_1067c463:
    add esp, 4
loc_1067c466:
    test esi, esi
loc_1067c468:
    je loc_1067c480
loc_1067c46a:
    lea ecx, [esi + 048h]
loc_1067c46d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c473:
    call StringCtor
loc_1067c478:
    mov dword ptr [esi], OFFSET Vtable_ba3cdc
loc_1067c47e:
    jmp loc_1067c482
loc_1067c480:
    xor esi, esi
loc_1067c482:
    mov ecx, dword ptr [ebp + 8]
loc_1067c485:
    lea eax, [esi + 05ch]
loc_1067c488:
    push eax
loc_1067c489:
    push ecx
loc_1067c48a:
    mov dword ptr [esi + 058h], edi
loc_1067c48d:
    call CopyUniqueId
loc_1067c492:
    add esp, 8
loc_1067c495:
    pop edi
loc_1067c496:
    mov eax, esi
loc_1067c498:
    pop esi
loc_1067c499:
    pop ebp
loc_1067c49a:
    ret 4
CreateCull ENDP
PUBLIC CreateInterpolateRadius
CreateInterpolateRadius PROC
loc_1067c4a0:
    push ebp
loc_1067c4a1:
    mov ebp, esp
loc_1067c4a3:
    push esi
loc_1067c4a4:
    push edi
loc_1067c4a5:
    push 0a0h
loc_1067c4aa:
    mov edi, ecx
loc_1067c4ac:
    call ParticleAlloc
loc_1067c4b1:
    mov esi, eax
loc_1067c4b3:
    add esp, 4
loc_1067c4b6:
    test esi, esi
loc_1067c4b8:
    je loc_1067c4d0
loc_1067c4ba:
    lea ecx, [esi + 048h]
loc_1067c4bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c4c3:
    call StringCtor
loc_1067c4c8:
    mov dword ptr [esi], OFFSET Vtable_ba3d7c
loc_1067c4ce:
    jmp loc_1067c4d2
loc_1067c4d0:
    xor esi, esi
loc_1067c4d2:
    mov ecx, dword ptr [ebp + 8]
loc_1067c4d5:
    lea eax, [esi + 05ch]
loc_1067c4d8:
    push eax
loc_1067c4d9:
    push ecx
loc_1067c4da:
    mov dword ptr [esi + 058h], edi
loc_1067c4dd:
    call CopyUniqueId
loc_1067c4e2:
    add esp, 8
loc_1067c4e5:
    pop edi
loc_1067c4e6:
    mov eax, esi
loc_1067c4e8:
    pop esi
loc_1067c4e9:
    pop ebp
loc_1067c4ea:
    ret 4
CreateInterpolateRadius ENDP
PUBLIC CreatePositionLock
CreatePositionLock PROC
loc_1067c660:
    push ebp
loc_1067c661:
    mov ebp, esp
loc_1067c663:
    push esi
loc_1067c664:
    push edi
loc_1067c665:
    push 0a0h
loc_1067c66a:
    mov edi, ecx
loc_1067c66c:
    call ParticleAlloc
loc_1067c671:
    mov esi, eax
loc_1067c673:
    add esp, 4
loc_1067c676:
    test esi, esi
loc_1067c678:
    je loc_1067c690
loc_1067c67a:
    lea ecx, [esi + 048h]
loc_1067c67d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c683:
    call StringCtor
loc_1067c688:
    mov dword ptr [esi], OFFSET Vtable_ba3ebc
loc_1067c68e:
    jmp loc_1067c692
loc_1067c690:
    xor esi, esi
loc_1067c692:
    mov ecx, dword ptr [ebp + 8]
loc_1067c695:
    lea eax, [esi + 05ch]
loc_1067c698:
    push eax
loc_1067c699:
    push ecx
loc_1067c69a:
    mov dword ptr [esi + 058h], edi
loc_1067c69d:
    call CopyUniqueId
loc_1067c6a2:
    add esp, 8
loc_1067c6a5:
    pop edi
loc_1067c6a6:
    mov eax, esi
loc_1067c6a8:
    pop esi
loc_1067c6a9:
    pop ebp
loc_1067c6aa:
    ret 4
CreatePositionLock ENDP
PUBLIC CreateSetChildControlPoints
CreateSetChildControlPoints PROC
loc_1067c830:
    push ebp
loc_1067c831:
    mov ebp, esp
loc_1067c833:
    push esi
loc_1067c834:
    push edi
loc_1067c835:
    push 080h
loc_1067c83a:
    mov edi, ecx
loc_1067c83c:
    call ParticleAlloc
loc_1067c841:
    mov esi, eax
loc_1067c843:
    add esp, 4
loc_1067c846:
    test esi, esi
loc_1067c848:
    je loc_1067c860
loc_1067c84a:
    lea ecx, [esi + 048h]
loc_1067c84d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c853:
    call StringCtor
loc_1067c858:
    mov dword ptr [esi], OFFSET Vtable_ba3ffc
loc_1067c85e:
    jmp loc_1067c862
loc_1067c860:
    xor esi, esi
loc_1067c862:
    mov ecx, dword ptr [ebp + 8]
loc_1067c865:
    lea eax, [esi + 05ch]
loc_1067c868:
    push eax
loc_1067c869:
    push ecx
loc_1067c86a:
    mov dword ptr [esi + 058h], edi
loc_1067c86d:
    call CopyUniqueId
loc_1067c872:
    add esp, 8
loc_1067c875:
    pop edi
loc_1067c876:
    mov eax, esi
loc_1067c878:
    pop esi
loc_1067c879:
    pop ebp
loc_1067c87a:
    ret 4
CreateSetChildControlPoints ENDP
PUBLIC CreateSetControlPointsToParticle
CreateSetControlPointsToParticle PROC
loc_1067c8e0:
    push ebp
loc_1067c8e1:
    mov ebp, esp
loc_1067c8e3:
    push esi
loc_1067c8e4:
    push edi
loc_1067c8e5:
    push 080h
loc_1067c8ea:
    mov edi, ecx
loc_1067c8ec:
    call ParticleAlloc
loc_1067c8f1:
    mov esi, eax
loc_1067c8f3:
    add esp, 4
loc_1067c8f6:
    test esi, esi
loc_1067c8f8:
    je loc_1067c910
loc_1067c8fa:
    lea ecx, [esi + 048h]
loc_1067c8fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c903:
    call StringCtor
loc_1067c908:
    mov dword ptr [esi], OFFSET Vtable_ba409c
loc_1067c90e:
    jmp loc_1067c912
loc_1067c910:
    xor esi, esi
loc_1067c912:
    mov ecx, dword ptr [ebp + 8]
loc_1067c915:
    lea eax, [esi + 05ch]
loc_1067c918:
    push eax
loc_1067c919:
    push ecx
loc_1067c91a:
    mov dword ptr [esi + 058h], edi
loc_1067c91d:
    call CopyUniqueId
loc_1067c922:
    add esp, 8
loc_1067c925:
    pop edi
loc_1067c926:
    mov eax, esi
loc_1067c928:
    pop esi
loc_1067c929:
    pop ebp
loc_1067c92a:
    ret 4
CreateSetControlPointsToParticle ENDP
PUBLIC CreateSetPerChildControlPoint
CreateSetPerChildControlPoint PROC
loc_1067c930:
    push ebp
loc_1067c931:
    mov ebp, esp
loc_1067c933:
    push esi
loc_1067c934:
    push edi
loc_1067c935:
    push 084h
loc_1067c93a:
    mov edi, ecx
loc_1067c93c:
    call ParticleAlloc
loc_1067c941:
    mov esi, eax
loc_1067c943:
    add esp, 4
loc_1067c946:
    test esi, esi
loc_1067c948:
    je loc_1067c960
loc_1067c94a:
    lea ecx, [esi + 048h]
loc_1067c94d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c953:
    call StringCtor
loc_1067c958:
    mov dword ptr [esi], OFFSET Vtable_ba413c
loc_1067c95e:
    jmp loc_1067c962
loc_1067c960:
    xor esi, esi
loc_1067c962:
    mov ecx, dword ptr [ebp + 8]
loc_1067c965:
    lea eax, [esi + 05ch]
loc_1067c968:
    push eax
loc_1067c969:
    push ecx
loc_1067c96a:
    mov dword ptr [esi + 058h], edi
loc_1067c96d:
    call CopyUniqueId
loc_1067c972:
    add esp, 8
loc_1067c975:
    pop edi
loc_1067c976:
    mov eax, esi
loc_1067c978:
    pop esi
loc_1067c979:
    pop ebp
loc_1067c97a:
    ret 4
CreateSetPerChildControlPoint ENDP
PUBLIC CreateSetParentControlPointsToChildCP
CreateSetParentControlPointsToChildCP PROC
loc_1067c980:
    push ebp
loc_1067c981:
    mov ebp, esp
loc_1067c983:
    push esi
loc_1067c984:
    push edi
loc_1067c985:
    push 080h
loc_1067c98a:
    mov edi, ecx
loc_1067c98c:
    call ParticleAlloc
loc_1067c991:
    mov esi, eax
loc_1067c993:
    add esp, 4
loc_1067c996:
    test esi, esi
loc_1067c998:
    je loc_1067c9b0
loc_1067c99a:
    lea ecx, [esi + 048h]
loc_1067c99d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c9a3:
    call StringCtor
loc_1067c9a8:
    mov dword ptr [esi], OFFSET Vtable_ba41dc
loc_1067c9ae:
    jmp loc_1067c9b2
loc_1067c9b0:
    xor esi, esi
loc_1067c9b2:
    mov ecx, dword ptr [ebp + 8]
loc_1067c9b5:
    lea eax, [esi + 05ch]
loc_1067c9b8:
    push eax
loc_1067c9b9:
    push ecx
loc_1067c9ba:
    mov dword ptr [esi + 058h], edi
loc_1067c9bd:
    call CopyUniqueId
loc_1067c9c2:
    add esp, 8
loc_1067c9c5:
    pop edi
loc_1067c9c6:
    mov eax, esi
loc_1067c9c8:
    pop esi
loc_1067c9c9:
    pop ebp
loc_1067c9ca:
    ret 4
CreateSetParentControlPointsToChildCP ENDP
PUBLIC CreateSetControlPointPositions
CreateSetControlPointPositions PROC
loc_1067c9d0:
    push ebp
loc_1067c9d1:
    mov ebp, esp
loc_1067c9d3:
    push esi
loc_1067c9d4:
    push edi
loc_1067c9d5:
    push 0c4h
loc_1067c9da:
    mov edi, ecx
loc_1067c9dc:
    call ParticleAlloc
loc_1067c9e1:
    mov esi, eax
loc_1067c9e3:
    add esp, 4
loc_1067c9e6:
    test esi, esi
loc_1067c9e8:
    je loc_1067ca00
loc_1067c9ea:
    lea ecx, [esi + 048h]
loc_1067c9ed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c9f3:
    call StringCtor
loc_1067c9f8:
    mov dword ptr [esi], OFFSET Vtable_ba427c
loc_1067c9fe:
    jmp loc_1067ca02
loc_1067ca00:
    xor esi, esi
loc_1067ca02:
    mov ecx, dword ptr [ebp + 8]
loc_1067ca05:
    lea eax, [esi + 05ch]
loc_1067ca08:
    push eax
loc_1067ca09:
    push ecx
loc_1067ca0a:
    mov dword ptr [esi + 058h], edi
loc_1067ca0d:
    call CopyUniqueId
loc_1067ca12:
    add esp, 8
loc_1067ca15:
    pop edi
loc_1067ca16:
    mov eax, esi
loc_1067ca18:
    pop esi
loc_1067ca19:
    pop ebp
loc_1067ca1a:
    ret 4
CreateSetControlPointPositions ENDP
PUBLIC CreateSetSingleControlPointPosition
CreateSetSingleControlPointPosition PROC
loc_1067ca80:
    push ebp
loc_1067ca81:
    mov ebp, esp
loc_1067ca83:
    push esi
loc_1067ca84:
    push edi
loc_1067ca85:
    push 084h
loc_1067ca8a:
    mov edi, ecx
loc_1067ca8c:
    call ParticleAlloc
loc_1067ca91:
    mov esi, eax
loc_1067ca93:
    add esp, 4
loc_1067ca96:
    test esi, esi
loc_1067ca98:
    je loc_1067cab0
loc_1067ca9a:
    lea ecx, [esi + 048h]
loc_1067ca9d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067caa3:
    call StringCtor
loc_1067caa8:
    mov dword ptr [esi], OFFSET Vtable_ba431c
loc_1067caae:
    jmp loc_1067cab2
loc_1067cab0:
    xor esi, esi
loc_1067cab2:
    mov ecx, dword ptr [ebp + 8]
loc_1067cab5:
    lea eax, [esi + 05ch]
loc_1067cab8:
    push eax
loc_1067cab9:
    push ecx
loc_1067caba:
    mov dword ptr [esi + 058h], edi
loc_1067cabd:
    call CopyUniqueId
loc_1067cac2:
    add esp, 8
loc_1067cac5:
    pop edi
loc_1067cac6:
    mov eax, esi
loc_1067cac8:
    pop esi
loc_1067cac9:
    pop ebp
loc_1067caca:
    ret 4
CreateSetSingleControlPointPosition ENDP
PUBLIC CreateSetRandomControlPointPosition
CreateSetRandomControlPointPosition PROC
loc_1067cad0:
    push ebp
loc_1067cad1:
    mov ebp, esp
loc_1067cad3:
    push esi
loc_1067cad4:
    push edi
loc_1067cad5:
    push 094h
loc_1067cada:
    mov edi, ecx
loc_1067cadc:
    call ParticleAlloc
loc_1067cae1:
    mov esi, eax
loc_1067cae3:
    add esp, 4
loc_1067cae6:
    test esi, esi
loc_1067cae8:
    je loc_1067cb00
loc_1067caea:
    lea ecx, [esi + 048h]
loc_1067caed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067caf3:
    call StringCtor
loc_1067caf8:
    mov dword ptr [esi], OFFSET Vtable_ba43bc
loc_1067cafe:
    jmp loc_1067cb02
loc_1067cb00:
    xor esi, esi
loc_1067cb02:
    mov ecx, dword ptr [ebp + 8]
loc_1067cb05:
    lea eax, [esi + 05ch]
loc_1067cb08:
    push eax
loc_1067cb09:
    push ecx
loc_1067cb0a:
    mov dword ptr [esi + 058h], edi
loc_1067cb0d:
    call CopyUniqueId
loc_1067cb12:
    add esp, 8
loc_1067cb15:
    pop edi
loc_1067cb16:
    mov eax, esi
loc_1067cb18:
    pop esi
loc_1067cb19:
    pop ebp
loc_1067cb1a:
    ret 4
CreateSetRandomControlPointPosition ENDP
PUBLIC CreateSetControlPointOrientation
CreateSetControlPointOrientation PROC
loc_1067cb80:
    push ebp
loc_1067cb81:
    mov ebp, esp
loc_1067cb83:
    push esi
loc_1067cb84:
    push edi
loc_1067cb85:
    push 090h
loc_1067cb8a:
    mov edi, ecx
loc_1067cb8c:
    call ParticleAlloc
loc_1067cb91:
    mov esi, eax
loc_1067cb93:
    add esp, 4
loc_1067cb96:
    test esi, esi
loc_1067cb98:
    je loc_1067cbb0
loc_1067cb9a:
    lea ecx, [esi + 048h]
loc_1067cb9d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067cba3:
    call StringCtor
loc_1067cba8:
    mov dword ptr [esi], OFFSET Vtable_ba445c
loc_1067cbae:
    jmp loc_1067cbb2
loc_1067cbb0:
    xor esi, esi
loc_1067cbb2:
    mov ecx, dword ptr [ebp + 8]
loc_1067cbb5:
    lea eax, [esi + 05ch]
loc_1067cbb8:
    push eax
loc_1067cbb9:
    push ecx
loc_1067cbba:
    mov dword ptr [esi + 058h], edi
loc_1067cbbd:
    call CopyUniqueId
loc_1067cbc2:
    add esp, 8
loc_1067cbc5:
    pop edi
loc_1067cbc6:
    mov eax, esi
loc_1067cbc8:
    pop esi
loc_1067cbc9:
    pop ebp
loc_1067cbca:
    ret 4
CreateSetControlPointOrientation ENDP
PUBLIC CreateRemapCPOrientationToYaw
CreateRemapCPOrientationToYaw PROC
loc_1067cc30:
    push ebp
loc_1067cc31:
    mov ebp, esp
loc_1067cc33:
    push esi
loc_1067cc34:
    push edi
loc_1067cc35:
    push 080h
loc_1067cc3a:
    mov edi, ecx
loc_1067cc3c:
    call ParticleAlloc
loc_1067cc41:
    mov esi, eax
loc_1067cc43:
    add esp, 4
loc_1067cc46:
    test esi, esi
loc_1067cc48:
    je loc_1067cc60
loc_1067cc4a:
    lea ecx, [esi + 048h]
loc_1067cc4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067cc53:
    call StringCtor
loc_1067cc58:
    mov dword ptr [esi], OFFSET Vtable_ba44fc
loc_1067cc5e:
    jmp loc_1067cc62
loc_1067cc60:
    xor esi, esi
loc_1067cc62:
    mov ecx, dword ptr [ebp + 8]
loc_1067cc65:
    lea eax, [esi + 05ch]
loc_1067cc68:
    push eax
loc_1067cc69:
    push ecx
loc_1067cc6a:
    mov dword ptr [esi + 058h], edi
loc_1067cc6d:
    call CopyUniqueId
loc_1067cc72:
    add esp, 8
loc_1067cc75:
    pop edi
loc_1067cc76:
    mov eax, esi
loc_1067cc78:
    pop esi
loc_1067cc79:
    pop ebp
loc_1067cc7a:
    ret 4
CreateRemapCPOrientationToYaw ENDP
PUBLIC CreateDampenToCP
CreateDampenToCP PROC
loc_1067cce0:
    push ebp
loc_1067cce1:
    mov ebp, esp
loc_1067cce3:
    push esi
loc_1067cce4:
    push edi
loc_1067cce5:
    push 078h
loc_1067ccea:
    mov edi, ecx
loc_1067ccec:
    call ParticleAlloc
loc_1067ccf1:
    mov esi, eax
loc_1067ccf3:
    add esp, 4
loc_1067ccf6:
    test esi, esi
loc_1067ccf8:
    je loc_1067cd10
loc_1067ccfa:
    lea ecx, [esi + 048h]
loc_1067ccfd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067cd03:
    call StringCtor
loc_1067cd08:
    mov dword ptr [esi], OFFSET Vtable_ba459c
loc_1067cd0e:
    jmp loc_1067cd12
loc_1067cd10:
    xor esi, esi
loc_1067cd12:
    mov ecx, dword ptr [ebp + 8]
loc_1067cd15:
    lea eax, [esi + 05ch]
loc_1067cd18:
    push eax
loc_1067cd19:
    push ecx
loc_1067cd1a:
    mov dword ptr [esi + 058h], edi
loc_1067cd1d:
    call CopyUniqueId
loc_1067cd22:
    add esp, 8
loc_1067cd25:
    pop edi
loc_1067cd26:
    mov eax, esi
loc_1067cd28:
    pop esi
loc_1067cd29:
    pop ebp
loc_1067cd2a:
    ret 4
CreateDampenToCP ENDP
PUBLIC CreateSetToCP
CreateSetToCP PROC
loc_1067cda0:
    push ebp
loc_1067cda1:
    mov ebp, esp
loc_1067cda3:
    push esi
loc_1067cda4:
    push edi
loc_1067cda5:
    push 080h
loc_1067cdaa:
    mov edi, ecx
loc_1067cdac:
    call ParticleAlloc
loc_1067cdb1:
    mov esi, eax
loc_1067cdb3:
    add esp, 4
loc_1067cdb6:
    test esi, esi
loc_1067cdb8:
    je loc_1067cdd0
loc_1067cdba:
    lea ecx, [esi + 048h]
loc_1067cdbd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067cdc3:
    call StringCtor
loc_1067cdc8:
    mov dword ptr [esi], OFFSET Vtable_ba463c
loc_1067cdce:
    jmp loc_1067cdd2
loc_1067cdd0:
    xor esi, esi
loc_1067cdd2:
    mov ecx, dword ptr [ebp + 8]
loc_1067cdd5:
    lea eax, [esi + 05ch]
loc_1067cdd8:
    push eax
loc_1067cdd9:
    push ecx
loc_1067cdda:
    mov dword ptr [esi + 058h], edi
loc_1067cddd:
    call CopyUniqueId
loc_1067cde2:
    add esp, 8
loc_1067cde5:
    pop edi
loc_1067cde6:
    mov eax, esi
loc_1067cde8:
    pop esi
loc_1067cde9:
    pop ebp
loc_1067cdea:
    ret 4
CreateSetToCP ENDP
PUBLIC CreateMovementRigidAttachToCP
CreateMovementRigidAttachToCP PROC
loc_1067ce70:
    push ebp
loc_1067ce71:
    mov ebp, esp
loc_1067ce73:
    push esi
loc_1067ce74:
    push edi
loc_1067ce75:
    push 074h
loc_1067ce7a:
    mov edi, ecx
loc_1067ce7c:
    call ParticleAlloc
loc_1067ce81:
    mov esi, eax
loc_1067ce83:
    add esp, 4
loc_1067ce86:
    test esi, esi
loc_1067ce88:
    je loc_1067cea0
loc_1067ce8a:
    lea ecx, [esi + 048h]
loc_1067ce8d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ce93:
    call StringCtor
loc_1067ce98:
    mov dword ptr [esi], OFFSET Vtable_ba46dc
loc_1067ce9e:
    jmp loc_1067cea2
loc_1067cea0:
    xor esi, esi
loc_1067cea2:
    mov ecx, dword ptr [ebp + 8]
loc_1067cea5:
    lea eax, [esi + 05ch]
loc_1067cea8:
    push eax
loc_1067cea9:
    push ecx
loc_1067ceaa:
    mov dword ptr [esi + 058h], edi
loc_1067cead:
    call CopyUniqueId
loc_1067ceb2:
    add esp, 8
loc_1067ceb5:
    pop edi
loc_1067ceb6:
    mov eax, esi
loc_1067ceb8:
    pop esi
loc_1067ceb9:
    pop ebp
loc_1067ceba:
    ret 4
CreateMovementRigidAttachToCP ENDP
PUBLIC CreateDistanceBetweenCPs
CreateDistanceBetweenCPs PROC
loc_1067cf30:
    push ebp
loc_1067cf31:
    mov ebp, esp
loc_1067cf33:
    push esi
loc_1067cf34:
    push edi
loc_1067cf35:
    push 0118h
loc_1067cf3a:
    mov edi, ecx
loc_1067cf3c:
    call ParticleAlloc
loc_1067cf41:
    mov esi, eax
loc_1067cf43:
    add esp, 4
loc_1067cf46:
    test esi, esi
loc_1067cf48:
    je loc_1067cf60
loc_1067cf4a:
    lea ecx, [esi + 048h]
loc_1067cf4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067cf53:
    call StringCtor
loc_1067cf58:
    mov dword ptr [esi], OFFSET Vtable_ba477c
loc_1067cf5e:
    jmp loc_1067cf62
loc_1067cf60:
    xor esi, esi
loc_1067cf62:
    mov ecx, dword ptr [ebp + 8]
loc_1067cf65:
    lea eax, [esi + 05ch]
loc_1067cf68:
    push eax
loc_1067cf69:
    push ecx
loc_1067cf6a:
    mov dword ptr [esi + 058h], edi
loc_1067cf6d:
    call CopyUniqueId
loc_1067cf72:
    add esp, 8
loc_1067cf75:
    pop edi
loc_1067cf76:
    mov eax, esi
loc_1067cf78:
    pop esi
loc_1067cf79:
    pop ebp
loc_1067cf7a:
    ret 4
CreateDistanceBetweenCPs ENDP
PUBLIC CreateDistanceBetweenCPsToCP
CreateDistanceBetweenCPsToCP PROC
loc_1067cff0:
    push ebp
loc_1067cff1:
    mov ebp, esp
loc_1067cff3:
    push esi
loc_1067cff4:
    push edi
loc_1067cff5:
    push 011ch
loc_1067cffa:
    mov edi, ecx
loc_1067cffc:
    call ParticleAlloc
loc_1067d001:
    mov esi, eax
loc_1067d003:
    add esp, 4
loc_1067d006:
    test esi, esi
loc_1067d008:
    je loc_1067d020
loc_1067d00a:
    lea ecx, [esi + 048h]
loc_1067d00d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d013:
    call StringCtor
loc_1067d018:
    mov dword ptr [esi], OFFSET Vtable_ba481c
loc_1067d01e:
    jmp loc_1067d022
loc_1067d020:
    xor esi, esi
loc_1067d022:
    mov ecx, dword ptr [ebp + 8]
loc_1067d025:
    lea eax, [esi + 05ch]
loc_1067d028:
    push eax
loc_1067d029:
    push ecx
loc_1067d02a:
    mov dword ptr [esi + 058h], edi
loc_1067d02d:
    call CopyUniqueId
loc_1067d032:
    add esp, 8
loc_1067d035:
    pop edi
loc_1067d036:
    mov eax, esi
loc_1067d038:
    pop esi
loc_1067d039:
    pop ebp
loc_1067d03a:
    ret 4
CreateDistanceBetweenCPsToCP ENDP
PUBLIC CreatePercentageBetweenCPs
CreatePercentageBetweenCPs PROC
loc_1067d040:
    push ebp
loc_1067d041:
    mov ebp, esp
loc_1067d043:
    push esi
loc_1067d044:
    push edi
loc_1067d045:
    push 08ch
loc_1067d04a:
    mov edi, ecx
loc_1067d04c:
    call ParticleAlloc
loc_1067d051:
    mov esi, eax
loc_1067d053:
    add esp, 4
loc_1067d056:
    test esi, esi
loc_1067d058:
    je loc_1067d070
loc_1067d05a:
    lea ecx, [esi + 048h]
loc_1067d05d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d063:
    call StringCtor
loc_1067d068:
    mov dword ptr [esi], OFFSET Vtable_ba48bc
loc_1067d06e:
    jmp loc_1067d072
loc_1067d070:
    xor esi, esi
loc_1067d072:
    mov ecx, dword ptr [ebp + 8]
loc_1067d075:
    lea eax, [esi + 05ch]
loc_1067d078:
    push eax
loc_1067d079:
    push ecx
loc_1067d07a:
    mov dword ptr [esi + 058h], edi
loc_1067d07d:
    call CopyUniqueId
loc_1067d082:
    add esp, 8
loc_1067d085:
    pop edi
loc_1067d086:
    mov eax, esi
loc_1067d088:
    pop esi
loc_1067d089:
    pop ebp
loc_1067d08a:
    ret 4
CreatePercentageBetweenCPs ENDP
PUBLIC CreatePercentageBetweenCPsVector
CreatePercentageBetweenCPsVector PROC
loc_1067d090:
    push ebp
loc_1067d091:
    mov ebp, esp
loc_1067d093:
    push esi
loc_1067d094:
    push edi
loc_1067d095:
    push 09ch
loc_1067d09a:
    mov edi, ecx
loc_1067d09c:
    call ParticleAlloc
loc_1067d0a1:
    mov esi, eax
loc_1067d0a3:
    add esp, 4
loc_1067d0a6:
    test esi, esi
loc_1067d0a8:
    je loc_1067d0c0
loc_1067d0aa:
    lea ecx, [esi + 048h]
loc_1067d0ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d0b3:
    call StringCtor
loc_1067d0b8:
    mov dword ptr [esi], OFFSET Vtable_ba495c
loc_1067d0be:
    jmp loc_1067d0c2
loc_1067d0c0:
    xor esi, esi
loc_1067d0c2:
    mov ecx, dword ptr [ebp + 8]
loc_1067d0c5:
    lea eax, [esi + 05ch]
loc_1067d0c8:
    push eax
loc_1067d0c9:
    push ecx
loc_1067d0ca:
    mov dword ptr [esi + 058h], edi
loc_1067d0cd:
    call CopyUniqueId
loc_1067d0d2:
    add esp, 8
loc_1067d0d5:
    pop edi
loc_1067d0d6:
    mov eax, esi
loc_1067d0d8:
    pop esi
loc_1067d0d9:
    pop ebp
loc_1067d0da:
    ret 4
CreatePercentageBetweenCPsVector ENDP
PUBLIC CreateDistanceToCP
CreateDistanceToCP PROC
loc_1067d140:
    push ebp
loc_1067d141:
    mov ebp, esp
loc_1067d143:
    push esi
loc_1067d144:
    push edi
loc_1067d145:
    push 0118h
loc_1067d14a:
    mov edi, ecx
loc_1067d14c:
    call ParticleAlloc
loc_1067d151:
    mov esi, eax
loc_1067d153:
    add esp, 4
loc_1067d156:
    test esi, esi
loc_1067d158:
    je loc_1067d170
loc_1067d15a:
    lea ecx, [esi + 048h]
loc_1067d15d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d163:
    call StringCtor
loc_1067d168:
    mov dword ptr [esi], OFFSET Vtable_ba49fc
loc_1067d16e:
    jmp loc_1067d172
loc_1067d170:
    xor esi, esi
loc_1067d172:
    mov ecx, dword ptr [ebp + 8]
loc_1067d175:
    lea eax, [esi + 05ch]
loc_1067d178:
    push eax
loc_1067d179:
    push ecx
loc_1067d17a:
    mov dword ptr [esi + 058h], edi
loc_1067d17d:
    call CopyUniqueId
loc_1067d182:
    add esp, 8
loc_1067d185:
    pop edi
loc_1067d186:
    mov eax, esi
loc_1067d188:
    pop esi
loc_1067d189:
    pop ebp
loc_1067d18a:
    ret 4
CreateDistanceToCP ENDP
PUBLIC CreateSetControlPointToPlayer
CreateSetControlPointToPlayer PROC
loc_1067d190:
    push ebp
loc_1067d191:
    mov ebp, esp
loc_1067d193:
    push esi
loc_1067d194:
    push edi
loc_1067d195:
    push 080h
loc_1067d19a:
    mov edi, ecx
loc_1067d19c:
    call ParticleAlloc
loc_1067d1a1:
    mov esi, eax
loc_1067d1a3:
    add esp, 4
loc_1067d1a6:
    test esi, esi
loc_1067d1a8:
    je loc_1067d1c0
loc_1067d1aa:
    lea ecx, [esi + 048h]
loc_1067d1ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d1b3:
    call StringCtor
loc_1067d1b8:
    mov dword ptr [esi], OFFSET Vtable_ba4a9c
loc_1067d1be:
    jmp loc_1067d1c2
loc_1067d1c0:
    xor esi, esi
loc_1067d1c2:
    mov ecx, dword ptr [ebp + 8]
loc_1067d1c5:
    lea eax, [esi + 05ch]
loc_1067d1c8:
    push eax
loc_1067d1c9:
    push ecx
loc_1067d1ca:
    mov dword ptr [esi + 058h], edi
loc_1067d1cd:
    call CopyUniqueId
loc_1067d1d2:
    add esp, 8
loc_1067d1d5:
    pop edi
loc_1067d1d6:
    mov eax, esi
loc_1067d1d8:
    pop esi
loc_1067d1d9:
    pop ebp
loc_1067d1da:
    ret 4
CreateSetControlPointToPlayer ENDP
PUBLIC CreateLockToBone
CreateLockToBone PROC
loc_1067d2b0:
    push ebp
loc_1067d2b1:
    mov ebp, esp
loc_1067d2b3:
    push esi
loc_1067d2b4:
    push edi
loc_1067d2b5:
    push 0100h
loc_1067d2ba:
    mov edi, ecx
loc_1067d2bc:
    call ParticleAlloc
loc_1067d2c1:
    mov esi, eax
loc_1067d2c3:
    add esp, 4
loc_1067d2c6:
    test esi, esi
loc_1067d2c8:
    je loc_1067d2e0
loc_1067d2ca:
    lea ecx, [esi + 048h]
loc_1067d2cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d2d3:
    call StringCtor
loc_1067d2d8:
    mov dword ptr [esi], OFFSET Vtable_ba4bdc
loc_1067d2de:
    jmp loc_1067d2e2
loc_1067d2e0:
    xor esi, esi
loc_1067d2e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067d2e5:
    lea eax, [esi + 05ch]
loc_1067d2e8:
    push eax
loc_1067d2e9:
    push ecx
loc_1067d2ea:
    mov dword ptr [esi + 058h], edi
loc_1067d2ed:
    call CopyUniqueId
loc_1067d2f2:
    add esp, 8
loc_1067d2f5:
    pop edi
loc_1067d2f6:
    mov eax, esi
loc_1067d2f8:
    pop esi
loc_1067d2f9:
    pop ebp
loc_1067d2fa:
    ret 4
CreateLockToBone ENDP
PUBLIC CreateCPOffsetToPercentageBetweenCPs
CreateCPOffsetToPercentageBetweenCPs PROC
loc_1067d380:
    push ebp
loc_1067d381:
    mov ebp, esp
loc_1067d383:
    push esi
loc_1067d384:
    push edi
loc_1067d385:
    push 09ch
loc_1067d38a:
    mov edi, ecx
loc_1067d38c:
    call ParticleAlloc
loc_1067d391:
    mov esi, eax
loc_1067d393:
    add esp, 4
loc_1067d396:
    test esi, esi
loc_1067d398:
    je loc_1067d3b0
loc_1067d39a:
    lea ecx, [esi + 048h]
loc_1067d39d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d3a3:
    call StringCtor
loc_1067d3a8:
    mov dword ptr [esi], OFFSET Vtable_ba4c7c
loc_1067d3ae:
    jmp loc_1067d3b2
loc_1067d3b0:
    xor esi, esi
loc_1067d3b2:
    mov ecx, dword ptr [ebp + 8]
loc_1067d3b5:
    lea eax, [esi + 05ch]
loc_1067d3b8:
    push eax
loc_1067d3b9:
    push ecx
loc_1067d3ba:
    mov dword ptr [esi + 058h], edi
loc_1067d3bd:
    call CopyUniqueId
loc_1067d3c2:
    add esp, 8
loc_1067d3c5:
    pop edi
loc_1067d3c6:
    mov eax, esi
loc_1067d3c8:
    pop esi
loc_1067d3c9:
    pop ebp
loc_1067d3ca:
    ret 4
CreateCPOffsetToPercentageBetweenCPs ENDP
PUBLIC CreatePlaneCull
CreatePlaneCull PROC
loc_1067d3d0:
    push ebp
loc_1067d3d1:
    mov ebp, esp
loc_1067d3d3:
    push esi
loc_1067d3d4:
    push edi
loc_1067d3d5:
    push 080h
loc_1067d3da:
    mov edi, ecx
loc_1067d3dc:
    call ParticleAlloc
loc_1067d3e1:
    mov esi, eax
loc_1067d3e3:
    add esp, 4
loc_1067d3e6:
    test esi, esi
loc_1067d3e8:
    je loc_1067d400
loc_1067d3ea:
    lea ecx, [esi + 048h]
loc_1067d3ed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d3f3:
    call StringCtor
loc_1067d3f8:
    mov dword ptr [esi], OFFSET Vtable_ba4d1c
loc_1067d3fe:
    jmp loc_1067d402
loc_1067d400:
    xor esi, esi
loc_1067d402:
    mov ecx, dword ptr [ebp + 8]
loc_1067d405:
    lea eax, [esi + 05ch]
loc_1067d408:
    push eax
loc_1067d409:
    push ecx
loc_1067d40a:
    mov dword ptr [esi + 058h], edi
loc_1067d40d:
    call CopyUniqueId
loc_1067d412:
    add esp, 8
loc_1067d415:
    pop edi
loc_1067d416:
    mov eax, esi
loc_1067d418:
    pop esi
loc_1067d419:
    pop ebp
loc_1067d41a:
    ret 4
CreatePlaneCull ENDP
PUBLIC CreateDistanceCull
CreateDistanceCull PROC
loc_1067d480:
    push ebp
loc_1067d481:
    mov ebp, esp
loc_1067d483:
    push esi
loc_1067d484:
    push edi
loc_1067d485:
    push 084h
loc_1067d48a:
    mov edi, ecx
loc_1067d48c:
    call ParticleAlloc
loc_1067d491:
    mov esi, eax
loc_1067d493:
    add esp, 4
loc_1067d496:
    test esi, esi
loc_1067d498:
    je loc_1067d4b0
loc_1067d49a:
    lea ecx, [esi + 048h]
loc_1067d49d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d4a3:
    call StringCtor
loc_1067d4a8:
    mov dword ptr [esi], OFFSET Vtable_ba4dbc
loc_1067d4ae:
    jmp loc_1067d4b2
loc_1067d4b0:
    xor esi, esi
loc_1067d4b2:
    mov ecx, dword ptr [ebp + 8]
loc_1067d4b5:
    lea eax, [esi + 05ch]
loc_1067d4b8:
    push eax
loc_1067d4b9:
    push ecx
loc_1067d4ba:
    mov dword ptr [esi + 058h], edi
loc_1067d4bd:
    call CopyUniqueId
loc_1067d4c2:
    add esp, 8
loc_1067d4c5:
    pop edi
loc_1067d4c6:
    mov eax, esi
loc_1067d4c8:
    pop esi
loc_1067d4c9:
    pop ebp
loc_1067d4ca:
    ret 4
CreateDistanceCull ENDP
PUBLIC CreateModelCull
CreateModelCull PROC
loc_1067d530:
    push ebp
loc_1067d531:
    mov ebp, esp
loc_1067d533:
    push esi
loc_1067d534:
    push edi
loc_1067d535:
    push 0f4h
loc_1067d53a:
    mov edi, ecx
loc_1067d53c:
    call ParticleAlloc
loc_1067d541:
    mov esi, eax
loc_1067d543:
    add esp, 4
loc_1067d546:
    test esi, esi
loc_1067d548:
    je loc_1067d560
loc_1067d54a:
    lea ecx, [esi + 048h]
loc_1067d54d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d553:
    call StringCtor
loc_1067d558:
    mov dword ptr [esi], OFFSET Vtable_ba4e5c
loc_1067d55e:
    jmp loc_1067d562
loc_1067d560:
    xor esi, esi
loc_1067d562:
    mov ecx, dword ptr [ebp + 8]
loc_1067d565:
    lea eax, [esi + 05ch]
loc_1067d568:
    push eax
loc_1067d569:
    push ecx
loc_1067d56a:
    mov dword ptr [esi + 058h], edi
loc_1067d56d:
    call CopyUniqueId
loc_1067d572:
    add esp, 8
loc_1067d575:
    pop edi
loc_1067d576:
    mov eax, esi
loc_1067d578:
    pop esi
loc_1067d579:
    pop ebp
loc_1067d57a:
    ret 4
CreateModelCull ENDP
PUBLIC CreateSequenceFromModel
CreateSequenceFromModel PROC
loc_1067d5f0:
    push ebp
loc_1067d5f1:
    mov ebp, esp
loc_1067d5f3:
    push esi
loc_1067d5f4:
    push edi
loc_1067d5f5:
    push 088h
loc_1067d5fa:
    mov edi, ecx
loc_1067d5fc:
    call ParticleAlloc
loc_1067d601:
    mov esi, eax
loc_1067d603:
    add esp, 4
loc_1067d606:
    test esi, esi
loc_1067d608:
    je loc_1067d620
loc_1067d60a:
    lea ecx, [esi + 048h]
loc_1067d60d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d613:
    call StringCtor
loc_1067d618:
    mov dword ptr [esi], OFFSET Vtable_ba4efc
loc_1067d61e:
    jmp loc_1067d622
loc_1067d620:
    xor esi, esi
loc_1067d622:
    mov ecx, dword ptr [ebp + 8]
loc_1067d625:
    lea eax, [esi + 05ch]
loc_1067d628:
    push eax
loc_1067d629:
    push ecx
loc_1067d62a:
    mov dword ptr [esi + 058h], edi
loc_1067d62d:
    call CopyUniqueId
loc_1067d632:
    add esp, 8
loc_1067d635:
    pop edi
loc_1067d636:
    mov eax, esi
loc_1067d638:
    pop esi
loc_1067d639:
    pop ebp
loc_1067d63a:
    ret 4
CreateSequenceFromModel ENDP
PUBLIC CreateSetControlPointToCenter
CreateSetControlPointToCenter PROC
loc_1067d6a0:
    push ebp
loc_1067d6a1:
    mov ebp, esp
loc_1067d6a3:
    push esi
loc_1067d6a4:
    push edi
loc_1067d6a5:
    push 07ch
loc_1067d6aa:
    mov edi, ecx
loc_1067d6ac:
    call ParticleAlloc
loc_1067d6b1:
    mov esi, eax
loc_1067d6b3:
    add esp, 4
loc_1067d6b6:
    test esi, esi
loc_1067d6b8:
    je loc_1067d6d0
loc_1067d6ba:
    lea ecx, [esi + 048h]
loc_1067d6bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d6c3:
    call StringCtor
loc_1067d6c8:
    mov dword ptr [esi], OFFSET Vtable_ba4f9c
loc_1067d6ce:
    jmp loc_1067d6d2
loc_1067d6d0:
    xor esi, esi
loc_1067d6d2:
    mov ecx, dword ptr [ebp + 8]
loc_1067d6d5:
    lea eax, [esi + 05ch]
loc_1067d6d8:
    push eax
loc_1067d6d9:
    push ecx
loc_1067d6da:
    mov dword ptr [esi + 058h], edi
loc_1067d6dd:
    call CopyUniqueId
loc_1067d6e2:
    add esp, 8
loc_1067d6e5:
    pop edi
loc_1067d6e6:
    mov eax, esi
loc_1067d6e8:
    pop esi
loc_1067d6e9:
    pop ebp
loc_1067d6ea:
    ret 4
CreateSetControlPointToCenter ENDP
PUBLIC CreateVelocityMatchingForce
CreateVelocityMatchingForce PROC
loc_1067d750:
    push ebp
loc_1067d751:
    mov ebp, esp
loc_1067d753:
    push esi
loc_1067d754:
    push edi
loc_1067d755:
    push 078h
loc_1067d75a:
    mov edi, ecx
loc_1067d75c:
    call ParticleAlloc
loc_1067d761:
    mov esi, eax
loc_1067d763:
    add esp, 4
loc_1067d766:
    test esi, esi
loc_1067d768:
    je loc_1067d780
loc_1067d76a:
    lea ecx, [esi + 048h]
loc_1067d76d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d773:
    call StringCtor
loc_1067d778:
    mov dword ptr [esi], OFFSET Vtable_ba503c
loc_1067d77e:
    jmp loc_1067d782
loc_1067d780:
    xor esi, esi
loc_1067d782:
    mov ecx, dword ptr [ebp + 8]
loc_1067d785:
    lea eax, [esi + 05ch]
loc_1067d788:
    push eax
loc_1067d789:
    push ecx
loc_1067d78a:
    mov dword ptr [esi + 058h], edi
loc_1067d78d:
    call CopyUniqueId
loc_1067d792:
    add esp, 8
loc_1067d795:
    pop edi
loc_1067d796:
    mov eax, esi
loc_1067d798:
    pop esi
loc_1067d799:
    pop ebp
loc_1067d79a:
    ret 4
CreateVelocityMatchingForce ENDP
PUBLIC CreateMovementMaintainOffset
CreateMovementMaintainOffset PROC
loc_1067d810:
    push ebp
loc_1067d811:
    mov ebp, esp
loc_1067d813:
    push esi
loc_1067d814:
    push edi
loc_1067d815:
    push 080h
loc_1067d81a:
    mov edi, ecx
loc_1067d81c:
    call ParticleAlloc
loc_1067d821:
    mov esi, eax
loc_1067d823:
    add esp, 4
loc_1067d826:
    test esi, esi
loc_1067d828:
    je loc_1067d840
loc_1067d82a:
    lea ecx, [esi + 048h]
loc_1067d82d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d833:
    call StringCtor
loc_1067d838:
    mov dword ptr [esi], OFFSET Vtable_ba50dc
loc_1067d83e:
    jmp loc_1067d842
loc_1067d840:
    xor esi, esi
loc_1067d842:
    mov ecx, dword ptr [ebp + 8]
loc_1067d845:
    lea eax, [esi + 05ch]
loc_1067d848:
    push eax
loc_1067d849:
    push ecx
loc_1067d84a:
    mov dword ptr [esi + 058h], edi
loc_1067d84d:
    call CopyUniqueId
loc_1067d852:
    add esp, 8
loc_1067d855:
    pop edi
loc_1067d856:
    mov eax, esi
loc_1067d858:
    pop esi
loc_1067d859:
    pop ebp
loc_1067d85a:
    ret 4
CreateMovementMaintainOffset ENDP
PUBLIC CreateMovementPlaceOnGround
CreateMovementPlaceOnGround PROC
loc_1067d8e0:
    push ebp
loc_1067d8e1:
    mov ebp, esp
loc_1067d8e3:
    push esi
loc_1067d8e4:
    push edi
loc_1067d8e5:
    push 011ch
loc_1067d8ea:
    mov edi, ecx
loc_1067d8ec:
    call ParticleAlloc
loc_1067d8f1:
    mov esi, eax
loc_1067d8f3:
    add esp, 4
loc_1067d8f6:
    test esi, esi
loc_1067d8f8:
    je loc_1067d910
loc_1067d8fa:
    lea ecx, [esi + 048h]
loc_1067d8fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d903:
    call StringCtor
loc_1067d908:
    mov dword ptr [esi], OFFSET Vtable_ba517c
loc_1067d90e:
    jmp loc_1067d912
loc_1067d910:
    xor esi, esi
loc_1067d912:
    mov ecx, dword ptr [ebp + 8]
loc_1067d915:
    lea eax, [esi + 05ch]
loc_1067d918:
    push eax
loc_1067d919:
    push ecx
loc_1067d91a:
    mov dword ptr [esi + 058h], edi
loc_1067d91d:
    call CopyUniqueId
loc_1067d922:
    add esp, 8
loc_1067d925:
    pop edi
loc_1067d926:
    mov eax, esi
loc_1067d928:
    pop esi
loc_1067d929:
    pop ebp
loc_1067d92a:
    ret 4
CreateMovementPlaceOnGround ENDP
PUBLIC CreateOrientTo2dDirection
CreateOrientTo2dDirection PROC
loc_1067d9b0:
    push ebp
loc_1067d9b1:
    mov ebp, esp
loc_1067d9b3:
    push esi
loc_1067d9b4:
    push edi
loc_1067d9b5:
    push 078h
loc_1067d9ba:
    mov edi, ecx
loc_1067d9bc:
    call ParticleAlloc
loc_1067d9c1:
    mov esi, eax
loc_1067d9c3:
    add esp, 4
loc_1067d9c6:
    test esi, esi
loc_1067d9c8:
    je loc_1067d9e0
loc_1067d9ca:
    lea ecx, [esi + 048h]
loc_1067d9cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067d9d3:
    call StringCtor
loc_1067d9d8:
    mov dword ptr [esi], OFFSET Vtable_ba521c
loc_1067d9de:
    jmp loc_1067d9e2
loc_1067d9e0:
    xor esi, esi
loc_1067d9e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067d9e5:
    lea eax, [esi + 05ch]
loc_1067d9e8:
    push eax
loc_1067d9e9:
    push ecx
loc_1067d9ea:
    mov dword ptr [esi + 058h], edi
loc_1067d9ed:
    call CopyUniqueId
loc_1067d9f2:
    add esp, 8
loc_1067d9f5:
    pop edi
loc_1067d9f6:
    mov eax, esi
loc_1067d9f8:
    pop esi
loc_1067d9f9:
    pop ebp
loc_1067d9fa:
    ret 4
CreateOrientTo2dDirection ENDP
PUBLIC CreateRestartAfterDuration
CreateRestartAfterDuration PROC
loc_1067da70:
    push ebp
loc_1067da71:
    mov ebp, esp
loc_1067da73:
    push esi
loc_1067da74:
    push edi
loc_1067da75:
    push 084h
loc_1067da7a:
    mov edi, ecx
loc_1067da7c:
    call ParticleAlloc
loc_1067da81:
    mov esi, eax
loc_1067da83:
    add esp, 4
loc_1067da86:
    test esi, esi
loc_1067da88:
    je loc_1067daa0
loc_1067da8a:
    lea ecx, [esi + 048h]
loc_1067da8d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067da93:
    call StringCtor
loc_1067da98:
    mov dword ptr [esi], OFFSET Vtable_ba52bc
loc_1067da9e:
    jmp loc_1067daa2
loc_1067daa0:
    xor esi, esi
loc_1067daa2:
    mov ecx, dword ptr [ebp + 8]
loc_1067daa5:
    lea eax, [esi + 05ch]
loc_1067daa8:
    push eax
loc_1067daa9:
    push ecx
loc_1067daaa:
    mov dword ptr [esi + 058h], edi
loc_1067daad:
    call CopyUniqueId
loc_1067dab2:
    add esp, 8
loc_1067dab5:
    pop edi
loc_1067dab6:
    mov eax, esi
loc_1067dab8:
    pop esi
loc_1067dab9:
    pop ebp
loc_1067daba:
    ret 4
CreateRestartAfterDuration ENDP
PUBLIC CreateStopAfterCPDuration
CreateStopAfterCPDuration PROC
loc_1067db40:
    push ebp
loc_1067db41:
    mov ebp, esp
loc_1067db43:
    push esi
loc_1067db44:
    push edi
loc_1067db45:
    push 07ch
loc_1067db4a:
    mov edi, ecx
loc_1067db4c:
    call ParticleAlloc
loc_1067db51:
    mov esi, eax
loc_1067db53:
    add esp, 4
loc_1067db56:
    test esi, esi
loc_1067db58:
    je loc_1067db70
loc_1067db5a:
    lea ecx, [esi + 048h]
loc_1067db5d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067db63:
    call StringCtor
loc_1067db68:
    mov dword ptr [esi], OFFSET Vtable_ba535c
loc_1067db6e:
    jmp loc_1067db72
loc_1067db70:
    xor esi, esi
loc_1067db72:
    mov ecx, dword ptr [ebp + 8]
loc_1067db75:
    lea eax, [esi + 05ch]
loc_1067db78:
    push eax
loc_1067db79:
    push ecx
loc_1067db7a:
    mov dword ptr [esi + 058h], edi
loc_1067db7d:
    call CopyUniqueId
loc_1067db82:
    add esp, 8
loc_1067db85:
    pop edi
loc_1067db86:
    mov eax, esi
loc_1067db88:
    pop esi
loc_1067db89:
    pop ebp
loc_1067db8a:
    ret 4
CreateStopAfterCPDuration ENDP
PUBLIC CreateOrient2DRelToCP
CreateOrient2DRelToCP PROC
loc_1067dc00:
    push ebp
loc_1067dc01:
    mov ebp, esp
loc_1067dc03:
    push esi
loc_1067dc04:
    push edi
loc_1067dc05:
    push 07ch
loc_1067dc0a:
    mov edi, ecx
loc_1067dc0c:
    call ParticleAlloc
loc_1067dc11:
    mov esi, eax
loc_1067dc13:
    add esp, 4
loc_1067dc16:
    test esi, esi
loc_1067dc18:
    je loc_1067dc30
loc_1067dc1a:
    lea ecx, [esi + 048h]
loc_1067dc1d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067dc23:
    call StringCtor
loc_1067dc28:
    mov dword ptr [esi], OFFSET Vtable_ba53fc
loc_1067dc2e:
    jmp loc_1067dc32
loc_1067dc30:
    xor esi, esi
loc_1067dc32:
    mov ecx, dword ptr [ebp + 8]
loc_1067dc35:
    lea eax, [esi + 05ch]
loc_1067dc38:
    push eax
loc_1067dc39:
    push ecx
loc_1067dc3a:
    mov dword ptr [esi + 058h], edi
loc_1067dc3d:
    call CopyUniqueId
loc_1067dc42:
    add esp, 8
loc_1067dc45:
    pop edi
loc_1067dc46:
    mov eax, esi
loc_1067dc48:
    pop esi
loc_1067dc49:
    pop ebp
loc_1067dc4a:
    ret 4
CreateOrient2DRelToCP ENDP
PUBLIC CreateSetControlPointRotation
CreateSetControlPointRotation PROC
loc_1067dcc0:
    push ebp
loc_1067dcc1:
    mov ebp, esp
loc_1067dcc3:
    push esi
loc_1067dcc4:
    push edi
loc_1067dcc5:
    push 084h
loc_1067dcca:
    mov edi, ecx
loc_1067dccc:
    call ParticleAlloc
loc_1067dcd1:
    mov esi, eax
loc_1067dcd3:
    add esp, 4
loc_1067dcd6:
    test esi, esi
loc_1067dcd8:
    je loc_1067dcf0
loc_1067dcda:
    lea ecx, [esi + 048h]
loc_1067dcdd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067dce3:
    call StringCtor
loc_1067dce8:
    mov dword ptr [esi], OFFSET Vtable_ba549c
loc_1067dcee:
    jmp loc_1067dcf2
loc_1067dcf0:
    xor esi, esi
loc_1067dcf2:
    mov ecx, dword ptr [ebp + 8]
loc_1067dcf5:
    lea eax, [esi + 05ch]
loc_1067dcf8:
    push eax
loc_1067dcf9:
    push ecx
loc_1067dcfa:
    mov dword ptr [esi + 058h], edi
loc_1067dcfd:
    call CopyUniqueId
loc_1067dd02:
    add esp, 8
loc_1067dd05:
    pop edi
loc_1067dd06:
    mov eax, esi
loc_1067dd08:
    pop esi
loc_1067dd09:
    pop ebp
loc_1067dd0a:
    ret 4
CreateSetControlPointRotation ENDP
PUBLIC CreateMovementRotateParticleAroundAxis
CreateMovementRotateParticleAroundAxis PROC
loc_1067dd90:
    push ebp
loc_1067dd91:
    mov ebp, esp
loc_1067dd93:
    push esi
loc_1067dd94:
    push edi
loc_1067dd95:
    push 084h
loc_1067dd9a:
    mov edi, ecx
loc_1067dd9c:
    call ParticleAlloc
loc_1067dda1:
    mov esi, eax
loc_1067dda3:
    add esp, 4
loc_1067dda6:
    test esi, esi
loc_1067dda8:
    je loc_1067ddc0
loc_1067ddaa:
    lea ecx, [esi + 048h]
loc_1067ddad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ddb3:
    call StringCtor
loc_1067ddb8:
    mov dword ptr [esi], OFFSET Vtable_ba553c
loc_1067ddbe:
    jmp loc_1067ddc2
loc_1067ddc0:
    xor esi, esi
loc_1067ddc2:
    mov ecx, dword ptr [ebp + 8]
loc_1067ddc5:
    lea eax, [esi + 05ch]
loc_1067ddc8:
    push eax
loc_1067ddc9:
    push ecx
loc_1067ddca:
    mov dword ptr [esi + 058h], edi
loc_1067ddcd:
    call CopyUniqueId
loc_1067ddd2:
    add esp, 8
loc_1067ddd5:
    pop edi
loc_1067ddd6:
    mov eax, esi
loc_1067ddd8:
    pop esi
loc_1067ddd9:
    pop ebp
loc_1067ddda:
    ret 4
CreateMovementRotateParticleAroundAxis ENDP
PUBLIC CreateRotateVector
CreateRotateVector PROC
loc_1067de60:
    push ebp
loc_1067de61:
    mov ebp, esp
loc_1067de63:
    push esi
loc_1067de64:
    push edi
loc_1067de65:
    push 094h
loc_1067de6a:
    mov edi, ecx
loc_1067de6c:
    call ParticleAlloc
loc_1067de71:
    mov esi, eax
loc_1067de73:
    add esp, 4
loc_1067de76:
    test esi, esi
loc_1067de78:
    je loc_1067de90
loc_1067de7a:
    lea ecx, [esi + 048h]
loc_1067de7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067de83:
    call StringCtor
loc_1067de88:
    mov dword ptr [esi], OFFSET Vtable_ba55dc
loc_1067de8e:
    jmp loc_1067de92
loc_1067de90:
    xor esi, esi
loc_1067de92:
    mov ecx, dword ptr [ebp + 8]
loc_1067de95:
    lea eax, [esi + 05ch]
loc_1067de98:
    push eax
loc_1067de99:
    push ecx
loc_1067de9a:
    mov dword ptr [esi + 058h], edi
loc_1067de9d:
    call CopyUniqueId
loc_1067dea2:
    add esp, 8
loc_1067dea5:
    pop edi
loc_1067dea6:
    mov eax, esi
loc_1067dea8:
    pop esi
loc_1067dea9:
    pop ebp
loc_1067deaa:
    ret 4
CreateRotateVector ENDP
PUBLIC CreateMaxVelocity
CreateMaxVelocity PROC
loc_1067df30:
    push ebp
loc_1067df31:
    mov ebp, esp
loc_1067df33:
    push esi
loc_1067df34:
    push edi
loc_1067df35:
    push 078h
loc_1067df3a:
    mov edi, ecx
loc_1067df3c:
    call ParticleAlloc
loc_1067df41:
    mov esi, eax
loc_1067df43:
    add esp, 4
loc_1067df46:
    test esi, esi
loc_1067df48:
    je loc_1067df60
loc_1067df4a:
    lea ecx, [esi + 048h]
loc_1067df4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067df53:
    call StringCtor
loc_1067df58:
    mov dword ptr [esi], OFFSET Vtable_ba567c
loc_1067df5e:
    jmp loc_1067df62
loc_1067df60:
    xor esi, esi
loc_1067df62:
    mov ecx, dword ptr [ebp + 8]
loc_1067df65:
    lea eax, [esi + 05ch]
loc_1067df68:
    push eax
loc_1067df69:
    push ecx
loc_1067df6a:
    mov dword ptr [esi + 058h], edi
loc_1067df6d:
    call CopyUniqueId
loc_1067df72:
    add esp, 8
loc_1067df75:
    pop edi
loc_1067df76:
    mov eax, esi
loc_1067df78:
    pop esi
loc_1067df79:
    pop ebp
loc_1067df7a:
    ret 4
CreateMaxVelocity ENDP
PUBLIC CreateLagCompensation
CreateLagCompensation PROC
loc_1067dff0:
    push ebp
loc_1067dff1:
    mov ebp, esp
loc_1067dff3:
    push esi
loc_1067dff4:
    push edi
loc_1067dff5:
    push 07ch
loc_1067dffa:
    mov edi, ecx
loc_1067dffc:
    call ParticleAlloc
loc_1067e001:
    mov esi, eax
loc_1067e003:
    add esp, 4
loc_1067e006:
    test esi, esi
loc_1067e008:
    je loc_1067e020
loc_1067e00a:
    lea ecx, [esi + 048h]
loc_1067e00d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e013:
    call StringCtor
loc_1067e018:
    mov dword ptr [esi], OFFSET Vtable_ba571c
loc_1067e01e:
    jmp loc_1067e022
loc_1067e020:
    xor esi, esi
loc_1067e022:
    mov ecx, dword ptr [ebp + 8]
loc_1067e025:
    lea eax, [esi + 05ch]
loc_1067e028:
    push eax
loc_1067e029:
    push ecx
loc_1067e02a:
    mov dword ptr [esi + 058h], edi
loc_1067e02d:
    call CopyUniqueId
loc_1067e032:
    add esp, 8
loc_1067e035:
    pop edi
loc_1067e036:
    mov eax, esi
loc_1067e038:
    pop esi
loc_1067e039:
    pop ebp
loc_1067e03a:
    ret 4
CreateLagCompensation ENDP
END
