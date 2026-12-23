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
EXTERN Vtable_b9cbb4:DWORD
EXTERN Vtable_b9cc54:DWORD
EXTERN Vtable_b9ccf4:DWORD
EXTERN Vtable_b9cd94:DWORD
EXTERN Vtable_b9d0b4:DWORD
EXTERN Vtable_b9d154:DWORD
EXTERN Vtable_b9d1f4:DWORD
EXTERN Vtable_b9d334:DWORD
EXTERN Vtable_b9d3d4:DWORD
EXTERN Vtable_b9d474:DWORD
EXTERN Vtable_b9d5b4:DWORD
EXTERN Vtable_b9d654:DWORD
EXTERN Vtable_b9d6f4:DWORD
EXTERN Vtable_b9d794:DWORD
EXTERN Vtable_b9d974:DWORD
EXTERN Vtable_b9da14:DWORD
EXTERN Vtable_b9dabc:DWORD
EXTERN Vtable_b9db64:DWORD
EXTERN Vtable_b9de8c:DWORD
EXTERN Vtable_b9df2c:DWORD
EXTERN Vtable_b9dfcc:DWORD
EXTERN Vtable_b9e10c:DWORD
EXTERN Vtable_b9e1ac:DWORD
EXTERN Vtable_b9e42c:DWORD
EXTERN Vtable_b9e4cc:DWORD
EXTERN Vtable_b9e60c:DWORD
EXTERN Vtable_b9e7ec:DWORD
EXTERN Vtable_b9ebac:DWORD
EXTERN Vtable_b9eecc:DWORD
EXTERN Vtable_b9ef6c:DWORD
EXTERN Vtable_b9f0ac:DWORD
EXTERN Vtable_b9f14c:DWORD
EXTERN Vtable_b9f1ec:DWORD
EXTERN Vtable_b9f32c:DWORD
EXTERN Vtable_b9f46c:DWORD
EXTERN Vtable_b9f50c:DWORD
.code
PUBLIC FilterRingWave
FilterRingWave PROC
loc_1062f770:
    push ebp
loc_1062f771:
    mov ebp, esp
loc_1062f773:
    sub esp, 0a4h
loc_1062f779:
    mov eax, dword ptr [SecurityCookie]
loc_1062f77e:
    xor eax, ebp
loc_1062f780:
    mov dword ptr [ebp - 4], eax
loc_1062f783:
    push esi
loc_1062f784:
    lea ecx, [ebp - 05ch]
loc_1062f787:
    mov dword ptr [ebp - 0a4h], OFFSET BaseVtable
loc_1062f791:
    call StringCtor
loc_1062f796:
    lea ecx, [ebp - 0a4h]
loc_1062f79c:
    mov dword ptr [ebp - 0a4h], OFFSET Vtable_b9cbb4
loc_1062f7a6:
    call GetFilter
loc_1062f7ab:
    cmp dword ptr [ebp - 054h], 0
loc_1062f7af:
    mov esi, eax
loc_1062f7b1:
    mov dword ptr [ebp - 0a4h], OFFSET BaseVtable
loc_1062f7bb:
    jl loc_1062f7d6
loc_1062f7bd:
    mov eax, dword ptr [ebp - 05ch]
loc_1062f7c0:
    test eax, eax
loc_1062f7c2:
    je loc_1062f7d4
loc_1062f7c4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062f7ca:
    mov ecx, dword ptr [ecx]
loc_1062f7cc:
    mov edx, dword ptr [ecx]
loc_1062f7ce:
    push eax
loc_1062f7cf:
    mov eax, dword ptr [edx + 014h]
loc_1062f7d2:
    call eax
loc_1062f7d4:
    mov eax, esi
loc_1062f7d6:
    mov ecx, dword ptr [ebp - 4]
loc_1062f7d9:
    xor ecx, ebp
loc_1062f7db:
    pop esi
loc_1062f7dc:
    call CheckCookie
loc_1062f7e1:
    mov esp, ebp
loc_1062f7e3:
    pop ebp
loc_1062f7e4:
    ret 
FilterRingWave ENDP
PUBLIC FilterCreateSpiralSphere
FilterCreateSpiralSphere PROC
loc_1062f840:
    push ebp
loc_1062f841:
    mov ebp, esp
loc_1062f843:
    sub esp, 090h
loc_1062f849:
    mov eax, dword ptr [SecurityCookie]
loc_1062f84e:
    xor eax, ebp
loc_1062f850:
    mov dword ptr [ebp - 4], eax
loc_1062f853:
    push esi
loc_1062f854:
    lea ecx, [ebp - 048h]
loc_1062f857:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_1062f861:
    call StringCtor
loc_1062f866:
    lea ecx, [ebp - 090h]
loc_1062f86c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9cc54
loc_1062f876:
    call GetFilter
loc_1062f87b:
    cmp dword ptr [ebp - 040h], 0
loc_1062f87f:
    mov esi, eax
loc_1062f881:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_1062f88b:
    jl loc_1062f8a6
loc_1062f88d:
    mov eax, dword ptr [ebp - 048h]
loc_1062f890:
    test eax, eax
loc_1062f892:
    je loc_1062f8a4
loc_1062f894:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062f89a:
    mov ecx, dword ptr [ecx]
loc_1062f89c:
    mov edx, dword ptr [ecx]
loc_1062f89e:
    push eax
loc_1062f89f:
    mov eax, dword ptr [edx + 014h]
loc_1062f8a2:
    call eax
loc_1062f8a4:
    mov eax, esi
loc_1062f8a6:
    mov ecx, dword ptr [ebp - 4]
loc_1062f8a9:
    xor ecx, ebp
loc_1062f8ab:
    pop esi
loc_1062f8ac:
    call CheckCookie
loc_1062f8b1:
    mov esp, ebp
loc_1062f8b3:
    pop ebp
loc_1062f8b4:
    ret 
FilterCreateSpiralSphere ENDP
PUBLIC FilterCreateInEpitrochoid
FilterCreateInEpitrochoid PROC
loc_1062f910:
    push ebp
loc_1062f911:
    mov ebp, esp
loc_1062f913:
    sub esp, 098h
loc_1062f919:
    mov eax, dword ptr [SecurityCookie]
loc_1062f91e:
    xor eax, ebp
loc_1062f920:
    mov dword ptr [ebp - 4], eax
loc_1062f923:
    push esi
loc_1062f924:
    lea ecx, [ebp - 050h]
loc_1062f927:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1062f931:
    call StringCtor
loc_1062f936:
    lea ecx, [ebp - 098h]
loc_1062f93c:
    mov dword ptr [ebp - 098h], OFFSET Vtable_b9ccf4
loc_1062f946:
    call GetFilter
loc_1062f94b:
    cmp dword ptr [ebp - 048h], 0
loc_1062f94f:
    mov esi, eax
loc_1062f951:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_1062f95b:
    jl loc_1062f976
loc_1062f95d:
    mov eax, dword ptr [ebp - 050h]
loc_1062f960:
    test eax, eax
loc_1062f962:
    je loc_1062f974
loc_1062f964:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062f96a:
    mov ecx, dword ptr [ecx]
loc_1062f96c:
    mov edx, dword ptr [ecx]
loc_1062f96e:
    push eax
loc_1062f96f:
    mov eax, dword ptr [edx + 014h]
loc_1062f972:
    call eax
loc_1062f974:
    mov eax, esi
loc_1062f976:
    mov ecx, dword ptr [ebp - 4]
loc_1062f979:
    xor ecx, ebp
loc_1062f97b:
    pop esi
loc_1062f97c:
    call CheckCookie
loc_1062f981:
    mov esp, ebp
loc_1062f983:
    pop ebp
loc_1062f984:
    ret 
FilterCreateInEpitrochoid ENDP
PUBLIC FilterCreatePhyllotaxis
FilterCreatePhyllotaxis PROC
loc_1062f9e0:
    push ebp
loc_1062f9e1:
    mov ebp, esp
loc_1062f9e3:
    sub esp, 0a8h
loc_1062f9e9:
    mov eax, dword ptr [SecurityCookie]
loc_1062f9ee:
    xor eax, ebp
loc_1062f9f0:
    mov dword ptr [ebp - 4], eax
loc_1062f9f3:
    push esi
loc_1062f9f4:
    lea ecx, [ebp - 060h]
loc_1062f9f7:
    mov dword ptr [ebp - 0a8h], OFFSET BaseVtable
loc_1062fa01:
    call StringCtor
loc_1062fa06:
    lea ecx, [ebp - 0a8h]
loc_1062fa0c:
    mov dword ptr [ebp - 0a8h], OFFSET Vtable_b9cd94
loc_1062fa16:
    call GetFilter
loc_1062fa1b:
    cmp dword ptr [ebp - 058h], 0
loc_1062fa1f:
    mov esi, eax
loc_1062fa21:
    mov dword ptr [ebp - 0a8h], OFFSET BaseVtable
loc_1062fa2b:
    jl loc_1062fa46
loc_1062fa2d:
    mov eax, dword ptr [ebp - 060h]
loc_1062fa30:
    test eax, eax
loc_1062fa32:
    je loc_1062fa44
loc_1062fa34:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062fa3a:
    mov ecx, dword ptr [ecx]
loc_1062fa3c:
    mov edx, dword ptr [ecx]
loc_1062fa3e:
    push eax
loc_1062fa3f:
    mov eax, dword ptr [edx + 014h]
loc_1062fa42:
    call eax
loc_1062fa44:
    mov eax, esi
loc_1062fa46:
    mov ecx, dword ptr [ebp - 4]
loc_1062fa49:
    xor ecx, ebp
loc_1062fa4b:
    pop esi
loc_1062fa4c:
    call CheckCookie
loc_1062fa51:
    mov esp, ebp
loc_1062fa53:
    pop ebp
loc_1062fa54:
    ret 
FilterCreatePhyllotaxis ENDP
PUBLIC FilterCreateWithinSphere
FilterCreateWithinSphere PROC
loc_1062fdf0:
    push ebp
loc_1062fdf1:
    mov ebp, esp
loc_1062fdf3:
    sub esp, 0c8h
loc_1062fdf9:
    mov eax, dword ptr [SecurityCookie]
loc_1062fdfe:
    xor eax, ebp
loc_1062fe00:
    mov dword ptr [ebp - 4], eax
loc_1062fe03:
    push esi
loc_1062fe04:
    lea ecx, [ebp - 080h]
loc_1062fe07:
    mov dword ptr [ebp - 0c8h], OFFSET BaseVtable
loc_1062fe11:
    call StringCtor
loc_1062fe16:
    lea ecx, [ebp - 0c8h]
loc_1062fe1c:
    mov dword ptr [ebp - 0c8h], OFFSET Vtable_b9d0b4
loc_1062fe26:
    call GetFilter
loc_1062fe2b:
    cmp dword ptr [ebp - 078h], 0
loc_1062fe2f:
    mov esi, eax
loc_1062fe31:
    mov dword ptr [ebp - 0c8h], OFFSET BaseVtable
loc_1062fe3b:
    jl loc_1062fe56
loc_1062fe3d:
    mov eax, dword ptr [ebp - 080h]
loc_1062fe40:
    test eax, eax
loc_1062fe42:
    je loc_1062fe54
loc_1062fe44:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062fe4a:
    mov ecx, dword ptr [ecx]
loc_1062fe4c:
    mov edx, dword ptr [ecx]
loc_1062fe4e:
    push eax
loc_1062fe4f:
    mov eax, dword ptr [edx + 014h]
loc_1062fe52:
    call eax
loc_1062fe54:
    mov eax, esi
loc_1062fe56:
    mov ecx, dword ptr [ebp - 4]
loc_1062fe59:
    xor ecx, ebp
loc_1062fe5b:
    pop esi
loc_1062fe5c:
    call CheckCookie
loc_1062fe61:
    mov esp, ebp
loc_1062fe63:
    pop ebp
loc_1062fe64:
    ret 
FilterCreateWithinSphere ENDP
PUBLIC FilterCreateWithinBox
FilterCreateWithinBox PROC
loc_1062fec0:
    push ebp
loc_1062fec1:
    mov ebp, esp
loc_1062fec3:
    sub esp, 094h
loc_1062fec9:
    mov eax, dword ptr [SecurityCookie]
loc_1062fece:
    xor eax, ebp
loc_1062fed0:
    mov dword ptr [ebp - 4], eax
loc_1062fed3:
    push esi
loc_1062fed4:
    lea ecx, [ebp - 04ch]
loc_1062fed7:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_1062fee1:
    call StringCtor
loc_1062fee6:
    lea ecx, [ebp - 094h]
loc_1062feec:
    mov dword ptr [ebp - 094h], OFFSET Vtable_b9d154
loc_1062fef6:
    call GetFilter
loc_1062fefb:
    cmp dword ptr [ebp - 044h], 0
loc_1062feff:
    mov esi, eax
loc_1062ff01:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_1062ff0b:
    jl loc_1062ff26
loc_1062ff0d:
    mov eax, dword ptr [ebp - 04ch]
loc_1062ff10:
    test eax, eax
loc_1062ff12:
    je loc_1062ff24
loc_1062ff14:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062ff1a:
    mov ecx, dword ptr [ecx]
loc_1062ff1c:
    mov edx, dword ptr [ecx]
loc_1062ff1e:
    push eax
loc_1062ff1f:
    mov eax, dword ptr [edx + 014h]
loc_1062ff22:
    call eax
loc_1062ff24:
    mov eax, esi
loc_1062ff26:
    mov ecx, dword ptr [ebp - 4]
loc_1062ff29:
    xor ecx, ebp
loc_1062ff2b:
    pop esi
loc_1062ff2c:
    call CheckCookie
loc_1062ff31:
    mov esp, ebp
loc_1062ff33:
    pop ebp
loc_1062ff34:
    ret 
FilterCreateWithinBox ENDP
PUBLIC FilterPositionOffset
FilterPositionOffset PROC
loc_1062ff90:
    push ebp
loc_1062ff91:
    mov ebp, esp
loc_1062ff93:
    sub esp, 094h
loc_1062ff99:
    mov eax, dword ptr [SecurityCookie]
loc_1062ff9e:
    xor eax, ebp
loc_1062ffa0:
    mov dword ptr [ebp - 4], eax
loc_1062ffa3:
    push esi
loc_1062ffa4:
    lea ecx, [ebp - 04ch]
loc_1062ffa7:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_1062ffb1:
    call StringCtor
loc_1062ffb6:
    lea ecx, [ebp - 094h]
loc_1062ffbc:
    mov dword ptr [ebp - 094h], OFFSET Vtable_b9d1f4
loc_1062ffc6:
    call GetFilter
loc_1062ffcb:
    cmp dword ptr [ebp - 044h], 0
loc_1062ffcf:
    mov esi, eax
loc_1062ffd1:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_1062ffdb:
    jl loc_1062fff6
loc_1062ffdd:
    mov eax, dword ptr [ebp - 04ch]
loc_1062ffe0:
    test eax, eax
loc_1062ffe2:
    je loc_1062fff4
loc_1062ffe4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062ffea:
    mov ecx, dword ptr [ecx]
loc_1062ffec:
    mov edx, dword ptr [ecx]
loc_1062ffee:
    push eax
loc_1062ffef:
    mov eax, dword ptr [edx + 014h]
loc_1062fff2:
    call eax
loc_1062fff4:
    mov eax, esi
loc_1062fff6:
    mov ecx, dword ptr [ebp - 4]
loc_1062fff9:
    xor ecx, ebp
loc_1062fffb:
    pop esi
loc_1062fffc:
    call CheckCookie
loc_10630001:
    mov esp, ebp
loc_10630003:
    pop ebp
loc_10630004:
    ret 
FilterPositionOffset ENDP
PUBLIC FilterPositionPlaceOnGround
FilterPositionPlaceOnGround PROC
loc_10630120:
    push ebp
loc_10630121:
    mov ebp, esp
loc_10630123:
    sub esp, 0108h
loc_10630129:
    mov eax, dword ptr [SecurityCookie]
loc_1063012e:
    xor eax, ebp
loc_10630130:
    mov dword ptr [ebp - 4], eax
loc_10630133:
    push esi
loc_10630134:
    lea ecx, [ebp - 0c0h]
loc_10630137:
    mov dword ptr [ebp - 0108h], OFFSET BaseVtable
loc_10630141:
    call StringCtor
loc_10630146:
    lea ecx, [ebp - 0108h]
loc_1063014c:
    mov dword ptr [ebp - 0108h], OFFSET Vtable_b9d334
loc_10630156:
    call GetFilter
loc_1063015b:
    cmp dword ptr [ebp - 0b8h], 0
loc_1063015f:
    mov esi, eax
loc_10630161:
    mov dword ptr [ebp - 0108h], OFFSET BaseVtable
loc_1063016b:
    jl loc_10630186
loc_1063016d:
    mov eax, dword ptr [ebp - 0c0h]
loc_10630170:
    test eax, eax
loc_10630172:
    je loc_10630184
loc_10630174:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063017a:
    mov ecx, dword ptr [ecx]
loc_1063017c:
    mov edx, dword ptr [ecx]
loc_1063017e:
    push eax
loc_1063017f:
    mov eax, dword ptr [edx + 014h]
loc_10630182:
    call eax
loc_10630184:
    mov eax, esi
loc_10630186:
    mov ecx, dword ptr [ebp - 4]
loc_10630189:
    xor ecx, ebp
loc_1063018b:
    pop esi
loc_1063018c:
    call CheckCookie
loc_10630191:
    mov esp, ebp
loc_10630193:
    pop ebp
loc_10630194:
    ret 
FilterPositionPlaceOnGround ENDP
PUBLIC FilterVelocityRandom
FilterVelocityRandom PROC
loc_106301f0:
    push ebp
loc_106301f1:
    mov ebp, esp
loc_106301f3:
    sub esp, 09ch
loc_106301f9:
    mov eax, dword ptr [SecurityCookie]
loc_106301fe:
    xor eax, ebp
loc_10630200:
    mov dword ptr [ebp - 4], eax
loc_10630203:
    push esi
loc_10630204:
    lea ecx, [ebp - 054h]
loc_10630207:
    mov dword ptr [ebp - 09ch], OFFSET BaseVtable
loc_10630211:
    call StringCtor
loc_10630216:
    lea ecx, [ebp - 09ch]
loc_1063021c:
    mov dword ptr [ebp - 09ch], OFFSET Vtable_b9d3d4
loc_10630226:
    call GetFilter
loc_1063022b:
    cmp dword ptr [ebp - 04ch], 0
loc_1063022f:
    mov esi, eax
loc_10630231:
    mov dword ptr [ebp - 09ch], OFFSET BaseVtable
loc_1063023b:
    jl loc_10630256
loc_1063023d:
    mov eax, dword ptr [ebp - 054h]
loc_10630240:
    test eax, eax
loc_10630242:
    je loc_10630254
loc_10630244:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063024a:
    mov ecx, dword ptr [ecx]
loc_1063024c:
    mov edx, dword ptr [ecx]
loc_1063024e:
    push eax
loc_1063024f:
    mov eax, dword ptr [edx + 014h]
loc_10630252:
    call eax
loc_10630254:
    mov eax, esi
loc_10630256:
    mov ecx, dword ptr [ebp - 4]
loc_10630259:
    xor ecx, ebp
loc_1063025b:
    pop esi
loc_1063025c:
    call CheckCookie
loc_10630261:
    mov esp, ebp
loc_10630263:
    pop ebp
loc_10630264:
    ret 
FilterVelocityRandom ENDP
PUBLIC FilterInitialVelocityNoise
FilterInitialVelocityNoise PROC
loc_106302c0:
    push ebp
loc_106302c1:
    mov ebp, esp
loc_106302c3:
    sub esp, 0c8h
loc_106302c9:
    mov eax, dword ptr [SecurityCookie]
loc_106302ce:
    xor eax, ebp
loc_106302d0:
    mov dword ptr [ebp - 4], eax
loc_106302d3:
    push esi
loc_106302d4:
    lea ecx, [ebp - 080h]
loc_106302d7:
    mov dword ptr [ebp - 0c8h], OFFSET BaseVtable
loc_106302e1:
    call StringCtor
loc_106302e6:
    lea ecx, [ebp - 0c8h]
loc_106302ec:
    mov dword ptr [ebp - 0c8h], OFFSET Vtable_b9d474
loc_106302f6:
    call GetFilter
loc_106302fb:
    cmp dword ptr [ebp - 078h], 0
loc_106302ff:
    mov esi, eax
loc_10630301:
    mov dword ptr [ebp - 0c8h], OFFSET BaseVtable
loc_1063030b:
    jl loc_10630326
loc_1063030d:
    mov eax, dword ptr [ebp - 080h]
loc_10630310:
    test eax, eax
loc_10630312:
    je loc_10630324
loc_10630314:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063031a:
    mov ecx, dword ptr [ecx]
loc_1063031c:
    mov edx, dword ptr [ecx]
loc_1063031e:
    push eax
loc_1063031f:
    mov eax, dword ptr [edx + 014h]
loc_10630322:
    call eax
loc_10630324:
    mov eax, esi
loc_10630326:
    mov ecx, dword ptr [ebp - 4]
loc_10630329:
    xor ecx, ebp
loc_1063032b:
    pop esi
loc_1063032c:
    call CheckCookie
loc_10630331:
    mov esp, ebp
loc_10630333:
    pop ebp
loc_10630334:
    ret 
FilterInitialVelocityNoise ENDP
PUBLIC FilterRandomScalar
FilterRandomScalar PROC
loc_10630450:
    push ebp
loc_10630451:
    mov ebp, esp
loc_10630453:
    sub esp, 084h
loc_10630459:
    mov eax, dword ptr [SecurityCookie]
loc_1063045e:
    xor eax, ebp
loc_10630460:
    mov dword ptr [ebp - 4], eax
loc_10630463:
    push esi
loc_10630464:
    lea ecx, [ebp - 03ch]
loc_10630467:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_10630471:
    call StringCtor
loc_10630476:
    lea ecx, [ebp - 084h]
loc_1063047c:
    mov dword ptr [ebp - 084h], OFFSET Vtable_b9d5b4
loc_10630486:
    call GetFilter
loc_1063048b:
    cmp dword ptr [ebp - 034h], 0
loc_1063048f:
    mov esi, eax
loc_10630491:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1063049b:
    jl loc_106304b6
loc_1063049d:
    mov eax, dword ptr [ebp - 03ch]
loc_106304a0:
    test eax, eax
loc_106304a2:
    je loc_106304b4
loc_106304a4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106304aa:
    mov ecx, dword ptr [ecx]
loc_106304ac:
    mov edx, dword ptr [ecx]
loc_106304ae:
    push eax
loc_106304af:
    mov eax, dword ptr [edx + 014h]
loc_106304b2:
    call eax
loc_106304b4:
    mov eax, esi
loc_106304b6:
    mov ecx, dword ptr [ebp - 4]
loc_106304b9:
    xor ecx, ebp
loc_106304bb:
    pop esi
loc_106304bc:
    call CheckCookie
loc_106304c1:
    mov esp, ebp
loc_106304c3:
    pop ebp
loc_106304c4:
    ret 
FilterRandomScalar ENDP
PUBLIC FilterRandomVector
FilterRandomVector PROC
loc_10630520:
    push ebp
loc_10630521:
    mov ebp, esp
loc_10630523:
    sub esp, 090h
loc_10630529:
    mov eax, dword ptr [SecurityCookie]
loc_1063052e:
    xor eax, ebp
loc_10630530:
    mov dword ptr [ebp - 4], eax
loc_10630533:
    push esi
loc_10630534:
    lea ecx, [ebp - 048h]
loc_10630537:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_10630541:
    call StringCtor
loc_10630546:
    lea ecx, [ebp - 090h]
loc_1063054c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9d654
loc_10630556:
    call GetFilter
loc_1063055b:
    cmp dword ptr [ebp - 040h], 0
loc_1063055f:
    mov esi, eax
loc_10630561:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_1063056b:
    jl loc_10630586
loc_1063056d:
    mov eax, dword ptr [ebp - 048h]
loc_10630570:
    test eax, eax
loc_10630572:
    je loc_10630584
loc_10630574:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063057a:
    mov ecx, dword ptr [ecx]
loc_1063057c:
    mov edx, dword ptr [ecx]
loc_1063057e:
    push eax
loc_1063057f:
    mov eax, dword ptr [edx + 014h]
loc_10630582:
    call eax
loc_10630584:
    mov eax, esi
loc_10630586:
    mov ecx, dword ptr [ebp - 4]
loc_10630589:
    xor ecx, ebp
loc_1063058b:
    pop esi
loc_1063058c:
    call CheckCookie
loc_10630591:
    mov esp, ebp
loc_10630593:
    pop ebp
loc_10630594:
    ret 
FilterRandomVector ENDP
PUBLIC FilterRandomVectorComponent
FilterRandomVectorComponent PROC
loc_106305f0:
    push ebp
loc_106305f1:
    mov ebp, esp
loc_106305f3:
    sub esp, 084h
loc_106305f9:
    mov eax, dword ptr [SecurityCookie]
loc_106305fe:
    xor eax, ebp
loc_10630600:
    mov dword ptr [ebp - 4], eax
loc_10630603:
    push esi
loc_10630604:
    lea ecx, [ebp - 03ch]
loc_10630607:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_10630611:
    call StringCtor
loc_10630616:
    lea ecx, [ebp - 084h]
loc_1063061c:
    mov dword ptr [ebp - 084h], OFFSET Vtable_b9d6f4
loc_10630626:
    call GetFilter
loc_1063062b:
    cmp dword ptr [ebp - 034h], 0
loc_1063062f:
    mov esi, eax
loc_10630631:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_1063063b:
    jl loc_10630656
loc_1063063d:
    mov eax, dword ptr [ebp - 03ch]
loc_10630640:
    test eax, eax
loc_10630642:
    je loc_10630654
loc_10630644:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063064a:
    mov ecx, dword ptr [ecx]
loc_1063064c:
    mov edx, dword ptr [ecx]
loc_1063064e:
    push eax
loc_1063064f:
    mov eax, dword ptr [edx + 014h]
loc_10630652:
    call eax
loc_10630654:
    mov eax, esi
loc_10630656:
    mov ecx, dword ptr [ebp - 4]
loc_10630659:
    xor ecx, ebp
loc_1063065b:
    pop esi
loc_1063065c:
    call CheckCookie
loc_10630661:
    mov esp, ebp
loc_10630663:
    pop ebp
loc_10630664:
    ret 
FilterRandomVectorComponent ENDP
PUBLIC FilterRandomAlpha
FilterRandomAlpha PROC
loc_10630910:
    push ebp
loc_10630911:
    mov ebp, esp
loc_10630913:
    sub esp, 08ch
loc_10630919:
    mov eax, dword ptr [SecurityCookie]
loc_1063091e:
    xor eax, ebp
loc_10630920:
    mov dword ptr [ebp - 4], eax
loc_10630923:
    push esi
loc_10630924:
    lea ecx, [ebp - 044h]
loc_10630927:
    mov dword ptr [ebp - 08ch], OFFSET BaseVtable
loc_10630931:
    call StringCtor
loc_10630936:
    lea ecx, [ebp - 08ch]
loc_1063093c:
    mov dword ptr [ebp - 08ch], OFFSET Vtable_b9d974
loc_10630946:
    call GetFilter
loc_1063094b:
    cmp dword ptr [ebp - 03ch], 0
loc_1063094f:
    mov esi, eax
loc_10630951:
    mov dword ptr [ebp - 08ch], OFFSET BaseVtable
loc_1063095b:
    jl loc_10630976
loc_1063095d:
    mov eax, dword ptr [ebp - 044h]
loc_10630960:
    test eax, eax
loc_10630962:
    je loc_10630974
loc_10630964:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063096a:
    mov ecx, dword ptr [ecx]
loc_1063096c:
    mov edx, dword ptr [ecx]
loc_1063096e:
    push eax
loc_1063096f:
    mov eax, dword ptr [edx + 014h]
loc_10630972:
    call eax
loc_10630974:
    mov eax, esi
loc_10630976:
    mov ecx, dword ptr [ebp - 4]
loc_10630979:
    xor ecx, ebp
loc_1063097b:
    pop esi
loc_1063097c:
    call CheckCookie
loc_10630981:
    mov esp, ebp
loc_10630983:
    pop ebp
loc_10630984:
    ret 
FilterRandomAlpha ENDP
PUBLIC FilterRandomRotation
FilterRandomRotation PROC
loc_106309e0:
    push ebp
loc_106309e1:
    mov ebp, esp
loc_106309e3:
    sub esp, 098h
loc_106309e9:
    mov eax, dword ptr [SecurityCookie]
loc_106309ee:
    xor eax, ebp
loc_106309f0:
    mov dword ptr [ebp - 4], eax
loc_106309f3:
    push esi
loc_106309f4:
    lea ecx, [ebp - 050h]
loc_106309f7:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10630a01:
    call StringCtor
loc_10630a06:
    lea ecx, [ebp - 098h]
loc_10630a0c:
    mov dword ptr [ebp - 098h], OFFSET Vtable_b9da14
loc_10630a16:
    call GetFilter
loc_10630a1b:
    cmp dword ptr [ebp - 048h], 0
loc_10630a1f:
    mov esi, eax
loc_10630a21:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10630a2b:
    jl loc_10630a46
loc_10630a2d:
    mov eax, dword ptr [ebp - 050h]
loc_10630a30:
    test eax, eax
loc_10630a32:
    je loc_10630a44
loc_10630a34:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10630a3a:
    mov ecx, dword ptr [ecx]
loc_10630a3c:
    mov edx, dword ptr [ecx]
loc_10630a3e:
    push eax
loc_10630a3f:
    mov eax, dword ptr [edx + 014h]
loc_10630a42:
    call eax
loc_10630a44:
    mov eax, esi
loc_10630a46:
    mov ecx, dword ptr [ebp - 4]
loc_10630a49:
    xor ecx, ebp
loc_10630a4b:
    pop esi
loc_10630a4c:
    call CheckCookie
loc_10630a51:
    mov esp, ebp
loc_10630a53:
    pop ebp
loc_10630a54:
    ret 
FilterRandomRotation ENDP
PUBLIC FilterRandomRotationSpeed
FilterRandomRotationSpeed PROC
loc_10630ab0:
    push ebp
loc_10630ab1:
    mov ebp, esp
loc_10630ab3:
    sub esp, 098h
loc_10630ab9:
    mov eax, dword ptr [SecurityCookie]
loc_10630abe:
    xor eax, ebp
loc_10630ac0:
    mov dword ptr [ebp - 4], eax
loc_10630ac3:
    push esi
loc_10630ac4:
    lea ecx, [ebp - 050h]
loc_10630ac7:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10630ad1:
    call StringCtor
loc_10630ad6:
    lea ecx, [ebp - 098h]
loc_10630adc:
    mov dword ptr [ebp - 098h], OFFSET Vtable_b9dabc
loc_10630ae6:
    call GetFilter
loc_10630aeb:
    cmp dword ptr [ebp - 048h], 0
loc_10630aef:
    mov esi, eax
loc_10630af1:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10630afb:
    jl loc_10630b16
loc_10630afd:
    mov eax, dword ptr [ebp - 050h]
loc_10630b00:
    test eax, eax
loc_10630b02:
    je loc_10630b14
loc_10630b04:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10630b0a:
    mov ecx, dword ptr [ecx]
loc_10630b0c:
    mov edx, dword ptr [ecx]
loc_10630b0e:
    push eax
loc_10630b0f:
    mov eax, dword ptr [edx + 014h]
loc_10630b12:
    call eax
loc_10630b14:
    mov eax, esi
loc_10630b16:
    mov ecx, dword ptr [ebp - 4]
loc_10630b19:
    xor ecx, ebp
loc_10630b1b:
    pop esi
loc_10630b1c:
    call CheckCookie
loc_10630b21:
    mov esp, ebp
loc_10630b23:
    pop ebp
loc_10630b24:
    ret 
FilterRandomRotationSpeed ENDP
PUBLIC FilterRandomYaw
FilterRandomYaw PROC
loc_10630b80:
    push ebp
loc_10630b81:
    mov ebp, esp
loc_10630b83:
    sub esp, 098h
loc_10630b89:
    mov eax, dword ptr [SecurityCookie]
loc_10630b8e:
    xor eax, ebp
loc_10630b90:
    mov dword ptr [ebp - 4], eax
loc_10630b93:
    push esi
loc_10630b94:
    lea ecx, [ebp - 050h]
loc_10630b97:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10630ba1:
    call StringCtor
loc_10630ba6:
    lea ecx, [ebp - 098h]
loc_10630bac:
    mov dword ptr [ebp - 098h], OFFSET Vtable_b9db64
loc_10630bb6:
    call GetFilter
loc_10630bbb:
    cmp dword ptr [ebp - 048h], 0
loc_10630bbf:
    mov esi, eax
loc_10630bc1:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10630bcb:
    jl loc_10630be6
loc_10630bcd:
    mov eax, dword ptr [ebp - 050h]
loc_10630bd0:
    test eax, eax
loc_10630bd2:
    je loc_10630be4
loc_10630bd4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10630bda:
    mov ecx, dword ptr [ecx]
loc_10630bdc:
    mov edx, dword ptr [ecx]
loc_10630bde:
    push eax
loc_10630bdf:
    mov eax, dword ptr [edx + 014h]
loc_10630be2:
    call eax
loc_10630be4:
    mov eax, esi
loc_10630be6:
    mov ecx, dword ptr [ebp - 4]
loc_10630be9:
    xor ecx, ebp
loc_10630beb:
    pop esi
loc_10630bec:
    call CheckCookie
loc_10630bf1:
    mov esp, ebp
loc_10630bf3:
    pop ebp
loc_10630bf4:
    ret 
FilterRandomYaw ENDP
PUBLIC FilterRandomModelSequence
FilterRandomModelSequence PROC
loc_106310a0:
    push ebp
loc_106310a1:
    mov ebp, esp
loc_106310a3:
    sub esp, 0278h
loc_106310a9:
    mov eax, dword ptr [SecurityCookie]
loc_106310ae:
    xor eax, ebp
loc_106310b0:
    mov dword ptr [ebp - 4], eax
loc_106310b3:
    push esi
loc_106310b4:
    lea ecx, [ebp - 0230h]
loc_106310b7:
    mov dword ptr [ebp - 0278h], OFFSET BaseVtable
loc_106310c1:
    call StringCtor
loc_106310c6:
    lea ecx, [ebp - 0278h]
loc_106310cc:
    mov dword ptr [ebp - 0278h], OFFSET Vtable_b9df2c
loc_106310d6:
    call GetFilter
loc_106310db:
    cmp dword ptr [ebp - 0228h], 0
loc_106310df:
    mov esi, eax
loc_106310e1:
    mov dword ptr [ebp - 0278h], OFFSET BaseVtable
loc_106310eb:
    jl loc_10631106
loc_106310ed:
    mov eax, dword ptr [ebp - 0230h]
loc_106310f0:
    test eax, eax
loc_106310f2:
    je loc_10631104
loc_106310f4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106310fa:
    mov ecx, dword ptr [ecx]
loc_106310fc:
    mov edx, dword ptr [ecx]
loc_106310fe:
    push eax
loc_106310ff:
    mov eax, dword ptr [edx + 014h]
loc_10631102:
    call eax
loc_10631104:
    mov eax, esi
loc_10631106:
    mov ecx, dword ptr [ebp - 4]
loc_10631109:
    xor ecx, ebp
loc_1063110b:
    pop esi
loc_1063110c:
    call CheckCookie
loc_10631111:
    mov esp, ebp
loc_10631113:
    pop ebp
loc_10631114:
    ret 
FilterRandomModelSequence ENDP
PUBLIC FilterPositionWarp
FilterPositionWarp PROC
loc_10631170:
    push ebp
loc_10631171:
    mov ebp, esp
loc_10631173:
    sub esp, 09ch
loc_10631179:
    mov eax, dword ptr [SecurityCookie]
loc_1063117e:
    xor eax, ebp
loc_10631180:
    mov dword ptr [ebp - 4], eax
loc_10631183:
    push esi
loc_10631184:
    lea ecx, [ebp - 054h]
loc_10631187:
    mov dword ptr [ebp - 09ch], OFFSET BaseVtable
loc_10631191:
    call StringCtor
loc_10631196:
    lea ecx, [ebp - 09ch]
loc_1063119c:
    mov dword ptr [ebp - 09ch], OFFSET Vtable_b9dfcc
loc_106311a6:
    call GetFilter
loc_106311ab:
    cmp dword ptr [ebp - 04ch], 0
loc_106311af:
    mov esi, eax
loc_106311b1:
    mov dword ptr [ebp - 09ch], OFFSET BaseVtable
loc_106311bb:
    jl loc_106311d6
loc_106311bd:
    mov eax, dword ptr [ebp - 054h]
loc_106311c0:
    test eax, eax
loc_106311c2:
    je loc_106311d4
loc_106311c4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106311ca:
    mov ecx, dword ptr [ecx]
loc_106311cc:
    mov edx, dword ptr [ecx]
loc_106311ce:
    push eax
loc_106311cf:
    mov eax, dword ptr [edx + 014h]
loc_106311d2:
    call eax
loc_106311d4:
    mov eax, esi
loc_106311d6:
    mov ecx, dword ptr [ebp - 4]
loc_106311d9:
    xor ecx, ebp
loc_106311db:
    pop esi
loc_106311dc:
    call CheckCookie
loc_106311e1:
    mov esp, ebp
loc_106311e3:
    pop ebp
loc_106311e4:
    ret 
FilterPositionWarp ENDP
PUBLIC FilterCreateAlongPath
FilterCreateAlongPath PROC
loc_10631290:
    push ebp
loc_10631291:
    mov ebp, esp
loc_10631293:
    sub esp, 090h
loc_10631299:
    mov eax, dword ptr [SecurityCookie]
loc_1063129e:
    xor eax, ebp
loc_106312a0:
    mov dword ptr [ebp - 4], eax
loc_106312a3:
    push esi
loc_106312a4:
    lea ecx, [ebp - 048h]
loc_106312a7:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_106312b1:
    call StringCtor
loc_106312b6:
    lea ecx, [ebp - 090h]
loc_106312bc:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9e10c
loc_106312c6:
    call GetFilter
loc_106312cb:
    cmp dword ptr [ebp - 040h], 0
loc_106312cf:
    mov esi, eax
loc_106312d1:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_106312db:
    jl loc_106312f6
loc_106312dd:
    mov eax, dword ptr [ebp - 048h]
loc_106312e0:
    test eax, eax
loc_106312e2:
    je loc_106312f4
loc_106312e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106312ea:
    mov ecx, dword ptr [ecx]
loc_106312ec:
    mov edx, dword ptr [ecx]
loc_106312ee:
    push eax
loc_106312ef:
    mov eax, dword ptr [edx + 014h]
loc_106312f2:
    call eax
loc_106312f4:
    mov eax, esi
loc_106312f6:
    mov ecx, dword ptr [ebp - 4]
loc_106312f9:
    xor ecx, ebp
loc_106312fb:
    pop esi
loc_106312fc:
    call CheckCookie
loc_10631301:
    mov esp, ebp
loc_10631303:
    pop ebp
loc_10631304:
    ret 
FilterCreateAlongPath ENDP
PUBLIC FilterMoveBetweenPoints
FilterMoveBetweenPoints PROC
loc_10631360:
    push ebp
loc_10631361:
    mov ebp, esp
loc_10631363:
    sub esp, 090h
loc_10631369:
    mov eax, dword ptr [SecurityCookie]
loc_1063136e:
    xor eax, ebp
loc_10631370:
    mov dword ptr [ebp - 4], eax
loc_10631373:
    push esi
loc_10631374:
    lea ecx, [ebp - 048h]
loc_10631377:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_10631381:
    call StringCtor
loc_10631386:
    lea ecx, [ebp - 090h]
loc_1063138c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9e1ac
loc_10631396:
    call GetFilter
loc_1063139b:
    cmp dword ptr [ebp - 040h], 0
loc_1063139f:
    mov esi, eax
loc_106313a1:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_106313ab:
    jl loc_106313c6
loc_106313ad:
    mov eax, dword ptr [ebp - 048h]
loc_106313b0:
    test eax, eax
loc_106313b2:
    je loc_106313c4
loc_106313b4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106313ba:
    mov ecx, dword ptr [ecx]
loc_106313bc:
    mov edx, dword ptr [ecx]
loc_106313be:
    push eax
loc_106313bf:
    mov eax, dword ptr [edx + 014h]
loc_106313c2:
    call eax
loc_106313c4:
    mov eax, esi
loc_106313c6:
    mov ecx, dword ptr [ebp - 4]
loc_106313c9:
    xor ecx, ebp
loc_106313cb:
    pop esi
loc_106313cc:
    call CheckCookie
loc_106313d1:
    mov esp, ebp
loc_106313d3:
    pop ebp
loc_106313d4:
    ret 
FilterMoveBetweenPoints ENDP
PUBLIC FilterAgeNoise
FilterAgeNoise PROC
loc_10631660:
    push ebp
loc_10631661:
    mov ebp, esp
loc_10631663:
    sub esp, 098h
loc_10631669:
    mov eax, dword ptr [SecurityCookie]
loc_1063166e:
    xor eax, ebp
loc_10631670:
    mov dword ptr [ebp - 4], eax
loc_10631673:
    push esi
loc_10631674:
    lea ecx, [ebp - 050h]
loc_10631677:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10631681:
    call StringCtor
loc_10631686:
    lea ecx, [ebp - 098h]
loc_1063168c:
    mov dword ptr [ebp - 098h], OFFSET Vtable_b9e4cc
loc_10631696:
    call GetFilter
loc_1063169b:
    cmp dword ptr [ebp - 048h], 0
loc_1063169f:
    mov esi, eax
loc_106316a1:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_106316ab:
    jl loc_106316c6
loc_106316ad:
    mov eax, dword ptr [ebp - 050h]
loc_106316b0:
    test eax, eax
loc_106316b2:
    je loc_106316c4
loc_106316b4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106316ba:
    mov ecx, dword ptr [ecx]
loc_106316bc:
    mov edx, dword ptr [ecx]
loc_106316be:
    push eax
loc_106316bf:
    mov eax, dword ptr [edx + 014h]
loc_106316c2:
    call eax
loc_106316c4:
    mov eax, esi
loc_106316c6:
    mov ecx, dword ptr [ebp - 4]
loc_106316c9:
    xor ecx, ebp
loc_106316cb:
    pop esi
loc_106316cc:
    call CheckCookie
loc_106316d1:
    mov esp, ebp
loc_106316d3:
    pop ebp
loc_106316d4:
    ret 
FilterAgeNoise ENDP
PUBLIC FilterCreateInHierarchy
FilterCreateInHierarchy PROC
loc_106317f0:
    push ebp
loc_106317f1:
    mov ebp, esp
loc_106317f3:
    sub esp, 0b0h
loc_106317f9:
    mov eax, dword ptr [SecurityCookie]
loc_106317fe:
    xor eax, ebp
loc_10631800:
    mov dword ptr [ebp - 4], eax
loc_10631803:
    push esi
loc_10631804:
    lea ecx, [ebp - 068h]
loc_10631807:
    mov dword ptr [ebp - 0b0h], OFFSET BaseVtable
loc_10631811:
    call StringCtor
loc_10631816:
    lea ecx, [ebp - 0b0h]
loc_1063181c:
    mov dword ptr [ebp - 0b0h], OFFSET Vtable_b9e60c
loc_10631826:
    call GetFilter
loc_1063182b:
    cmp dword ptr [ebp - 060h], 0
loc_1063182f:
    mov esi, eax
loc_10631831:
    mov dword ptr [ebp - 0b0h], OFFSET BaseVtable
loc_1063183b:
    jl loc_10631856
loc_1063183d:
    mov eax, dword ptr [ebp - 068h]
loc_10631840:
    test eax, eax
loc_10631842:
    je loc_10631854
loc_10631844:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063184a:
    mov ecx, dword ptr [ecx]
loc_1063184c:
    mov edx, dword ptr [ecx]
loc_1063184e:
    push eax
loc_1063184f:
    mov eax, dword ptr [edx + 014h]
loc_10631852:
    call eax
loc_10631854:
    mov eax, esi
loc_10631856:
    mov ecx, dword ptr [ebp - 4]
loc_10631859:
    xor ecx, ebp
loc_1063185b:
    pop esi
loc_1063185c:
    call CheckCookie
loc_10631861:
    mov esp, ebp
loc_10631863:
    pop ebp
loc_10631864:
    ret 
FilterCreateInHierarchy ENDP
PUBLIC FilterCreateSequentialPath
FilterCreateSequentialPath PROC
loc_10631a20:
    push ebp
loc_10631a21:
    mov ebp, esp
loc_10631a23:
    sub esp, 094h
loc_10631a29:
    mov eax, dword ptr [SecurityCookie]
loc_10631a2e:
    xor eax, ebp
loc_10631a30:
    mov dword ptr [ebp - 4], eax
loc_10631a33:
    push esi
loc_10631a34:
    lea ecx, [ebp - 04ch]
loc_10631a37:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_10631a41:
    call StringCtor
loc_10631a46:
    lea ecx, [ebp - 094h]
loc_10631a4c:
    mov dword ptr [ebp - 094h], OFFSET Vtable_b9e7ec
loc_10631a56:
    call GetFilter
loc_10631a5b:
    cmp dword ptr [ebp - 044h], 0
loc_10631a5f:
    mov esi, eax
loc_10631a61:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_10631a6b:
    jl loc_10631a86
loc_10631a6d:
    mov eax, dword ptr [ebp - 04ch]
loc_10631a70:
    test eax, eax
loc_10631a72:
    je loc_10631a84
loc_10631a74:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10631a7a:
    mov ecx, dword ptr [ecx]
loc_10631a7c:
    mov edx, dword ptr [ecx]
loc_10631a7e:
    push eax
loc_10631a7f:
    mov eax, dword ptr [edx + 014h]
loc_10631a82:
    call eax
loc_10631a84:
    mov eax, esi
loc_10631a86:
    mov ecx, dword ptr [ebp - 4]
loc_10631a89:
    xor ecx, ebp
loc_10631a8b:
    pop esi
loc_10631a8c:
    call CheckCookie
loc_10631a91:
    mov esp, ebp
loc_10631a93:
    pop ebp
loc_10631a94:
    ret 
FilterCreateSequentialPath ENDP
PUBLIC FilterChaoticAttractor
FilterChaoticAttractor PROC
loc_10631ea0:
    push ebp
loc_10631ea1:
    mov ebp, esp
loc_10631ea3:
    sub esp, 098h
loc_10631ea9:
    mov eax, dword ptr [SecurityCookie]
loc_10631eae:
    xor eax, ebp
loc_10631eb0:
    mov dword ptr [ebp - 4], eax
loc_10631eb3:
    push esi
loc_10631eb4:
    lea ecx, [ebp - 050h]
loc_10631eb7:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10631ec1:
    call StringCtor
loc_10631ec6:
    lea ecx, [ebp - 098h]
loc_10631ecc:
    mov dword ptr [ebp - 098h], OFFSET Vtable_b9ebac
loc_10631ed6:
    call GetFilter
loc_10631edb:
    cmp dword ptr [ebp - 048h], 0
loc_10631edf:
    mov esi, eax
loc_10631ee1:
    mov dword ptr [ebp - 098h], OFFSET BaseVtable
loc_10631eeb:
    jl loc_10631f06
loc_10631eed:
    mov eax, dword ptr [ebp - 050h]
loc_10631ef0:
    test eax, eax
loc_10631ef2:
    je loc_10631f04
loc_10631ef4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10631efa:
    mov ecx, dword ptr [ecx]
loc_10631efc:
    mov edx, dword ptr [ecx]
loc_10631efe:
    push eax
loc_10631eff:
    mov eax, dword ptr [edx + 014h]
loc_10631f02:
    call eax
loc_10631f04:
    mov eax, esi
loc_10631f06:
    mov ecx, dword ptr [ebp - 4]
loc_10631f09:
    xor ecx, ebp
loc_10631f0b:
    pop esi
loc_10631f0c:
    call CheckCookie
loc_10631f11:
    mov esp, ebp
loc_10631f13:
    pop ebp
loc_10631f14:
    ret 
FilterChaoticAttractor ENDP
PUBLIC FilterLifespanFromVelocity
FilterLifespanFromVelocity PROC
loc_10632210:
    push ebp
loc_10632211:
    mov ebp, esp
loc_10632213:
    sub esp, 0120h
loc_10632219:
    mov eax, dword ptr [SecurityCookie]
loc_1063221e:
    xor eax, ebp
loc_10632220:
    mov dword ptr [ebp - 4], eax
loc_10632223:
    push esi
loc_10632224:
    lea ecx, [ebp - 0d8h]
loc_10632227:
    mov dword ptr [ebp - 0120h], OFFSET BaseVtable
loc_10632231:
    call StringCtor
loc_10632236:
    lea ecx, [ebp - 0120h]
loc_1063223c:
    mov dword ptr [ebp - 0120h], OFFSET Vtable_b9eecc
loc_10632246:
    call GetFilter
loc_1063224b:
    cmp dword ptr [ebp - 0d0h], 0
loc_1063224f:
    mov esi, eax
loc_10632251:
    mov dword ptr [ebp - 0120h], OFFSET BaseVtable
loc_1063225b:
    jl loc_10632276
loc_1063225d:
    mov eax, dword ptr [ebp - 0d8h]
loc_10632260:
    test eax, eax
loc_10632262:
    je loc_10632274
loc_10632264:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063226a:
    mov ecx, dword ptr [ecx]
loc_1063226c:
    mov edx, dword ptr [ecx]
loc_1063226e:
    push eax
loc_1063226f:
    mov eax, dword ptr [edx + 014h]
loc_10632272:
    call eax
loc_10632274:
    mov eax, esi
loc_10632276:
    mov ecx, dword ptr [ebp - 4]
loc_10632279:
    xor ecx, ebp
loc_1063227b:
    pop esi
loc_1063227c:
    call CheckCookie
loc_10632281:
    mov esp, ebp
loc_10632283:
    pop ebp
loc_10632284:
    ret 
FilterLifespanFromVelocity ENDP
PUBLIC FilterCreateFromPlaneCache
FilterCreateFromPlaneCache PROC
loc_106322e0:
    push ebp
loc_106322e1:
    mov ebp, esp
loc_106322e3:
    sub esp, 090h
loc_106322e9:
    mov eax, dword ptr [SecurityCookie]
loc_106322ee:
    xor eax, ebp
loc_106322f0:
    mov dword ptr [ebp - 4], eax
loc_106322f3:
    push esi
loc_106322f4:
    lea ecx, [ebp - 048h]
loc_106322f7:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_10632301:
    call StringCtor
loc_10632306:
    lea ecx, [ebp - 090h]
loc_1063230c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9ef6c
loc_10632316:
    call GetFilter
loc_1063231b:
    cmp dword ptr [ebp - 040h], 0
loc_1063231f:
    mov esi, eax
loc_10632321:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_1063232b:
    jl loc_10632346
loc_1063232d:
    mov eax, dword ptr [ebp - 048h]
loc_10632330:
    test eax, eax
loc_10632332:
    je loc_10632344
loc_10632334:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063233a:
    mov ecx, dword ptr [ecx]
loc_1063233c:
    mov edx, dword ptr [ecx]
loc_1063233e:
    push eax
loc_1063233f:
    mov eax, dword ptr [edx + 014h]
loc_10632342:
    call eax
loc_10632344:
    mov eax, esi
loc_10632346:
    mov ecx, dword ptr [ebp - 4]
loc_10632349:
    xor ecx, ebp
loc_1063234b:
    pop esi
loc_1063234c:
    call CheckCookie
loc_10632351:
    mov esp, ebp
loc_10632353:
    pop ebp
loc_10632354:
    ret 
FilterCreateFromPlaneCache ENDP
PUBLIC FilterRtEnvCull
FilterRtEnvCull PROC
loc_10632480:
    push ebp
loc_10632481:
    mov ebp, esp
loc_10632483:
    sub esp, 0114h
loc_10632489:
    mov eax, dword ptr [SecurityCookie]
loc_1063248e:
    xor eax, ebp
loc_10632490:
    mov dword ptr [ebp - 4], eax
loc_10632493:
    push esi
loc_10632494:
    lea ecx, [ebp - 0cch]
loc_10632497:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_106324a1:
    call StringCtor
loc_106324a6:
    lea ecx, [ebp - 0114h]
loc_106324ac:
    mov dword ptr [ebp - 0114h], OFFSET Vtable_b9f0ac
loc_106324b6:
    call GetFilter
loc_106324bb:
    cmp dword ptr [ebp - 0c4h], 0
loc_106324bf:
    mov esi, eax
loc_106324c1:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_106324cb:
    jl loc_106324e6
loc_106324cd:
    mov eax, dword ptr [ebp - 0cch]
loc_106324d0:
    test eax, eax
loc_106324d2:
    je loc_106324e4
loc_106324d4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106324da:
    mov ecx, dword ptr [ecx]
loc_106324dc:
    mov edx, dword ptr [ecx]
loc_106324de:
    push eax
loc_106324df:
    mov eax, dword ptr [edx + 014h]
loc_106324e2:
    call eax
loc_106324e4:
    mov eax, esi
loc_106324e6:
    mov ecx, dword ptr [ebp - 4]
loc_106324e9:
    xor ecx, ebp
loc_106324eb:
    pop esi
loc_106324ec:
    call CheckCookie
loc_106324f1:
    mov esp, ebp
loc_106324f3:
    pop ebp
loc_106324f4:
    ret 
FilterRtEnvCull ENDP
PUBLIC FilterNormalAlignToCP
FilterNormalAlignToCP PROC
loc_10632550:
    push ebp
loc_10632551:
    mov ebp, esp
loc_10632553:
    sub esp, 090h
loc_10632559:
    mov eax, dword ptr [SecurityCookie]
loc_1063255e:
    xor eax, ebp
loc_10632560:
    mov dword ptr [ebp - 4], eax
loc_10632563:
    push esi
loc_10632564:
    lea ecx, [ebp - 048h]
loc_10632567:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_10632571:
    call StringCtor
loc_10632576:
    lea ecx, [ebp - 090h]
loc_1063257c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9f14c
loc_10632586:
    call GetFilter
loc_1063258b:
    cmp dword ptr [ebp - 040h], 0
loc_1063258f:
    mov esi, eax
loc_10632591:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_1063259b:
    jl loc_106325b6
loc_1063259d:
    mov eax, dword ptr [ebp - 048h]
loc_106325a0:
    test eax, eax
loc_106325a2:
    je loc_106325b4
loc_106325a4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106325aa:
    mov ecx, dword ptr [ecx]
loc_106325ac:
    mov edx, dword ptr [ecx]
loc_106325ae:
    push eax
loc_106325af:
    mov eax, dword ptr [edx + 014h]
loc_106325b2:
    call eax
loc_106325b4:
    mov eax, esi
loc_106325b6:
    mov ecx, dword ptr [ebp - 4]
loc_106325b9:
    xor ecx, ebp
loc_106325bb:
    pop esi
loc_106325bc:
    call CheckCookie
loc_106325c1:
    mov esp, ebp
loc_106325c3:
    pop ebp
loc_106325c4:
    ret 
FilterNormalAlignToCP ENDP
PUBLIC FilterNormalOffset
FilterNormalOffset PROC
loc_10632620:
    push ebp
loc_10632621:
    mov ebp, esp
loc_10632623:
    sub esp, 094h
loc_10632629:
    mov eax, dword ptr [SecurityCookie]
loc_1063262e:
    xor eax, ebp
loc_10632630:
    mov dword ptr [ebp - 4], eax
loc_10632633:
    push esi
loc_10632634:
    lea ecx, [ebp - 04ch]
loc_10632637:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_10632641:
    call StringCtor
loc_10632646:
    lea ecx, [ebp - 094h]
loc_1063264c:
    mov dword ptr [ebp - 094h], OFFSET Vtable_b9f1ec
loc_10632656:
    call GetFilter
loc_1063265b:
    cmp dword ptr [ebp - 044h], 0
loc_1063265f:
    mov esi, eax
loc_10632661:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_1063266b:
    jl loc_10632686
loc_1063266d:
    mov eax, dword ptr [ebp - 04ch]
loc_10632670:
    test eax, eax
loc_10632672:
    je loc_10632684
loc_10632674:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063267a:
    mov ecx, dword ptr [ecx]
loc_1063267c:
    mov edx, dword ptr [ecx]
loc_1063267e:
    push eax
loc_1063267f:
    mov eax, dword ptr [edx + 014h]
loc_10632682:
    call eax
loc_10632684:
    mov eax, esi
loc_10632686:
    mov ecx, dword ptr [ebp - 4]
loc_10632689:
    xor ecx, ebp
loc_1063268b:
    pop esi
loc_1063268c:
    call CheckCookie
loc_10632691:
    mov esp, ebp
loc_10632693:
    pop ebp
loc_10632694:
    ret 
FilterNormalOffset ENDP
PUBLIC FilterInitFromCPSnapshot
FilterInitFromCPSnapshot PROC
loc_106327a0:
    push ebp
loc_106327a1:
    mov ebp, esp
loc_106327a3:
    sub esp, 084h
loc_106327a9:
    mov eax, dword ptr [SecurityCookie]
loc_106327ae:
    xor eax, ebp
loc_106327b0:
    mov dword ptr [ebp - 4], eax
loc_106327b3:
    push esi
loc_106327b4:
    lea ecx, [ebp - 03ch]
loc_106327b7:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_106327c1:
    call StringCtor
loc_106327c6:
    lea ecx, [ebp - 084h]
loc_106327cc:
    mov dword ptr [ebp - 084h], OFFSET Vtable_b9f32c
loc_106327d6:
    call GetFilter
loc_106327db:
    cmp dword ptr [ebp - 034h], 0
loc_106327df:
    mov esi, eax
loc_106327e1:
    mov dword ptr [ebp - 084h], OFFSET BaseVtable
loc_106327eb:
    jl loc_10632806
loc_106327ed:
    mov eax, dword ptr [ebp - 03ch]
loc_106327f0:
    test eax, eax
loc_106327f2:
    je loc_10632804
loc_106327f4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106327fa:
    mov ecx, dword ptr [ecx]
loc_106327fc:
    mov edx, dword ptr [ecx]
loc_106327fe:
    push eax
loc_106327ff:
    mov eax, dword ptr [edx + 014h]
loc_10632802:
    call eax
loc_10632804:
    mov eax, esi
loc_10632806:
    mov ecx, dword ptr [ebp - 4]
loc_10632809:
    xor ecx, ebp
loc_1063280b:
    pop esi
loc_1063280c:
    call CheckCookie
loc_10632811:
    mov esp, ebp
loc_10632813:
    pop ebp
loc_10632814:
    ret 
FilterInitFromCPSnapshot ENDP
PUBLIC FilterRemapInitialDirectionToCPToVector
FilterRemapInitialDirectionToCPToVector PROC
loc_10632940:
    push ebp
loc_10632941:
    mov ebp, esp
loc_10632943:
    sub esp, 094h
loc_10632949:
    mov eax, dword ptr [SecurityCookie]
loc_1063294e:
    xor eax, ebp
loc_10632950:
    mov dword ptr [ebp - 4], eax
loc_10632953:
    push esi
loc_10632954:
    lea ecx, [ebp - 04ch]
loc_10632957:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_10632961:
    call StringCtor
loc_10632966:
    lea ecx, [ebp - 094h]
loc_1063296c:
    mov dword ptr [ebp - 094h], OFFSET Vtable_b9f46c
loc_10632976:
    call GetFilter
loc_1063297b:
    cmp dword ptr [ebp - 044h], 0
loc_1063297f:
    mov esi, eax
loc_10632981:
    mov dword ptr [ebp - 094h], OFFSET BaseVtable
loc_1063298b:
    jl loc_106329a6
loc_1063298d:
    mov eax, dword ptr [ebp - 04ch]
loc_10632990:
    test eax, eax
loc_10632992:
    je loc_106329a4
loc_10632994:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063299a:
    mov ecx, dword ptr [ecx]
loc_1063299c:
    mov edx, dword ptr [ecx]
loc_1063299e:
    push eax
loc_1063299f:
    mov eax, dword ptr [edx + 014h]
loc_106329a2:
    call eax
loc_106329a4:
    mov eax, esi
loc_106329a6:
    mov ecx, dword ptr [ebp - 4]
loc_106329a9:
    xor ecx, ebp
loc_106329ab:
    pop esi
loc_106329ac:
    call CheckCookie
loc_106329b1:
    mov esp, ebp
loc_106329b3:
    pop ebp
loc_106329b4:
    ret 
FilterRemapInitialDirectionToCPToVector ENDP
PUBLIC FilterRemapInitialCPDirectionToRotation
FilterRemapInitialCPDirectionToRotation PROC
loc_10632a10:
    push ebp
loc_10632a11:
    mov ebp, esp
loc_10632a13:
    sub esp, 090h
loc_10632a19:
    mov eax, dword ptr [SecurityCookie]
loc_10632a1e:
    xor eax, ebp
loc_10632a20:
    mov dword ptr [ebp - 4], eax
loc_10632a23:
    push esi
loc_10632a24:
    lea ecx, [ebp - 048h]
loc_10632a27:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_10632a31:
    call StringCtor
loc_10632a36:
    lea ecx, [ebp - 090h]
loc_10632a3c:
    mov dword ptr [ebp - 090h], OFFSET Vtable_b9f50c
loc_10632a46:
    call GetFilter
loc_10632a4b:
    cmp dword ptr [ebp - 040h], 0
loc_10632a4f:
    mov esi, eax
loc_10632a51:
    mov dword ptr [ebp - 090h], OFFSET BaseVtable
loc_10632a5b:
    jl loc_10632a76
loc_10632a5d:
    mov eax, dword ptr [ebp - 048h]
loc_10632a60:
    test eax, eax
loc_10632a62:
    je loc_10632a74
loc_10632a64:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10632a6a:
    mov ecx, dword ptr [ecx]
loc_10632a6c:
    mov edx, dword ptr [ecx]
loc_10632a6e:
    push eax
loc_10632a6f:
    mov eax, dword ptr [edx + 014h]
loc_10632a72:
    call eax
loc_10632a74:
    mov eax, esi
loc_10632a76:
    mov ecx, dword ptr [ebp - 4]
loc_10632a79:
    xor ecx, ebp
loc_10632a7b:
    pop esi
loc_10632a7c:
    call CheckCookie
loc_10632a81:
    mov esp, ebp
loc_10632a83:
    pop ebp
loc_10632a84:
    ret 
FilterRemapInitialCPDirectionToRotation ENDP
END
