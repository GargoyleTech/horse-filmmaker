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
EXTERN Vtable_ba229c:DWORD
EXTERN Vtable_ba23dc:DWORD
EXTERN Vtable_ba247c:DWORD
EXTERN Vtable_ba459c:DWORD
EXTERN Vtable_ba46dc:DWORD
EXTERN Vtable_ba503c:DWORD
EXTERN Vtable_ba521c:DWORD
EXTERN Vtable_ba535c:DWORD
EXTERN Vtable_ba53fc:DWORD
EXTERN Vtable_ba567c:DWORD
EXTERN Vtable_ba571c:DWORD
EXTERN Vtable_ba5b7c:DWORD
EXTERN Vtable_ba5cbc:DWORD
EXTERN Vtable_ba5d5c:DWORD
EXTERN Vtable_ba5dfc:DWORD
EXTERN Vtable_ba5f3c:DWORD
EXTERN Vtable_ba5fdc:DWORD
EXTERN Vtable_ba611c:DWORD
.code
PUBLIC FilterFadeIn
FilterFadeIn PROC
loc_1067adc0:
    push ebp
loc_1067adc1:
    mov ebp, esp
loc_1067adc3:
    sub esp, 080h
loc_1067adc9:
    mov eax, dword ptr [SecurityCookie]
loc_1067adce:
    xor eax, ebp
loc_1067add0:
    mov dword ptr [ebp - 4], eax
loc_1067add3:
    push esi
loc_1067add4:
    lea ecx, [ebp - 038h]
loc_1067add7:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067ade1:
    call StringCtor
loc_1067ade6:
    lea ecx, [ebp - 080h]
loc_1067adec:
    mov dword ptr [ebp - 080h], OFFSET Vtable_ba229c
loc_1067adf6:
    call GetFilter
loc_1067adfb:
    cmp dword ptr [ebp - 030h], 0
loc_1067adff:
    mov esi, eax
loc_1067ae01:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067ae0b:
    jl loc_1067ae26
loc_1067ae0d:
    mov eax, dword ptr [ebp - 038h]
loc_1067ae10:
    test eax, eax
loc_1067ae12:
    je loc_1067ae24
loc_1067ae14:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067ae1a:
    mov ecx, dword ptr [ecx]
loc_1067ae1c:
    mov edx, dword ptr [ecx]
loc_1067ae1e:
    push eax
loc_1067ae1f:
    mov eax, dword ptr [edx + 014h]
loc_1067ae22:
    call eax
loc_1067ae24:
    mov eax, esi
loc_1067ae26:
    mov ecx, dword ptr [ebp - 4]
loc_1067ae29:
    xor ecx, ebp
loc_1067ae2b:
    pop esi
loc_1067ae2c:
    call CheckCookie
loc_1067ae31:
    mov esp, ebp
loc_1067ae33:
    pop ebp
loc_1067ae34:
    ret 
FilterFadeIn ENDP
PUBLIC FilterFadeInSimple
FilterFadeInSimple PROC
loc_1067af60:
    push ebp
loc_1067af61:
    mov ebp, esp
loc_1067af63:
    sub esp, 078h
loc_1067af69:
    mov eax, dword ptr [SecurityCookie]
loc_1067af6e:
    xor eax, ebp
loc_1067af70:
    mov dword ptr [ebp - 4], eax
loc_1067af73:
    push esi
loc_1067af74:
    lea ecx, [ebp - 030h]
loc_1067af77:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067af81:
    call StringCtor
loc_1067af86:
    lea ecx, [ebp - 078h]
loc_1067af8c:
    mov dword ptr [ebp - 078h], OFFSET Vtable_ba23dc
loc_1067af96:
    call GetFilter
loc_1067af9b:
    cmp dword ptr [ebp - 028h], 0
loc_1067af9f:
    mov esi, eax
loc_1067afa1:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067afab:
    jl loc_1067afc6
loc_1067afad:
    mov eax, dword ptr [ebp - 030h]
loc_1067afb0:
    test eax, eax
loc_1067afb2:
    je loc_1067afc4
loc_1067afb4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067afba:
    mov ecx, dword ptr [ecx]
loc_1067afbc:
    mov edx, dword ptr [ecx]
loc_1067afbe:
    push eax
loc_1067afbf:
    mov eax, dword ptr [edx + 014h]
loc_1067afc2:
    call eax
loc_1067afc4:
    mov eax, esi
loc_1067afc6:
    mov ecx, dword ptr [ebp - 4]
loc_1067afc9:
    xor ecx, ebp
loc_1067afcb:
    pop esi
loc_1067afcc:
    call CheckCookie
loc_1067afd1:
    mov esp, ebp
loc_1067afd3:
    pop ebp
loc_1067afd4:
    ret 
FilterFadeInSimple ENDP
PUBLIC FilterFadeOutSimple
FilterFadeOutSimple PROC
loc_1067b020:
    push ebp
loc_1067b021:
    mov ebp, esp
loc_1067b023:
    sub esp, 078h
loc_1067b029:
    mov eax, dword ptr [SecurityCookie]
loc_1067b02e:
    xor eax, ebp
loc_1067b030:
    mov dword ptr [ebp - 4], eax
loc_1067b033:
    push esi
loc_1067b034:
    lea ecx, [ebp - 030h]
loc_1067b037:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067b041:
    call StringCtor
loc_1067b046:
    lea ecx, [ebp - 078h]
loc_1067b04c:
    mov dword ptr [ebp - 078h], OFFSET Vtable_ba247c
loc_1067b056:
    call GetFilter
loc_1067b05b:
    cmp dword ptr [ebp - 028h], 0
loc_1067b05f:
    mov esi, eax
loc_1067b061:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067b06b:
    jl loc_1067b086
loc_1067b06d:
    mov eax, dword ptr [ebp - 030h]
loc_1067b070:
    test eax, eax
loc_1067b072:
    je loc_1067b084
loc_1067b074:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067b07a:
    mov ecx, dword ptr [ecx]
loc_1067b07c:
    mov edx, dword ptr [ecx]
loc_1067b07e:
    push eax
loc_1067b07f:
    mov eax, dword ptr [edx + 014h]
loc_1067b082:
    call eax
loc_1067b084:
    mov eax, esi
loc_1067b086:
    mov ecx, dword ptr [ebp - 4]
loc_1067b089:
    xor ecx, ebp
loc_1067b08b:
    pop esi
loc_1067b08c:
    call CheckCookie
loc_1067b091:
    mov esp, ebp
loc_1067b093:
    pop ebp
loc_1067b094:
    ret 
FilterFadeOutSimple ENDP
PUBLIC FilterDampenToCP
FilterDampenToCP PROC
loc_1067cd30:
    push ebp
loc_1067cd31:
    mov ebp, esp
loc_1067cd33:
    sub esp, 07ch
loc_1067cd39:
    mov eax, dword ptr [SecurityCookie]
loc_1067cd3e:
    xor eax, ebp
loc_1067cd40:
    mov dword ptr [ebp - 4], eax
loc_1067cd43:
    push esi
loc_1067cd44:
    lea ecx, [ebp - 034h]
loc_1067cd47:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067cd51:
    call StringCtor
loc_1067cd56:
    lea ecx, [ebp - 07ch]
loc_1067cd5c:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_ba459c
loc_1067cd66:
    call GetFilter
loc_1067cd6b:
    cmp dword ptr [ebp - 02ch], 0
loc_1067cd6f:
    mov esi, eax
loc_1067cd71:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067cd7b:
    jl loc_1067cd96
loc_1067cd7d:
    mov eax, dword ptr [ebp - 034h]
loc_1067cd80:
    test eax, eax
loc_1067cd82:
    je loc_1067cd94
loc_1067cd84:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067cd8a:
    mov ecx, dword ptr [ecx]
loc_1067cd8c:
    mov edx, dword ptr [ecx]
loc_1067cd8e:
    push eax
loc_1067cd8f:
    mov eax, dword ptr [edx + 014h]
loc_1067cd92:
    call eax
loc_1067cd94:
    mov eax, esi
loc_1067cd96:
    mov ecx, dword ptr [ebp - 4]
loc_1067cd99:
    xor ecx, ebp
loc_1067cd9b:
    pop esi
loc_1067cd9c:
    call CheckCookie
loc_1067cda1:
    mov esp, ebp
loc_1067cda3:
    pop ebp
loc_1067cda4:
    ret 
FilterDampenToCP ENDP
PUBLIC FilterMovementRigidAttachToCP
FilterMovementRigidAttachToCP PROC
loc_1067cec0:
    push ebp
loc_1067cec1:
    mov ebp, esp
loc_1067cec3:
    sub esp, 078h
loc_1067cec9:
    mov eax, dword ptr [SecurityCookie]
loc_1067cece:
    xor eax, ebp
loc_1067ced0:
    mov dword ptr [ebp - 4], eax
loc_1067ced3:
    push esi
loc_1067ced4:
    lea ecx, [ebp - 030h]
loc_1067ced7:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067cee1:
    call StringCtor
loc_1067cee6:
    lea ecx, [ebp - 078h]
loc_1067ceec:
    mov dword ptr [ebp - 078h], OFFSET Vtable_ba46dc
loc_1067cef6:
    call GetFilter
loc_1067cefb:
    cmp dword ptr [ebp - 028h], 0
loc_1067ceff:
    mov esi, eax
loc_1067cf01:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067cf0b:
    jl loc_1067cf26
loc_1067cf0d:
    mov eax, dword ptr [ebp - 030h]
loc_1067cf10:
    test eax, eax
loc_1067cf12:
    je loc_1067cf24
loc_1067cf14:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067cf1a:
    mov ecx, dword ptr [ecx]
loc_1067cf1c:
    mov edx, dword ptr [ecx]
loc_1067cf1e:
    push eax
loc_1067cf1f:
    mov eax, dword ptr [edx + 014h]
loc_1067cf22:
    call eax
loc_1067cf24:
    mov eax, esi
loc_1067cf26:
    mov ecx, dword ptr [ebp - 4]
loc_1067cf29:
    xor ecx, ebp
loc_1067cf2b:
    pop esi
loc_1067cf2c:
    call CheckCookie
loc_1067cf31:
    mov esp, ebp
loc_1067cf33:
    pop ebp
loc_1067cf34:
    ret 
FilterMovementRigidAttachToCP ENDP
PUBLIC FilterVelocityMatchingForce
FilterVelocityMatchingForce PROC
loc_1067d7a0:
    push ebp
loc_1067d7a1:
    mov ebp, esp
loc_1067d7a3:
    sub esp, 07ch
loc_1067d7a9:
    mov eax, dword ptr [SecurityCookie]
loc_1067d7ae:
    xor eax, ebp
loc_1067d7b0:
    mov dword ptr [ebp - 4], eax
loc_1067d7b3:
    push esi
loc_1067d7b4:
    lea ecx, [ebp - 034h]
loc_1067d7b7:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067d7c1:
    call StringCtor
loc_1067d7c6:
    lea ecx, [ebp - 07ch]
loc_1067d7cc:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_ba503c
loc_1067d7d6:
    call GetFilter
loc_1067d7db:
    cmp dword ptr [ebp - 02ch], 0
loc_1067d7df:
    mov esi, eax
loc_1067d7e1:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067d7eb:
    jl loc_1067d806
loc_1067d7ed:
    mov eax, dword ptr [ebp - 034h]
loc_1067d7f0:
    test eax, eax
loc_1067d7f2:
    je loc_1067d804
loc_1067d7f4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067d7fa:
    mov ecx, dword ptr [ecx]
loc_1067d7fc:
    mov edx, dword ptr [ecx]
loc_1067d7fe:
    push eax
loc_1067d7ff:
    mov eax, dword ptr [edx + 014h]
loc_1067d802:
    call eax
loc_1067d804:
    mov eax, esi
loc_1067d806:
    mov ecx, dword ptr [ebp - 4]
loc_1067d809:
    xor ecx, ebp
loc_1067d80b:
    pop esi
loc_1067d80c:
    call CheckCookie
loc_1067d811:
    mov esp, ebp
loc_1067d813:
    pop ebp
loc_1067d814:
    ret 
FilterVelocityMatchingForce ENDP
PUBLIC FilterOrientTo2dDirection
FilterOrientTo2dDirection PROC
loc_1067da00:
    push ebp
loc_1067da01:
    mov ebp, esp
loc_1067da03:
    sub esp, 07ch
loc_1067da09:
    mov eax, dword ptr [SecurityCookie]
loc_1067da0e:
    xor eax, ebp
loc_1067da10:
    mov dword ptr [ebp - 4], eax
loc_1067da13:
    push esi
loc_1067da14:
    lea ecx, [ebp - 034h]
loc_1067da17:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067da21:
    call StringCtor
loc_1067da26:
    lea ecx, [ebp - 07ch]
loc_1067da2c:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_ba521c
loc_1067da36:
    call GetFilter
loc_1067da3b:
    cmp dword ptr [ebp - 02ch], 0
loc_1067da3f:
    mov esi, eax
loc_1067da41:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067da4b:
    jl loc_1067da66
loc_1067da4d:
    mov eax, dword ptr [ebp - 034h]
loc_1067da50:
    test eax, eax
loc_1067da52:
    je loc_1067da64
loc_1067da54:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067da5a:
    mov ecx, dword ptr [ecx]
loc_1067da5c:
    mov edx, dword ptr [ecx]
loc_1067da5e:
    push eax
loc_1067da5f:
    mov eax, dword ptr [edx + 014h]
loc_1067da62:
    call eax
loc_1067da64:
    mov eax, esi
loc_1067da66:
    mov ecx, dword ptr [ebp - 4]
loc_1067da69:
    xor ecx, ebp
loc_1067da6b:
    pop esi
loc_1067da6c:
    call CheckCookie
loc_1067da71:
    mov esp, ebp
loc_1067da73:
    pop ebp
loc_1067da74:
    ret 
FilterOrientTo2dDirection ENDP
PUBLIC FilterStopAfterCPDuration
FilterStopAfterCPDuration PROC
loc_1067db90:
    push ebp
loc_1067db91:
    mov ebp, esp
loc_1067db93:
    sub esp, 080h
loc_1067db99:
    mov eax, dword ptr [SecurityCookie]
loc_1067db9e:
    xor eax, ebp
loc_1067dba0:
    mov dword ptr [ebp - 4], eax
loc_1067dba3:
    push esi
loc_1067dba4:
    lea ecx, [ebp - 038h]
loc_1067dba7:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067dbb1:
    call StringCtor
loc_1067dbb6:
    lea ecx, [ebp - 080h]
loc_1067dbbc:
    mov dword ptr [ebp - 080h], OFFSET Vtable_ba535c
loc_1067dbc6:
    call GetFilter
loc_1067dbcb:
    cmp dword ptr [ebp - 030h], 0
loc_1067dbcf:
    mov esi, eax
loc_1067dbd1:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067dbdb:
    jl loc_1067dbf6
loc_1067dbdd:
    mov eax, dword ptr [ebp - 038h]
loc_1067dbe0:
    test eax, eax
loc_1067dbe2:
    je loc_1067dbf4
loc_1067dbe4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067dbea:
    mov ecx, dword ptr [ecx]
loc_1067dbec:
    mov edx, dword ptr [ecx]
loc_1067dbee:
    push eax
loc_1067dbef:
    mov eax, dword ptr [edx + 014h]
loc_1067dbf2:
    call eax
loc_1067dbf4:
    mov eax, esi
loc_1067dbf6:
    mov ecx, dword ptr [ebp - 4]
loc_1067dbf9:
    xor ecx, ebp
loc_1067dbfb:
    pop esi
loc_1067dbfc:
    call CheckCookie
loc_1067dc01:
    mov esp, ebp
loc_1067dc03:
    pop ebp
loc_1067dc04:
    ret 
FilterStopAfterCPDuration ENDP
PUBLIC FilterOrient2DRelToCP
FilterOrient2DRelToCP PROC
loc_1067dc50:
    push ebp
loc_1067dc51:
    mov ebp, esp
loc_1067dc53:
    sub esp, 080h
loc_1067dc59:
    mov eax, dword ptr [SecurityCookie]
loc_1067dc5e:
    xor eax, ebp
loc_1067dc60:
    mov dword ptr [ebp - 4], eax
loc_1067dc63:
    push esi
loc_1067dc64:
    lea ecx, [ebp - 038h]
loc_1067dc67:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067dc71:
    call StringCtor
loc_1067dc76:
    lea ecx, [ebp - 080h]
loc_1067dc7c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_ba53fc
loc_1067dc86:
    call GetFilter
loc_1067dc8b:
    cmp dword ptr [ebp - 030h], 0
loc_1067dc8f:
    mov esi, eax
loc_1067dc91:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067dc9b:
    jl loc_1067dcb6
loc_1067dc9d:
    mov eax, dword ptr [ebp - 038h]
loc_1067dca0:
    test eax, eax
loc_1067dca2:
    je loc_1067dcb4
loc_1067dca4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067dcaa:
    mov ecx, dword ptr [ecx]
loc_1067dcac:
    mov edx, dword ptr [ecx]
loc_1067dcae:
    push eax
loc_1067dcaf:
    mov eax, dword ptr [edx + 014h]
loc_1067dcb2:
    call eax
loc_1067dcb4:
    mov eax, esi
loc_1067dcb6:
    mov ecx, dword ptr [ebp - 4]
loc_1067dcb9:
    xor ecx, ebp
loc_1067dcbb:
    pop esi
loc_1067dcbc:
    call CheckCookie
loc_1067dcc1:
    mov esp, ebp
loc_1067dcc3:
    pop ebp
loc_1067dcc4:
    ret 
FilterOrient2DRelToCP ENDP
PUBLIC FilterMaxVelocity
FilterMaxVelocity PROC
loc_1067df80:
    push ebp
loc_1067df81:
    mov ebp, esp
loc_1067df83:
    sub esp, 07ch
loc_1067df89:
    mov eax, dword ptr [SecurityCookie]
loc_1067df8e:
    xor eax, ebp
loc_1067df90:
    mov dword ptr [ebp - 4], eax
loc_1067df93:
    push esi
loc_1067df94:
    lea ecx, [ebp - 034h]
loc_1067df97:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067dfa1:
    call StringCtor
loc_1067dfa6:
    lea ecx, [ebp - 07ch]
loc_1067dfac:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_ba567c
loc_1067dfb6:
    call GetFilter
loc_1067dfbb:
    cmp dword ptr [ebp - 02ch], 0
loc_1067dfbf:
    mov esi, eax
loc_1067dfc1:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067dfcb:
    jl loc_1067dfe6
loc_1067dfcd:
    mov eax, dword ptr [ebp - 034h]
loc_1067dfd0:
    test eax, eax
loc_1067dfd2:
    je loc_1067dfe4
loc_1067dfd4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067dfda:
    mov ecx, dword ptr [ecx]
loc_1067dfdc:
    mov edx, dword ptr [ecx]
loc_1067dfde:
    push eax
loc_1067dfdf:
    mov eax, dword ptr [edx + 014h]
loc_1067dfe2:
    call eax
loc_1067dfe4:
    mov eax, esi
loc_1067dfe6:
    mov ecx, dword ptr [ebp - 4]
loc_1067dfe9:
    xor ecx, ebp
loc_1067dfeb:
    pop esi
loc_1067dfec:
    call CheckCookie
loc_1067dff1:
    mov esp, ebp
loc_1067dff3:
    pop ebp
loc_1067dff4:
    ret 
FilterMaxVelocity ENDP
PUBLIC FilterLagCompensation
FilterLagCompensation PROC
loc_1067e040:
    push ebp
loc_1067e041:
    mov ebp, esp
loc_1067e043:
    sub esp, 080h
loc_1067e049:
    mov eax, dword ptr [SecurityCookie]
loc_1067e04e:
    xor eax, ebp
loc_1067e050:
    mov dword ptr [ebp - 4], eax
loc_1067e053:
    push esi
loc_1067e054:
    lea ecx, [ebp - 038h]
loc_1067e057:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067e061:
    call StringCtor
loc_1067e066:
    lea ecx, [ebp - 080h]
loc_1067e06c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_ba571c
loc_1067e076:
    call GetFilter
loc_1067e07b:
    cmp dword ptr [ebp - 030h], 0
loc_1067e07f:
    mov esi, eax
loc_1067e081:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067e08b:
    jl loc_1067e0a6
loc_1067e08d:
    mov eax, dword ptr [ebp - 038h]
loc_1067e090:
    test eax, eax
loc_1067e092:
    je loc_1067e0a4
loc_1067e094:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e09a:
    mov ecx, dword ptr [ecx]
loc_1067e09c:
    mov edx, dword ptr [ecx]
loc_1067e09e:
    push eax
loc_1067e09f:
    mov eax, dword ptr [edx + 014h]
loc_1067e0a2:
    call eax
loc_1067e0a4:
    mov eax, esi
loc_1067e0a6:
    mov ecx, dword ptr [ebp - 4]
loc_1067e0a9:
    xor ecx, ebp
loc_1067e0ab:
    pop esi
loc_1067e0ac:
    call CheckCookie
loc_1067e0b1:
    mov esp, ebp
loc_1067e0b3:
    pop ebp
loc_1067e0b4:
    ret 
FilterLagCompensation ENDP
PUBLIC FilterReplaceSnapshotFromEcon
FilterReplaceSnapshotFromEcon PROC
loc_1067e4d0:
    push ebp
loc_1067e4d1:
    mov ebp, esp
loc_1067e4d3:
    sub esp, 078h
loc_1067e4d9:
    mov eax, dword ptr [SecurityCookie]
loc_1067e4de:
    xor eax, ebp
loc_1067e4e0:
    mov dword ptr [ebp - 4], eax
loc_1067e4e3:
    push esi
loc_1067e4e4:
    lea ecx, [ebp - 030h]
loc_1067e4e7:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067e4f1:
    call StringCtor
loc_1067e4f6:
    lea ecx, [ebp - 078h]
loc_1067e4fc:
    mov dword ptr [ebp - 078h], OFFSET Vtable_ba5b7c
loc_1067e506:
    call GetFilter
loc_1067e50b:
    cmp dword ptr [ebp - 028h], 0
loc_1067e50f:
    mov esi, eax
loc_1067e511:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067e51b:
    jl loc_1067e536
loc_1067e51d:
    mov eax, dword ptr [ebp - 030h]
loc_1067e520:
    test eax, eax
loc_1067e522:
    je loc_1067e534
loc_1067e524:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e52a:
    mov ecx, dword ptr [ecx]
loc_1067e52c:
    mov edx, dword ptr [ecx]
loc_1067e52e:
    push eax
loc_1067e52f:
    mov eax, dword ptr [edx + 014h]
loc_1067e532:
    call eax
loc_1067e534:
    mov eax, esi
loc_1067e536:
    mov ecx, dword ptr [ebp - 4]
loc_1067e539:
    xor ecx, ebp
loc_1067e53b:
    pop esi
loc_1067e53c:
    call CheckCookie
loc_1067e541:
    mov esp, ebp
loc_1067e543:
    pop ebp
loc_1067e544:
    ret 
FilterReplaceSnapshotFromEcon ENDP
PUBLIC FilterRemapVelocityToVector
FilterRemapVelocityToVector PROC
loc_1067e660:
    push ebp
loc_1067e661:
    mov ebp, esp
loc_1067e663:
    sub esp, 07ch
loc_1067e669:
    mov eax, dword ptr [SecurityCookie]
loc_1067e66e:
    xor eax, ebp
loc_1067e670:
    mov dword ptr [ebp - 4], eax
loc_1067e673:
    push esi
loc_1067e674:
    lea ecx, [ebp - 034h]
loc_1067e677:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067e681:
    call StringCtor
loc_1067e686:
    lea ecx, [ebp - 07ch]
loc_1067e68c:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_ba5cbc
loc_1067e696:
    call GetFilter
loc_1067e69b:
    cmp dword ptr [ebp - 02ch], 0
loc_1067e69f:
    mov esi, eax
loc_1067e6a1:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067e6ab:
    jl loc_1067e6c6
loc_1067e6ad:
    mov eax, dword ptr [ebp - 034h]
loc_1067e6b0:
    test eax, eax
loc_1067e6b2:
    je loc_1067e6c4
loc_1067e6b4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e6ba:
    mov ecx, dword ptr [ecx]
loc_1067e6bc:
    mov edx, dword ptr [ecx]
loc_1067e6be:
    push eax
loc_1067e6bf:
    mov eax, dword ptr [edx + 014h]
loc_1067e6c2:
    call eax
loc_1067e6c4:
    mov eax, esi
loc_1067e6c6:
    mov ecx, dword ptr [ebp - 4]
loc_1067e6c9:
    xor ecx, ebp
loc_1067e6cb:
    pop esi
loc_1067e6cc:
    call CheckCookie
loc_1067e6d1:
    mov esp, ebp
loc_1067e6d3:
    pop ebp
loc_1067e6d4:
    ret 
FilterRemapVelocityToVector ENDP
PUBLIC FilterRemapCPVelocityToVector
FilterRemapCPVelocityToVector PROC
loc_1067e720:
    push ebp
loc_1067e721:
    mov ebp, esp
loc_1067e723:
    sub esp, 080h
loc_1067e729:
    mov eax, dword ptr [SecurityCookie]
loc_1067e72e:
    xor eax, ebp
loc_1067e730:
    mov dword ptr [ebp - 4], eax
loc_1067e733:
    push esi
loc_1067e734:
    lea ecx, [ebp - 038h]
loc_1067e737:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067e741:
    call StringCtor
loc_1067e746:
    lea ecx, [ebp - 080h]
loc_1067e74c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_ba5d5c
loc_1067e756:
    call GetFilter
loc_1067e75b:
    cmp dword ptr [ebp - 030h], 0
loc_1067e75f:
    mov esi, eax
loc_1067e761:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067e76b:
    jl loc_1067e786
loc_1067e76d:
    mov eax, dword ptr [ebp - 038h]
loc_1067e770:
    test eax, eax
loc_1067e772:
    je loc_1067e784
loc_1067e774:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e77a:
    mov ecx, dword ptr [ecx]
loc_1067e77c:
    mov edx, dword ptr [ecx]
loc_1067e77e:
    push eax
loc_1067e77f:
    mov eax, dword ptr [edx + 014h]
loc_1067e782:
    call eax
loc_1067e784:
    mov eax, esi
loc_1067e786:
    mov ecx, dword ptr [ebp - 4]
loc_1067e789:
    xor ecx, ebp
loc_1067e78b:
    pop esi
loc_1067e78c:
    call CheckCookie
loc_1067e791:
    mov esp, ebp
loc_1067e793:
    pop ebp
loc_1067e794:
    ret 
FilterRemapCPVelocityToVector ENDP
PUBLIC FilterSetCPOrientationToDirection
FilterSetCPOrientationToDirection PROC
loc_1067e7e0:
    push ebp
loc_1067e7e1:
    mov ebp, esp
loc_1067e7e3:
    sub esp, 078h
loc_1067e7e9:
    mov eax, dword ptr [SecurityCookie]
loc_1067e7ee:
    xor eax, ebp
loc_1067e7f0:
    mov dword ptr [ebp - 4], eax
loc_1067e7f3:
    push esi
loc_1067e7f4:
    lea ecx, [ebp - 030h]
loc_1067e7f7:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067e801:
    call StringCtor
loc_1067e806:
    lea ecx, [ebp - 078h]
loc_1067e80c:
    mov dword ptr [ebp - 078h], OFFSET Vtable_ba5dfc
loc_1067e816:
    call GetFilter
loc_1067e81b:
    cmp dword ptr [ebp - 028h], 0
loc_1067e81f:
    mov esi, eax
loc_1067e821:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067e82b:
    jl loc_1067e846
loc_1067e82d:
    mov eax, dword ptr [ebp - 030h]
loc_1067e830:
    test eax, eax
loc_1067e832:
    je loc_1067e844
loc_1067e834:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e83a:
    mov ecx, dword ptr [ecx]
loc_1067e83c:
    mov edx, dword ptr [ecx]
loc_1067e83e:
    push eax
loc_1067e83f:
    mov eax, dword ptr [edx + 014h]
loc_1067e842:
    call eax
loc_1067e844:
    mov eax, esi
loc_1067e846:
    mov ecx, dword ptr [ebp - 4]
loc_1067e849:
    xor ecx, ebp
loc_1067e84b:
    pop esi
loc_1067e84c:
    call CheckCookie
loc_1067e851:
    mov esp, ebp
loc_1067e853:
    pop ebp
loc_1067e854:
    ret 
FilterSetCPOrientationToDirection ENDP
PUBLIC FilterNormalizeVector
FilterNormalizeVector PROC
loc_1067e970:
    push ebp
loc_1067e971:
    mov ebp, esp
loc_1067e973:
    sub esp, 078h
loc_1067e979:
    mov eax, dword ptr [SecurityCookie]
loc_1067e97e:
    xor eax, ebp
loc_1067e980:
    mov dword ptr [ebp - 4], eax
loc_1067e983:
    push esi
loc_1067e984:
    lea ecx, [ebp - 030h]
loc_1067e987:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067e991:
    call StringCtor
loc_1067e996:
    lea ecx, [ebp - 078h]
loc_1067e99c:
    mov dword ptr [ebp - 078h], OFFSET Vtable_ba5f3c
loc_1067e9a6:
    call GetFilter
loc_1067e9ab:
    cmp dword ptr [ebp - 028h], 0
loc_1067e9af:
    mov esi, eax
loc_1067e9b1:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1067e9bb:
    jl loc_1067e9d6
loc_1067e9bd:
    mov eax, dword ptr [ebp - 030h]
loc_1067e9c0:
    test eax, eax
loc_1067e9c2:
    je loc_1067e9d4
loc_1067e9c4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067e9ca:
    mov ecx, dword ptr [ecx]
loc_1067e9cc:
    mov edx, dword ptr [ecx]
loc_1067e9ce:
    push eax
loc_1067e9cf:
    mov eax, dword ptr [edx + 014h]
loc_1067e9d2:
    call eax
loc_1067e9d4:
    mov eax, esi
loc_1067e9d6:
    mov ecx, dword ptr [ebp - 4]
loc_1067e9d9:
    xor ecx, ebp
loc_1067e9db:
    pop esi
loc_1067e9dc:
    call CheckCookie
loc_1067e9e1:
    mov esp, ebp
loc_1067e9e3:
    pop ebp
loc_1067e9e4:
    ret 
FilterNormalizeVector ENDP
PUBLIC FilterRemapControlPointDirectionToVector
FilterRemapControlPointDirectionToVector PROC
loc_1067ea30:
    push ebp
loc_1067ea31:
    mov ebp, esp
loc_1067ea33:
    sub esp, 07ch
loc_1067ea39:
    mov eax, dword ptr [SecurityCookie]
loc_1067ea3e:
    xor eax, ebp
loc_1067ea40:
    mov dword ptr [ebp - 4], eax
loc_1067ea43:
    push esi
loc_1067ea44:
    lea ecx, [ebp - 034h]
loc_1067ea47:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067ea51:
    call StringCtor
loc_1067ea56:
    lea ecx, [ebp - 07ch]
loc_1067ea5c:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_ba5fdc
loc_1067ea66:
    call GetFilter
loc_1067ea6b:
    cmp dword ptr [ebp - 02ch], 0
loc_1067ea6f:
    mov esi, eax
loc_1067ea71:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1067ea7b:
    jl loc_1067ea96
loc_1067ea7d:
    mov eax, dword ptr [ebp - 034h]
loc_1067ea80:
    test eax, eax
loc_1067ea82:
    je loc_1067ea94
loc_1067ea84:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067ea8a:
    mov ecx, dword ptr [ecx]
loc_1067ea8c:
    mov edx, dword ptr [ecx]
loc_1067ea8e:
    push eax
loc_1067ea8f:
    mov eax, dword ptr [edx + 014h]
loc_1067ea92:
    call eax
loc_1067ea94:
    mov eax, esi
loc_1067ea96:
    mov ecx, dword ptr [ebp - 4]
loc_1067ea99:
    xor ecx, ebp
loc_1067ea9b:
    pop esi
loc_1067ea9c:
    call CheckCookie
loc_1067eaa1:
    mov esp, ebp
loc_1067eaa3:
    pop ebp
loc_1067eaa4:
    ret 
FilterRemapControlPointDirectionToVector ENDP
PUBLIC FilterRemapCPOrientationToRotations
FilterRemapCPOrientationToRotations PROC
loc_1067ebc0:
    push ebp
loc_1067ebc1:
    mov ebp, esp
loc_1067ebc3:
    sub esp, 080h
loc_1067ebc9:
    mov eax, dword ptr [SecurityCookie]
loc_1067ebce:
    xor eax, ebp
loc_1067ebd0:
    mov dword ptr [ebp - 4], eax
loc_1067ebd3:
    push esi
loc_1067ebd4:
    lea ecx, [ebp - 038h]
loc_1067ebd7:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067ebe1:
    call StringCtor
loc_1067ebe6:
    lea ecx, [ebp - 080h]
loc_1067ebec:
    mov dword ptr [ebp - 080h], OFFSET Vtable_ba611c
loc_1067ebf6:
    call GetFilter
loc_1067ebfb:
    cmp dword ptr [ebp - 030h], 0
loc_1067ebff:
    mov esi, eax
loc_1067ec01:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1067ec0b:
    jl loc_1067ec26
loc_1067ec0d:
    mov eax, dword ptr [ebp - 038h]
loc_1067ec10:
    test eax, eax
loc_1067ec12:
    je loc_1067ec24
loc_1067ec14:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1067ec1a:
    mov ecx, dword ptr [ecx]
loc_1067ec1c:
    mov edx, dword ptr [ecx]
loc_1067ec1e:
    push eax
loc_1067ec1f:
    mov eax, dword ptr [edx + 014h]
loc_1067ec22:
    call eax
loc_1067ec24:
    mov eax, esi
loc_1067ec26:
    mov ecx, dword ptr [ebp - 4]
loc_1067ec29:
    xor ecx, ebp
loc_1067ec2b:
    pop esi
loc_1067ec2c:
    call CheckCookie
loc_1067ec31:
    mov esp, ebp
loc_1067ec33:
    pop ebp
loc_1067ec34:
    ret 
FilterRemapCPOrientationToRotations ENDP
END
