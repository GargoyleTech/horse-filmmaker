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
EXTERN Vtable_ba20bc:DWORD
EXTERN Vtable_ba3ebc:DWORD
EXTERN Vtable_ba463c:DWORD
EXTERN Vtable_ba50dc:DWORD
EXTERN Vtable_ba52bc:DWORD
EXTERN Vtable_ba549c:DWORD
EXTERN Vtable_ba553c:DWORD
EXTERN Vtable_ba55dc:DWORD
EXTERN Vtable_ba57bc:DWORD
EXTERN Vtable_ba585c:DWORD
EXTERN Vtable_ba5c1c:DWORD
EXTERN Vtable_ba5e9c:DWORD
EXTERN Vtable_ba61bc:DWORD
.code
PUBLIC FilterBasicMovement
FilterBasicMovement PROC
loc_1067abf0:
    push ebp
loc_1067abf1:
    mov ebp, esp
loc_1067abf3:
    sub esp, 084h
loc_1067abf9:
    mov eax, dword ptr [SecurityCookie]
loc_1067abfe:
    xor eax, ebp
loc_1067ac00:
    mov dword ptr [ebp - 4], eax
loc_1067ac03:
    push esi
loc_1067ac04:
    lea ecx, [ebp - 03ch]
loc_1067ac07:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067ac11:
    call StringCtor
loc_1067ac16:
    lea ecx, [ebp - 084h]
loc_1067ac1c:
    mov dword ptr [ebp - 084h], OFFSET Vtable_ba20bc
loc_1067ac26:
    call GetFilter
loc_1067ac2b:
    cmp dword ptr [ebp - 034h], 0
loc_1067ac2f:
    mov esi, eax
loc_1067ac31:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067ac3b:
    jl loc_1067ac56
loc_1067ac3d:
    mov eax, dword ptr [ebp - 03ch]
loc_1067ac40:
    test eax, eax
loc_1067ac42:
    je loc_1067ac54
loc_1067ac44:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067ac4a:
    mov ecx, dword ptr [ecx]
loc_1067ac4c:
    mov edx, dword ptr [ecx]
loc_1067ac4e:
    push eax
loc_1067ac4f:
    mov eax, dword ptr [edx + 014h]
loc_1067ac52:
    call eax
loc_1067ac54:
    mov eax, esi
loc_1067ac56:
    mov ecx, dword ptr [ebp - 4]
loc_1067ac59:
    xor ecx, ebp
loc_1067ac5b:
    pop esi
loc_1067ac5c:
    call CheckCookie
loc_1067ac61:
    mov esp, ebp
loc_1067ac63:
    pop ebp
loc_1067ac64:
    ret 
FilterBasicMovement ENDP
PUBLIC FilterPositionLock
FilterPositionLock PROC
loc_1067c6b0:
    push ebp
loc_1067c6b1:
    mov ebp, esp
loc_1067c6b3:
    sub esp, 0a4h
loc_1067c6b9:
    mov eax, dword ptr [SecurityCookie]
loc_1067c6be:
    xor eax, ebp
loc_1067c6c0:
    mov dword ptr [ebp - 4], eax
loc_1067c6c3:
    push esi
loc_1067c6c4:
    lea ecx, [ebp - 05ch]
loc_1067c6c7:
    mov dword ptr [ebp - 0a4h], OFFSET BaseVtable
loc_1067c6d1:
    call StringCtor
loc_1067c6d6:
    lea ecx, [ebp - 0a4h]
loc_1067c6dc:
    mov dword ptr [ebp - 0a4h], OFFSET Vtable_ba3ebc
loc_1067c6e6:
    call GetFilter
loc_1067c6eb:
    cmp dword ptr [ebp - 054h], 0
loc_1067c6ef:
    mov esi, eax
loc_1067c6f1:
    mov dword ptr [ebp - 0a4h], OFFSET BaseVtable
loc_1067c6fb:
    jl loc_1067c716
loc_1067c6fd:
    mov eax, dword ptr [ebp - 05ch]
loc_1067c700:
    test eax, eax
loc_1067c702:
    je loc_1067c714
loc_1067c704:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067c70a:
    mov ecx, dword ptr [ecx]
loc_1067c70c:
    mov edx, dword ptr [ecx]
loc_1067c70e:
    push eax
loc_1067c70f:
    mov eax, dword ptr [edx + 014h]
loc_1067c712:
    call eax
loc_1067c714:
    mov eax, esi
loc_1067c716:
    mov ecx, dword ptr [ebp - 4]
loc_1067c719:
    xor ecx, ebp
loc_1067c71b:
    pop esi
loc_1067c71c:
    call CheckCookie
loc_1067c721:
    mov esp, ebp
loc_1067c723:
    pop ebp
loc_1067c724:
    ret 
FilterPositionLock ENDP
PUBLIC FilterSetToCP
FilterSetToCP PROC
loc_1067cdf0:
    push ebp
loc_1067cdf1:
    mov ebp, esp
loc_1067cdf3:
    sub esp, 084h
loc_1067cdf9:
    mov eax, dword ptr [SecurityCookie]
loc_1067cdfe:
    xor eax, ebp
loc_1067ce00:
    mov dword ptr [ebp - 4], eax
loc_1067ce03:
    push esi
loc_1067ce04:
    lea ecx, [ebp - 03ch]
loc_1067ce07:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067ce11:
    call StringCtor
loc_1067ce16:
    lea ecx, [ebp - 084h]
loc_1067ce1c:
    mov dword ptr [ebp - 084h], OFFSET Vtable_ba463c
loc_1067ce26:
    call GetFilter
loc_1067ce2b:
    cmp dword ptr [ebp - 034h], 0
loc_1067ce2f:
    mov esi, eax
loc_1067ce31:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067ce3b:
    jl loc_1067ce56
loc_1067ce3d:
    mov eax, dword ptr [ebp - 03ch]
loc_1067ce40:
    test eax, eax
loc_1067ce42:
    je loc_1067ce54
loc_1067ce44:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067ce4a:
    mov ecx, dword ptr [ecx]
loc_1067ce4c:
    mov edx, dword ptr [ecx]
loc_1067ce4e:
    push eax
loc_1067ce4f:
    mov eax, dword ptr [edx + 014h]
loc_1067ce52:
    call eax
loc_1067ce54:
    mov eax, esi
loc_1067ce56:
    mov ecx, dword ptr [ebp - 4]
loc_1067ce59:
    xor ecx, ebp
loc_1067ce5b:
    pop esi
loc_1067ce5c:
    call CheckCookie
loc_1067ce61:
    mov esp, ebp
loc_1067ce63:
    pop ebp
loc_1067ce64:
    ret 
FilterSetToCP ENDP
PUBLIC FilterMovementMaintainOffset
FilterMovementMaintainOffset PROC
loc_1067d860:
    push ebp
loc_1067d861:
    mov ebp, esp
loc_1067d863:
    sub esp, 084h
loc_1067d869:
    mov eax, dword ptr [SecurityCookie]
loc_1067d86e:
    xor eax, ebp
loc_1067d870:
    mov dword ptr [ebp - 4], eax
loc_1067d873:
    push esi
loc_1067d874:
    lea ecx, [ebp - 03ch]
loc_1067d877:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067d881:
    call StringCtor
loc_1067d886:
    lea ecx, [ebp - 084h]
loc_1067d88c:
    mov dword ptr [ebp - 084h], OFFSET Vtable_ba50dc
loc_1067d896:
    call GetFilter
loc_1067d89b:
    cmp dword ptr [ebp - 034h], 0
loc_1067d89f:
    mov esi, eax
loc_1067d8a1:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067d8ab:
    jl loc_1067d8c6
loc_1067d8ad:
    mov eax, dword ptr [ebp - 03ch]
loc_1067d8b0:
    test eax, eax
loc_1067d8b2:
    je loc_1067d8c4
loc_1067d8b4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067d8ba:
    mov ecx, dword ptr [ecx]
loc_1067d8bc:
    mov edx, dword ptr [ecx]
loc_1067d8be:
    push eax
loc_1067d8bf:
    mov eax, dword ptr [edx + 014h]
loc_1067d8c2:
    call eax
loc_1067d8c4:
    mov eax, esi
loc_1067d8c6:
    mov ecx, dword ptr [ebp - 4]
loc_1067d8c9:
    xor ecx, ebp
loc_1067d8cb:
    pop esi
loc_1067d8cc:
    call CheckCookie
loc_1067d8d1:
    mov esp, ebp
loc_1067d8d3:
    pop ebp
loc_1067d8d4:
    ret 
FilterMovementMaintainOffset ENDP
PUBLIC FilterRestartAfterDuration
FilterRestartAfterDuration PROC
loc_1067dac0:
    push ebp
loc_1067dac1:
    mov ebp, esp
loc_1067dac3:
    sub esp, 088h
loc_1067dac9:
    mov eax, dword ptr [SecurityCookie]
loc_1067dace:
    xor eax, ebp
loc_1067dad0:
    mov dword ptr [ebp - 4], eax
loc_1067dad3:
    push esi
loc_1067dad4:
    lea ecx, [ebp - 040h]
loc_1067dad7:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1067dae1:
    call StringCtor
loc_1067dae6:
    lea ecx, [ebp - 088h]
loc_1067daec:
    mov dword ptr [ebp - 088h], OFFSET Vtable_ba52bc
loc_1067daf6:
    call GetFilter
loc_1067dafb:
    cmp dword ptr [ebp - 038h], 0
loc_1067daff:
    mov esi, eax
loc_1067db01:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1067db0b:
    jl loc_1067db26
loc_1067db0d:
    mov eax, dword ptr [ebp - 040h]
loc_1067db10:
    test eax, eax
loc_1067db12:
    je loc_1067db24
loc_1067db14:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067db1a:
    mov ecx, dword ptr [ecx]
loc_1067db1c:
    mov edx, dword ptr [ecx]
loc_1067db1e:
    push eax
loc_1067db1f:
    mov eax, dword ptr [edx + 014h]
loc_1067db22:
    call eax
loc_1067db24:
    mov eax, esi
loc_1067db26:
    mov ecx, dword ptr [ebp - 4]
loc_1067db29:
    xor ecx, ebp
loc_1067db2b:
    pop esi
loc_1067db2c:
    call CheckCookie
loc_1067db31:
    mov esp, ebp
loc_1067db33:
    pop ebp
loc_1067db34:
    ret 
FilterRestartAfterDuration ENDP
PUBLIC FilterSetControlPointRotation
FilterSetControlPointRotation PROC
loc_1067dd10:
    push ebp
loc_1067dd11:
    mov ebp, esp
loc_1067dd13:
    sub esp, 088h
loc_1067dd19:
    mov eax, dword ptr [SecurityCookie]
loc_1067dd1e:
    xor eax, ebp
loc_1067dd20:
    mov dword ptr [ebp - 4], eax
loc_1067dd23:
    push esi
loc_1067dd24:
    lea ecx, [ebp - 040h]
loc_1067dd27:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1067dd31:
    call StringCtor
loc_1067dd36:
    lea ecx, [ebp - 088h]
loc_1067dd3c:
    mov dword ptr [ebp - 088h], OFFSET Vtable_ba549c
loc_1067dd46:
    call GetFilter
loc_1067dd4b:
    cmp dword ptr [ebp - 038h], 0
loc_1067dd4f:
    mov esi, eax
loc_1067dd51:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1067dd5b:
    jl loc_1067dd76
loc_1067dd5d:
    mov eax, dword ptr [ebp - 040h]
loc_1067dd60:
    test eax, eax
loc_1067dd62:
    je loc_1067dd74
loc_1067dd64:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067dd6a:
    mov ecx, dword ptr [ecx]
loc_1067dd6c:
    mov edx, dword ptr [ecx]
loc_1067dd6e:
    push eax
loc_1067dd6f:
    mov eax, dword ptr [edx + 014h]
loc_1067dd72:
    call eax
loc_1067dd74:
    mov eax, esi
loc_1067dd76:
    mov ecx, dword ptr [ebp - 4]
loc_1067dd79:
    xor ecx, ebp
loc_1067dd7b:
    pop esi
loc_1067dd7c:
    call CheckCookie
loc_1067dd81:
    mov esp, ebp
loc_1067dd83:
    pop ebp
loc_1067dd84:
    ret 
FilterSetControlPointRotation ENDP
PUBLIC FilterMovementRotateParticleAroundAxis
FilterMovementRotateParticleAroundAxis PROC
loc_1067dde0:
    push ebp
loc_1067dde1:
    mov ebp, esp
loc_1067dde3:
    sub esp, 088h
loc_1067dde9:
    mov eax, dword ptr [SecurityCookie]
loc_1067ddee:
    xor eax, ebp
loc_1067ddf0:
    mov dword ptr [ebp - 4], eax
loc_1067ddf3:
    push esi
loc_1067ddf4:
    lea ecx, [ebp - 040h]
loc_1067ddf7:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1067de01:
    call StringCtor
loc_1067de06:
    lea ecx, [ebp - 088h]
loc_1067de0c:
    mov dword ptr [ebp - 088h], OFFSET Vtable_ba553c
loc_1067de16:
    call GetFilter
loc_1067de1b:
    cmp dword ptr [ebp - 038h], 0
loc_1067de1f:
    mov esi, eax
loc_1067de21:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1067de2b:
    jl loc_1067de46
loc_1067de2d:
    mov eax, dword ptr [ebp - 040h]
loc_1067de30:
    test eax, eax
loc_1067de32:
    je loc_1067de44
loc_1067de34:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067de3a:
    mov ecx, dword ptr [ecx]
loc_1067de3c:
    mov edx, dword ptr [ecx]
loc_1067de3e:
    push eax
loc_1067de3f:
    mov eax, dword ptr [edx + 014h]
loc_1067de42:
    call eax
loc_1067de44:
    mov eax, esi
loc_1067de46:
    mov ecx, dword ptr [ebp - 4]
loc_1067de49:
    xor ecx, ebp
loc_1067de4b:
    pop esi
loc_1067de4c:
    call CheckCookie
loc_1067de51:
    mov esp, ebp
loc_1067de53:
    pop ebp
loc_1067de54:
    ret 
FilterMovementRotateParticleAroundAxis ENDP
PUBLIC FilterRotateVector
FilterRotateVector PROC
loc_1067deb0:
    push ebp
loc_1067deb1:
    mov ebp, esp
loc_1067deb3:
    sub esp, 098h
loc_1067deb9:
    mov eax, dword ptr [SecurityCookie]
loc_1067debe:
    xor eax, ebp
loc_1067dec0:
    mov dword ptr [ebp - 4], eax
loc_1067dec3:
    push esi
loc_1067dec4:
    lea ecx, [ebp - 050h]
loc_1067dec7:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1067ded1:
    call StringCtor
loc_1067ded6:
    lea ecx, [ebp - 098h]
loc_1067dedc:
    mov dword ptr [ebp - 098h], OFFSET Vtable_ba55dc
loc_1067dee6:
    call GetFilter
loc_1067deeb:
    cmp dword ptr [ebp - 048h], 0
loc_1067deef:
    mov esi, eax
loc_1067def1:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1067defb:
    jl loc_1067df16
loc_1067defd:
    mov eax, dword ptr [ebp - 050h]
loc_1067df00:
    test eax, eax
loc_1067df02:
    je loc_1067df14
loc_1067df04:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067df0a:
    mov ecx, dword ptr [ecx]
loc_1067df0c:
    mov edx, dword ptr [ecx]
loc_1067df0e:
    push eax
loc_1067df0f:
    mov eax, dword ptr [edx + 014h]
loc_1067df12:
    call eax
loc_1067df14:
    mov eax, esi
loc_1067df16:
    mov ecx, dword ptr [ebp - 4]
loc_1067df19:
    xor ecx, ebp
loc_1067df1b:
    pop esi
loc_1067df1c:
    call CheckCookie
loc_1067df21:
    mov esp, ebp
loc_1067df23:
    pop ebp
loc_1067df24:
    ret 
FilterRotateVector ENDP
PUBLIC FilterMaintainSequentialPath
FilterMaintainSequentialPath PROC
loc_1067e100:
    push ebp
loc_1067e101:
    mov ebp, esp
loc_1067e103:
    sub esp, 098h
loc_1067e109:
    mov eax, dword ptr [SecurityCookie]
loc_1067e10e:
    xor eax, ebp
loc_1067e110:
    mov dword ptr [ebp - 4], eax
loc_1067e113:
    push esi
loc_1067e114:
    lea ecx, [ebp - 050h]
loc_1067e117:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1067e121:
    call StringCtor
loc_1067e126:
    lea ecx, [ebp - 098h]
loc_1067e12c:
    mov dword ptr [ebp - 098h], OFFSET Vtable_ba57bc
loc_1067e136:
    call GetFilter
loc_1067e13b:
    cmp dword ptr [ebp - 048h], 0
loc_1067e13f:
    mov esi, eax
loc_1067e141:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1067e14b:
    jl loc_1067e166
loc_1067e14d:
    mov eax, dword ptr [ebp - 050h]
loc_1067e150:
    test eax, eax
loc_1067e152:
    je loc_1067e164
loc_1067e154:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e15a:
    mov ecx, dword ptr [ecx]
loc_1067e15c:
    mov edx, dword ptr [ecx]
loc_1067e15e:
    push eax
loc_1067e15f:
    mov eax, dword ptr [edx + 014h]
loc_1067e162:
    call eax
loc_1067e164:
    mov eax, esi
loc_1067e166:
    mov ecx, dword ptr [ebp - 4]
loc_1067e169:
    xor ecx, ebp
loc_1067e16b:
    pop esi
loc_1067e16c:
    call CheckCookie
loc_1067e171:
    mov esp, ebp
loc_1067e173:
    pop ebp
loc_1067e174:
    ret 
FilterMaintainSequentialPath ENDP
PUBLIC FilterLockToSavedSequentialPath
FilterLockToSavedSequentialPath PROC
loc_1067e1d0:
    push ebp
loc_1067e1d1:
    mov ebp, esp
loc_1067e1d3:
    sub esp, 098h
loc_1067e1d9:
    mov eax, dword ptr [SecurityCookie]
loc_1067e1de:
    xor eax, ebp
loc_1067e1e0:
    mov dword ptr [ebp - 4], eax
loc_1067e1e3:
    push esi
loc_1067e1e4:
    lea ecx, [ebp - 050h]
loc_1067e1e7:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1067e1f1:
    call StringCtor
loc_1067e1f6:
    lea ecx, [ebp - 098h]
loc_1067e1fc:
    mov dword ptr [ebp - 098h], OFFSET Vtable_ba585c
loc_1067e206:
    call GetFilter
loc_1067e20b:
    cmp dword ptr [ebp - 048h], 0
loc_1067e20f:
    mov esi, eax
loc_1067e211:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1067e21b:
    jl loc_1067e236
loc_1067e21d:
    mov eax, dword ptr [ebp - 050h]
loc_1067e220:
    test eax, eax
loc_1067e222:
    je loc_1067e234
loc_1067e224:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e22a:
    mov ecx, dword ptr [ecx]
loc_1067e22c:
    mov edx, dword ptr [ecx]
loc_1067e22e:
    push eax
loc_1067e22f:
    mov eax, dword ptr [edx + 014h]
loc_1067e232:
    call eax
loc_1067e234:
    mov eax, esi
loc_1067e236:
    mov ecx, dword ptr [ebp - 4]
loc_1067e239:
    xor ecx, ebp
loc_1067e23b:
    pop esi
loc_1067e23c:
    call CheckCookie
loc_1067e241:
    mov esp, ebp
loc_1067e243:
    pop ebp
loc_1067e244:
    ret 
FilterLockToSavedSequentialPath ENDP
PUBLIC FilterRemapCPtoVector
FilterRemapCPtoVector PROC
loc_1067e590:
    push ebp
loc_1067e591:
    mov ebp, esp
loc_1067e593:
    sub esp, 0c0h
loc_1067e599:
    mov eax, dword ptr [SecurityCookie]
loc_1067e59e:
    xor eax, ebp
loc_1067e5a0:
    mov dword ptr [ebp - 4], eax
loc_1067e5a3:
    push esi
loc_1067e5a4:
    lea ecx, [ebp - 078h]
loc_1067e5a7:
    mov dword ptr [ebp - 0c0h], OFFSET BaseVtable
loc_1067e5b1:
    call StringCtor
loc_1067e5b6:
    lea ecx, [ebp - 0c0h]
loc_1067e5bc:
    mov dword ptr [ebp - 0c0h], OFFSET Vtable_ba5c1c
loc_1067e5c6:
    call GetFilter
loc_1067e5cb:
    cmp dword ptr [ebp - 070h], 0
loc_1067e5cf:
    mov esi, eax
loc_1067e5d1:
    mov dword ptr [ebp - 0c0h], OFFSET BaseVtable
loc_1067e5db:
    jl loc_1067e5f6
loc_1067e5dd:
    mov eax, dword ptr [ebp - 078h]
loc_1067e5e0:
    test eax, eax
loc_1067e5e2:
    je loc_1067e5f4
loc_1067e5e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e5ea:
    mov ecx, dword ptr [ecx]
loc_1067e5ec:
    mov edx, dword ptr [ecx]
loc_1067e5ee:
    push eax
loc_1067e5ef:
    mov eax, dword ptr [edx + 014h]
loc_1067e5f2:
    call eax
loc_1067e5f4:
    mov eax, esi
loc_1067e5f6:
    mov ecx, dword ptr [ebp - 4]
loc_1067e5f9:
    xor ecx, ebp
loc_1067e5fb:
    pop esi
loc_1067e5fc:
    call CheckCookie
loc_1067e601:
    mov esp, ebp
loc_1067e603:
    pop ebp
loc_1067e604:
    ret 
FilterRemapCPtoVector ENDP
PUBLIC FilterRemapDirectionToCPToVector
FilterRemapDirectionToCPToVector PROC
loc_1067e8a0:
    push ebp
loc_1067e8a1:
    mov ebp, esp
loc_1067e8a3:
    sub esp, 090h
loc_1067e8a9:
    mov eax, dword ptr [SecurityCookie]
loc_1067e8ae:
    xor eax, ebp
loc_1067e8b0:
    mov dword ptr [ebp - 4], eax
loc_1067e8b3:
    push esi
loc_1067e8b4:
    lea ecx, [ebp - 048h]
loc_1067e8b7:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_1067e8c1:
    call StringCtor
loc_1067e8c6:
    lea ecx, [ebp - 090h]
loc_1067e8cc:
    mov dword ptr [ebp - 090h], OFFSET Vtable_ba5e9c
loc_1067e8d6:
    call GetFilter
loc_1067e8db:
    cmp dword ptr [ebp - 040h], 0
loc_1067e8df:
    mov esi, eax
loc_1067e8e1:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_1067e8eb:
    jl loc_1067e906
loc_1067e8ed:
    mov eax, dword ptr [ebp - 048h]
loc_1067e8f0:
    test eax, eax
loc_1067e8f2:
    je loc_1067e904
loc_1067e8f4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e8fa:
    mov ecx, dword ptr [ecx]
loc_1067e8fc:
    mov edx, dword ptr [ecx]
loc_1067e8fe:
    push eax
loc_1067e8ff:
    mov eax, dword ptr [edx + 014h]
loc_1067e902:
    call eax
loc_1067e904:
    mov eax, esi
loc_1067e906:
    mov ecx, dword ptr [ebp - 4]
loc_1067e909:
    xor ecx, ebp
loc_1067e90b:
    pop esi
loc_1067e90c:
    call CheckCookie
loc_1067e911:
    mov esp, ebp
loc_1067e913:
    pop ebp
loc_1067e914:
    ret 
FilterRemapDirectionToCPToVector ENDP
PUBLIC FilterSpin
FilterSpin PROC
loc_1067ec80:
    push ebp
loc_1067ec81:
    mov ebp, esp
loc_1067ec83:
    sub esp, 084h
loc_1067ec89:
    mov eax, dword ptr [SecurityCookie]
loc_1067ec8e:
    xor eax, ebp
loc_1067ec90:
    mov dword ptr [ebp - 4], eax
loc_1067ec93:
    push esi
loc_1067ec94:
    lea ecx, [ebp - 03ch]
loc_1067ec97:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067eca1:
    call StringCtor
loc_1067eca6:
    lea ecx, [ebp - 084h]
loc_1067ecac:
    mov dword ptr [ebp - 084h], OFFSET Vtable_ba61bc
loc_1067ecb6:
    call GetFilter
loc_1067ecbb:
    cmp dword ptr [ebp - 034h], 0
loc_1067ecbf:
    mov esi, eax
loc_1067ecc1:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1067eccb:
    jl loc_1067ece6
loc_1067eccd:
    mov eax, dword ptr [ebp - 03ch]
loc_1067ecd0:
    test eax, eax
loc_1067ecd2:
    je loc_1067ece4
loc_1067ecd4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067ecda:
    mov ecx, dword ptr [ecx]
loc_1067ecdc:
    mov edx, dword ptr [ecx]
loc_1067ecde:
    push eax
loc_1067ecdf:
    mov eax, dword ptr [edx + 014h]
loc_1067ece2:
    call eax
loc_1067ece4:
    mov eax, esi
loc_1067ece6:
    mov ecx, dword ptr [ebp - 4]
loc_1067ece9:
    xor ecx, ebp
loc_1067eceb:
    pop esi
loc_1067ecec:
    call CheckCookie
loc_1067ecf1:
    mov esp, ebp
loc_1067ecf3:
    pop ebp
loc_1067ecf4:
    ret 
FilterSpin ENDP
END
