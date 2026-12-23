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
EXTERN Vtable_ba4bdc:DWORD
EXTERN Vtable_ba517c:DWORD
EXTERN Vtable_ba5adc:DWORD
EXTERN Vtable_ba607c:DWORD
.code
PUBLIC FilterLockToBone
FilterLockToBone PROC
loc_1067d300:
    push ebp
loc_1067d301:
    mov ebp, esp
loc_1067d303:
    sub esp, 0104h
loc_1067d309:
    mov eax, dword ptr [SecurityCookie]
loc_1067d30e:
    xor eax, ebp
loc_1067d310:
    mov dword ptr [ebp - 4], eax
loc_1067d313:
    push esi
loc_1067d314:
    lea ecx, [ebp - 0bch]
loc_1067d317:
    mov dword ptr [ebp - 0104h], OFFSET BaseVtable
loc_1067d321:
    call StringCtor
loc_1067d326:
    lea ecx, [ebp - 0104h]
loc_1067d32c:
    mov dword ptr [ebp - 0104h], OFFSET Vtable_ba4bdc
loc_1067d336:
    call GetFilter
loc_1067d33b:
    cmp dword ptr [ebp - 0b4h], 0
loc_1067d33f:
    mov esi, eax
loc_1067d341:
    mov dword ptr [ebp - 0104h], OFFSET BaseVtable
loc_1067d34b:
    jl loc_1067d366
loc_1067d34d:
    mov eax, dword ptr [ebp - 0bch]
loc_1067d350:
    test eax, eax
loc_1067d352:
    je loc_1067d364
loc_1067d354:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067d35a:
    mov ecx, dword ptr [ecx]
loc_1067d35c:
    mov edx, dword ptr [ecx]
loc_1067d35e:
    push eax
loc_1067d35f:
    mov eax, dword ptr [edx + 014h]
loc_1067d362:
    call eax
loc_1067d364:
    mov eax, esi
loc_1067d366:
    mov ecx, dword ptr [ebp - 4]
loc_1067d369:
    xor ecx, ebp
loc_1067d36b:
    pop esi
loc_1067d36c:
    call CheckCookie
loc_1067d371:
    mov esp, ebp
loc_1067d373:
    pop ebp
loc_1067d374:
    ret 
FilterLockToBone ENDP
PUBLIC FilterPlaceOnGround
FilterPlaceOnGround PROC
loc_1067d930:
    push ebp
loc_1067d931:
    mov ebp, esp
loc_1067d933:
    sub esp, 0120h
loc_1067d939:
    mov eax, dword ptr [SecurityCookie]
loc_1067d93e:
    xor eax, ebp
loc_1067d940:
    mov dword ptr [ebp - 4], eax
loc_1067d943:
    push esi
loc_1067d944:
    lea ecx, [ebp - 0d8h]
loc_1067d947:
    mov dword ptr [ebp - 0120h], OFFSET BaseVtable
loc_1067d951:
    call StringCtor
loc_1067d956:
    lea ecx, [ebp - 0120h]
loc_1067d95c:
    mov dword ptr [ebp - 0120h], OFFSET Vtable_ba517c
loc_1067d966:
    call GetFilter
loc_1067d96b:
    cmp dword ptr [ebp - 0d0h], 0
loc_1067d96f:
    mov esi, eax
loc_1067d971:
    mov dword ptr [ebp - 0120h], OFFSET BaseVtable
loc_1067d97b:
    jl loc_1067d996
loc_1067d97d:
    mov eax, dword ptr [ebp - 0d8h]
loc_1067d980:
    test eax, eax
loc_1067d982:
    je loc_1067d994
loc_1067d984:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067d98a:
    mov ecx, dword ptr [ecx]
loc_1067d98c:
    mov edx, dword ptr [ecx]
loc_1067d98e:
    push eax
loc_1067d98f:
    mov eax, dword ptr [edx + 014h]
loc_1067d992:
    call eax
loc_1067d994:
    mov eax, esi
loc_1067d996:
    mov ecx, dword ptr [ebp - 4]
loc_1067d999:
    xor ecx, ebp
loc_1067d99b:
    pop esi
loc_1067d99c:
    call CheckCookie
loc_1067d9a1:
    mov esp, ebp
loc_1067d9a3:
    pop ebp
loc_1067d9a4:
    ret 
FilterPlaceOnGround ENDP
PUBLIC FilterCPImpact
FilterCPImpact PROC
loc_1067e400:
    push ebp
loc_1067e401:
    mov ebp, esp
loc_1067e403:
    sub esp, 0114h
loc_1067e409:
    mov eax, dword ptr [SecurityCookie]
loc_1067e40e:
    xor eax, ebp
loc_1067e410:
    mov dword ptr [ebp - 4], eax
loc_1067e413:
    push esi
loc_1067e414:
    lea ecx, [ebp - 0cch]
loc_1067e417:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_1067e421:
    call StringCtor
loc_1067e426:
    lea ecx, [ebp - 0114h]
loc_1067e42c:
    mov dword ptr [ebp - 0114h], OFFSET Vtable_ba5adc
loc_1067e436:
    call GetFilter
loc_1067e43b:
    cmp dword ptr [ebp - 0c4h], 0
loc_1067e43f:
    mov esi, eax
loc_1067e441:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_1067e44b:
    jl loc_1067e466
loc_1067e44d:
    mov eax, dword ptr [ebp - 0cch]
loc_1067e450:
    test eax, eax
loc_1067e452:
    je loc_1067e464
loc_1067e454:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e45a:
    mov ecx, dword ptr [ecx]
loc_1067e45c:
    mov edx, dword ptr [ecx]
loc_1067e45e:
    push eax
loc_1067e45f:
    mov eax, dword ptr [edx + 014h]
loc_1067e462:
    call eax
loc_1067e464:
    mov eax, esi
loc_1067e466:
    mov ecx, dword ptr [ebp - 4]
loc_1067e469:
    xor ecx, ebp
loc_1067e46b:
    pop esi
loc_1067e46c:
    call CheckCookie
loc_1067e471:
    mov esp, ebp
loc_1067e473:
    pop ebp
loc_1067e474:
    ret 
FilterCPImpact ENDP
PUBLIC FilterCPGroundNormal
FilterCPGroundNormal PROC
loc_1067eaf0:
    push ebp
loc_1067eaf1:
    mov ebp, esp
loc_1067eaf3:
    sub esp, 0118h
loc_1067eaf9:
    mov eax, dword ptr [SecurityCookie]
loc_1067eafe:
    xor eax, ebp
loc_1067eb00:
    mov dword ptr [ebp - 4], eax
loc_1067eb03:
    push esi
loc_1067eb04:
    lea ecx, [ebp - 0d0h]
loc_1067eb07:
    mov dword ptr [ebp - 0118h], OFFSET BaseVtable
loc_1067eb11:
    call StringCtor
loc_1067eb16:
    lea ecx, [ebp - 0118h]
loc_1067eb1c:
    mov dword ptr [ebp - 0118h], OFFSET Vtable_ba607c
loc_1067eb26:
    call GetFilter
loc_1067eb2b:
    cmp dword ptr [ebp - 0c8h], 0
loc_1067eb2f:
    mov esi, eax
loc_1067eb31:
    mov dword ptr [ebp - 0118h], OFFSET BaseVtable
loc_1067eb3b:
    jl loc_1067eb56
loc_1067eb3d:
    mov eax, dword ptr [ebp - 0d0h]
loc_1067eb40:
    test eax, eax
loc_1067eb42:
    je loc_1067eb54
loc_1067eb44:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067eb4a:
    mov ecx, dword ptr [ecx]
loc_1067eb4c:
    mov edx, dword ptr [ecx]
loc_1067eb4e:
    push eax
loc_1067eb4f:
    mov eax, dword ptr [edx + 014h]
loc_1067eb52:
    call eax
loc_1067eb54:
    mov eax, esi
loc_1067eb56:
    mov ecx, dword ptr [ebp - 4]
loc_1067eb59:
    xor ecx, ebp
loc_1067eb5b:
    pop esi
loc_1067eb5c:
    call CheckCookie
loc_1067eb61:
    mov esp, ebp
loc_1067eb63:
    pop ebp
loc_1067eb64:
    ret 
FilterCPGroundNormal ENDP
END
