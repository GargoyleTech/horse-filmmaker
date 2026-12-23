.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_ba57bc:DWORD
EXTERN Vtable_ba585c:DWORD
EXTERN Vtable_ba58fc:DWORD
EXTERN Vtable_ba599c:DWORD
EXTERN Vtable_ba5adc:DWORD
EXTERN Vtable_ba5b7c:DWORD
EXTERN Vtable_ba5c1c:DWORD
EXTERN Vtable_ba5cbc:DWORD
EXTERN Vtable_ba5d5c:DWORD
EXTERN Vtable_ba5dfc:DWORD
EXTERN Vtable_ba5e9c:DWORD
EXTERN Vtable_ba5f3c:DWORD
EXTERN Vtable_ba5fdc:DWORD
EXTERN Vtable_ba607c:DWORD
EXTERN Vtable_ba611c:DWORD
.code
PUBLIC CreateMaintainSequentialPath
CreateMaintainSequentialPath PROC
loc_1067e0b0:
    push ebp
loc_1067e0b1:
    mov ebp, esp
loc_1067e0b3:
    push esi
loc_1067e0b4:
    push edi
loc_1067e0b5:
    push 094h
loc_1067e0ba:
    mov edi, ecx
loc_1067e0bc:
    call ParticleAlloc
loc_1067e0c1:
    mov esi, eax
loc_1067e0c3:
    add esp, 4
loc_1067e0c6:
    test esi, esi
loc_1067e0c8:
    je loc_1067e0e0
loc_1067e0ca:
    lea ecx, [esi + 048h]
loc_1067e0cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e0d3:
    call StringCtor
loc_1067e0d8:
    mov dword ptr [esi], OFFSET Vtable_ba57bc
loc_1067e0de:
    jmp loc_1067e0e2
loc_1067e0e0:
    xor esi, esi
loc_1067e0e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067e0e5:
    lea eax, [esi + 05ch]
loc_1067e0e8:
    push eax
loc_1067e0e9:
    push ecx
loc_1067e0ea:
    mov dword ptr [esi + 058h], edi
loc_1067e0ed:
    call CopyUniqueId
loc_1067e0f2:
    add esp, 8
loc_1067e0f5:
    pop edi
loc_1067e0f6:
    mov eax, esi
loc_1067e0f8:
    pop esi
loc_1067e0f9:
    pop ebp
loc_1067e0fa:
    ret 4
CreateMaintainSequentialPath ENDP
PUBLIC CreateLockToSavedSequentialPath
CreateLockToSavedSequentialPath PROC
loc_1067e180:
    push ebp
loc_1067e181:
    mov ebp, esp
loc_1067e183:
    push esi
loc_1067e184:
    push edi
loc_1067e185:
    push 094h
loc_1067e18a:
    mov edi, ecx
loc_1067e18c:
    call ParticleAlloc
loc_1067e191:
    mov esi, eax
loc_1067e193:
    add esp, 4
loc_1067e196:
    test esi, esi
loc_1067e198:
    je loc_1067e1b0
loc_1067e19a:
    lea ecx, [esi + 048h]
loc_1067e19d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e1a3:
    call StringCtor
loc_1067e1a8:
    mov dword ptr [esi], OFFSET Vtable_ba585c
loc_1067e1ae:
    jmp loc_1067e1b2
loc_1067e1b0:
    xor esi, esi
loc_1067e1b2:
    mov ecx, dword ptr [ebp + 8]
loc_1067e1b5:
    lea eax, [esi + 05ch]
loc_1067e1b8:
    push eax
loc_1067e1b9:
    push ecx
loc_1067e1ba:
    mov dword ptr [esi + 058h], edi
loc_1067e1bd:
    call CopyUniqueId
loc_1067e1c2:
    add esp, 8
loc_1067e1c5:
    pop edi
loc_1067e1c6:
    mov eax, esi
loc_1067e1c8:
    pop esi
loc_1067e1c9:
    pop ebp
loc_1067e1ca:
    ret 4
CreateLockToSavedSequentialPath ENDP
PUBLIC CreateRemapDotProductToScalar
CreateRemapDotProductToScalar PROC
loc_1067e250:
    push ebp
loc_1067e251:
    mov ebp, esp
loc_1067e253:
    push esi
loc_1067e254:
    push edi
loc_1067e255:
    push 08ch
loc_1067e25a:
    mov edi, ecx
loc_1067e25c:
    call ParticleAlloc
loc_1067e261:
    mov esi, eax
loc_1067e263:
    add esp, 4
loc_1067e266:
    test esi, esi
loc_1067e268:
    je loc_1067e280
loc_1067e26a:
    lea ecx, [esi + 048h]
loc_1067e26d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e273:
    call StringCtor
loc_1067e278:
    mov dword ptr [esi], OFFSET Vtable_ba58fc
loc_1067e27e:
    jmp loc_1067e282
loc_1067e280:
    xor esi, esi
loc_1067e282:
    mov ecx, dword ptr [ebp + 8]
loc_1067e285:
    lea eax, [esi + 05ch]
loc_1067e288:
    push eax
loc_1067e289:
    push ecx
loc_1067e28a:
    mov dword ptr [esi + 058h], edi
loc_1067e28d:
    call CopyUniqueId
loc_1067e292:
    add esp, 8
loc_1067e295:
    pop edi
loc_1067e296:
    mov eax, esi
loc_1067e298:
    pop esi
loc_1067e299:
    pop ebp
loc_1067e29a:
    ret 4
CreateRemapDotProductToScalar ENDP
PUBLIC CreateRemapCPtoScalar
CreateRemapCPtoScalar PROC
loc_1067e2a0:
    push ebp
loc_1067e2a1:
    mov ebp, esp
loc_1067e2a3:
    push esi
loc_1067e2a4:
    push edi
loc_1067e2a5:
    push 098h
loc_1067e2aa:
    mov edi, ecx
loc_1067e2ac:
    call ParticleAlloc
loc_1067e2b1:
    mov esi, eax
loc_1067e2b3:
    add esp, 4
loc_1067e2b6:
    test esi, esi
loc_1067e2b8:
    je loc_1067e2d0
loc_1067e2ba:
    lea ecx, [esi + 048h]
loc_1067e2bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e2c3:
    call StringCtor
loc_1067e2c8:
    mov dword ptr [esi], OFFSET Vtable_ba599c
loc_1067e2ce:
    jmp loc_1067e2d2
loc_1067e2d0:
    xor esi, esi
loc_1067e2d2:
    mov ecx, dword ptr [ebp + 8]
loc_1067e2d5:
    lea eax, [esi + 05ch]
loc_1067e2d8:
    push eax
loc_1067e2d9:
    push ecx
loc_1067e2da:
    mov dword ptr [esi + 058h], edi
loc_1067e2dd:
    call CopyUniqueId
loc_1067e2e2:
    add esp, 8
loc_1067e2e5:
    pop edi
loc_1067e2e6:
    mov eax, esi
loc_1067e2e8:
    pop esi
loc_1067e2e9:
    pop ebp
loc_1067e2ea:
    ret 4
CreateRemapCPtoScalar ENDP
PUBLIC CreateSetControlPointToImpactPoint
CreateSetControlPointToImpactPoint PROC
loc_1067e3b0:
    push ebp
loc_1067e3b1:
    mov ebp, esp
loc_1067e3b3:
    push esi
loc_1067e3b4:
    push edi
loc_1067e3b5:
    push 0110h
loc_1067e3ba:
    mov edi, ecx
loc_1067e3bc:
    call ParticleAlloc
loc_1067e3c1:
    mov esi, eax
loc_1067e3c3:
    add esp, 4
loc_1067e3c6:
    test esi, esi
loc_1067e3c8:
    je loc_1067e3e0
loc_1067e3ca:
    lea ecx, [esi + 048h]
loc_1067e3cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e3d3:
    call StringCtor
loc_1067e3d8:
    mov dword ptr [esi], OFFSET Vtable_ba5adc
loc_1067e3de:
    jmp loc_1067e3e2
loc_1067e3e0:
    xor esi, esi
loc_1067e3e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067e3e5:
    lea eax, [esi + 05ch]
loc_1067e3e8:
    push eax
loc_1067e3e9:
    push ecx
loc_1067e3ea:
    mov dword ptr [esi + 058h], edi
loc_1067e3ed:
    call CopyUniqueId
loc_1067e3f2:
    add esp, 8
loc_1067e3f5:
    pop edi
loc_1067e3f6:
    mov eax, esi
loc_1067e3f8:
    pop esi
loc_1067e3f9:
    pop ebp
loc_1067e3fa:
    ret 4
CreateSetControlPointToImpactPoint ENDP
PUBLIC CreateReplaceSnapshotFromEcon
CreateReplaceSnapshotFromEcon PROC
loc_1067e480:
    push ebp
loc_1067e481:
    mov ebp, esp
loc_1067e483:
    push esi
loc_1067e484:
    push edi
loc_1067e485:
    push 074h
loc_1067e48a:
    mov edi, ecx
loc_1067e48c:
    call ParticleAlloc
loc_1067e491:
    mov esi, eax
loc_1067e493:
    add esp, 4
loc_1067e496:
    test esi, esi
loc_1067e498:
    je loc_1067e4b0
loc_1067e49a:
    lea ecx, [esi + 048h]
loc_1067e49d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e4a3:
    call StringCtor
loc_1067e4a8:
    mov dword ptr [esi], OFFSET Vtable_ba5b7c
loc_1067e4ae:
    jmp loc_1067e4b2
loc_1067e4b0:
    xor esi, esi
loc_1067e4b2:
    mov ecx, dword ptr [ebp + 8]
loc_1067e4b5:
    lea eax, [esi + 05ch]
loc_1067e4b8:
    push eax
loc_1067e4b9:
    push ecx
loc_1067e4ba:
    mov dword ptr [esi + 058h], edi
loc_1067e4bd:
    call CopyUniqueId
loc_1067e4c2:
    add esp, 8
loc_1067e4c5:
    pop edi
loc_1067e4c6:
    mov eax, esi
loc_1067e4c8:
    pop esi
loc_1067e4c9:
    pop ebp
loc_1067e4ca:
    ret 4
CreateReplaceSnapshotFromEcon ENDP
PUBLIC CreateRemapCPtoVector
CreateRemapCPtoVector PROC
loc_1067e540:
    push ebp
loc_1067e541:
    mov ebp, esp
loc_1067e543:
    push esi
loc_1067e544:
    push edi
loc_1067e545:
    push 0bch
loc_1067e54a:
    mov edi, ecx
loc_1067e54c:
    call ParticleAlloc
loc_1067e551:
    mov esi, eax
loc_1067e553:
    add esp, 4
loc_1067e556:
    test esi, esi
loc_1067e558:
    je loc_1067e570
loc_1067e55a:
    lea ecx, [esi + 048h]
loc_1067e55d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e563:
    call StringCtor
loc_1067e568:
    mov dword ptr [esi], OFFSET Vtable_ba5c1c
loc_1067e56e:
    jmp loc_1067e572
loc_1067e570:
    xor esi, esi
loc_1067e572:
    mov ecx, dword ptr [ebp + 8]
loc_1067e575:
    lea eax, [esi + 05ch]
loc_1067e578:
    push eax
loc_1067e579:
    push ecx
loc_1067e57a:
    mov dword ptr [esi + 058h], edi
loc_1067e57d:
    call CopyUniqueId
loc_1067e582:
    add esp, 8
loc_1067e585:
    pop edi
loc_1067e586:
    mov eax, esi
loc_1067e588:
    pop esi
loc_1067e589:
    pop ebp
loc_1067e58a:
    ret 4
CreateRemapCPtoVector ENDP
PUBLIC CreateRemapVelocityToVector
CreateRemapVelocityToVector PROC
loc_1067e610:
    push ebp
loc_1067e611:
    mov ebp, esp
loc_1067e613:
    push esi
loc_1067e614:
    push edi
loc_1067e615:
    push 078h
loc_1067e61a:
    mov edi, ecx
loc_1067e61c:
    call ParticleAlloc
loc_1067e621:
    mov esi, eax
loc_1067e623:
    add esp, 4
loc_1067e626:
    test esi, esi
loc_1067e628:
    je loc_1067e640
loc_1067e62a:
    lea ecx, [esi + 048h]
loc_1067e62d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e633:
    call StringCtor
loc_1067e638:
    mov dword ptr [esi], OFFSET Vtable_ba5cbc
loc_1067e63e:
    jmp loc_1067e642
loc_1067e640:
    xor esi, esi
loc_1067e642:
    mov ecx, dword ptr [ebp + 8]
loc_1067e645:
    lea eax, [esi + 05ch]
loc_1067e648:
    push eax
loc_1067e649:
    push ecx
loc_1067e64a:
    mov dword ptr [esi + 058h], edi
loc_1067e64d:
    call CopyUniqueId
loc_1067e652:
    add esp, 8
loc_1067e655:
    pop edi
loc_1067e656:
    mov eax, esi
loc_1067e658:
    pop esi
loc_1067e659:
    pop ebp
loc_1067e65a:
    ret 4
CreateRemapVelocityToVector ENDP
PUBLIC CreateRemapCPVelocityToVector
CreateRemapCPVelocityToVector PROC
loc_1067e6d0:
    push ebp
loc_1067e6d1:
    mov ebp, esp
loc_1067e6d3:
    push esi
loc_1067e6d4:
    push edi
loc_1067e6d5:
    push 07ch
loc_1067e6da:
    mov edi, ecx
loc_1067e6dc:
    call ParticleAlloc
loc_1067e6e1:
    mov esi, eax
loc_1067e6e3:
    add esp, 4
loc_1067e6e6:
    test esi, esi
loc_1067e6e8:
    je loc_1067e700
loc_1067e6ea:
    lea ecx, [esi + 048h]
loc_1067e6ed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e6f3:
    call StringCtor
loc_1067e6f8:
    mov dword ptr [esi], OFFSET Vtable_ba5d5c
loc_1067e6fe:
    jmp loc_1067e702
loc_1067e700:
    xor esi, esi
loc_1067e702:
    mov ecx, dword ptr [ebp + 8]
loc_1067e705:
    lea eax, [esi + 05ch]
loc_1067e708:
    push eax
loc_1067e709:
    push ecx
loc_1067e70a:
    mov dword ptr [esi + 058h], edi
loc_1067e70d:
    call CopyUniqueId
loc_1067e712:
    add esp, 8
loc_1067e715:
    pop edi
loc_1067e716:
    mov eax, esi
loc_1067e718:
    pop esi
loc_1067e719:
    pop ebp
loc_1067e71a:
    ret 4
CreateRemapCPVelocityToVector ENDP
PUBLIC CreateSetCPOrientationToDirection
CreateSetCPOrientationToDirection PROC
loc_1067e790:
    push ebp
loc_1067e791:
    mov ebp, esp
loc_1067e793:
    push esi
loc_1067e794:
    push edi
loc_1067e795:
    push 074h
loc_1067e79a:
    mov edi, ecx
loc_1067e79c:
    call ParticleAlloc
loc_1067e7a1:
    mov esi, eax
loc_1067e7a3:
    add esp, 4
loc_1067e7a6:
    test esi, esi
loc_1067e7a8:
    je loc_1067e7c0
loc_1067e7aa:
    lea ecx, [esi + 048h]
loc_1067e7ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e7b3:
    call StringCtor
loc_1067e7b8:
    mov dword ptr [esi], OFFSET Vtable_ba5dfc
loc_1067e7be:
    jmp loc_1067e7c2
loc_1067e7c0:
    xor esi, esi
loc_1067e7c2:
    mov ecx, dword ptr [ebp + 8]
loc_1067e7c5:
    lea eax, [esi + 05ch]
loc_1067e7c8:
    push eax
loc_1067e7c9:
    push ecx
loc_1067e7ca:
    mov dword ptr [esi + 058h], edi
loc_1067e7cd:
    call CopyUniqueId
loc_1067e7d2:
    add esp, 8
loc_1067e7d5:
    pop edi
loc_1067e7d6:
    mov eax, esi
loc_1067e7d8:
    pop esi
loc_1067e7d9:
    pop ebp
loc_1067e7da:
    ret 4
CreateSetCPOrientationToDirection ENDP
PUBLIC CreateRemapDirectionToCPToVector
CreateRemapDirectionToCPToVector PROC
loc_1067e850:
    push ebp
loc_1067e851:
    mov ebp, esp
loc_1067e853:
    push esi
loc_1067e854:
    push edi
loc_1067e855:
    push 08ch
loc_1067e85a:
    mov edi, ecx
loc_1067e85c:
    call ParticleAlloc
loc_1067e861:
    mov esi, eax
loc_1067e863:
    add esp, 4
loc_1067e866:
    test esi, esi
loc_1067e868:
    je loc_1067e880
loc_1067e86a:
    lea ecx, [esi + 048h]
loc_1067e86d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e873:
    call StringCtor
loc_1067e878:
    mov dword ptr [esi], OFFSET Vtable_ba5e9c
loc_1067e87e:
    jmp loc_1067e882
loc_1067e880:
    xor esi, esi
loc_1067e882:
    mov ecx, dword ptr [ebp + 8]
loc_1067e885:
    lea eax, [esi + 05ch]
loc_1067e888:
    push eax
loc_1067e889:
    push ecx
loc_1067e88a:
    mov dword ptr [esi + 058h], edi
loc_1067e88d:
    call CopyUniqueId
loc_1067e892:
    add esp, 8
loc_1067e895:
    pop edi
loc_1067e896:
    mov eax, esi
loc_1067e898:
    pop esi
loc_1067e899:
    pop ebp
loc_1067e89a:
    ret 4
CreateRemapDirectionToCPToVector ENDP
PUBLIC CreateNormalizeVector
CreateNormalizeVector PROC
loc_1067e920:
    push ebp
loc_1067e921:
    mov ebp, esp
loc_1067e923:
    push esi
loc_1067e924:
    push edi
loc_1067e925:
    push 074h
loc_1067e92a:
    mov edi, ecx
loc_1067e92c:
    call ParticleAlloc
loc_1067e931:
    mov esi, eax
loc_1067e933:
    add esp, 4
loc_1067e936:
    test esi, esi
loc_1067e938:
    je loc_1067e950
loc_1067e93a:
    lea ecx, [esi + 048h]
loc_1067e93d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067e943:
    call StringCtor
loc_1067e948:
    mov dword ptr [esi], OFFSET Vtable_ba5f3c
loc_1067e94e:
    jmp loc_1067e952
loc_1067e950:
    xor esi, esi
loc_1067e952:
    mov ecx, dword ptr [ebp + 8]
loc_1067e955:
    lea eax, [esi + 05ch]
loc_1067e958:
    push eax
loc_1067e959:
    push ecx
loc_1067e95a:
    mov dword ptr [esi + 058h], edi
loc_1067e95d:
    call CopyUniqueId
loc_1067e962:
    add esp, 8
loc_1067e965:
    pop edi
loc_1067e966:
    mov eax, esi
loc_1067e968:
    pop esi
loc_1067e969:
    pop ebp
loc_1067e96a:
    ret 4
CreateNormalizeVector ENDP
PUBLIC CreateRemapControlPointDirectionToVector
CreateRemapControlPointDirectionToVector PROC
loc_1067e9e0:
    push ebp
loc_1067e9e1:
    mov ebp, esp
loc_1067e9e3:
    push esi
loc_1067e9e4:
    push edi
loc_1067e9e5:
    push 078h
loc_1067e9ea:
    mov edi, ecx
loc_1067e9ec:
    call ParticleAlloc
loc_1067e9f1:
    mov esi, eax
loc_1067e9f3:
    add esp, 4
loc_1067e9f6:
    test esi, esi
loc_1067e9f8:
    je loc_1067ea10
loc_1067e9fa:
    lea ecx, [esi + 048h]
loc_1067e9fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ea03:
    call StringCtor
loc_1067ea08:
    mov dword ptr [esi], OFFSET Vtable_ba5fdc
loc_1067ea0e:
    jmp loc_1067ea12
loc_1067ea10:
    xor esi, esi
loc_1067ea12:
    mov ecx, dword ptr [ebp + 8]
loc_1067ea15:
    lea eax, [esi + 05ch]
loc_1067ea18:
    push eax
loc_1067ea19:
    push ecx
loc_1067ea1a:
    mov dword ptr [esi + 058h], edi
loc_1067ea1d:
    call CopyUniqueId
loc_1067ea22:
    add esp, 8
loc_1067ea25:
    pop edi
loc_1067ea26:
    mov eax, esi
loc_1067ea28:
    pop esi
loc_1067ea29:
    pop ebp
loc_1067ea2a:
    ret 4
CreateRemapControlPointDirectionToVector ENDP
PUBLIC CreateSetCPOrientationToGroundNormal
CreateSetCPOrientationToGroundNormal PROC
loc_1067eaa0:
    push ebp
loc_1067eaa1:
    mov ebp, esp
loc_1067eaa3:
    push esi
loc_1067eaa4:
    push edi
loc_1067eaa5:
    push 0114h
loc_1067eaaa:
    mov edi, ecx
loc_1067eaac:
    call ParticleAlloc
loc_1067eab1:
    mov esi, eax
loc_1067eab3:
    add esp, 4
loc_1067eab6:
    test esi, esi
loc_1067eab8:
    je loc_1067ead0
loc_1067eaba:
    lea ecx, [esi + 048h]
loc_1067eabd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067eac3:
    call StringCtor
loc_1067eac8:
    mov dword ptr [esi], OFFSET Vtable_ba607c
loc_1067eace:
    jmp loc_1067ead2
loc_1067ead0:
    xor esi, esi
loc_1067ead2:
    mov ecx, dword ptr [ebp + 8]
loc_1067ead5:
    lea eax, [esi + 05ch]
loc_1067ead8:
    push eax
loc_1067ead9:
    push ecx
loc_1067eada:
    mov dword ptr [esi + 058h], edi
loc_1067eadd:
    call CopyUniqueId
loc_1067eae2:
    add esp, 8
loc_1067eae5:
    pop edi
loc_1067eae6:
    mov eax, esi
loc_1067eae8:
    pop esi
loc_1067eae9:
    pop ebp
loc_1067eaea:
    ret 4
CreateSetCPOrientationToGroundNormal ENDP
PUBLIC CreateRemapCPOrientationToRotations
CreateRemapCPOrientationToRotations PROC
loc_1067eb70:
    push ebp
loc_1067eb71:
    mov ebp, esp
loc_1067eb73:
    push esi
loc_1067eb74:
    push edi
loc_1067eb75:
    push 07ch
loc_1067eb7a:
    mov edi, ecx
loc_1067eb7c:
    call ParticleAlloc
loc_1067eb81:
    mov esi, eax
loc_1067eb83:
    add esp, 4
loc_1067eb86:
    test esi, esi
loc_1067eb88:
    je loc_1067eba0
loc_1067eb8a:
    lea ecx, [esi + 048h]
loc_1067eb8d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067eb93:
    call StringCtor
loc_1067eb98:
    mov dword ptr [esi], OFFSET Vtable_ba611c
loc_1067eb9e:
    jmp loc_1067eba2
loc_1067eba0:
    xor esi, esi
loc_1067eba2:
    mov ecx, dword ptr [ebp + 8]
loc_1067eba5:
    lea eax, [esi + 05ch]
loc_1067eba8:
    push eax
loc_1067eba9:
    push ecx
loc_1067ebaa:
    mov dword ptr [esi + 058h], edi
loc_1067ebad:
    call CopyUniqueId
loc_1067ebb2:
    add esp, 8
loc_1067ebb5:
    pop edi
loc_1067ebb6:
    mov eax, esi
loc_1067ebb8:
    pop esi
loc_1067ebb9:
    pop ebp
loc_1067ebba:
    ret 4
CreateRemapCPOrientationToRotations ENDP
END
