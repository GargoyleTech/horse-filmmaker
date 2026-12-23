.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BaseVtable:DWORD
EXTERN StringCtor:NEAR
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_b9e10c:DWORD
EXTERN Vtable_b9e1ac:DWORD
EXTERN Vtable_b9e38c:DWORD
.code
PUBLIC CreateAlongPath
CreateAlongPath PROC
loc_10631240:
    push ebp
loc_10631241:
    mov ebp, esp
loc_10631243:
    push esi
loc_10631244:
    push edi
loc_10631245:
    push 08ch
loc_1063124a:
    mov edi, ecx
loc_1063124c:
    call ParticleAlloc
loc_10631251:
    mov esi, eax
loc_10631253:
    add esp, 4
loc_10631256:
    test esi, esi
loc_10631258:
    je loc_10631270
loc_1063125a:
    lea ecx, [esi + 048h]
loc_1063125d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631263:
    call StringCtor
loc_10631268:
    mov dword ptr [esi], OFFSET Vtable_b9e10c
loc_1063126e:
    jmp loc_10631272
loc_10631270:
    xor esi, esi
loc_10631272:
    mov ecx, dword ptr [ebp + 8]
loc_10631275:
    lea eax, [esi + 05ch]
loc_10631278:
    push eax
loc_10631279:
    push ecx
loc_1063127a:
    mov dword ptr [esi + 058h], edi
loc_1063127d:
    call CopyUniqueId
loc_10631282:
    add esp, 8
loc_10631285:
    pop edi
loc_10631286:
    mov eax, esi
loc_10631288:
    pop esi
loc_10631289:
    pop ebp
loc_1063128a:
    ret 4
CreateAlongPath ENDP
PUBLIC CreateMoveBetweenPoints
CreateMoveBetweenPoints PROC
loc_10631310:
    push ebp
loc_10631311:
    mov ebp, esp
loc_10631313:
    push esi
loc_10631314:
    push edi
loc_10631315:
    push 08ch
loc_1063131a:
    mov edi, ecx
loc_1063131c:
    call ParticleAlloc
loc_10631321:
    mov esi, eax
loc_10631323:
    add esp, 4
loc_10631326:
    test esi, esi
loc_10631328:
    je loc_10631340
loc_1063132a:
    lea ecx, [esi + 048h]
loc_1063132d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10631333:
    call StringCtor
loc_10631338:
    mov dword ptr [esi], OFFSET Vtable_b9e1ac
loc_1063133e:
    jmp loc_10631342
loc_10631340:
    xor esi, esi
loc_10631342:
    mov ecx, dword ptr [ebp + 8]
loc_10631345:
    lea eax, [esi + 05ch]
loc_10631348:
    push eax
loc_10631349:
    push ecx
loc_1063134a:
    mov dword ptr [esi + 058h], edi
loc_1063134d:
    call CopyUniqueId
loc_10631352:
    add esp, 8
loc_10631355:
    pop edi
loc_10631356:
    mov eax, esi
loc_10631358:
    pop esi
loc_10631359:
    pop ebp
loc_1063135a:
    ret 4
CreateMoveBetweenPoints ENDP
PUBLIC CreateInheritVelocity
CreateInheritVelocity PROC
loc_10631480:
    push ebp
loc_10631481:
    mov ebp, esp
loc_10631483:
    push esi
loc_10631484:
    push edi
loc_10631485:
    push 078h
loc_1063148a:
    mov edi, ecx
loc_1063148c:
    call ParticleAlloc
loc_10631491:
    mov esi, eax
loc_10631493:
    add esp, 4
loc_10631496:
    test esi, esi
loc_10631498:
    je loc_106314b0
loc_1063149a:
    lea ecx, [esi + 048h]
loc_1063149d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106314a3:
    call StringCtor
loc_106314a8:
    mov dword ptr [esi], OFFSET Vtable_b9e38c
loc_106314ae:
    jmp loc_106314b2
loc_106314b0:
    xor esi, esi
loc_106314b2:
    mov ecx, dword ptr [ebp + 8]
loc_106314b5:
    lea eax, [esi + 05ch]
loc_106314b8:
    push eax
loc_106314b9:
    push ecx
loc_106314ba:
    mov dword ptr [esi + 058h], edi
loc_106314bd:
    call CopyUniqueId
loc_106314c2:
    add esp, 8
loc_106314c5:
    pop edi
loc_106314c6:
    mov eax, esi
loc_106314c8:
    pop esi
loc_106314c9:
    pop ebp
loc_106314ca:
    ret 4
CreateInheritVelocity ENDP
END
