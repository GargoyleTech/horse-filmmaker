.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9ce34:DWORD
EXTERN Vtable_b9ced4:DWORD
EXTERN Vtable_b9cf74:DWORD
EXTERN Vtable_b9d014:DWORD
EXTERN Vtable_b9d0b4:DWORD
EXTERN Vtable_b9d154:DWORD
EXTERN Vtable_b9d1f4:DWORD
EXTERN Vtable_b9d294:DWORD
.code
PUBLIC CreateOnModel
CreateOnModel PROC
loc_1062fa60:
    push ebp
loc_1062fa61:
    mov ebp, esp
loc_1062fa63:
    push esi
loc_1062fa64:
    push edi
loc_1062fa65:
    push 0110h
loc_1062fa6a:
    mov edi, ecx
loc_1062fa6c:
    call ParticleAlloc
loc_1062fa71:
    mov esi, eax
loc_1062fa73:
    add esp, 4
loc_1062fa76:
    test esi, esi
loc_1062fa78:
    je loc_1062fa90
loc_1062fa7a:
    lea ecx, [esi + 048h]
loc_1062fa7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062fa83:
    call StringCtor
loc_1062fa88:
    mov dword ptr [esi], OFFSET Vtable_b9ce34
loc_1062fa8e:
    jmp loc_1062fa92
loc_1062fa90:
    xor esi, esi
loc_1062fa92:
    mov ecx, dword ptr [ebp + 8]
loc_1062fa95:
    lea eax, [esi + 05ch]
loc_1062fa98:
    push eax
loc_1062fa99:
    push ecx
loc_1062fa9a:
    mov dword ptr [esi + 058h], edi
loc_1062fa9d:
    call CopyUniqueId
loc_1062faa2:
    add esp, 8
loc_1062faa5:
    pop edi
loc_1062faa6:
    mov eax, esi
loc_1062faa8:
    pop esi
loc_1062faa9:
    pop ebp
loc_1062faaa:
    ret 4
CreateOnModel ENDP
PUBLIC CreateOnModelHeight
CreateOnModelHeight PROC
loc_1062fb30:
    push ebp
loc_1062fb31:
    mov ebp, esp
loc_1062fb33:
    push esi
loc_1062fb34:
    push edi
loc_1062fb35:
    push 0104h
loc_1062fb3a:
    mov edi, ecx
loc_1062fb3c:
    call ParticleAlloc
loc_1062fb41:
    mov esi, eax
loc_1062fb43:
    add esp, 4
loc_1062fb46:
    test esi, esi
loc_1062fb48:
    je loc_1062fb60
loc_1062fb4a:
    lea ecx, [esi + 048h]
loc_1062fb4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062fb53:
    call StringCtor
loc_1062fb58:
    mov dword ptr [esi], OFFSET Vtable_b9ced4
loc_1062fb5e:
    jmp loc_1062fb62
loc_1062fb60:
    xor esi, esi
loc_1062fb62:
    mov ecx, dword ptr [ebp + 8]
loc_1062fb65:
    lea eax, [esi + 05ch]
loc_1062fb68:
    push eax
loc_1062fb69:
    push ecx
loc_1062fb6a:
    mov dword ptr [esi + 058h], edi
loc_1062fb6d:
    call CopyUniqueId
loc_1062fb72:
    add esp, 8
loc_1062fb75:
    pop edi
loc_1062fb76:
    mov eax, esi
loc_1062fb78:
    pop esi
loc_1062fb79:
    pop ebp
loc_1062fb7a:
    ret 4
CreateOnModelHeight ENDP
PUBLIC CreateHitboxClosest
CreateHitboxClosest PROC
loc_1062fc00:
    push ebp
loc_1062fc01:
    mov ebp, esp
loc_1062fc03:
    push esi
loc_1062fc04:
    push edi
loc_1062fc05:
    push 0100h
loc_1062fc0a:
    mov edi, ecx
loc_1062fc0c:
    call ParticleAlloc
loc_1062fc11:
    mov esi, eax
loc_1062fc13:
    add esp, 4
loc_1062fc16:
    test esi, esi
loc_1062fc18:
    je loc_1062fc30
loc_1062fc1a:
    lea ecx, [esi + 048h]
loc_1062fc1d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062fc23:
    call StringCtor
loc_1062fc28:
    mov dword ptr [esi], OFFSET Vtable_b9cf74
loc_1062fc2e:
    jmp loc_1062fc32
loc_1062fc30:
    xor esi, esi
loc_1062fc32:
    mov ecx, dword ptr [ebp + 8]
loc_1062fc35:
    lea eax, [esi + 05ch]
loc_1062fc38:
    push eax
loc_1062fc39:
    push ecx
loc_1062fc3a:
    mov dword ptr [esi + 058h], edi
loc_1062fc3d:
    call CopyUniqueId
loc_1062fc42:
    add esp, 8
loc_1062fc45:
    pop edi
loc_1062fc46:
    mov eax, esi
loc_1062fc48:
    pop esi
loc_1062fc49:
    pop ebp
loc_1062fc4a:
    ret 4
CreateHitboxClosest ENDP
PUBLIC CreateHitboxModel
CreateHitboxModel PROC
loc_1062fcd0:
    push ebp
loc_1062fcd1:
    mov ebp, esp
loc_1062fcd3:
    push esi
loc_1062fcd4:
    push edi
loc_1062fcd5:
    push 0110h
loc_1062fcda:
    mov edi, ecx
loc_1062fcdc:
    call ParticleAlloc
loc_1062fce1:
    mov esi, eax
loc_1062fce3:
    add esp, 4
loc_1062fce6:
    test esi, esi
loc_1062fce8:
    je loc_1062fd00
loc_1062fcea:
    lea ecx, [esi + 048h]
loc_1062fced:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062fcf3:
    call StringCtor
loc_1062fcf8:
    mov dword ptr [esi], OFFSET Vtable_b9d014
loc_1062fcfe:
    jmp loc_1062fd02
loc_1062fd00:
    xor esi, esi
loc_1062fd02:
    mov ecx, dword ptr [ebp + 8]
loc_1062fd05:
    lea eax, [esi + 05ch]
loc_1062fd08:
    push eax
loc_1062fd09:
    push ecx
loc_1062fd0a:
    mov dword ptr [esi + 058h], edi
loc_1062fd0d:
    call CopyUniqueId
loc_1062fd12:
    add esp, 8
loc_1062fd15:
    pop edi
loc_1062fd16:
    mov eax, esi
loc_1062fd18:
    pop esi
loc_1062fd19:
    pop ebp
loc_1062fd1a:
    ret 4
CreateHitboxModel ENDP
PUBLIC CreateWithinSphere
CreateWithinSphere PROC
loc_1062fda0:
    push ebp
loc_1062fda1:
    mov ebp, esp
loc_1062fda3:
    push esi
loc_1062fda4:
    push edi
loc_1062fda5:
    push 0c4h
loc_1062fdaa:
    mov edi, ecx
loc_1062fdac:
    call ParticleAlloc
loc_1062fdb1:
    mov esi, eax
loc_1062fdb3:
    add esp, 4
loc_1062fdb6:
    test esi, esi
loc_1062fdb8:
    je loc_1062fdd0
loc_1062fdba:
    lea ecx, [esi + 048h]
loc_1062fdbd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062fdc3:
    call StringCtor
loc_1062fdc8:
    mov dword ptr [esi], OFFSET Vtable_b9d0b4
loc_1062fdce:
    jmp loc_1062fdd2
loc_1062fdd0:
    xor esi, esi
loc_1062fdd2:
    mov ecx, dword ptr [ebp + 8]
loc_1062fdd5:
    lea eax, [esi + 05ch]
loc_1062fdd8:
    push eax
loc_1062fdd9:
    push ecx
loc_1062fdda:
    mov dword ptr [esi + 058h], edi
loc_1062fddd:
    call CopyUniqueId
loc_1062fde2:
    add esp, 8
loc_1062fde5:
    pop edi
loc_1062fde6:
    mov eax, esi
loc_1062fde8:
    pop esi
loc_1062fde9:
    pop ebp
loc_1062fdea:
    ret 4
CreateWithinSphere ENDP
PUBLIC CreateWithinBox
CreateWithinBox PROC
loc_1062fe70:
    push ebp
loc_1062fe71:
    mov ebp, esp
loc_1062fe73:
    push esi
loc_1062fe74:
    push edi
loc_1062fe75:
    push 090h
loc_1062fe7a:
    mov edi, ecx
loc_1062fe7c:
    call ParticleAlloc
loc_1062fe81:
    mov esi, eax
loc_1062fe83:
    add esp, 4
loc_1062fe86:
    test esi, esi
loc_1062fe88:
    je loc_1062fea0
loc_1062fe8a:
    lea ecx, [esi + 048h]
loc_1062fe8d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062fe93:
    call StringCtor
loc_1062fe98:
    mov dword ptr [esi], OFFSET Vtable_b9d154
loc_1062fe9e:
    jmp loc_1062fea2
loc_1062fea0:
    xor esi, esi
loc_1062fea2:
    mov ecx, dword ptr [ebp + 8]
loc_1062fea5:
    lea eax, [esi + 05ch]
loc_1062fea8:
    push eax
loc_1062fea9:
    push ecx
loc_1062feaa:
    mov dword ptr [esi + 058h], edi
loc_1062fead:
    call CopyUniqueId
loc_1062feb2:
    add esp, 8
loc_1062feb5:
    pop edi
loc_1062feb6:
    mov eax, esi
loc_1062feb8:
    pop esi
loc_1062feb9:
    pop ebp
loc_1062feba:
    ret 4
CreateWithinBox ENDP
PUBLIC CreatePositionOffset
CreatePositionOffset PROC
loc_1062ff40:
    push ebp
loc_1062ff41:
    mov ebp, esp
loc_1062ff43:
    push esi
loc_1062ff44:
    push edi
loc_1062ff45:
    push 090h
loc_1062ff4a:
    mov edi, ecx
loc_1062ff4c:
    call ParticleAlloc
loc_1062ff51:
    mov esi, eax
loc_1062ff53:
    add esp, 4
loc_1062ff56:
    test esi, esi
loc_1062ff58:
    je loc_1062ff70
loc_1062ff5a:
    lea ecx, [esi + 048h]
loc_1062ff5d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_1062ff63:
    call StringCtor
loc_1062ff68:
    mov dword ptr [esi], OFFSET Vtable_b9d1f4
loc_1062ff6e:
    jmp loc_1062ff72
loc_1062ff70:
    xor esi, esi
loc_1062ff72:
    mov ecx, dword ptr [ebp + 8]
loc_1062ff75:
    lea eax, [esi + 05ch]
loc_1062ff78:
    push eax
loc_1062ff79:
    push ecx
loc_1062ff7a:
    mov dword ptr [esi + 058h], edi
loc_1062ff7d:
    call CopyUniqueId
loc_1062ff82:
    add esp, 8
loc_1062ff85:
    pop edi
loc_1062ff86:
    mov eax, esi
loc_1062ff88:
    pop esi
loc_1062ff89:
    pop ebp
loc_1062ff8a:
    ret 4
CreatePositionOffset ENDP
PUBLIC CreatePositionOffsetCP
CreatePositionOffsetCP PROC
loc_10630010:
    push ebp
loc_10630011:
    mov ebp, esp
loc_10630013:
    push esi
loc_10630014:
    push edi
loc_10630015:
    push 07ch
loc_10630017:
    mov edi, ecx
loc_10630019:
    call ParticleAlloc
loc_1063001e:
    mov esi, eax
loc_10630020:
    add esp, 4
loc_10630023:
    test esi, esi
loc_10630025:
    je loc_1063003d
loc_10630027:
    lea ecx, [esi + 048h]
loc_1063002a:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10630030:
    call StringCtor
loc_10630035:
    mov dword ptr [esi], OFFSET Vtable_b9d294
loc_1063003b:
    jmp loc_1063003f
loc_1063003d:
    xor esi, esi
loc_1063003f:
    mov ecx, dword ptr [ebp + 8]
loc_10630042:
    lea eax, [esi + 05ch]
loc_10630045:
    push eax
loc_10630046:
    push ecx
loc_10630047:
    mov dword ptr [esi + 058h], edi
loc_1063004a:
    call CopyUniqueId
loc_1063004f:
    add esp, 8
loc_10630052:
    pop edi
loc_10630053:
    mov eax, esi
loc_10630055:
    pop esi
loc_10630056:
    pop ebp
loc_10630057:
    ret 4
CreatePositionOffsetCP ENDP
END
