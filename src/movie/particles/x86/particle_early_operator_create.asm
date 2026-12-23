.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_ba20bc:DWORD
EXTERN Vtable_ba215c:DWORD
EXTERN Vtable_ba21fc:DWORD
EXTERN Vtable_ba229c:DWORD
EXTERN Vtable_ba233c:DWORD
EXTERN Vtable_ba23dc:DWORD
EXTERN Vtable_ba247c:DWORD
EXTERN Vtable_ba251c:DWORD
EXTERN Vtable_ba25bc:DWORD
EXTERN Vtable_ba265c:DWORD
EXTERN Vtable_ba26fc:DWORD
EXTERN Vtable_ba279c:DWORD
EXTERN Vtable_ba283c:DWORD
EXTERN Vtable_ba28dc:DWORD
EXTERN Vtable_ba297c:DWORD
EXTERN Vtable_ba2a1c:DWORD
EXTERN Vtable_ba2abc:DWORD
EXTERN Vtable_ba2b5c:DWORD
EXTERN Vtable_ba2bfc:DWORD
EXTERN Vtable_ba2c9c:DWORD
EXTERN Vtable_ba2d3c:DWORD
EXTERN Vtable_ba2ddc:DWORD
EXTERN Vtable_ba2e7c:DWORD
EXTERN Vtable_ba2f1c:DWORD
EXTERN Vtable_ba2fbc:DWORD
EXTERN Vtable_ba305c:DWORD
EXTERN Vtable_ba30fc:DWORD
EXTERN Vtable_ba319c:DWORD
EXTERN Vtable_ba323c:DWORD
EXTERN Vtable_ba32dc:DWORD
EXTERN Vtable_ba337c:DWORD
EXTERN Vtable_ba341c:DWORD
EXTERN Vtable_ba34bc:DWORD
EXTERN Vtable_ba355c:DWORD
EXTERN Vtable_ba35fc:DWORD
EXTERN Vtable_ba369c:DWORD
EXTERN Vtable_ba373c:DWORD
EXTERN Vtable_ba37dc:DWORD
.code
PUBLIC CreateBasicMovement
CreateBasicMovement PROC
loc_1067aba0:
    push ebp
loc_1067aba1:
    mov ebp, esp
loc_1067aba3:
    push esi
loc_1067aba4:
    push edi
loc_1067aba5:
    push 080h
loc_1067abaa:
    mov edi, ecx
loc_1067abac:
    call ParticleAlloc
loc_1067abb1:
    mov esi, eax
loc_1067abb3:
    add esp, 4
loc_1067abb6:
    test esi, esi
loc_1067abb8:
    je loc_1067abd0
loc_1067abba:
    lea ecx, [esi + 048h]
loc_1067abbd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067abc3:
    call StringCtor
loc_1067abc8:
    mov dword ptr [esi], OFFSET Vtable_ba20bc
loc_1067abce:
    jmp loc_1067abd2
loc_1067abd0:
    xor esi, esi
loc_1067abd2:
    mov ecx, dword ptr [ebp + 8]
loc_1067abd5:
    lea eax, [esi + 05ch]
loc_1067abd8:
    push eax
loc_1067abd9:
    push ecx
loc_1067abda:
    mov dword ptr [esi + 058h], edi
loc_1067abdd:
    call CopyUniqueId
loc_1067abe2:
    add esp, 8
loc_1067abe5:
    pop edi
loc_1067abe6:
    mov eax, esi
loc_1067abe8:
    pop esi
loc_1067abe9:
    pop ebp
loc_1067abea:
    ret 4
CreateBasicMovement ENDP
PUBLIC CreateFadeAndKill
CreateFadeAndKill PROC
loc_1067ac70:
    push ebp
loc_1067ac71:
    mov ebp, esp
loc_1067ac73:
    push esi
loc_1067ac74:
    push edi
loc_1067ac75:
    push 084h
loc_1067ac7a:
    mov edi, ecx
loc_1067ac7c:
    call ParticleAlloc
loc_1067ac81:
    mov esi, eax
loc_1067ac83:
    add esp, 4
loc_1067ac86:
    test esi, esi
loc_1067ac88:
    je loc_1067aca0
loc_1067ac8a:
    lea ecx, [esi + 048h]
loc_1067ac8d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ac93:
    call StringCtor
loc_1067ac98:
    mov dword ptr [esi], OFFSET Vtable_ba215c
loc_1067ac9e:
    jmp loc_1067aca2
loc_1067aca0:
    xor esi, esi
loc_1067aca2:
    mov ecx, dword ptr [ebp + 8]
loc_1067aca5:
    lea eax, [esi + 05ch]
loc_1067aca8:
    push eax
loc_1067aca9:
    push ecx
loc_1067acaa:
    mov dword ptr [esi + 058h], edi
loc_1067acad:
    call CopyUniqueId
loc_1067acb2:
    add esp, 8
loc_1067acb5:
    pop edi
loc_1067acb6:
    mov eax, esi
loc_1067acb8:
    pop esi
loc_1067acb9:
    pop ebp
loc_1067acba:
    ret 4
CreateFadeAndKill ENDP
PUBLIC CreateFadeAndKillForTracers
CreateFadeAndKillForTracers PROC
loc_1067ad20:
    push ebp
loc_1067ad21:
    mov ebp, esp
loc_1067ad23:
    push esi
loc_1067ad24:
    push edi
loc_1067ad25:
    push 084h
loc_1067ad2a:
    mov edi, ecx
loc_1067ad2c:
    call ParticleAlloc
loc_1067ad31:
    mov esi, eax
loc_1067ad33:
    add esp, 4
loc_1067ad36:
    test esi, esi
loc_1067ad38:
    je loc_1067ad50
loc_1067ad3a:
    lea ecx, [esi + 048h]
loc_1067ad3d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ad43:
    call StringCtor
loc_1067ad48:
    mov dword ptr [esi], OFFSET Vtable_ba21fc
loc_1067ad4e:
    jmp loc_1067ad52
loc_1067ad50:
    xor esi, esi
loc_1067ad52:
    mov ecx, dword ptr [ebp + 8]
loc_1067ad55:
    lea eax, [esi + 05ch]
loc_1067ad58:
    push eax
loc_1067ad59:
    push ecx
loc_1067ad5a:
    mov dword ptr [esi + 058h], edi
loc_1067ad5d:
    call CopyUniqueId
loc_1067ad62:
    add esp, 8
loc_1067ad65:
    pop edi
loc_1067ad66:
    mov eax, esi
loc_1067ad68:
    pop esi
loc_1067ad69:
    pop ebp
loc_1067ad6a:
    ret 4
CreateFadeAndKillForTracers ENDP
PUBLIC CreateFadeIn
CreateFadeIn PROC
loc_1067ad70:
    push ebp
loc_1067ad71:
    mov ebp, esp
loc_1067ad73:
    push esi
loc_1067ad74:
    push edi
loc_1067ad75:
    push 07ch
loc_1067ad7a:
    mov edi, ecx
loc_1067ad7c:
    call ParticleAlloc
loc_1067ad81:
    mov esi, eax
loc_1067ad83:
    add esp, 4
loc_1067ad86:
    test esi, esi
loc_1067ad88:
    je loc_1067ada0
loc_1067ad8a:
    lea ecx, [esi + 048h]
loc_1067ad8d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ad93:
    call StringCtor
loc_1067ad98:
    mov dword ptr [esi], OFFSET Vtable_ba229c
loc_1067ad9e:
    jmp loc_1067ada2
loc_1067ada0:
    xor esi, esi
loc_1067ada2:
    mov ecx, dword ptr [ebp + 8]
loc_1067ada5:
    lea eax, [esi + 05ch]
loc_1067ada8:
    push eax
loc_1067ada9:
    push ecx
loc_1067adaa:
    mov dword ptr [esi + 058h], edi
loc_1067adad:
    call CopyUniqueId
loc_1067adb2:
    add esp, 8
loc_1067adb5:
    pop edi
loc_1067adb6:
    mov eax, esi
loc_1067adb8:
    pop esi
loc_1067adb9:
    pop ebp
loc_1067adba:
    ret 4
CreateFadeIn ENDP
PUBLIC CreateFadeOut
CreateFadeOut PROC
loc_1067ae30:
    push ebp
loc_1067ae31:
    mov ebp, esp
loc_1067ae33:
    push esi
loc_1067ae34:
    push edi
loc_1067ae35:
    push 0a0h
loc_1067ae3a:
    mov edi, ecx
loc_1067ae3c:
    call ParticleAlloc
loc_1067ae41:
    mov esi, eax
loc_1067ae43:
    add esp, 4
loc_1067ae46:
    test esi, esi
loc_1067ae48:
    je loc_1067ae60
loc_1067ae4a:
    lea ecx, [esi + 048h]
loc_1067ae4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ae53:
    call StringCtor
loc_1067ae58:
    mov dword ptr [esi], OFFSET Vtable_ba233c
loc_1067ae5e:
    jmp loc_1067ae62
loc_1067ae60:
    xor esi, esi
loc_1067ae62:
    mov ecx, dword ptr [ebp + 8]
loc_1067ae65:
    lea eax, [esi + 05ch]
loc_1067ae68:
    push eax
loc_1067ae69:
    push ecx
loc_1067ae6a:
    mov dword ptr [esi + 058h], edi
loc_1067ae6d:
    call CopyUniqueId
loc_1067ae72:
    add esp, 8
loc_1067ae75:
    pop edi
loc_1067ae76:
    mov eax, esi
loc_1067ae78:
    pop esi
loc_1067ae79:
    pop ebp
loc_1067ae7a:
    ret 4
CreateFadeOut ENDP
PUBLIC CreateFadeInSimple
CreateFadeInSimple PROC
loc_1067af10:
    push ebp
loc_1067af11:
    mov ebp, esp
loc_1067af13:
    push esi
loc_1067af14:
    push edi
loc_1067af15:
    push 074h
loc_1067af1a:
    mov edi, ecx
loc_1067af1c:
    call ParticleAlloc
loc_1067af21:
    mov esi, eax
loc_1067af23:
    add esp, 4
loc_1067af26:
    test esi, esi
loc_1067af28:
    je loc_1067af40
loc_1067af2a:
    lea ecx, [esi + 048h]
loc_1067af2d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067af33:
    call StringCtor
loc_1067af38:
    mov dword ptr [esi], OFFSET Vtable_ba23dc
loc_1067af3e:
    jmp loc_1067af42
loc_1067af40:
    xor esi, esi
loc_1067af42:
    mov ecx, dword ptr [ebp + 8]
loc_1067af45:
    lea eax, [esi + 05ch]
loc_1067af48:
    push eax
loc_1067af49:
    push ecx
loc_1067af4a:
    mov dword ptr [esi + 058h], edi
loc_1067af4d:
    call CopyUniqueId
loc_1067af52:
    add esp, 8
loc_1067af55:
    pop edi
loc_1067af56:
    mov eax, esi
loc_1067af58:
    pop esi
loc_1067af59:
    pop ebp
loc_1067af5a:
    ret 4
CreateFadeInSimple ENDP
PUBLIC CreateFadeOutSimple
CreateFadeOutSimple PROC
loc_1067afd0:
    push ebp
loc_1067afd1:
    mov ebp, esp
loc_1067afd3:
    push esi
loc_1067afd4:
    push edi
loc_1067afd5:
    push 074h
loc_1067afda:
    mov edi, ecx
loc_1067afdc:
    call ParticleAlloc
loc_1067afe1:
    mov esi, eax
loc_1067afe3:
    add esp, 4
loc_1067afe6:
    test esi, esi
loc_1067afe8:
    je loc_1067b000
loc_1067afea:
    lea ecx, [esi + 048h]
loc_1067afed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067aff3:
    call StringCtor
loc_1067aff8:
    mov dword ptr [esi], OFFSET Vtable_ba247c
loc_1067affe:
    jmp loc_1067b002
loc_1067b000:
    xor esi, esi
loc_1067b002:
    mov ecx, dword ptr [ebp + 8]
loc_1067b005:
    lea eax, [esi + 05ch]
loc_1067b008:
    push eax
loc_1067b009:
    push ecx
loc_1067b00a:
    mov dword ptr [esi + 058h], edi
loc_1067b00d:
    call CopyUniqueId
loc_1067b012:
    add esp, 8
loc_1067b015:
    pop edi
loc_1067b016:
    mov eax, esi
loc_1067b018:
    pop esi
loc_1067b019:
    pop ebp
loc_1067b01a:
    ret 4
CreateFadeOutSimple ENDP
PUBLIC CreateClampScalar
CreateClampScalar PROC
loc_1067b090:
    push ebp
loc_1067b091:
    mov ebp, esp
loc_1067b093:
    push esi
loc_1067b094:
    push edi
loc_1067b095:
    push 078h
loc_1067b09a:
    mov edi, ecx
loc_1067b09c:
    call ParticleAlloc
loc_1067b0a1:
    mov esi, eax
loc_1067b0a3:
    add esp, 4
loc_1067b0a6:
    test esi, esi
loc_1067b0a8:
    je loc_1067b0c0
loc_1067b0aa:
    lea ecx, [esi + 048h]
loc_1067b0ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b0b3:
    call StringCtor
loc_1067b0b8:
    mov dword ptr [esi], OFFSET Vtable_ba251c
loc_1067b0be:
    jmp loc_1067b0c2
loc_1067b0c0:
    xor esi, esi
loc_1067b0c2:
    mov ecx, dword ptr [ebp + 8]
loc_1067b0c5:
    lea eax, [esi + 05ch]
loc_1067b0c8:
    push eax
loc_1067b0c9:
    push ecx
loc_1067b0ca:
    mov dword ptr [esi + 058h], edi
loc_1067b0cd:
    call CopyUniqueId
loc_1067b0d2:
    add esp, 8
loc_1067b0d5:
    pop edi
loc_1067b0d6:
    mov eax, esi
loc_1067b0d8:
    pop esi
loc_1067b0d9:
    pop ebp
loc_1067b0da:
    ret 4
CreateClampScalar ENDP
PUBLIC CreateClampVector
CreateClampVector PROC
loc_1067b140:
    push ebp
loc_1067b141:
    mov ebp, esp
loc_1067b143:
    push esi
loc_1067b144:
    push edi
loc_1067b145:
    push 088h
loc_1067b14a:
    mov edi, ecx
loc_1067b14c:
    call ParticleAlloc
loc_1067b151:
    mov esi, eax
loc_1067b153:
    add esp, 4
loc_1067b156:
    test esi, esi
loc_1067b158:
    je loc_1067b170
loc_1067b15a:
    lea ecx, [esi + 048h]
loc_1067b15d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b163:
    call StringCtor
loc_1067b168:
    mov dword ptr [esi], OFFSET Vtable_ba25bc
loc_1067b16e:
    jmp loc_1067b172
loc_1067b170:
    xor esi, esi
loc_1067b172:
    mov ecx, dword ptr [ebp + 8]
loc_1067b175:
    lea eax, [esi + 05ch]
loc_1067b178:
    push eax
loc_1067b179:
    push ecx
loc_1067b17a:
    mov dword ptr [esi + 058h], edi
loc_1067b17d:
    call CopyUniqueId
loc_1067b182:
    add esp, 8
loc_1067b185:
    pop edi
loc_1067b186:
    mov eax, esi
loc_1067b188:
    pop esi
loc_1067b189:
    pop ebp
loc_1067b18a:
    ret 4
CreateClampVector ENDP
PUBLIC CreateOscillateScalar
CreateOscillateScalar PROC
loc_1067b190:
    push ebp
loc_1067b191:
    mov ebp, esp
loc_1067b193:
    push esi
loc_1067b194:
    push edi
loc_1067b195:
    push 09ch
loc_1067b19a:
    mov edi, ecx
loc_1067b19c:
    call ParticleAlloc
loc_1067b1a1:
    mov esi, eax
loc_1067b1a3:
    add esp, 4
loc_1067b1a6:
    test esi, esi
loc_1067b1a8:
    je loc_1067b1c0
loc_1067b1aa:
    lea ecx, [esi + 048h]
loc_1067b1ad:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b1b3:
    call StringCtor
loc_1067b1b8:
    mov dword ptr [esi], OFFSET Vtable_ba265c
loc_1067b1be:
    jmp loc_1067b1c2
loc_1067b1c0:
    xor esi, esi
loc_1067b1c2:
    mov ecx, dword ptr [ebp + 8]
loc_1067b1c5:
    lea eax, [esi + 05ch]
loc_1067b1c8:
    push eax
loc_1067b1c9:
    push ecx
loc_1067b1ca:
    mov dword ptr [esi + 058h], edi
loc_1067b1cd:
    call CopyUniqueId
loc_1067b1d2:
    add esp, 8
loc_1067b1d5:
    pop edi
loc_1067b1d6:
    mov eax, esi
loc_1067b1d8:
    pop esi
loc_1067b1d9:
    pop ebp
loc_1067b1da:
    ret 4
CreateOscillateScalar ENDP
PUBLIC CreateOscillateScalarSimple
CreateOscillateScalarSimple PROC
loc_1067b1e0:
    push ebp
loc_1067b1e1:
    mov ebp, esp
loc_1067b1e3:
    push esi
loc_1067b1e4:
    push edi
loc_1067b1e5:
    push 0a0h
loc_1067b1ea:
    mov edi, ecx
loc_1067b1ec:
    call ParticleAlloc
loc_1067b1f1:
    mov esi, eax
loc_1067b1f3:
    add esp, 4
loc_1067b1f6:
    test esi, esi
loc_1067b1f8:
    je loc_1067b210
loc_1067b1fa:
    lea ecx, [esi + 048h]
loc_1067b1fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b203:
    call StringCtor
loc_1067b208:
    mov dword ptr [esi], OFFSET Vtable_ba26fc
loc_1067b20e:
    jmp loc_1067b212
loc_1067b210:
    xor esi, esi
loc_1067b212:
    mov ecx, dword ptr [ebp + 8]
loc_1067b215:
    lea eax, [esi + 05ch]
loc_1067b218:
    push eax
loc_1067b219:
    push ecx
loc_1067b21a:
    mov dword ptr [esi + 058h], edi
loc_1067b21d:
    call CopyUniqueId
loc_1067b222:
    add esp, 8
loc_1067b225:
    pop edi
loc_1067b226:
    mov eax, esi
loc_1067b228:
    pop esi
loc_1067b229:
    pop ebp
loc_1067b22a:
    ret 4
CreateOscillateScalarSimple ENDP
PUBLIC CreateOscillateVector
CreateOscillateVector PROC
loc_1067b2b0:
    push ebp
loc_1067b2b1:
    mov ebp, esp
loc_1067b2b3:
    push esi
loc_1067b2b4:
    push edi
loc_1067b2b5:
    push 0bch
loc_1067b2ba:
    mov edi, ecx
loc_1067b2bc:
    call ParticleAlloc
loc_1067b2c1:
    mov esi, eax
loc_1067b2c3:
    add esp, 4
loc_1067b2c6:
    test esi, esi
loc_1067b2c8:
    je loc_1067b2e0
loc_1067b2ca:
    lea ecx, [esi + 048h]
loc_1067b2cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b2d3:
    call StringCtor
loc_1067b2d8:
    mov dword ptr [esi], OFFSET Vtable_ba279c
loc_1067b2de:
    jmp loc_1067b2e2
loc_1067b2e0:
    xor esi, esi
loc_1067b2e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067b2e5:
    lea eax, [esi + 05ch]
loc_1067b2e8:
    push eax
loc_1067b2e9:
    push ecx
loc_1067b2ea:
    mov dword ptr [esi + 058h], edi
loc_1067b2ed:
    call CopyUniqueId
loc_1067b2f2:
    add esp, 8
loc_1067b2f5:
    pop edi
loc_1067b2f6:
    mov eax, esi
loc_1067b2f8:
    pop esi
loc_1067b2f9:
    pop ebp
loc_1067b2fa:
    ret 4
CreateOscillateVector ENDP
PUBLIC CreateOscillateVectorSimple
CreateOscillateVectorSimple PROC
loc_1067b360:
    push ebp
loc_1067b361:
    mov ebp, esp
loc_1067b363:
    push esi
loc_1067b364:
    push edi
loc_1067b365:
    push 094h
loc_1067b36a:
    mov edi, ecx
loc_1067b36c:
    call ParticleAlloc
loc_1067b371:
    mov esi, eax
loc_1067b373:
    add esp, 4
loc_1067b376:
    test esi, esi
loc_1067b378:
    je loc_1067b390
loc_1067b37a:
    lea ecx, [esi + 048h]
loc_1067b37d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b383:
    call StringCtor
loc_1067b388:
    mov dword ptr [esi], OFFSET Vtable_ba283c
loc_1067b38e:
    jmp loc_1067b392
loc_1067b390:
    xor esi, esi
loc_1067b392:
    mov ecx, dword ptr [ebp + 8]
loc_1067b395:
    lea eax, [esi + 05ch]
loc_1067b398:
    push eax
loc_1067b399:
    push ecx
loc_1067b39a:
    mov dword ptr [esi + 058h], edi
loc_1067b39d:
    call CopyUniqueId
loc_1067b3a2:
    add esp, 8
loc_1067b3a5:
    pop edi
loc_1067b3a6:
    mov eax, esi
loc_1067b3a8:
    pop esi
loc_1067b3a9:
    pop ebp
loc_1067b3aa:
    ret 4
CreateOscillateVectorSimple ENDP
PUBLIC CreateDifferencePreviousParticle
CreateDifferencePreviousParticle PROC
loc_1067b410:
    push ebp
loc_1067b411:
    mov ebp, esp
loc_1067b413:
    push esi
loc_1067b414:
    push edi
loc_1067b415:
    push 088h
loc_1067b41a:
    mov edi, ecx
loc_1067b41c:
    call ParticleAlloc
loc_1067b421:
    mov esi, eax
loc_1067b423:
    add esp, 4
loc_1067b426:
    test esi, esi
loc_1067b428:
    je loc_1067b440
loc_1067b42a:
    lea ecx, [esi + 048h]
loc_1067b42d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b433:
    call StringCtor
loc_1067b438:
    mov dword ptr [esi], OFFSET Vtable_ba28dc
loc_1067b43e:
    jmp loc_1067b442
loc_1067b440:
    xor esi, esi
loc_1067b442:
    mov ecx, dword ptr [ebp + 8]
loc_1067b445:
    lea eax, [esi + 05ch]
loc_1067b448:
    push eax
loc_1067b449:
    push ecx
loc_1067b44a:
    mov dword ptr [esi + 058h], edi
loc_1067b44d:
    call CopyUniqueId
loc_1067b452:
    add esp, 8
loc_1067b455:
    pop edi
loc_1067b456:
    mov eax, esi
loc_1067b458:
    pop esi
loc_1067b459:
    pop ebp
loc_1067b45a:
    ret 4
CreateDifferencePreviousParticle ENDP
PUBLIC CreateRemapScalar
CreateRemapScalar PROC
loc_1067b460:
    push ebp
loc_1067b461:
    mov ebp, esp
loc_1067b463:
    push esi
loc_1067b464:
    push edi
loc_1067b465:
    push 084h
loc_1067b46a:
    mov edi, ecx
loc_1067b46c:
    call ParticleAlloc
loc_1067b471:
    mov esi, eax
loc_1067b473:
    add esp, 4
loc_1067b476:
    test esi, esi
loc_1067b478:
    je loc_1067b490
loc_1067b47a:
    lea ecx, [esi + 048h]
loc_1067b47d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b483:
    call StringCtor
loc_1067b488:
    mov dword ptr [esi], OFFSET Vtable_ba297c
loc_1067b48e:
    jmp loc_1067b492
loc_1067b490:
    xor esi, esi
loc_1067b492:
    mov ecx, dword ptr [ebp + 8]
loc_1067b495:
    lea eax, [esi + 05ch]
loc_1067b498:
    push eax
loc_1067b499:
    push ecx
loc_1067b49a:
    mov dword ptr [esi + 058h], edi
loc_1067b49d:
    call CopyUniqueId
loc_1067b4a2:
    add esp, 8
loc_1067b4a5:
    pop edi
loc_1067b4a6:
    mov eax, esi
loc_1067b4a8:
    pop esi
loc_1067b4a9:
    pop ebp
loc_1067b4aa:
    ret 4
CreateRemapScalar ENDP
PUBLIC CreateRemapScalarEndCap
CreateRemapScalarEndCap PROC
loc_1067b4b0:
    push ebp
loc_1067b4b1:
    mov ebp, esp
loc_1067b4b3:
    push esi
loc_1067b4b4:
    push edi
loc_1067b4b5:
    push 084h
loc_1067b4ba:
    mov edi, ecx
loc_1067b4bc:
    call ParticleAlloc
loc_1067b4c1:
    mov esi, eax
loc_1067b4c3:
    add esp, 4
loc_1067b4c6:
    test esi, esi
loc_1067b4c8:
    je loc_1067b4e0
loc_1067b4ca:
    lea ecx, [esi + 048h]
loc_1067b4cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b4d3:
    call StringCtor
loc_1067b4d8:
    mov dword ptr [esi], OFFSET Vtable_ba2a1c
loc_1067b4de:
    jmp loc_1067b4e2
loc_1067b4e0:
    xor esi, esi
loc_1067b4e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067b4e5:
    lea eax, [esi + 05ch]
loc_1067b4e8:
    push eax
loc_1067b4e9:
    push ecx
loc_1067b4ea:
    mov dword ptr [esi + 058h], edi
loc_1067b4ed:
    call CopyUniqueId
loc_1067b4f2:
    add esp, 8
loc_1067b4f5:
    pop edi
loc_1067b4f6:
    mov eax, esi
loc_1067b4f8:
    pop esi
loc_1067b4f9:
    pop ebp
loc_1067b4fa:
    ret 4
CreateRemapScalarEndCap ENDP
PUBLIC CreateReinitializeScalarEndCap
CreateReinitializeScalarEndCap PROC
loc_1067b560:
    push ebp
loc_1067b561:
    mov ebp, esp
loc_1067b563:
    push esi
loc_1067b564:
    push edi
loc_1067b565:
    push 078h
loc_1067b56a:
    mov edi, ecx
loc_1067b56c:
    call ParticleAlloc
loc_1067b571:
    mov esi, eax
loc_1067b573:
    add esp, 4
loc_1067b576:
    test esi, esi
loc_1067b578:
    je loc_1067b590
loc_1067b57a:
    lea ecx, [esi + 048h]
loc_1067b57d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b583:
    call StringCtor
loc_1067b588:
    mov dword ptr [esi], OFFSET Vtable_ba2abc
loc_1067b58e:
    jmp loc_1067b592
loc_1067b590:
    xor esi, esi
loc_1067b592:
    mov ecx, dword ptr [ebp + 8]
loc_1067b595:
    lea eax, [esi + 05ch]
loc_1067b598:
    push eax
loc_1067b599:
    push ecx
loc_1067b59a:
    mov dword ptr [esi + 058h], edi
loc_1067b59d:
    call CopyUniqueId
loc_1067b5a2:
    add esp, 8
loc_1067b5a5:
    pop edi
loc_1067b5a6:
    mov eax, esi
loc_1067b5a8:
    pop esi
loc_1067b5a9:
    pop ebp
loc_1067b5aa:
    ret 4
CreateReinitializeScalarEndCap ENDP
PUBLIC CreateRemapScalarOnceTimed
CreateRemapScalarOnceTimed PROC
loc_1067b610:
    push ebp
loc_1067b611:
    mov ebp, esp
loc_1067b613:
    push esi
loc_1067b614:
    push edi
loc_1067b615:
    push 08ch
loc_1067b61a:
    mov edi, ecx
loc_1067b61c:
    call ParticleAlloc
loc_1067b621:
    mov esi, eax
loc_1067b623:
    add esp, 4
loc_1067b626:
    test esi, esi
loc_1067b628:
    je loc_1067b640
loc_1067b62a:
    lea ecx, [esi + 048h]
loc_1067b62d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b633:
    call StringCtor
loc_1067b638:
    mov dword ptr [esi], OFFSET Vtable_ba2b5c
loc_1067b63e:
    jmp loc_1067b642
loc_1067b640:
    xor esi, esi
loc_1067b642:
    mov ecx, dword ptr [ebp + 8]
loc_1067b645:
    lea eax, [esi + 05ch]
loc_1067b648:
    push eax
loc_1067b649:
    push ecx
loc_1067b64a:
    mov dword ptr [esi + 058h], edi
loc_1067b64d:
    call CopyUniqueId
loc_1067b652:
    add esp, 8
loc_1067b655:
    pop edi
loc_1067b656:
    mov eax, esi
loc_1067b658:
    pop esi
loc_1067b659:
    pop ebp
loc_1067b65a:
    ret 4
CreateRemapScalarOnceTimed ENDP
PUBLIC CreateRemapVisibilityScalar
CreateRemapVisibilityScalar PROC
loc_1067b6c0:
    push ebp
loc_1067b6c1:
    mov ebp, esp
loc_1067b6c3:
    push esi
loc_1067b6c4:
    push edi
loc_1067b6c5:
    push 084h
loc_1067b6ca:
    mov edi, ecx
loc_1067b6cc:
    call ParticleAlloc
loc_1067b6d1:
    mov esi, eax
loc_1067b6d3:
    add esp, 4
loc_1067b6d6:
    test esi, esi
loc_1067b6d8:
    je loc_1067b6f0
loc_1067b6da:
    lea ecx, [esi + 048h]
loc_1067b6dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b6e3:
    call StringCtor
loc_1067b6e8:
    mov dword ptr [esi], OFFSET Vtable_ba2bfc
loc_1067b6ee:
    jmp loc_1067b6f2
loc_1067b6f0:
    xor esi, esi
loc_1067b6f2:
    mov ecx, dword ptr [ebp + 8]
loc_1067b6f5:
    lea eax, [esi + 05ch]
loc_1067b6f8:
    push eax
loc_1067b6f9:
    push ecx
loc_1067b6fa:
    mov dword ptr [esi + 058h], edi
loc_1067b6fd:
    call CopyUniqueId
loc_1067b702:
    add esp, 8
loc_1067b705:
    pop edi
loc_1067b706:
    mov eax, esi
loc_1067b708:
    pop esi
loc_1067b709:
    pop ebp
loc_1067b70a:
    ret 4
CreateRemapVisibilityScalar ENDP
PUBLIC CreateRemapCPVisibilityToScalar
CreateRemapCPVisibilityToScalar PROC
loc_1067b710:
    push ebp
loc_1067b711:
    mov ebp, esp
loc_1067b713:
    push esi
loc_1067b714:
    push edi
loc_1067b715:
    push 08ch
loc_1067b71a:
    mov edi, ecx
loc_1067b71c:
    call ParticleAlloc
loc_1067b721:
    mov esi, eax
loc_1067b723:
    add esp, 4
loc_1067b726:
    test esi, esi
loc_1067b728:
    je loc_1067b740
loc_1067b72a:
    lea ecx, [esi + 048h]
loc_1067b72d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b733:
    call StringCtor
loc_1067b738:
    mov dword ptr [esi], OFFSET Vtable_ba2c9c
loc_1067b73e:
    jmp loc_1067b742
loc_1067b740:
    xor esi, esi
loc_1067b742:
    mov ecx, dword ptr [ebp + 8]
loc_1067b745:
    lea eax, [esi + 05ch]
loc_1067b748:
    push eax
loc_1067b749:
    push ecx
loc_1067b74a:
    mov dword ptr [esi + 058h], edi
loc_1067b74d:
    call CopyUniqueId
loc_1067b752:
    add esp, 8
loc_1067b755:
    pop edi
loc_1067b756:
    mov eax, esi
loc_1067b758:
    pop esi
loc_1067b759:
    pop ebp
loc_1067b75a:
    ret 4
CreateRemapCPVisibilityToScalar ENDP
PUBLIC CreateRemapCPVisibilityToVector
CreateRemapCPVisibilityToVector PROC
loc_1067b760:
    push ebp
loc_1067b761:
    mov ebp, esp
loc_1067b763:
    push esi
loc_1067b764:
    push edi
loc_1067b765:
    push 09ch
loc_1067b76a:
    mov edi, ecx
loc_1067b76c:
    call ParticleAlloc
loc_1067b771:
    mov esi, eax
loc_1067b773:
    add esp, 4
loc_1067b776:
    test esi, esi
loc_1067b778:
    je loc_1067b790
loc_1067b77a:
    lea ecx, [esi + 048h]
loc_1067b77d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b783:
    call StringCtor
loc_1067b788:
    mov dword ptr [esi], OFFSET Vtable_ba2d3c
loc_1067b78e:
    jmp loc_1067b792
loc_1067b790:
    xor esi, esi
loc_1067b792:
    mov ecx, dword ptr [ebp + 8]
loc_1067b795:
    lea eax, [esi + 05ch]
loc_1067b798:
    push eax
loc_1067b799:
    push ecx
loc_1067b79a:
    mov dword ptr [esi + 058h], edi
loc_1067b79d:
    call CopyUniqueId
loc_1067b7a2:
    add esp, 8
loc_1067b7a5:
    pop edi
loc_1067b7a6:
    mov eax, esi
loc_1067b7a8:
    pop esi
loc_1067b7a9:
    pop ebp
loc_1067b7aa:
    ret 4
CreateRemapCPVisibilityToVector ENDP
PUBLIC CreateLerpScalar
CreateLerpScalar PROC
loc_1067b7b0:
    push ebp
loc_1067b7b1:
    mov ebp, esp
loc_1067b7b3:
    push esi
loc_1067b7b4:
    push edi
loc_1067b7b5:
    push 07ch
loc_1067b7ba:
    mov edi, ecx
loc_1067b7bc:
    call ParticleAlloc
loc_1067b7c1:
    mov esi, eax
loc_1067b7c3:
    add esp, 4
loc_1067b7c6:
    test esi, esi
loc_1067b7c8:
    je loc_1067b7e0
loc_1067b7ca:
    lea ecx, [esi + 048h]
loc_1067b7cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b7d3:
    call StringCtor
loc_1067b7d8:
    mov dword ptr [esi], OFFSET Vtable_ba2ddc
loc_1067b7de:
    jmp loc_1067b7e2
loc_1067b7e0:
    xor esi, esi
loc_1067b7e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067b7e5:
    lea eax, [esi + 05ch]
loc_1067b7e8:
    push eax
loc_1067b7e9:
    push ecx
loc_1067b7ea:
    mov dword ptr [esi + 058h], edi
loc_1067b7ed:
    call CopyUniqueId
loc_1067b7f2:
    add esp, 8
loc_1067b7f5:
    pop edi
loc_1067b7f6:
    mov eax, esi
loc_1067b7f8:
    pop esi
loc_1067b7f9:
    pop ebp
loc_1067b7fa:
    ret 4
CreateLerpScalar ENDP
PUBLIC CreateLerpEndCapScalar
CreateLerpEndCapScalar PROC
loc_1067b860:
    push ebp
loc_1067b861:
    mov ebp, esp
loc_1067b863:
    push esi
loc_1067b864:
    push edi
loc_1067b865:
    push 078h
loc_1067b86a:
    mov edi, ecx
loc_1067b86c:
    call ParticleAlloc
loc_1067b871:
    mov esi, eax
loc_1067b873:
    add esp, 4
loc_1067b876:
    test esi, esi
loc_1067b878:
    je loc_1067b890
loc_1067b87a:
    lea ecx, [esi + 048h]
loc_1067b87d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b883:
    call StringCtor
loc_1067b888:
    mov dword ptr [esi], OFFSET Vtable_ba2e7c
loc_1067b88e:
    jmp loc_1067b892
loc_1067b890:
    xor esi, esi
loc_1067b892:
    mov ecx, dword ptr [ebp + 8]
loc_1067b895:
    lea eax, [esi + 05ch]
loc_1067b898:
    push eax
loc_1067b899:
    push ecx
loc_1067b89a:
    mov dword ptr [esi + 058h], edi
loc_1067b89d:
    call CopyUniqueId
loc_1067b8a2:
    add esp, 8
loc_1067b8a5:
    pop edi
loc_1067b8a6:
    mov eax, esi
loc_1067b8a8:
    pop esi
loc_1067b8a9:
    pop ebp
loc_1067b8aa:
    ret 4
CreateLerpEndCapScalar ENDP
PUBLIC CreateLerpEndCapVector
CreateLerpEndCapVector PROC
loc_1067b8b0:
    push ebp
loc_1067b8b1:
    mov ebp, esp
loc_1067b8b3:
    push esi
loc_1067b8b4:
    push edi
loc_1067b8b5:
    push 080h
loc_1067b8ba:
    mov edi, ecx
loc_1067b8bc:
    call ParticleAlloc
loc_1067b8c1:
    mov esi, eax
loc_1067b8c3:
    add esp, 4
loc_1067b8c6:
    test esi, esi
loc_1067b8c8:
    je loc_1067b8e0
loc_1067b8ca:
    lea ecx, [esi + 048h]
loc_1067b8cd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b8d3:
    call StringCtor
loc_1067b8d8:
    mov dword ptr [esi], OFFSET Vtable_ba2f1c
loc_1067b8de:
    jmp loc_1067b8e2
loc_1067b8e0:
    xor esi, esi
loc_1067b8e2:
    mov ecx, dword ptr [ebp + 8]
loc_1067b8e5:
    lea eax, [esi + 05ch]
loc_1067b8e8:
    push eax
loc_1067b8e9:
    push ecx
loc_1067b8ea:
    mov dword ptr [esi + 058h], edi
loc_1067b8ed:
    call CopyUniqueId
loc_1067b8f2:
    add esp, 8
loc_1067b8f5:
    pop edi
loc_1067b8f6:
    mov eax, esi
loc_1067b8f8:
    pop esi
loc_1067b8f9:
    pop ebp
loc_1067b8fa:
    ret 4
CreateLerpEndCapVector ENDP
PUBLIC CreateLerpVector
CreateLerpVector PROC
loc_1067b960:
    push ebp
loc_1067b961:
    mov ebp, esp
loc_1067b963:
    push esi
loc_1067b964:
    push edi
loc_1067b965:
    push 084h
loc_1067b96a:
    mov edi, ecx
loc_1067b96c:
    call ParticleAlloc
loc_1067b971:
    mov esi, eax
loc_1067b973:
    add esp, 4
loc_1067b976:
    test esi, esi
loc_1067b978:
    je loc_1067b990
loc_1067b97a:
    lea ecx, [esi + 048h]
loc_1067b97d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067b983:
    call StringCtor
loc_1067b988:
    mov dword ptr [esi], OFFSET Vtable_ba2fbc
loc_1067b98e:
    jmp loc_1067b992
loc_1067b990:
    xor esi, esi
loc_1067b992:
    mov ecx, dword ptr [ebp + 8]
loc_1067b995:
    lea eax, [esi + 05ch]
loc_1067b998:
    push eax
loc_1067b999:
    push ecx
loc_1067b99a:
    mov dword ptr [esi + 058h], edi
loc_1067b99d:
    call CopyUniqueId
loc_1067b9a2:
    add esp, 8
loc_1067b9a5:
    pop edi
loc_1067b9a6:
    mov eax, esi
loc_1067b9a8:
    pop esi
loc_1067b9a9:
    pop ebp
loc_1067b9aa:
    ret 4
CreateLerpVector ENDP
PUBLIC CreateRemapSpeed
CreateRemapSpeed PROC
loc_1067ba10:
    push ebp
loc_1067ba11:
    mov ebp, esp
loc_1067ba13:
    push esi
loc_1067ba14:
    push edi
loc_1067ba15:
    push 084h
loc_1067ba1a:
    mov edi, ecx
loc_1067ba1c:
    call ParticleAlloc
loc_1067ba21:
    mov esi, eax
loc_1067ba23:
    add esp, 4
loc_1067ba26:
    test esi, esi
loc_1067ba28:
    je loc_1067ba40
loc_1067ba2a:
    lea ecx, [esi + 048h]
loc_1067ba2d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ba33:
    call StringCtor
loc_1067ba38:
    mov dword ptr [esi], OFFSET Vtable_ba305c
loc_1067ba3e:
    jmp loc_1067ba42
loc_1067ba40:
    xor esi, esi
loc_1067ba42:
    mov ecx, dword ptr [ebp + 8]
loc_1067ba45:
    lea eax, [esi + 05ch]
loc_1067ba48:
    push eax
loc_1067ba49:
    push ecx
loc_1067ba4a:
    mov dword ptr [esi + 058h], edi
loc_1067ba4d:
    call CopyUniqueId
loc_1067ba52:
    add esp, 8
loc_1067ba55:
    pop edi
loc_1067ba56:
    mov eax, esi
loc_1067ba58:
    pop esi
loc_1067ba59:
    pop ebp
loc_1067ba5a:
    ret 4
CreateRemapSpeed ENDP
PUBLIC CreateRemapVectortoCP
CreateRemapVectortoCP PROC
loc_1067ba60:
    push ebp
loc_1067ba61:
    mov ebp, esp
loc_1067ba63:
    push esi
loc_1067ba64:
    push edi
loc_1067ba65:
    push 078h
loc_1067ba6a:
    mov edi, ecx
loc_1067ba6c:
    call ParticleAlloc
loc_1067ba71:
    mov esi, eax
loc_1067ba73:
    add esp, 4
loc_1067ba76:
    test esi, esi
loc_1067ba78:
    je loc_1067ba90
loc_1067ba7a:
    lea ecx, [esi + 048h]
loc_1067ba7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067ba83:
    call StringCtor
loc_1067ba88:
    mov dword ptr [esi], OFFSET Vtable_ba30fc
loc_1067ba8e:
    jmp loc_1067ba92
loc_1067ba90:
    xor esi, esi
loc_1067ba92:
    mov ecx, dword ptr [ebp + 8]
loc_1067ba95:
    lea eax, [esi + 05ch]
loc_1067ba98:
    push eax
loc_1067ba99:
    push ecx
loc_1067ba9a:
    mov dword ptr [esi + 058h], edi
loc_1067ba9d:
    call CopyUniqueId
loc_1067baa2:
    add esp, 8
loc_1067baa5:
    pop edi
loc_1067baa6:
    mov eax, esi
loc_1067baa8:
    pop esi
loc_1067baa9:
    pop ebp
loc_1067baaa:
    ret 4
CreateRemapVectortoCP ENDP
PUBLIC CreateRemapSpeedtoCP
CreateRemapSpeedtoCP PROC
loc_1067bb10:
    push ebp
loc_1067bb11:
    mov ebp, esp
loc_1067bb13:
    push esi
loc_1067bb14:
    push edi
loc_1067bb15:
    push 088h
loc_1067bb1a:
    mov edi, ecx
loc_1067bb1c:
    call ParticleAlloc
loc_1067bb21:
    mov esi, eax
loc_1067bb23:
    add esp, 4
loc_1067bb26:
    test esi, esi
loc_1067bb28:
    je loc_1067bb40
loc_1067bb2a:
    lea ecx, [esi + 048h]
loc_1067bb2d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bb33:
    call StringCtor
loc_1067bb38:
    mov dword ptr [esi], OFFSET Vtable_ba319c
loc_1067bb3e:
    jmp loc_1067bb42
loc_1067bb40:
    xor esi, esi
loc_1067bb42:
    mov ecx, dword ptr [ebp + 8]
loc_1067bb45:
    lea eax, [esi + 05ch]
loc_1067bb48:
    push eax
loc_1067bb49:
    push ecx
loc_1067bb4a:
    mov dword ptr [esi + 058h], edi
loc_1067bb4d:
    call CopyUniqueId
loc_1067bb52:
    add esp, 8
loc_1067bb55:
    pop edi
loc_1067bb56:
    mov eax, esi
loc_1067bb58:
    pop esi
loc_1067bb59:
    pop ebp
loc_1067bb5a:
    ret 4
CreateRemapSpeedtoCP ENDP
PUBLIC CreateRemapModelVolumetoCP
CreateRemapModelVolumetoCP PROC
loc_1067bb60:
    push ebp
loc_1067bb61:
    mov ebp, esp
loc_1067bb63:
    push esi
loc_1067bb64:
    push edi
loc_1067bb65:
    push 084h
loc_1067bb6a:
    mov edi, ecx
loc_1067bb6c:
    call ParticleAlloc
loc_1067bb71:
    mov esi, eax
loc_1067bb73:
    add esp, 4
loc_1067bb76:
    test esi, esi
loc_1067bb78:
    je loc_1067bb90
loc_1067bb7a:
    lea ecx, [esi + 048h]
loc_1067bb7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bb83:
    call StringCtor
loc_1067bb88:
    mov dword ptr [esi], OFFSET Vtable_ba323c
loc_1067bb8e:
    jmp loc_1067bb92
loc_1067bb90:
    xor esi, esi
loc_1067bb92:
    mov ecx, dword ptr [ebp + 8]
loc_1067bb95:
    lea eax, [esi + 05ch]
loc_1067bb98:
    push eax
loc_1067bb99:
    push ecx
loc_1067bb9a:
    mov dword ptr [esi + 058h], edi
loc_1067bb9d:
    call CopyUniqueId
loc_1067bba2:
    add esp, 8
loc_1067bba5:
    pop edi
loc_1067bba6:
    mov eax, esi
loc_1067bba8:
    pop esi
loc_1067bba9:
    pop ebp
loc_1067bbaa:
    ret 4
CreateRemapModelVolumetoCP ENDP
PUBLIC CreateRemapBoundingVolumetoCP
CreateRemapBoundingVolumetoCP PROC
loc_1067bc10:
    push ebp
loc_1067bc11:
    mov ebp, esp
loc_1067bc13:
    push esi
loc_1067bc14:
    push edi
loc_1067bc15:
    push 080h
loc_1067bc1a:
    mov edi, ecx
loc_1067bc1c:
    call ParticleAlloc
loc_1067bc21:
    mov esi, eax
loc_1067bc23:
    add esp, 4
loc_1067bc26:
    test esi, esi
loc_1067bc28:
    je loc_1067bc40
loc_1067bc2a:
    lea ecx, [esi + 048h]
loc_1067bc2d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bc33:
    call StringCtor
loc_1067bc38:
    mov dword ptr [esi], OFFSET Vtable_ba32dc
loc_1067bc3e:
    jmp loc_1067bc42
loc_1067bc40:
    xor esi, esi
loc_1067bc42:
    mov ecx, dword ptr [ebp + 8]
loc_1067bc45:
    lea eax, [esi + 05ch]
loc_1067bc48:
    push eax
loc_1067bc49:
    push ecx
loc_1067bc4a:
    mov dword ptr [esi + 058h], edi
loc_1067bc4d:
    call CopyUniqueId
loc_1067bc52:
    add esp, 8
loc_1067bc55:
    pop edi
loc_1067bc56:
    mov eax, esi
loc_1067bc58:
    pop esi
loc_1067bc59:
    pop ebp
loc_1067bc5a:
    ret 4
CreateRemapBoundingVolumetoCP ENDP
PUBLIC CreateRemapAverageScalarValuetoCP
CreateRemapAverageScalarValuetoCP PROC
loc_1067bc60:
    push ebp
loc_1067bc61:
    mov ebp, esp
loc_1067bc63:
    push esi
loc_1067bc64:
    push edi
loc_1067bc65:
    push 084h
loc_1067bc6a:
    mov edi, ecx
loc_1067bc6c:
    call ParticleAlloc
loc_1067bc71:
    mov esi, eax
loc_1067bc73:
    add esp, 4
loc_1067bc76:
    test esi, esi
loc_1067bc78:
    je loc_1067bc90
loc_1067bc7a:
    lea ecx, [esi + 048h]
loc_1067bc7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bc83:
    call StringCtor
loc_1067bc88:
    mov dword ptr [esi], OFFSET Vtable_ba337c
loc_1067bc8e:
    jmp loc_1067bc92
loc_1067bc90:
    xor esi, esi
loc_1067bc92:
    mov ecx, dword ptr [ebp + 8]
loc_1067bc95:
    lea eax, [esi + 05ch]
loc_1067bc98:
    push eax
loc_1067bc99:
    push ecx
loc_1067bc9a:
    mov dword ptr [esi + 058h], edi
loc_1067bc9d:
    call CopyUniqueId
loc_1067bca2:
    add esp, 8
loc_1067bca5:
    pop edi
loc_1067bca6:
    mov eax, esi
loc_1067bca8:
    pop esi
loc_1067bca9:
    pop ebp
loc_1067bcaa:
    ret 4
CreateRemapAverageScalarValuetoCP ENDP
PUBLIC CreateRampCPLinearRandom
CreateRampCPLinearRandom PROC
loc_1067bcb0:
    push ebp
loc_1067bcb1:
    mov ebp, esp
loc_1067bcb3:
    push esi
loc_1067bcb4:
    push edi
loc_1067bcb5:
    push 088h
loc_1067bcba:
    mov edi, ecx
loc_1067bcbc:
    call ParticleAlloc
loc_1067bcc1:
    mov esi, eax
loc_1067bcc3:
    add esp, 4
loc_1067bcc6:
    test esi, esi
loc_1067bcc8:
    je loc_1067bce0
loc_1067bcca:
    lea ecx, [esi + 048h]
loc_1067bccd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bcd3:
    call StringCtor
loc_1067bcd8:
    mov dword ptr [esi], OFFSET Vtable_ba341c
loc_1067bcde:
    jmp loc_1067bce2
loc_1067bce0:
    xor esi, esi
loc_1067bce2:
    mov ecx, dword ptr [ebp + 8]
loc_1067bce5:
    lea eax, [esi + 05ch]
loc_1067bce8:
    push eax
loc_1067bce9:
    push ecx
loc_1067bcea:
    mov dword ptr [esi + 058h], edi
loc_1067bced:
    call CopyUniqueId
loc_1067bcf2:
    add esp, 8
loc_1067bcf5:
    pop edi
loc_1067bcf6:
    mov eax, esi
loc_1067bcf8:
    pop esi
loc_1067bcf9:
    pop ebp
loc_1067bcfa:
    ret 4
CreateRampCPLinearRandom ENDP
PUBLIC CreateRampScalarLinear
CreateRampScalarLinear PROC
loc_1067bd60:
    push ebp
loc_1067bd61:
    mov ebp, esp
loc_1067bd63:
    push esi
loc_1067bd64:
    push edi
loc_1067bd65:
    push 0c0h
loc_1067bd6a:
    mov edi, ecx
loc_1067bd6c:
    call ParticleAlloc
loc_1067bd71:
    mov esi, eax
loc_1067bd73:
    add esp, 4
loc_1067bd76:
    test esi, esi
loc_1067bd78:
    je loc_1067bd90
loc_1067bd7a:
    lea ecx, [esi + 048h]
loc_1067bd7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bd83:
    call StringCtor
loc_1067bd88:
    mov dword ptr [esi], OFFSET Vtable_ba34bc
loc_1067bd8e:
    jmp loc_1067bd92
loc_1067bd90:
    xor esi, esi
loc_1067bd92:
    mov ecx, dword ptr [ebp + 8]
loc_1067bd95:
    lea eax, [esi + 05ch]
loc_1067bd98:
    push eax
loc_1067bd99:
    push ecx
loc_1067bd9a:
    mov dword ptr [esi + 058h], edi
loc_1067bd9d:
    call CopyUniqueId
loc_1067bda2:
    add esp, 8
loc_1067bda5:
    pop edi
loc_1067bda6:
    mov eax, esi
loc_1067bda8:
    pop esi
loc_1067bda9:
    pop ebp
loc_1067bdaa:
    ret 4
CreateRampScalarLinear ENDP
PUBLIC CreateRampScalarSpline
CreateRampScalarSpline PROC
loc_1067bdb0:
    push ebp
loc_1067bdb1:
    mov ebp, esp
loc_1067bdb3:
    push esi
loc_1067bdb4:
    push edi
loc_1067bdb5:
    push 0c0h
loc_1067bdba:
    mov edi, ecx
loc_1067bdbc:
    call ParticleAlloc
loc_1067bdc1:
    mov esi, eax
loc_1067bdc3:
    add esp, 4
loc_1067bdc6:
    test esi, esi
loc_1067bdc8:
    je loc_1067bde0
loc_1067bdca:
    lea ecx, [esi + 048h]
loc_1067bdcd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bdd3:
    call StringCtor
loc_1067bdd8:
    mov dword ptr [esi], OFFSET Vtable_ba355c
loc_1067bdde:
    jmp loc_1067bde2
loc_1067bde0:
    xor esi, esi
loc_1067bde2:
    mov ecx, dword ptr [ebp + 8]
loc_1067bde5:
    lea eax, [esi + 05ch]
loc_1067bde8:
    push eax
loc_1067bde9:
    push ecx
loc_1067bdea:
    mov dword ptr [esi + 058h], edi
loc_1067bded:
    call CopyUniqueId
loc_1067bdf2:
    add esp, 8
loc_1067bdf5:
    pop edi
loc_1067bdf6:
    mov eax, esi
loc_1067bdf8:
    pop esi
loc_1067bdf9:
    pop ebp
loc_1067bdfa:
    ret 4
CreateRampScalarSpline ENDP
PUBLIC CreateRampScalarLinearSimple
CreateRampScalarLinearSimple PROC
loc_1067be80:
    push ebp
loc_1067be81:
    mov ebp, esp
loc_1067be83:
    push esi
loc_1067be84:
    push edi
loc_1067be85:
    push 0b0h
loc_1067be8a:
    mov edi, ecx
loc_1067be8c:
    call ParticleAlloc
loc_1067be91:
    mov esi, eax
loc_1067be93:
    add esp, 4
loc_1067be96:
    test esi, esi
loc_1067be98:
    je loc_1067beb0
loc_1067be9a:
    lea ecx, [esi + 048h]
loc_1067be9d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bea3:
    call StringCtor
loc_1067bea8:
    mov dword ptr [esi], OFFSET Vtable_ba35fc
loc_1067beae:
    jmp loc_1067beb2
loc_1067beb0:
    xor esi, esi
loc_1067beb2:
    mov ecx, dword ptr [ebp + 8]
loc_1067beb5:
    lea eax, [esi + 05ch]
loc_1067beb8:
    push eax
loc_1067beb9:
    push ecx
loc_1067beba:
    mov dword ptr [esi + 058h], edi
loc_1067bebd:
    call CopyUniqueId
loc_1067bec2:
    add esp, 8
loc_1067bec5:
    pop edi
loc_1067bec6:
    mov eax, esi
loc_1067bec8:
    pop esi
loc_1067bec9:
    pop ebp
loc_1067beca:
    ret 4
CreateRampScalarLinearSimple ENDP
PUBLIC CreateRampScalarSplineSimple
CreateRampScalarSplineSimple PROC
loc_1067bed0:
    push ebp
loc_1067bed1:
    mov ebp, esp
loc_1067bed3:
    push esi
loc_1067bed4:
    push edi
loc_1067bed5:
    push 0b0h
loc_1067beda:
    mov edi, ecx
loc_1067bedc:
    call ParticleAlloc
loc_1067bee1:
    mov esi, eax
loc_1067bee3:
    add esp, 4
loc_1067bee6:
    test esi, esi
loc_1067bee8:
    je loc_1067bf00
loc_1067beea:
    lea ecx, [esi + 048h]
loc_1067beed:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bef3:
    call StringCtor
loc_1067bef8:
    mov dword ptr [esi], OFFSET Vtable_ba369c
loc_1067befe:
    jmp loc_1067bf02
loc_1067bf00:
    xor esi, esi
loc_1067bf02:
    mov ecx, dword ptr [ebp + 8]
loc_1067bf05:
    lea eax, [esi + 05ch]
loc_1067bf08:
    push eax
loc_1067bf09:
    push ecx
loc_1067bf0a:
    mov dword ptr [esi + 058h], edi
loc_1067bf0d:
    call CopyUniqueId
loc_1067bf12:
    add esp, 8
loc_1067bf15:
    pop edi
loc_1067bf16:
    mov eax, esi
loc_1067bf18:
    pop esi
loc_1067bf19:
    pop ebp
loc_1067bf1a:
    ret 4
CreateRampScalarSplineSimple ENDP
PUBLIC CreateNoise
CreateNoise PROC
loc_1067bfa0:
    push ebp
loc_1067bfa1:
    mov ebp, esp
loc_1067bfa3:
    push esi
loc_1067bfa4:
    push edi
loc_1067bfa5:
    push 0a0h
loc_1067bfaa:
    mov edi, ecx
loc_1067bfac:
    call ParticleAlloc
loc_1067bfb1:
    mov esi, eax
loc_1067bfb3:
    add esp, 4
loc_1067bfb6:
    test esi, esi
loc_1067bfb8:
    je loc_1067bfd0
loc_1067bfba:
    lea ecx, [esi + 048h]
loc_1067bfbd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067bfc3:
    call StringCtor
loc_1067bfc8:
    mov dword ptr [esi], OFFSET Vtable_ba373c
loc_1067bfce:
    jmp loc_1067bfd2
loc_1067bfd0:
    xor esi, esi
loc_1067bfd2:
    mov ecx, dword ptr [ebp + 8]
loc_1067bfd5:
    lea eax, [esi + 05ch]
loc_1067bfd8:
    push eax
loc_1067bfd9:
    push ecx
loc_1067bfda:
    mov dword ptr [esi + 058h], edi
loc_1067bfdd:
    call CopyUniqueId
loc_1067bfe2:
    add esp, 8
loc_1067bfe5:
    pop edi
loc_1067bfe6:
    mov eax, esi
loc_1067bfe8:
    pop esi
loc_1067bfe9:
    pop ebp
loc_1067bfea:
    ret 4
CreateNoise ENDP
PUBLIC CreateVectorNoise
CreateVectorNoise PROC
loc_1067bff0:
    push ebp
loc_1067bff1:
    mov ebp, esp
loc_1067bff3:
    push esi
loc_1067bff4:
    push edi
loc_1067bff5:
    push 0b0h
loc_1067bffa:
    mov edi, ecx
loc_1067bffc:
    call ParticleAlloc
loc_1067c001:
    mov esi, eax
loc_1067c003:
    add esp, 4
loc_1067c006:
    test esi, esi
loc_1067c008:
    je loc_1067c020
loc_1067c00a:
    lea ecx, [esi + 048h]
loc_1067c00d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1067c013:
    call StringCtor
loc_1067c018:
    mov dword ptr [esi], OFFSET Vtable_ba37dc
loc_1067c01e:
    jmp loc_1067c022
loc_1067c020:
    xor esi, esi
loc_1067c022:
    mov ecx, dword ptr [ebp + 8]
loc_1067c025:
    lea eax, [esi + 05ch]
loc_1067c028:
    push eax
loc_1067c029:
    push ecx
loc_1067c02a:
    mov dword ptr [esi + 058h], edi
loc_1067c02d:
    call CopyUniqueId
loc_1067c032:
    add esp, 8
loc_1067c035:
    pop edi
loc_1067c036:
    mov eax, esi
loc_1067c038:
    pop esi
loc_1067c039:
    pop ebp
loc_1067c03a:
    ret 4
CreateVectorNoise ENDP
END
