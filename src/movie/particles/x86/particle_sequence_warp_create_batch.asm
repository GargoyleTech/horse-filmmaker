.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9dd4c:DWORD
EXTERN Vtable_b9ddec:DWORD
EXTERN Vtable_b9de8c:DWORD
EXTERN Vtable_b9df2c:DWORD
EXTERN Vtable_b9dfcc:DWORD
EXTERN Vtable_b9e24c:DWORD
EXTERN Vtable_b9e2ec:DWORD
.code
PUBLIC CreateRandomTrailLength
CreateRandomTrailLength PROC
loc_10630e00:
    push ebp
loc_10630e01:
    mov ebp, esp
loc_10630e03:
    push esi
loc_10630e04:
    push edi
loc_10630e05:
    push 07ch
loc_10630e0a:
    mov edi, ecx
loc_10630e0c:
    call ParticleAlloc
loc_10630e11:
    mov esi, eax
loc_10630e13:
    add esp, 4
loc_10630e16:
    test esi, esi
loc_10630e18:
    je loc_10630e30
loc_10630e1a:
    lea ecx, [esi + 048h]
loc_10630e1d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630e23:
    call StringCtor
loc_10630e28:
    mov dword ptr [esi], OFFSET Vtable_b9dd4c
loc_10630e2e:
    jmp loc_10630e32
loc_10630e30:
    xor esi, esi
loc_10630e32:
    mov ecx, dword ptr [ebp + 8]
loc_10630e35:
    lea eax, [esi + 05ch]
loc_10630e38:
    push eax
loc_10630e39:
    push ecx
loc_10630e3a:
    mov dword ptr [esi + 058h], edi
loc_10630e3d:
    call CopyUniqueId
loc_10630e42:
    add esp, 8
loc_10630e45:
    pop edi
loc_10630e46:
    mov eax, esi
loc_10630e48:
    pop esi
loc_10630e49:
    pop ebp
loc_10630e4a:
    ret 4
CreateRandomTrailLength ENDP
PUBLIC CreateRandomSequence
CreateRandomSequence PROC
loc_10630ec0:
    push ebp
loc_10630ec1:
    mov ebp, esp
loc_10630ec3:
    push esi
loc_10630ec4:
    push edi
loc_10630ec5:
    push 07ch
loc_10630eca:
    mov edi, ecx
loc_10630ecc:
    call ParticleAlloc
loc_10630ed1:
    mov esi, eax
loc_10630ed3:
    add esp, 4
loc_10630ed6:
    test esi, esi
loc_10630ed8:
    je loc_10630ef0
loc_10630eda:
    lea ecx, [esi + 048h]
loc_10630edd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630ee3:
    call StringCtor
loc_10630ee8:
    mov dword ptr [esi], OFFSET Vtable_b9ddec
loc_10630eee:
    jmp loc_10630ef2
loc_10630ef0:
    xor esi, esi
loc_10630ef2:
    mov ecx, dword ptr [ebp + 8]
loc_10630ef5:
    lea eax, [esi + 05ch]
loc_10630ef8:
    push eax
loc_10630ef9:
    push ecx
loc_10630efa:
    mov dword ptr [esi + 058h], edi
loc_10630efd:
    call CopyUniqueId
loc_10630f02:
    add esp, 8
loc_10630f05:
    pop edi
loc_10630f06:
    mov eax, esi
loc_10630f08:
    pop esi
loc_10630f09:
    pop ebp
loc_10630f0a:
    ret 4
CreateRandomSequence ENDP
PUBLIC CreateSequenceFromCP
CreateSequenceFromCP PROC
loc_10630f80:
    push ebp
loc_10630f81:
    mov ebp, esp
loc_10630f83:
    push esi
loc_10630f84:
    push edi
loc_10630f85:
    push 084h
loc_10630f8a:
    mov edi, ecx
loc_10630f8c:
    call ParticleAlloc
loc_10630f91:
    mov esi, eax
loc_10630f93:
    add esp, 4
loc_10630f96:
    test esi, esi
loc_10630f98:
    je loc_10630fb0
loc_10630f9a:
    lea ecx, [esi + 048h]
loc_10630f9d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630fa3:
    call StringCtor
loc_10630fa8:
    mov dword ptr [esi], OFFSET Vtable_b9de8c
loc_10630fae:
    jmp loc_10630fb2
loc_10630fb0:
    xor esi, esi
loc_10630fb2:
    mov ecx, dword ptr [ebp + 8]
loc_10630fb5:
    lea eax, [esi + 05ch]
loc_10630fb8:
    push eax
loc_10630fb9:
    push ecx
loc_10630fba:
    mov dword ptr [esi + 058h], edi
loc_10630fbd:
    call CopyUniqueId
loc_10630fc2:
    add esp, 8
loc_10630fc5:
    pop edi
loc_10630fc6:
    mov eax, esi
loc_10630fc8:
    pop esi
loc_10630fc9:
    pop ebp
loc_10630fca:
    ret 4
CreateSequenceFromCP ENDP
PUBLIC CreateRandomModelSequence
CreateRandomModelSequence PROC
loc_10631050:
    push ebp
loc_10631051:
    mov ebp, esp
loc_10631053:
    push esi
loc_10631054:
    push edi
loc_10631055:
    push 0274h
loc_1063105a:
    mov edi, ecx
loc_1063105c:
    call ParticleAlloc
loc_10631061:
    mov esi, eax
loc_10631063:
    add esp, 4
loc_10631066:
    test esi, esi
loc_10631068:
    je loc_10631080
loc_1063106a:
    lea ecx, [esi + 048h]
loc_1063106d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631073:
    call StringCtor
loc_10631078:
    mov dword ptr [esi], OFFSET Vtable_b9df2c
loc_1063107e:
    jmp loc_10631082
loc_10631080:
    xor esi, esi
loc_10631082:
    mov ecx, dword ptr [ebp + 8]
loc_10631085:
    lea eax, [esi + 05ch]
loc_10631088:
    push eax
loc_10631089:
    push ecx
loc_1063108a:
    mov dword ptr [esi + 058h], edi
loc_1063108d:
    call CopyUniqueId
loc_10631092:
    add esp, 8
loc_10631095:
    pop edi
loc_10631096:
    mov eax, esi
loc_10631098:
    pop esi
loc_10631099:
    pop ebp
loc_1063109a:
    ret 4
CreateRandomModelSequence ENDP
PUBLIC CreatePositionWarp
CreatePositionWarp PROC
loc_10631120:
    push ebp
loc_10631121:
    mov ebp, esp
loc_10631123:
    push esi
loc_10631124:
    push edi
loc_10631125:
    push 098h
loc_1063112a:
    mov edi, ecx
loc_1063112c:
    call ParticleAlloc
loc_10631131:
    mov esi, eax
loc_10631133:
    add esp, 4
loc_10631136:
    test esi, esi
loc_10631138:
    je loc_10631150
loc_1063113a:
    lea ecx, [esi + 048h]
loc_1063113d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631143:
    call StringCtor
loc_10631148:
    mov dword ptr [esi], OFFSET Vtable_b9dfcc
loc_1063114e:
    jmp loc_10631152
loc_10631150:
    xor esi, esi
loc_10631152:
    mov ecx, dword ptr [ebp + 8]
loc_10631155:
    lea eax, [esi + 05ch]
loc_10631158:
    push eax
loc_10631159:
    push ecx
loc_1063115a:
    mov dword ptr [esi + 058h], edi
loc_1063115d:
    call CopyUniqueId
loc_10631162:
    add esp, 8
loc_10631165:
    pop edi
loc_10631166:
    mov eax, esi
loc_10631168:
    pop esi
loc_10631169:
    pop ebp
loc_1063116a:
    ret 4
CreatePositionWarp ENDP
PUBLIC CreateRemapScalar
CreateRemapScalar PROC
loc_106313e0:
    push ebp
loc_106313e1:
    mov ebp, esp
loc_106313e3:
    push esi
loc_106313e4:
    push edi
loc_106313e5:
    push 094h
loc_106313ea:
    mov edi, ecx
loc_106313ec:
    call ParticleAlloc
loc_106313f1:
    mov esi, eax
loc_106313f3:
    add esp, 4
loc_106313f6:
    test esi, esi
loc_106313f8:
    je loc_10631410
loc_106313fa:
    lea ecx, [esi + 048h]
loc_106313fd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631403:
    call StringCtor
loc_10631408:
    mov dword ptr [esi], OFFSET Vtable_b9e24c
loc_1063140e:
    jmp loc_10631412
loc_10631410:
    xor esi, esi
loc_10631412:
    mov ecx, dword ptr [ebp + 8]
loc_10631415:
    lea eax, [esi + 05ch]
loc_10631418:
    push eax
loc_10631419:
    push ecx
loc_1063141a:
    mov dword ptr [esi + 058h], edi
loc_1063141d:
    call CopyUniqueId
loc_10631422:
    add esp, 8
loc_10631425:
    pop edi
loc_10631426:
    mov eax, esi
loc_10631428:
    pop esi
loc_10631429:
    pop ebp
loc_1063142a:
    ret 4
CreateRemapScalar ENDP
PUBLIC CreateRemapParticleCountToScalar
CreateRemapParticleCountToScalar PROC
loc_10631430:
    push ebp
loc_10631431:
    mov ebp, esp
loc_10631433:
    push esi
loc_10631434:
    push edi
loc_10631435:
    push 08ch
loc_1063143a:
    mov edi, ecx
loc_1063143c:
    call ParticleAlloc
loc_10631441:
    mov esi, eax
loc_10631443:
    add esp, 4
loc_10631446:
    test esi, esi
loc_10631448:
    je loc_10631460
loc_1063144a:
    lea ecx, [esi + 048h]
loc_1063144d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631453:
    call StringCtor
loc_10631458:
    mov dword ptr [esi], OFFSET Vtable_b9e2ec
loc_1063145e:
    jmp loc_10631462
loc_10631460:
    xor esi, esi
loc_10631462:
    mov ecx, dword ptr [ebp + 8]
loc_10631465:
    lea eax, [esi + 05ch]
loc_10631468:
    push eax
loc_10631469:
    push ecx
loc_1063146a:
    mov dword ptr [esi + 058h], edi
loc_1063146d:
    call CopyUniqueId
loc_10631472:
    add esp, 8
loc_10631475:
    pop edi
loc_10631476:
    mov eax, esi
loc_10631478:
    pop esi
loc_10631479:
    pop ebp
loc_1063147a:
    ret 4
CreateRemapParticleCountToScalar ENDP
END
