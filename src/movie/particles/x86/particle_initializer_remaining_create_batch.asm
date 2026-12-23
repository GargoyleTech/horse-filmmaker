.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9e42c:DWORD
EXTERN Vtable_b9e4cc:DWORD
EXTERN Vtable_b9e56c:DWORD
EXTERN Vtable_b9e60c:DWORD
EXTERN Vtable_b9e6ac:DWORD
EXTERN Vtable_b9e74c:DWORD
EXTERN Vtable_b9e7ec:DWORD
EXTERN Vtable_b9e92c:DWORD
EXTERN Vtable_b9e9cc:DWORD
EXTERN Vtable_b9ea6c:DWORD
EXTERN Vtable_b9ebac:DWORD
EXTERN Vtable_b9ec4c:DWORD
EXTERN Vtable_b9ecec:DWORD
EXTERN Vtable_b9ed8c:DWORD
EXTERN Vtable_b9ee2c:DWORD
EXTERN Vtable_b9eecc:DWORD
EXTERN Vtable_b9ef6c:DWORD
EXTERN Vtable_b9f0ac:DWORD
EXTERN Vtable_b9f14c:DWORD
EXTERN Vtable_b9f1ec:DWORD
EXTERN Vtable_b9f28c:DWORD
EXTERN Vtable_b9f32c:DWORD
EXTERN Vtable_b9f46c:DWORD
EXTERN Vtable_b9f50c:DWORD
EXTERN Vtable_b9f5ac:DWORD
EXTERN Vtable_b9f64c:DWORD
EXTERN Vtable_b9f6ec:DWORD
.code
PUBLIC CreateVelocityFromCP
CreateVelocityFromCP PROC
loc_10631540:
    push ebp
loc_10631541:
    mov ebp, esp
loc_10631543:
    push esi
loc_10631544:
    push edi
loc_10631545:
    push 084h
loc_1063154a:
    mov edi, ecx
loc_1063154c:
    call ParticleAlloc
loc_10631551:
    mov esi, eax
loc_10631553:
    add esp, 4
loc_10631556:
    test esi, esi
loc_10631558:
    je loc_10631570
loc_1063155a:
    lea ecx, [esi + 048h]
loc_1063155d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631563:
    call StringCtor
loc_10631568:
    mov dword ptr [esi], OFFSET Vtable_b9e42c
loc_1063156e:
    jmp loc_10631572
loc_10631570:
    xor esi, esi
loc_10631572:
    mov ecx, dword ptr [ebp + 8]
loc_10631575:
    lea eax, [esi + 05ch]
loc_10631578:
    push eax
loc_10631579:
    push ecx
loc_1063157a:
    mov dword ptr [esi + 058h], edi
loc_1063157d:
    call CopyUniqueId
loc_10631582:
    add esp, 8
loc_10631585:
    pop edi
loc_10631586:
    mov eax, esi
loc_10631588:
    pop esi
loc_10631589:
    pop ebp
loc_1063158a:
    ret 4
CreateVelocityFromCP ENDP
PUBLIC CreateAgeNoise
CreateAgeNoise PROC
loc_10631610:
    push ebp
loc_10631611:
    mov ebp, esp
loc_10631613:
    push esi
loc_10631614:
    push edi
loc_10631615:
    push 094h
loc_1063161a:
    mov edi, ecx
loc_1063161c:
    call ParticleAlloc
loc_10631621:
    mov esi, eax
loc_10631623:
    add esp, 4
loc_10631626:
    test esi, esi
loc_10631628:
    je loc_10631640
loc_1063162a:
    lea ecx, [esi + 048h]
loc_1063162d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631633:
    call StringCtor
loc_10631638:
    mov dword ptr [esi], OFFSET Vtable_b9e4cc
loc_1063163e:
    jmp loc_10631642
loc_10631640:
    xor esi, esi
loc_10631642:
    mov ecx, dword ptr [ebp + 8]
loc_10631645:
    lea eax, [esi + 05ch]
loc_10631648:
    push eax
loc_10631649:
    push ecx
loc_1063164a:
    mov dword ptr [esi + 058h], edi
loc_1063164d:
    call CopyUniqueId
loc_10631652:
    add esp, 8
loc_10631655:
    pop edi
loc_10631656:
    mov eax, esi
loc_10631658:
    pop esi
loc_10631659:
    pop ebp
loc_1063165a:
    ret 4
CreateAgeNoise ENDP
PUBLIC CreateSequenceLifeTime
CreateSequenceLifeTime PROC
loc_106316e0:
    push ebp
loc_106316e1:
    mov ebp, esp
loc_106316e3:
    push esi
loc_106316e4:
    push edi
loc_106316e5:
    push 074h
loc_106316ea:
    mov edi, ecx
loc_106316ec:
    call ParticleAlloc
loc_106316f1:
    mov esi, eax
loc_106316f3:
    add esp, 4
loc_106316f6:
    test esi, esi
loc_106316f8:
    je loc_10631710
loc_106316fa:
    lea ecx, [esi + 048h]
loc_106316fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631703:
    call StringCtor
loc_10631708:
    mov dword ptr [esi], OFFSET Vtable_b9e56c
loc_1063170e:
    jmp loc_10631712
loc_10631710:
    xor esi, esi
loc_10631712:
    mov ecx, dword ptr [ebp + 8]
loc_10631715:
    lea eax, [esi + 05ch]
loc_10631718:
    push eax
loc_10631719:
    push ecx
loc_1063171a:
    mov dword ptr [esi + 058h], edi
loc_1063171d:
    call CopyUniqueId
loc_10631722:
    add esp, 8
loc_10631725:
    pop edi
loc_10631726:
    mov eax, esi
loc_10631728:
    pop esi
loc_10631729:
    pop ebp
loc_1063172a:
    ret 4
CreateSequenceLifeTime ENDP
PUBLIC CreateCreateInHierarchy
CreateCreateInHierarchy PROC
loc_106317a0:
    push ebp
loc_106317a1:
    mov ebp, esp
loc_106317a3:
    push esi
loc_106317a4:
    push edi
loc_106317a5:
    push 0ach
loc_106317aa:
    mov edi, ecx
loc_106317ac:
    call ParticleAlloc
loc_106317b1:
    mov esi, eax
loc_106317b3:
    add esp, 4
loc_106317b6:
    test esi, esi
loc_106317b8:
    je loc_106317d0
loc_106317ba:
    lea ecx, [esi + 048h]
loc_106317bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106317c3:
    call StringCtor
loc_106317c8:
    mov dword ptr [esi], OFFSET Vtable_b9e60c
loc_106317ce:
    jmp loc_106317d2
loc_106317d0:
    xor esi, esi
loc_106317d2:
    mov ecx, dword ptr [ebp + 8]
loc_106317d5:
    lea eax, [esi + 05ch]
loc_106317d8:
    push eax
loc_106317d9:
    push ecx
loc_106317da:
    mov dword ptr [esi + 058h], edi
loc_106317dd:
    call CopyUniqueId
loc_106317e2:
    add esp, 8
loc_106317e5:
    pop edi
loc_106317e6:
    mov eax, esi
loc_106317e8:
    pop esi
loc_106317e9:
    pop ebp
loc_106317ea:
    ret 4
CreateCreateInHierarchy ENDP
PUBLIC CreateRemapScalarToVector
CreateRemapScalarToVector PROC
loc_10631870:
    push ebp
loc_10631871:
    mov ebp, esp
loc_10631873:
    push esi
loc_10631874:
    push edi
loc_10631875:
    push 0ach
loc_1063187a:
    mov edi, ecx
loc_1063187c:
    call ParticleAlloc
loc_10631881:
    mov esi, eax
loc_10631883:
    add esp, 4
loc_10631886:
    test esi, esi
loc_10631888:
    je loc_106318a0
loc_1063188a:
    lea ecx, [esi + 048h]
loc_1063188d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631893:
    call StringCtor
loc_10631898:
    mov dword ptr [esi], OFFSET Vtable_b9e6ac
loc_1063189e:
    jmp loc_106318a2
loc_106318a0:
    xor esi, esi
loc_106318a2:
    mov ecx, dword ptr [ebp + 8]
loc_106318a5:
    lea eax, [esi + 05ch]
loc_106318a8:
    push eax
loc_106318a9:
    push ecx
loc_106318aa:
    mov dword ptr [esi + 058h], edi
loc_106318ad:
    call CopyUniqueId
loc_106318b2:
    add esp, 8
loc_106318b5:
    pop edi
loc_106318b6:
    mov eax, esi
loc_106318b8:
    pop esi
loc_106318b9:
    pop ebp
loc_106318ba:
    ret 4
CreateRemapScalarToVector ENDP
PUBLIC CreateOffsetVectorToVector
CreateOffsetVectorToVector PROC
loc_10631920:
    push ebp
loc_10631921:
    mov ebp, esp
loc_10631923:
    push esi
loc_10631924:
    push edi
loc_10631925:
    push 0a4h
loc_1063192a:
    mov edi, ecx
loc_1063192c:
    call ParticleAlloc
loc_10631931:
    mov esi, eax
loc_10631933:
    add esp, 4
loc_10631936:
    test esi, esi
loc_10631938:
    je loc_10631950
loc_1063193a:
    lea ecx, [esi + 048h]
loc_1063193d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631943:
    call StringCtor
loc_10631948:
    mov dword ptr [esi], OFFSET Vtable_b9e74c
loc_1063194e:
    jmp loc_10631952
loc_10631950:
    xor esi, esi
loc_10631952:
    mov ecx, dword ptr [ebp + 8]
loc_10631955:
    lea eax, [esi + 05ch]
loc_10631958:
    push eax
loc_10631959:
    push ecx
loc_1063195a:
    mov dword ptr [esi + 058h], edi
loc_1063195d:
    call CopyUniqueId
loc_10631962:
    add esp, 8
loc_10631965:
    pop edi
loc_10631966:
    mov eax, esi
loc_10631968:
    pop esi
loc_10631969:
    pop ebp
loc_1063196a:
    ret 4
CreateOffsetVectorToVector ENDP
PUBLIC CreateCreateSequentialPath
CreateCreateSequentialPath PROC
loc_106319d0:
    push ebp
loc_106319d1:
    mov ebp, esp
loc_106319d3:
    push esi
loc_106319d4:
    push edi
loc_106319d5:
    push 090h
loc_106319da:
    mov edi, ecx
loc_106319dc:
    call ParticleAlloc
loc_106319e1:
    mov esi, eax
loc_106319e3:
    add esp, 4
loc_106319e6:
    test esi, esi
loc_106319e8:
    je loc_10631a00
loc_106319ea:
    lea ecx, [esi + 048h]
loc_106319ed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106319f3:
    call StringCtor
loc_106319f8:
    mov dword ptr [esi], OFFSET Vtable_b9e7ec
loc_106319fe:
    jmp loc_10631a02
loc_10631a00:
    xor esi, esi
loc_10631a02:
    mov ecx, dword ptr [ebp + 8]
loc_10631a05:
    lea eax, [esi + 05ch]
loc_10631a08:
    push eax
loc_10631a09:
    push ecx
loc_10631a0a:
    mov dword ptr [esi + 058h], edi
loc_10631a0d:
    call CopyUniqueId
loc_10631a12:
    add esp, 8
loc_10631a15:
    pop edi
loc_10631a16:
    mov eax, esi
loc_10631a18:
    pop esi
loc_10631a19:
    pop ebp
loc_10631a1a:
    ret 4
CreateCreateSequentialPath ENDP
PUBLIC CreateRandomYawFlip
CreateRandomYawFlip PROC
loc_10631b70:
    push ebp
loc_10631b71:
    mov ebp, esp
loc_10631b73:
    push esi
loc_10631b74:
    push edi
loc_10631b75:
    push 074h
loc_10631b7a:
    mov edi, ecx
loc_10631b7c:
    call ParticleAlloc
loc_10631b81:
    mov esi, eax
loc_10631b83:
    add esp, 4
loc_10631b86:
    test esi, esi
loc_10631b88:
    je loc_10631ba0
loc_10631b8a:
    lea ecx, [esi + 048h]
loc_10631b8d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631b93:
    call StringCtor
loc_10631b98:
    mov dword ptr [esi], OFFSET Vtable_b9e92c
loc_10631b9e:
    jmp loc_10631ba2
loc_10631ba0:
    xor esi, esi
loc_10631ba2:
    mov ecx, dword ptr [ebp + 8]
loc_10631ba5:
    lea eax, [esi + 05ch]
loc_10631ba8:
    push eax
loc_10631ba9:
    push ecx
loc_10631baa:
    mov dword ptr [esi + 058h], edi
loc_10631bad:
    call CopyUniqueId
loc_10631bb2:
    add esp, 8
loc_10631bb5:
    pop edi
loc_10631bb6:
    mov eax, esi
loc_10631bb8:
    pop esi
loc_10631bb9:
    pop ebp
loc_10631bba:
    ret 4
CreateRandomYawFlip ENDP
PUBLIC CreateRandomSecondSequence
CreateRandomSecondSequence PROC
loc_10631c30:
    push ebp
loc_10631c31:
    mov ebp, esp
loc_10631c33:
    push esi
loc_10631c34:
    push edi
loc_10631c35:
    push 078h
loc_10631c3a:
    mov edi, ecx
loc_10631c3c:
    call ParticleAlloc
loc_10631c41:
    mov esi, eax
loc_10631c43:
    add esp, 4
loc_10631c46:
    test esi, esi
loc_10631c48:
    je loc_10631c60
loc_10631c4a:
    lea ecx, [esi + 048h]
loc_10631c4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631c53:
    call StringCtor
loc_10631c58:
    mov dword ptr [esi], OFFSET Vtable_b9e9cc
loc_10631c5e:
    jmp loc_10631c62
loc_10631c60:
    xor esi, esi
loc_10631c62:
    mov ecx, dword ptr [ebp + 8]
loc_10631c65:
    lea eax, [esi + 05ch]
loc_10631c68:
    push eax
loc_10631c69:
    push ecx
loc_10631c6a:
    mov dword ptr [esi + 058h], edi
loc_10631c6d:
    call CopyUniqueId
loc_10631c72:
    add esp, 8
loc_10631c75:
    pop edi
loc_10631c76:
    mov eax, esi
loc_10631c78:
    pop esi
loc_10631c79:
    pop ebp
loc_10631c7a:
    ret 4
CreateRandomSecondSequence ENDP
PUBLIC CreateRemapCPtoScalar
CreateRemapCPtoScalar PROC
loc_10631cf0:
    push ebp
loc_10631cf1:
    mov ebp, esp
loc_10631cf3:
    push esi
loc_10631cf4:
    push edi
loc_10631cf5:
    push 098h
loc_10631cfa:
    mov edi, ecx
loc_10631cfc:
    call ParticleAlloc
loc_10631d01:
    mov esi, eax
loc_10631d03:
    add esp, 4
loc_10631d06:
    test esi, esi
loc_10631d08:
    je loc_10631d20
loc_10631d0a:
    lea ecx, [esi + 048h]
loc_10631d0d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631d13:
    call StringCtor
loc_10631d18:
    mov dword ptr [esi], OFFSET Vtable_b9ea6c
loc_10631d1e:
    jmp loc_10631d22
loc_10631d20:
    xor esi, esi
loc_10631d22:
    mov ecx, dword ptr [ebp + 8]
loc_10631d25:
    lea eax, [esi + 05ch]
loc_10631d28:
    push eax
loc_10631d29:
    push ecx
loc_10631d2a:
    mov dword ptr [esi + 058h], edi
loc_10631d2d:
    call CopyUniqueId
loc_10631d32:
    add esp, 8
loc_10631d35:
    pop edi
loc_10631d36:
    mov eax, esi
loc_10631d38:
    pop esi
loc_10631d39:
    pop ebp
loc_10631d3a:
    ret 4
CreateRemapCPtoScalar ENDP
PUBLIC CreateChaoticAttractor
CreateChaoticAttractor PROC
loc_10631e50:
    push ebp
loc_10631e51:
    mov ebp, esp
loc_10631e53:
    push esi
loc_10631e54:
    push edi
loc_10631e55:
    push 094h
loc_10631e5a:
    mov edi, ecx
loc_10631e5c:
    call ParticleAlloc
loc_10631e61:
    mov esi, eax
loc_10631e63:
    add esp, 4
loc_10631e66:
    test esi, esi
loc_10631e68:
    je loc_10631e80
loc_10631e6a:
    lea ecx, [esi + 048h]
loc_10631e6d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631e73:
    call StringCtor
loc_10631e78:
    mov dword ptr [esi], OFFSET Vtable_b9ebac
loc_10631e7e:
    jmp loc_10631e82
loc_10631e80:
    xor esi, esi
loc_10631e82:
    mov ecx, dword ptr [ebp + 8]
loc_10631e85:
    lea eax, [esi + 05ch]
loc_10631e88:
    push eax
loc_10631e89:
    push ecx
loc_10631e8a:
    mov dword ptr [esi + 058h], edi
loc_10631e8d:
    call CopyUniqueId
loc_10631e92:
    add esp, 8
loc_10631e95:
    pop edi
loc_10631e96:
    mov eax, esi
loc_10631e98:
    pop esi
loc_10631e99:
    pop ebp
loc_10631e9a:
    ret 4
CreateChaoticAttractor ENDP
PUBLIC CreateCreateFromParentParticles
CreateCreateFromParentParticles PROC
loc_10631f20:
    push ebp
loc_10631f21:
    mov ebp, esp
loc_10631f23:
    push esi
loc_10631f24:
    push edi
loc_10631f25:
    push 07ch
loc_10631f2a:
    mov edi, ecx
loc_10631f2c:
    call ParticleAlloc
loc_10631f31:
    mov esi, eax
loc_10631f33:
    add esp, 4
loc_10631f36:
    test esi, esi
loc_10631f38:
    je loc_10631f50
loc_10631f3a:
    lea ecx, [esi + 048h]
loc_10631f3d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631f43:
    call StringCtor
loc_10631f48:
    mov dword ptr [esi], OFFSET Vtable_b9ec4c
loc_10631f4e:
    jmp loc_10631f52
loc_10631f50:
    xor esi, esi
loc_10631f52:
    mov ecx, dword ptr [ebp + 8]
loc_10631f55:
    lea eax, [esi + 05ch]
loc_10631f58:
    push eax
loc_10631f59:
    push ecx
loc_10631f5a:
    mov dword ptr [esi + 058h], edi
loc_10631f5d:
    call CopyUniqueId
loc_10631f62:
    add esp, 8
loc_10631f65:
    pop edi
loc_10631f66:
    mov eax, esi
loc_10631f68:
    pop esi
loc_10631f69:
    pop ebp
loc_10631f6a:
    ret 4
CreateCreateFromParentParticles ENDP
PUBLIC CreateInheritFromParentParticles
CreateInheritFromParentParticles PROC
loc_10631ff0:
    push ebp
loc_10631ff1:
    mov ebp, esp
loc_10631ff3:
    push esi
loc_10631ff4:
    push edi
loc_10631ff5:
    push 080h
loc_10631ffa:
    mov edi, ecx
loc_10631ffc:
    call ParticleAlloc
loc_10632001:
    mov esi, eax
loc_10632003:
    add esp, 4
loc_10632006:
    test esi, esi
loc_10632008:
    je loc_10632020
loc_1063200a:
    lea ecx, [esi + 048h]
loc_1063200d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632013:
    call StringCtor
loc_10632018:
    mov dword ptr [esi], OFFSET Vtable_b9ecec
loc_1063201e:
    jmp loc_10632022
loc_10632020:
    xor esi, esi
loc_10632022:
    mov ecx, dword ptr [ebp + 8]
loc_10632025:
    lea eax, [esi + 05ch]
loc_10632028:
    push eax
loc_10632029:
    push ecx
loc_1063202a:
    mov dword ptr [esi + 058h], edi
loc_1063202d:
    call CopyUniqueId
loc_10632032:
    add esp, 8
loc_10632035:
    pop edi
loc_10632036:
    mov eax, esi
loc_10632038:
    pop esi
loc_10632039:
    pop ebp
loc_1063203a:
    ret 4
CreateInheritFromParentParticles ENDP
PUBLIC CreateCreateFromCPs
CreateCreateFromCPs PROC
loc_10632040:
    push ebp
loc_10632041:
    mov ebp, esp
loc_10632043:
    push esi
loc_10632044:
    push edi
loc_10632045:
    push 07ch
loc_1063204a:
    mov edi, ecx
loc_1063204c:
    call ParticleAlloc
loc_10632051:
    mov esi, eax
loc_10632053:
    add esp, 4
loc_10632056:
    test esi, esi
loc_10632058:
    je loc_10632070
loc_1063205a:
    lea ecx, [esi + 048h]
loc_1063205d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632063:
    call StringCtor
loc_10632068:
    mov dword ptr [esi], OFFSET Vtable_b9ed8c
loc_1063206e:
    jmp loc_10632072
loc_10632070:
    xor esi, esi
loc_10632072:
    mov ecx, dword ptr [ebp + 8]
loc_10632075:
    lea eax, [esi + 05ch]
loc_10632078:
    push eax
loc_10632079:
    push ecx
loc_1063207a:
    mov dword ptr [esi + 058h], edi
loc_1063207d:
    call CopyUniqueId
loc_10632082:
    add esp, 8
loc_10632085:
    pop edi
loc_10632086:
    mov eax, esi
loc_10632088:
    pop esi
loc_10632089:
    pop ebp
loc_1063208a:
    ret 4
CreateCreateFromCPs ENDP
PUBLIC CreateDistanceToCPInit
CreateDistanceToCPInit PROC
loc_10632100:
    push ebp
loc_10632101:
    mov ebp, esp
loc_10632103:
    push esi
loc_10632104:
    push edi
loc_10632105:
    push 011ch
loc_1063210a:
    mov edi, ecx
loc_1063210c:
    call ParticleAlloc
loc_10632111:
    mov esi, eax
loc_10632113:
    add esp, 4
loc_10632116:
    test esi, esi
loc_10632118:
    je loc_10632130
loc_1063211a:
    lea ecx, [esi + 048h]
loc_1063211d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632123:
    call StringCtor
loc_10632128:
    mov dword ptr [esi], OFFSET Vtable_b9ee2c
loc_1063212e:
    jmp loc_10632132
loc_10632130:
    xor esi, esi
loc_10632132:
    mov ecx, dword ptr [ebp + 8]
loc_10632135:
    lea eax, [esi + 05ch]
loc_10632138:
    push eax
loc_10632139:
    push ecx
loc_1063213a:
    mov dword ptr [esi + 058h], edi
loc_1063213d:
    call CopyUniqueId
loc_10632142:
    add esp, 8
loc_10632145:
    pop edi
loc_10632146:
    mov eax, esi
loc_10632148:
    pop esi
loc_10632149:
    pop ebp
loc_1063214a:
    ret 4
CreateDistanceToCPInit ENDP
PUBLIC CreateLifespanFromVelocity
CreateLifespanFromVelocity PROC
loc_106321c0:
    push ebp
loc_106321c1:
    mov ebp, esp
loc_106321c3:
    push esi
loc_106321c4:
    push edi
loc_106321c5:
    push 011ch
loc_106321ca:
    mov edi, ecx
loc_106321cc:
    call ParticleAlloc
loc_106321d1:
    mov esi, eax
loc_106321d3:
    add esp, 4
loc_106321d6:
    test esi, esi
loc_106321d8:
    je loc_106321f0
loc_106321da:
    lea ecx, [esi + 048h]
loc_106321dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106321e3:
    call StringCtor
loc_106321e8:
    mov dword ptr [esi], OFFSET Vtable_b9eecc
loc_106321ee:
    jmp loc_106321f2
loc_106321f0:
    xor esi, esi
loc_106321f2:
    mov ecx, dword ptr [ebp + 8]
loc_106321f5:
    lea eax, [esi + 05ch]
loc_106321f8:
    push eax
loc_106321f9:
    push ecx
loc_106321fa:
    mov dword ptr [esi + 058h], edi
loc_106321fd:
    call CopyUniqueId
loc_10632202:
    add esp, 8
loc_10632205:
    pop edi
loc_10632206:
    mov eax, esi
loc_10632208:
    pop esi
loc_10632209:
    pop ebp
loc_1063220a:
    ret 4
CreateLifespanFromVelocity ENDP
PUBLIC CreateCreateFromPlaneCache
CreateCreateFromPlaneCache PROC
loc_10632290:
    push ebp
loc_10632291:
    mov ebp, esp
loc_10632293:
    push esi
loc_10632294:
    push edi
loc_10632295:
    push 08ch
loc_1063229a:
    mov edi, ecx
loc_1063229c:
    call ParticleAlloc
loc_106322a1:
    mov esi, eax
loc_106322a3:
    add esp, 4
loc_106322a6:
    test esi, esi
loc_106322a8:
    je loc_106322c0
loc_106322aa:
    lea ecx, [esi + 048h]
loc_106322ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106322b3:
    call StringCtor
loc_106322b8:
    mov dword ptr [esi], OFFSET Vtable_b9ef6c
loc_106322be:
    jmp loc_106322c2
loc_106322c0:
    xor esi, esi
loc_106322c2:
    mov ecx, dword ptr [ebp + 8]
loc_106322c5:
    lea eax, [esi + 05ch]
loc_106322c8:
    push eax
loc_106322c9:
    push ecx
loc_106322ca:
    mov dword ptr [esi + 058h], edi
loc_106322cd:
    call CopyUniqueId
loc_106322d2:
    add esp, 8
loc_106322d5:
    pop edi
loc_106322d6:
    mov eax, esi
loc_106322d8:
    pop esi
loc_106322d9:
    pop ebp
loc_106322da:
    ret 4
CreateCreateFromPlaneCache ENDP
PUBLIC CreateRtEnvCull
CreateRtEnvCull PROC
loc_10632430:
    push ebp
loc_10632431:
    mov ebp, esp
loc_10632433:
    push esi
loc_10632434:
    push edi
loc_10632435:
    push 0110h
loc_1063243a:
    mov edi, ecx
loc_1063243c:
    call ParticleAlloc
loc_10632441:
    mov esi, eax
loc_10632443:
    add esp, 4
loc_10632446:
    test esi, esi
loc_10632448:
    je loc_10632460
loc_1063244a:
    lea ecx, [esi + 048h]
loc_1063244d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632453:
    call StringCtor
loc_10632458:
    mov dword ptr [esi], OFFSET Vtable_b9f0ac
loc_1063245e:
    jmp loc_10632462
loc_10632460:
    xor esi, esi
loc_10632462:
    mov ecx, dword ptr [ebp + 8]
loc_10632465:
    lea eax, [esi + 05ch]
loc_10632468:
    push eax
loc_10632469:
    push ecx
loc_1063246a:
    mov dword ptr [esi + 058h], edi
loc_1063246d:
    call CopyUniqueId
loc_10632472:
    add esp, 8
loc_10632475:
    pop edi
loc_10632476:
    mov eax, esi
loc_10632478:
    pop esi
loc_10632479:
    pop ebp
loc_1063247a:
    ret 4
CreateRtEnvCull ENDP
PUBLIC CreateNormalAlignToCP
CreateNormalAlignToCP PROC
loc_10632500:
    push ebp
loc_10632501:
    mov ebp, esp
loc_10632503:
    push esi
loc_10632504:
    push edi
loc_10632505:
    push 08ch
loc_1063250a:
    mov edi, ecx
loc_1063250c:
    call ParticleAlloc
loc_10632511:
    mov esi, eax
loc_10632513:
    add esp, 4
loc_10632516:
    test esi, esi
loc_10632518:
    je loc_10632530
loc_1063251a:
    lea ecx, [esi + 048h]
loc_1063251d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632523:
    call StringCtor
loc_10632528:
    mov dword ptr [esi], OFFSET Vtable_b9f14c
loc_1063252e:
    jmp loc_10632532
loc_10632530:
    xor esi, esi
loc_10632532:
    mov ecx, dword ptr [ebp + 8]
loc_10632535:
    lea eax, [esi + 05ch]
loc_10632538:
    push eax
loc_10632539:
    push ecx
loc_1063253a:
    mov dword ptr [esi + 058h], edi
loc_1063253d:
    call CopyUniqueId
loc_10632542:
    add esp, 8
loc_10632545:
    pop edi
loc_10632546:
    mov eax, esi
loc_10632548:
    pop esi
loc_10632549:
    pop ebp
loc_1063254a:
    ret 4
CreateNormalAlignToCP ENDP
PUBLIC CreateNormalOffset
CreateNormalOffset PROC
loc_106325d0:
    push ebp
loc_106325d1:
    mov ebp, esp
loc_106325d3:
    push esi
loc_106325d4:
    push edi
loc_106325d5:
    push 090h
loc_106325da:
    mov edi, ecx
loc_106325dc:
    call ParticleAlloc
loc_106325e1:
    mov esi, eax
loc_106325e3:
    add esp, 4
loc_106325e6:
    test esi, esi
loc_106325e8:
    je loc_10632600
loc_106325ea:
    lea ecx, [esi + 048h]
loc_106325ed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106325f3:
    call StringCtor
loc_106325f8:
    mov dword ptr [esi], OFFSET Vtable_b9f1ec
loc_106325fe:
    jmp loc_10632602
loc_10632600:
    xor esi, esi
loc_10632602:
    mov ecx, dword ptr [ebp + 8]
loc_10632605:
    lea eax, [esi + 05ch]
loc_10632608:
    push eax
loc_10632609:
    push ecx
loc_1063260a:
    mov dword ptr [esi + 058h], edi
loc_1063260d:
    call CopyUniqueId
loc_10632612:
    add esp, 8
loc_10632615:
    pop edi
loc_10632616:
    mov eax, esi
loc_10632618:
    pop esi
loc_10632619:
    pop ebp
loc_1063261a:
    ret 4
CreateNormalOffset ENDP
PUBLIC CreateRemapSpeedToScalar
CreateRemapSpeedToScalar PROC
loc_106326a0:
    push ebp
loc_106326a1:
    mov ebp, esp
loc_106326a3:
    push esi
loc_106326a4:
    push edi
loc_106326a5:
    push 094h
loc_106326aa:
    mov edi, ecx
loc_106326ac:
    call ParticleAlloc
loc_106326b1:
    mov esi, eax
loc_106326b3:
    add esp, 4
loc_106326b6:
    test esi, esi
loc_106326b8:
    je loc_106326d0
loc_106326ba:
    lea ecx, [esi + 048h]
loc_106326bd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106326c3:
    call StringCtor
loc_106326c8:
    mov dword ptr [esi], OFFSET Vtable_b9f28c
loc_106326ce:
    jmp loc_106326d2
loc_106326d0:
    xor esi, esi
loc_106326d2:
    mov ecx, dword ptr [ebp + 8]
loc_106326d5:
    lea eax, [esi + 05ch]
loc_106326d8:
    push eax
loc_106326d9:
    push ecx
loc_106326da:
    mov dword ptr [esi + 058h], edi
loc_106326dd:
    call CopyUniqueId
loc_106326e2:
    add esp, 8
loc_106326e5:
    pop edi
loc_106326e6:
    mov eax, esi
loc_106326e8:
    pop esi
loc_106326e9:
    pop ebp
loc_106326ea:
    ret 4
CreateRemapSpeedToScalar ENDP
PUBLIC CreateInitFromCPSnapshot
CreateInitFromCPSnapshot PROC
loc_10632750:
    push ebp
loc_10632751:
    mov ebp, esp
loc_10632753:
    push esi
loc_10632754:
    push edi
loc_10632755:
    push 080h
loc_1063275a:
    mov edi, ecx
loc_1063275c:
    call ParticleAlloc
loc_10632761:
    mov esi, eax
loc_10632763:
    add esp, 4
loc_10632766:
    test esi, esi
loc_10632768:
    je loc_10632780
loc_1063276a:
    lea ecx, [esi + 048h]
loc_1063276d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632773:
    call StringCtor
loc_10632778:
    mov dword ptr [esi], OFFSET Vtable_b9f32c
loc_1063277e:
    jmp loc_10632782
loc_10632780:
    xor esi, esi
loc_10632782:
    mov ecx, dword ptr [ebp + 8]
loc_10632785:
    lea eax, [esi + 05ch]
loc_10632788:
    push eax
loc_10632789:
    push ecx
loc_1063278a:
    mov dword ptr [esi + 058h], edi
loc_1063278d:
    call CopyUniqueId
loc_10632792:
    add esp, 8
loc_10632795:
    pop edi
loc_10632796:
    mov eax, esi
loc_10632798:
    pop esi
loc_10632799:
    pop ebp
loc_1063279a:
    ret 4
CreateInitFromCPSnapshot ENDP
PUBLIC CreateRemapInitialDirectionToCPToVector
CreateRemapInitialDirectionToCPToVector PROC
loc_106328f0:
    push ebp
loc_106328f1:
    mov ebp, esp
loc_106328f3:
    push esi
loc_106328f4:
    push edi
loc_106328f5:
    push 090h
loc_106328fa:
    mov edi, ecx
loc_106328fc:
    call ParticleAlloc
loc_10632901:
    mov esi, eax
loc_10632903:
    add esp, 4
loc_10632906:
    test esi, esi
loc_10632908:
    je loc_10632920
loc_1063290a:
    lea ecx, [esi + 048h]
loc_1063290d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632913:
    call StringCtor
loc_10632918:
    mov dword ptr [esi], OFFSET Vtable_b9f46c
loc_1063291e:
    jmp loc_10632922
loc_10632920:
    xor esi, esi
loc_10632922:
    mov ecx, dword ptr [ebp + 8]
loc_10632925:
    lea eax, [esi + 05ch]
loc_10632928:
    push eax
loc_10632929:
    push ecx
loc_1063292a:
    mov dword ptr [esi + 058h], edi
loc_1063292d:
    call CopyUniqueId
loc_10632932:
    add esp, 8
loc_10632935:
    pop edi
loc_10632936:
    mov eax, esi
loc_10632938:
    pop esi
loc_10632939:
    pop ebp
loc_1063293a:
    ret 4
CreateRemapInitialDirectionToCPToVector ENDP
PUBLIC CreateRemapInitialCPDirectionToRotation
CreateRemapInitialCPDirectionToRotation PROC
loc_106329c0:
    push ebp
loc_106329c1:
    mov ebp, esp
loc_106329c3:
    push esi
loc_106329c4:
    push edi
loc_106329c5:
    push 08ch
loc_106329ca:
    mov edi, ecx
loc_106329cc:
    call ParticleAlloc
loc_106329d1:
    mov esi, eax
loc_106329d3:
    add esp, 4
loc_106329d6:
    test esi, esi
loc_106329d8:
    je loc_106329f0
loc_106329da:
    lea ecx, [esi + 048h]
loc_106329dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106329e3:
    call StringCtor
loc_106329e8:
    mov dword ptr [esi], OFFSET Vtable_b9f50c
loc_106329ee:
    jmp loc_106329f2
loc_106329f0:
    xor esi, esi
loc_106329f2:
    mov ecx, dword ptr [ebp + 8]
loc_106329f5:
    lea eax, [esi + 05ch]
loc_106329f8:
    push eax
loc_106329f9:
    push ecx
loc_106329fa:
    mov dword ptr [esi + 058h], edi
loc_106329fd:
    call CopyUniqueId
loc_10632a02:
    add esp, 8
loc_10632a05:
    pop edi
loc_10632a06:
    mov eax, esi
loc_10632a08:
    pop esi
loc_10632a09:
    pop ebp
loc_10632a0a:
    ret 4
CreateRemapInitialCPDirectionToRotation ENDP
PUBLIC CreateRemapQAnglesToRotation
CreateRemapQAnglesToRotation PROC
loc_10632a90:
    push ebp
loc_10632a91:
    mov ebp, esp
loc_10632a93:
    push esi
loc_10632a94:
    push edi
loc_10632a95:
    push 074h
loc_10632a9a:
    mov edi, ecx
loc_10632a9c:
    call ParticleAlloc
loc_10632aa1:
    mov esi, eax
loc_10632aa3:
    add esp, 4
loc_10632aa6:
    test esi, esi
loc_10632aa8:
    je loc_10632ac0
loc_10632aaa:
    lea ecx, [esi + 048h]
loc_10632aad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632ab3:
    call StringCtor
loc_10632ab8:
    mov dword ptr [esi], OFFSET Vtable_b9f5ac
loc_10632abe:
    jmp loc_10632ac2
loc_10632ac0:
    xor esi, esi
loc_10632ac2:
    mov ecx, dword ptr [ebp + 8]
loc_10632ac5:
    lea eax, [esi + 05ch]
loc_10632ac8:
    push eax
loc_10632ac9:
    push ecx
loc_10632aca:
    mov dword ptr [esi + 058h], edi
loc_10632acd:
    call CopyUniqueId
loc_10632ad2:
    add esp, 8
loc_10632ad5:
    pop edi
loc_10632ad6:
    mov eax, esi
loc_10632ad8:
    pop esi
loc_10632ad9:
    pop ebp
loc_10632ada:
    ret 4
CreateRemapQAnglesToRotation ENDP
PUBLIC CreateSetRigidAttachment
CreateSetRigidAttachment PROC
loc_10632b50:
    push ebp
loc_10632b51:
    mov ebp, esp
loc_10632b53:
    push esi
loc_10632b54:
    push edi
loc_10632b55:
    push 078h
loc_10632b5a:
    mov edi, ecx
loc_10632b5c:
    call ParticleAlloc
loc_10632b61:
    mov esi, eax
loc_10632b63:
    add esp, 4
loc_10632b66:
    test esi, esi
loc_10632b68:
    je loc_10632b80
loc_10632b6a:
    lea ecx, [esi + 048h]
loc_10632b6d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632b73:
    call StringCtor
loc_10632b78:
    mov dword ptr [esi], OFFSET Vtable_b9f64c
loc_10632b7e:
    jmp loc_10632b82
loc_10632b80:
    xor esi, esi
loc_10632b82:
    mov ecx, dword ptr [ebp + 8]
loc_10632b85:
    lea eax, [esi + 05ch]
loc_10632b88:
    push eax
loc_10632b89:
    push ecx
loc_10632b8a:
    mov dword ptr [esi + 058h], edi
loc_10632b8d:
    call CopyUniqueId
loc_10632b92:
    add esp, 8
loc_10632b95:
    pop edi
loc_10632b96:
    mov eax, esi
loc_10632b98:
    pop esi
loc_10632b99:
    pop ebp
loc_10632b9a:
    ret 4
CreateSetRigidAttachment ENDP
PUBLIC CreateRadiusFromCPObject
CreateRadiusFromCPObject PROC
loc_10632c10:
    push ebp
loc_10632c11:
    mov ebp, esp
loc_10632c13:
    push esi
loc_10632c14:
    push edi
loc_10632c15:
    push 074h
loc_10632c1a:
    mov edi, ecx
loc_10632c1c:
    call ParticleAlloc
loc_10632c21:
    mov esi, eax
loc_10632c23:
    add esp, 4
loc_10632c26:
    test esi, esi
loc_10632c28:
    je loc_10632c40
loc_10632c2a:
    lea ecx, [esi + 048h]
loc_10632c2d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10632c33:
    call StringCtor
loc_10632c38:
    mov dword ptr [esi], OFFSET Vtable_b9f6ec
loc_10632c3e:
    jmp loc_10632c42
loc_10632c40:
    xor esi, esi
loc_10632c42:
    mov ecx, dword ptr [ebp + 8]
loc_10632c45:
    lea eax, [esi + 05ch]
loc_10632c48:
    push eax
loc_10632c49:
    push ecx
loc_10632c4a:
    mov dword ptr [esi + 058h], edi
loc_10632c4d:
    call CopyUniqueId
loc_10632c52:
    add esp, 8
loc_10632c55:
    pop edi
loc_10632c56:
    mov eax, esi
loc_10632c58:
    pop esi
loc_10632c59:
    pop ebp
loc_10632c5a:
    ret 4
CreateRadiusFromCPObject ENDP
END
