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
EXTERN Vtable_b9ce34:DWORD
EXTERN Vtable_b9ced4:DWORD
EXTERN Vtable_b9cf74:DWORD
EXTERN Vtable_b9d014:DWORD
.code
PUBLIC FilterOnModel
FilterOnModel PROC
loc_1062fab0:
    push ebp
loc_1062fab1:
    mov ebp, esp
loc_1062fab3:
    sub esp, 0114h
loc_1062fab9:
    mov eax, dword ptr [SecurityCookie]
loc_1062fabe:
    xor eax, ebp
loc_1062fac0:
    mov dword ptr [ebp - 4], eax
loc_1062fac3:
    push esi
loc_1062fac4:
    lea ecx, [ebp - 0cch]
loc_1062fac7:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_1062fad1:
    call StringCtor
loc_1062fad6:
    lea ecx, [ebp - 0114h]
loc_1062fadc:
    mov dword ptr [ebp - 0114h], OFFSET Vtable_b9ce34
loc_1062fae6:
    call GetFilter
loc_1062faeb:
    cmp dword ptr [ebp - 0c4h], 0
loc_1062faef:
    mov esi, eax
loc_1062faf1:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_1062fafb:
    jl loc_1062fb16
loc_1062fafd:
    mov eax, dword ptr [ebp - 0cch]
loc_1062fb00:
    test eax, eax
loc_1062fb02:
    je loc_1062fb14
loc_1062fb04:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062fb0a:
    mov ecx, dword ptr [ecx]
loc_1062fb0c:
    mov edx, dword ptr [ecx]
loc_1062fb0e:
    push eax
loc_1062fb0f:
    mov eax, dword ptr [edx + 014h]
loc_1062fb12:
    call eax
loc_1062fb14:
    mov eax, esi
loc_1062fb16:
    mov ecx, dword ptr [ebp - 4]
loc_1062fb19:
    xor ecx, ebp
loc_1062fb1b:
    pop esi
loc_1062fb1c:
    call CheckCookie
loc_1062fb21:
    mov esp, ebp
loc_1062fb23:
    pop ebp
loc_1062fb24:
    ret 
FilterOnModel ENDP
PUBLIC FilterOnModelAtHeight
FilterOnModelAtHeight PROC
loc_1062fb80:
    push ebp
loc_1062fb81:
    mov ebp, esp
loc_1062fb83:
    sub esp, 0108h
loc_1062fb89:
    mov eax, dword ptr [SecurityCookie]
loc_1062fb8e:
    xor eax, ebp
loc_1062fb90:
    mov dword ptr [ebp - 4], eax
loc_1062fb93:
    push esi
loc_1062fb94:
    lea ecx, [ebp - 0c0h]
loc_1062fb97:
    mov dword ptr [ebp - 0108h], OFFSET BaseVtable
loc_1062fba1:
    call StringCtor
loc_1062fba6:
    lea ecx, [ebp - 0108h]
loc_1062fbac:
    mov dword ptr [ebp - 0108h], OFFSET Vtable_b9ced4
loc_1062fbb6:
    call GetFilter
loc_1062fbbb:
    cmp dword ptr [ebp - 0b8h], 0
loc_1062fbbf:
    mov esi, eax
loc_1062fbc1:
    mov dword ptr [ebp - 0108h], OFFSET BaseVtable
loc_1062fbcb:
    jl loc_1062fbe6
loc_1062fbcd:
    mov eax, dword ptr [ebp - 0c0h]
loc_1062fbd0:
    test eax, eax
loc_1062fbd2:
    je loc_1062fbe4
loc_1062fbd4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062fbda:
    mov ecx, dword ptr [ecx]
loc_1062fbdc:
    mov edx, dword ptr [ecx]
loc_1062fbde:
    push eax
loc_1062fbdf:
    mov eax, dword ptr [edx + 014h]
loc_1062fbe2:
    call eax
loc_1062fbe4:
    mov eax, esi
loc_1062fbe6:
    mov ecx, dword ptr [ebp - 4]
loc_1062fbe9:
    xor ecx, ebp
loc_1062fbeb:
    pop esi
loc_1062fbec:
    call CheckCookie
loc_1062fbf1:
    mov esp, ebp
loc_1062fbf3:
    pop ebp
loc_1062fbf4:
    ret 
FilterOnModelAtHeight ENDP
PUBLIC FilterHitboxClosest
FilterHitboxClosest PROC
loc_1062fc50:
    push ebp
loc_1062fc51:
    mov ebp, esp
loc_1062fc53:
    sub esp, 0104h
loc_1062fc59:
    mov eax, dword ptr [SecurityCookie]
loc_1062fc5e:
    xor eax, ebp
loc_1062fc60:
    mov dword ptr [ebp - 4], eax
loc_1062fc63:
    push esi
loc_1062fc64:
    lea ecx, [ebp - 0bch]
loc_1062fc67:
    mov dword ptr [ebp - 0104h], OFFSET BaseVtable
loc_1062fc71:
    call StringCtor
loc_1062fc76:
    lea ecx, [ebp - 0104h]
loc_1062fc7c:
    mov dword ptr [ebp - 0104h], OFFSET Vtable_b9cf74
loc_1062fc86:
    call GetFilter
loc_1062fc8b:
    cmp dword ptr [ebp - 0b4h], 0
loc_1062fc8f:
    mov esi, eax
loc_1062fc91:
    mov dword ptr [ebp - 0104h], OFFSET BaseVtable
loc_1062fc9b:
    jl loc_1062fcb6
loc_1062fc9d:
    mov eax, dword ptr [ebp - 0bch]
loc_1062fca0:
    test eax, eax
loc_1062fca2:
    je loc_1062fcb4
loc_1062fca4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062fcaa:
    mov ecx, dword ptr [ecx]
loc_1062fcac:
    mov edx, dword ptr [ecx]
loc_1062fcae:
    push eax
loc_1062fcaf:
    mov eax, dword ptr [edx + 014h]
loc_1062fcb2:
    call eax
loc_1062fcb4:
    mov eax, esi
loc_1062fcb6:
    mov ecx, dword ptr [ebp - 4]
loc_1062fcb9:
    xor ecx, ebp
loc_1062fcbb:
    pop esi
loc_1062fcbc:
    call CheckCookie
loc_1062fcc1:
    mov esp, ebp
loc_1062fcc3:
    pop ebp
loc_1062fcc4:
    ret 
FilterHitboxClosest ENDP
PUBLIC FilterHitboxModel
FilterHitboxModel PROC
loc_1062fd20:
    push ebp
loc_1062fd21:
    mov ebp, esp
loc_1062fd23:
    sub esp, 0114h
loc_1062fd29:
    mov eax, dword ptr [SecurityCookie]
loc_1062fd2e:
    xor eax, ebp
loc_1062fd30:
    mov dword ptr [ebp - 4], eax
loc_1062fd33:
    push esi
loc_1062fd34:
    lea ecx, [ebp - 0cch]
loc_1062fd37:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_1062fd41:
    call StringCtor
loc_1062fd46:
    lea ecx, [ebp - 0114h]
loc_1062fd4c:
    mov dword ptr [ebp - 0114h], OFFSET Vtable_b9d014
loc_1062fd56:
    call GetFilter
loc_1062fd5b:
    cmp dword ptr [ebp - 0c4h], 0
loc_1062fd5f:
    mov esi, eax
loc_1062fd61:
    mov dword ptr [ebp - 0114h], OFFSET BaseVtable
loc_1062fd6b:
    jl loc_1062fd86
loc_1062fd6d:
    mov eax, dword ptr [ebp - 0cch]
loc_1062fd70:
    test eax, eax
loc_1062fd72:
    je loc_1062fd84
loc_1062fd74:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1062fd7a:
    mov ecx, dword ptr [ecx]
loc_1062fd7c:
    mov edx, dword ptr [ecx]
loc_1062fd7e:
    push eax
loc_1062fd7f:
    mov eax, dword ptr [edx + 014h]
loc_1062fd82:
    call eax
loc_1062fd84:
    mov eax, esi
loc_1062fd86:
    mov ecx, dword ptr [ebp - 4]
loc_1062fd89:
    xor ecx, ebp
loc_1062fd8b:
    pop esi
loc_1062fd8c:
    call CheckCookie
loc_1062fd91:
    mov esp, ebp
loc_1062fd93:
    pop ebp
loc_1062fd94:
    ret 
FilterHitboxModel ENDP
END
