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
EXTERN Vtable_b9d294:DWORD
EXTERN Vtable_b9d514:DWORD
EXTERN Vtable_b9d834:DWORD
EXTERN Vtable_b9d8d4:DWORD
EXTERN Vtable_b9dd4c:DWORD
EXTERN Vtable_b9ddec:DWORD
EXTERN Vtable_b9e38c:DWORD
EXTERN Vtable_b9e56c:DWORD
EXTERN Vtable_b9e92c:DWORD
EXTERN Vtable_b9e9cc:DWORD
EXTERN Vtable_b9ec4c:DWORD
EXTERN Vtable_b9ed8c:DWORD
EXTERN Vtable_b9f5ac:DWORD
EXTERN Vtable_b9f64c:DWORD
EXTERN Vtable_b9f6ec:DWORD
.code
PUBLIC FilterPositionOffsetToCP
FilterPositionOffsetToCP PROC
loc_10630060:
    push ebp
loc_10630061:
    mov ebp, esp
loc_10630063:
    sub esp, 080h
loc_10630069:
    mov eax, dword ptr [SecurityCookie]
loc_1063006e:
    xor eax, ebp
loc_10630070:
    mov dword ptr [ebp - 4], eax
loc_10630073:
    push esi
loc_10630074:
    lea ecx, [ebp - 038h]
loc_10630077:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10630081:
    call StringCtor
loc_10630086:
    lea ecx, [ebp - 080h]
loc_1063008c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9d294
loc_10630096:
    call GetFilter
loc_1063009b:
    cmp dword ptr [ebp - 030h], 0
loc_1063009f:
    mov esi, eax
loc_106300a1:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_106300ab:
    jl loc_106300c6
loc_106300ad:
    mov eax, dword ptr [ebp - 038h]
loc_106300b0:
    test eax, eax
loc_106300b2:
    je loc_106300c4
loc_106300b4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106300ba:
    mov ecx, dword ptr [ecx]
loc_106300bc:
    mov edx, dword ptr [ecx]
loc_106300be:
    push eax
loc_106300bf:
    mov eax, dword ptr [edx + 014h]
loc_106300c2:
    call eax
loc_106300c4:
    mov eax, esi
loc_106300c6:
    mov ecx, dword ptr [ebp - 4]
loc_106300c9:
    xor ecx, ebp
loc_106300cb:
    pop esi
loc_106300cc:
    call CheckCookie
loc_106300d1:
    mov esp, ebp
loc_106300d3:
    pop ebp
loc_106300d4:
    ret 
FilterPositionOffsetToCP ENDP
PUBLIC FilterRandomLifeTime
FilterRandomLifeTime PROC
loc_10630390:
    push ebp
loc_10630391:
    mov ebp, esp
loc_10630393:
    sub esp, 080h
loc_10630399:
    mov eax, dword ptr [SecurityCookie]
loc_1063039e:
    xor eax, ebp
loc_106303a0:
    mov dword ptr [ebp - 4], eax
loc_106303a3:
    push esi
loc_106303a4:
    lea ecx, [ebp - 038h]
loc_106303a7:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_106303b1:
    call StringCtor
loc_106303b6:
    lea ecx, [ebp - 080h]
loc_106303bc:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9d514
loc_106303c6:
    call GetFilter
loc_106303cb:
    cmp dword ptr [ebp - 030h], 0
loc_106303cf:
    mov esi, eax
loc_106303d1:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_106303db:
    jl loc_106303f6
loc_106303dd:
    mov eax, dword ptr [ebp - 038h]
loc_106303e0:
    test eax, eax
loc_106303e2:
    je loc_106303f4
loc_106303e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106303ea:
    mov ecx, dword ptr [ecx]
loc_106303ec:
    mov edx, dword ptr [ecx]
loc_106303ee:
    push eax
loc_106303ef:
    mov eax, dword ptr [edx + 014h]
loc_106303f2:
    call eax
loc_106303f4:
    mov eax, esi
loc_106303f6:
    mov ecx, dword ptr [ebp - 4]
loc_106303f9:
    xor ecx, ebp
loc_106303fb:
    pop esi
loc_106303fc:
    call CheckCookie
loc_10630401:
    mov esp, ebp
loc_10630403:
    pop ebp
loc_10630404:
    ret 
FilterRandomLifeTime ENDP
PUBLIC FilterRandomAlphaWindowThreshold
FilterRandomAlphaWindowThreshold PROC
loc_10630790:
    push ebp
loc_10630791:
    mov ebp, esp
loc_10630793:
    sub esp, 080h
loc_10630799:
    mov eax, dword ptr [SecurityCookie]
loc_1063079e:
    xor eax, ebp
loc_106307a0:
    mov dword ptr [ebp - 4], eax
loc_106307a3:
    push esi
loc_106307a4:
    lea ecx, [ebp - 038h]
loc_106307a7:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_106307b1:
    call StringCtor
loc_106307b6:
    lea ecx, [ebp - 080h]
loc_106307bc:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9d834
loc_106307c6:
    call GetFilter
loc_106307cb:
    cmp dword ptr [ebp - 030h], 0
loc_106307cf:
    mov esi, eax
loc_106307d1:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_106307db:
    jl loc_106307f6
loc_106307dd:
    mov eax, dword ptr [ebp - 038h]
loc_106307e0:
    test eax, eax
loc_106307e2:
    je loc_106307f4
loc_106307e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106307ea:
    mov ecx, dword ptr [ecx]
loc_106307ec:
    mov edx, dword ptr [ecx]
loc_106307ee:
    push eax
loc_106307ef:
    mov eax, dword ptr [edx + 014h]
loc_106307f2:
    call eax
loc_106307f4:
    mov eax, esi
loc_106307f6:
    mov ecx, dword ptr [ebp - 4]
loc_106307f9:
    xor ecx, ebp
loc_106307fb:
    pop esi
loc_106307fc:
    call CheckCookie
loc_10630801:
    mov esp, ebp
loc_10630803:
    pop ebp
loc_10630804:
    ret 
FilterRandomAlphaWindowThreshold ENDP
PUBLIC FilterRandomRadius
FilterRandomRadius PROC
loc_10630850:
    push ebp
loc_10630851:
    mov ebp, esp
loc_10630853:
    sub esp, 080h
loc_10630859:
    mov eax, dword ptr [SecurityCookie]
loc_1063085e:
    xor eax, ebp
loc_10630860:
    mov dword ptr [ebp - 4], eax
loc_10630863:
    push esi
loc_10630864:
    lea ecx, [ebp - 038h]
loc_10630867:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10630871:
    call StringCtor
loc_10630876:
    lea ecx, [ebp - 080h]
loc_1063087c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9d8d4
loc_10630886:
    call GetFilter
loc_1063088b:
    cmp dword ptr [ebp - 030h], 0
loc_1063088f:
    mov esi, eax
loc_10630891:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_1063089b:
    jl loc_106308b6
loc_1063089d:
    mov eax, dword ptr [ebp - 038h]
loc_106308a0:
    test eax, eax
loc_106308a2:
    je loc_106308b4
loc_106308a4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106308aa:
    mov ecx, dword ptr [ecx]
loc_106308ac:
    mov edx, dword ptr [ecx]
loc_106308ae:
    push eax
loc_106308af:
    mov eax, dword ptr [edx + 014h]
loc_106308b2:
    call eax
loc_106308b4:
    mov eax, esi
loc_106308b6:
    mov ecx, dword ptr [ebp - 4]
loc_106308b9:
    xor ecx, ebp
loc_106308bb:
    pop esi
loc_106308bc:
    call CheckCookie
loc_106308c1:
    mov esp, ebp
loc_106308c3:
    pop ebp
loc_106308c4:
    ret 
FilterRandomRadius ENDP
PUBLIC FilterRandomTrailLength
FilterRandomTrailLength PROC
loc_10630e50:
    push ebp
loc_10630e51:
    mov ebp, esp
loc_10630e53:
    sub esp, 080h
loc_10630e59:
    mov eax, dword ptr [SecurityCookie]
loc_10630e5e:
    xor eax, ebp
loc_10630e60:
    mov dword ptr [ebp - 4], eax
loc_10630e63:
    push esi
loc_10630e64:
    lea ecx, [ebp - 038h]
loc_10630e67:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10630e71:
    call StringCtor
loc_10630e76:
    lea ecx, [ebp - 080h]
loc_10630e7c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9dd4c
loc_10630e86:
    call GetFilter
loc_10630e8b:
    cmp dword ptr [ebp - 030h], 0
loc_10630e8f:
    mov esi, eax
loc_10630e91:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10630e9b:
    jl loc_10630eb6
loc_10630e9d:
    mov eax, dword ptr [ebp - 038h]
loc_10630ea0:
    test eax, eax
loc_10630ea2:
    je loc_10630eb4
loc_10630ea4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10630eaa:
    mov ecx, dword ptr [ecx]
loc_10630eac:
    mov edx, dword ptr [ecx]
loc_10630eae:
    push eax
loc_10630eaf:
    mov eax, dword ptr [edx + 014h]
loc_10630eb2:
    call eax
loc_10630eb4:
    mov eax, esi
loc_10630eb6:
    mov ecx, dword ptr [ebp - 4]
loc_10630eb9:
    xor ecx, ebp
loc_10630ebb:
    pop esi
loc_10630ebc:
    call CheckCookie
loc_10630ec1:
    mov esp, ebp
loc_10630ec3:
    pop ebp
loc_10630ec4:
    ret 
FilterRandomTrailLength ENDP
PUBLIC FilterRandomSequence
FilterRandomSequence PROC
loc_10630f10:
    push ebp
loc_10630f11:
    mov ebp, esp
loc_10630f13:
    sub esp, 080h
loc_10630f19:
    mov eax, dword ptr [SecurityCookie]
loc_10630f1e:
    xor eax, ebp
loc_10630f20:
    mov dword ptr [ebp - 4], eax
loc_10630f23:
    push esi
loc_10630f24:
    lea ecx, [ebp - 038h]
loc_10630f27:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10630f31:
    call StringCtor
loc_10630f36:
    lea ecx, [ebp - 080h]
loc_10630f3c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9ddec
loc_10630f46:
    call GetFilter
loc_10630f4b:
    cmp dword ptr [ebp - 030h], 0
loc_10630f4f:
    mov esi, eax
loc_10630f51:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10630f5b:
    jl loc_10630f76
loc_10630f5d:
    mov eax, dword ptr [ebp - 038h]
loc_10630f60:
    test eax, eax
loc_10630f62:
    je loc_10630f74
loc_10630f64:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10630f6a:
    mov ecx, dword ptr [ecx]
loc_10630f6c:
    mov edx, dword ptr [ecx]
loc_10630f6e:
    push eax
loc_10630f6f:
    mov eax, dword ptr [edx + 014h]
loc_10630f72:
    call eax
loc_10630f74:
    mov eax, esi
loc_10630f76:
    mov ecx, dword ptr [ebp - 4]
loc_10630f79:
    xor ecx, ebp
loc_10630f7b:
    pop esi
loc_10630f7c:
    call CheckCookie
loc_10630f81:
    mov esp, ebp
loc_10630f83:
    pop ebp
loc_10630f84:
    ret 
FilterRandomSequence ENDP
PUBLIC FilterInheritVelocity
FilterInheritVelocity PROC
loc_106314d0:
    push ebp
loc_106314d1:
    mov ebp, esp
loc_106314d3:
    sub esp, 07ch
loc_106314d9:
    mov eax, dword ptr [SecurityCookie]
loc_106314de:
    xor eax, ebp
loc_106314e0:
    mov dword ptr [ebp - 4], eax
loc_106314e3:
    push esi
loc_106314e4:
    lea ecx, [ebp - 034h]
loc_106314e7:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_106314f1:
    call StringCtor
loc_106314f6:
    lea ecx, [ebp - 07ch]
loc_106314fc:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_b9e38c
loc_10631506:
    call GetFilter
loc_1063150b:
    cmp dword ptr [ebp - 02ch], 0
loc_1063150f:
    mov esi, eax
loc_10631511:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_1063151b:
    jl loc_10631536
loc_1063151d:
    mov eax, dword ptr [ebp - 034h]
loc_10631520:
    test eax, eax
loc_10631522:
    je loc_10631534
loc_10631524:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063152a:
    mov ecx, dword ptr [ecx]
loc_1063152c:
    mov edx, dword ptr [ecx]
loc_1063152e:
    push eax
loc_1063152f:
    mov eax, dword ptr [edx + 014h]
loc_10631532:
    call eax
loc_10631534:
    mov eax, esi
loc_10631536:
    mov ecx, dword ptr [ebp - 4]
loc_10631539:
    xor ecx, ebp
loc_1063153b:
    pop esi
loc_1063153c:
    call CheckCookie
loc_10631541:
    mov esp, ebp
loc_10631543:
    pop ebp
loc_10631544:
    ret 
FilterInheritVelocity ENDP
PUBLIC FilterSequenceLifeTime
FilterSequenceLifeTime PROC
loc_10631730:
    push ebp
loc_10631731:
    mov ebp, esp
loc_10631733:
    sub esp, 078h
loc_10631739:
    mov eax, dword ptr [SecurityCookie]
loc_1063173e:
    xor eax, ebp
loc_10631740:
    mov dword ptr [ebp - 4], eax
loc_10631743:
    push esi
loc_10631744:
    lea ecx, [ebp - 030h]
loc_10631747:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_10631751:
    call StringCtor
loc_10631756:
    lea ecx, [ebp - 078h]
loc_1063175c:
    mov dword ptr [ebp - 078h], OFFSET Vtable_b9e56c
loc_10631766:
    call GetFilter
loc_1063176b:
    cmp dword ptr [ebp - 028h], 0
loc_1063176f:
    mov esi, eax
loc_10631771:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_1063177b:
    jl loc_10631796
loc_1063177d:
    mov eax, dword ptr [ebp - 030h]
loc_10631780:
    test eax, eax
loc_10631782:
    je loc_10631794
loc_10631784:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063178a:
    mov ecx, dword ptr [ecx]
loc_1063178c:
    mov edx, dword ptr [ecx]
loc_1063178e:
    push eax
loc_1063178f:
    mov eax, dword ptr [edx + 014h]
loc_10631792:
    call eax
loc_10631794:
    mov eax, esi
loc_10631796:
    mov ecx, dword ptr [ebp - 4]
loc_10631799:
    xor ecx, ebp
loc_1063179b:
    pop esi
loc_1063179c:
    call CheckCookie
loc_106317a1:
    mov esp, ebp
loc_106317a3:
    pop ebp
loc_106317a4:
    ret 
FilterSequenceLifeTime ENDP
PUBLIC FilterRandomYawFlip
FilterRandomYawFlip PROC
loc_10631bc0:
    push ebp
loc_10631bc1:
    mov ebp, esp
loc_10631bc3:
    sub esp, 078h
loc_10631bc9:
    mov eax, dword ptr [SecurityCookie]
loc_10631bce:
    xor eax, ebp
loc_10631bd0:
    mov dword ptr [ebp - 4], eax
loc_10631bd3:
    push esi
loc_10631bd4:
    lea ecx, [ebp - 030h]
loc_10631bd7:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_10631be1:
    call StringCtor
loc_10631be6:
    lea ecx, [ebp - 078h]
loc_10631bec:
    mov dword ptr [ebp - 078h], OFFSET Vtable_b9e92c
loc_10631bf6:
    call GetFilter
loc_10631bfb:
    cmp dword ptr [ebp - 028h], 0
loc_10631bff:
    mov esi, eax
loc_10631c01:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_10631c0b:
    jl loc_10631c26
loc_10631c0d:
    mov eax, dword ptr [ebp - 030h]
loc_10631c10:
    test eax, eax
loc_10631c12:
    je loc_10631c24
loc_10631c14:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10631c1a:
    mov ecx, dword ptr [ecx]
loc_10631c1c:
    mov edx, dword ptr [ecx]
loc_10631c1e:
    push eax
loc_10631c1f:
    mov eax, dword ptr [edx + 014h]
loc_10631c22:
    call eax
loc_10631c24:
    mov eax, esi
loc_10631c26:
    mov ecx, dword ptr [ebp - 4]
loc_10631c29:
    xor ecx, ebp
loc_10631c2b:
    pop esi
loc_10631c2c:
    call CheckCookie
loc_10631c31:
    mov esp, ebp
loc_10631c33:
    pop ebp
loc_10631c34:
    ret 
FilterRandomYawFlip ENDP
PUBLIC FilterRandomSecondSequence
FilterRandomSecondSequence PROC
loc_10631c80:
    push ebp
loc_10631c81:
    mov ebp, esp
loc_10631c83:
    sub esp, 07ch
loc_10631c89:
    mov eax, dword ptr [SecurityCookie]
loc_10631c8e:
    xor eax, ebp
loc_10631c90:
    mov dword ptr [ebp - 4], eax
loc_10631c93:
    push esi
loc_10631c94:
    lea ecx, [ebp - 034h]
loc_10631c97:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_10631ca1:
    call StringCtor
loc_10631ca6:
    lea ecx, [ebp - 07ch]
loc_10631cac:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_b9e9cc
loc_10631cb6:
    call GetFilter
loc_10631cbb:
    cmp dword ptr [ebp - 02ch], 0
loc_10631cbf:
    mov esi, eax
loc_10631cc1:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_10631ccb:
    jl loc_10631ce6
loc_10631ccd:
    mov eax, dword ptr [ebp - 034h]
loc_10631cd0:
    test eax, eax
loc_10631cd2:
    je loc_10631ce4
loc_10631cd4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10631cda:
    mov ecx, dword ptr [ecx]
loc_10631cdc:
    mov edx, dword ptr [ecx]
loc_10631cde:
    push eax
loc_10631cdf:
    mov eax, dword ptr [edx + 014h]
loc_10631ce2:
    call eax
loc_10631ce4:
    mov eax, esi
loc_10631ce6:
    mov ecx, dword ptr [ebp - 4]
loc_10631ce9:
    xor ecx, ebp
loc_10631ceb:
    pop esi
loc_10631cec:
    call CheckCookie
loc_10631cf1:
    mov esp, ebp
loc_10631cf3:
    pop ebp
loc_10631cf4:
    ret 
FilterRandomSecondSequence ENDP
PUBLIC FilterCreateFromParentParticles
FilterCreateFromParentParticles PROC
loc_10631f70:
    push ebp
loc_10631f71:
    mov ebp, esp
loc_10631f73:
    sub esp, 080h
loc_10631f79:
    mov eax, dword ptr [SecurityCookie]
loc_10631f7e:
    xor eax, ebp
loc_10631f80:
    mov dword ptr [ebp - 4], eax
loc_10631f83:
    push esi
loc_10631f84:
    lea ecx, [ebp - 038h]
loc_10631f87:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10631f91:
    call StringCtor
loc_10631f96:
    lea ecx, [ebp - 080h]
loc_10631f9c:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9ec4c
loc_10631fa6:
    call GetFilter
loc_10631fab:
    cmp dword ptr [ebp - 030h], 0
loc_10631faf:
    mov esi, eax
loc_10631fb1:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_10631fbb:
    jl loc_10631fd6
loc_10631fbd:
    mov eax, dword ptr [ebp - 038h]
loc_10631fc0:
    test eax, eax
loc_10631fc2:
    je loc_10631fd4
loc_10631fc4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10631fca:
    mov ecx, dword ptr [ecx]
loc_10631fcc:
    mov edx, dword ptr [ecx]
loc_10631fce:
    push eax
loc_10631fcf:
    mov eax, dword ptr [edx + 014h]
loc_10631fd2:
    call eax
loc_10631fd4:
    mov eax, esi
loc_10631fd6:
    mov ecx, dword ptr [ebp - 4]
loc_10631fd9:
    xor ecx, ebp
loc_10631fdb:
    pop esi
loc_10631fdc:
    call CheckCookie
loc_10631fe1:
    mov esp, ebp
loc_10631fe3:
    pop ebp
loc_10631fe4:
    ret 
FilterCreateFromParentParticles ENDP
PUBLIC FilterCreateFromCPs
FilterCreateFromCPs PROC
loc_10632090:
    push ebp
loc_10632091:
    mov ebp, esp
loc_10632093:
    sub esp, 080h
loc_10632099:
    mov eax, dword ptr [SecurityCookie]
loc_1063209e:
    xor eax, ebp
loc_106320a0:
    mov dword ptr [ebp - 4], eax
loc_106320a3:
    push esi
loc_106320a4:
    lea ecx, [ebp - 038h]
loc_106320a7:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_106320b1:
    call StringCtor
loc_106320b6:
    lea ecx, [ebp - 080h]
loc_106320bc:
    mov dword ptr [ebp - 080h], OFFSET Vtable_b9ed8c
loc_106320c6:
    call GetFilter
loc_106320cb:
    cmp dword ptr [ebp - 030h], 0
loc_106320cf:
    mov esi, eax
loc_106320d1:
    mov dword ptr [ebp - 080h], OFFSET BaseVtable
loc_106320db:
    jl loc_106320f6
loc_106320dd:
    mov eax, dword ptr [ebp - 038h]
loc_106320e0:
    test eax, eax
loc_106320e2:
    je loc_106320f4
loc_106320e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106320ea:
    mov ecx, dword ptr [ecx]
loc_106320ec:
    mov edx, dword ptr [ecx]
loc_106320ee:
    push eax
loc_106320ef:
    mov eax, dword ptr [edx + 014h]
loc_106320f2:
    call eax
loc_106320f4:
    mov eax, esi
loc_106320f6:
    mov ecx, dword ptr [ebp - 4]
loc_106320f9:
    xor ecx, ebp
loc_106320fb:
    pop esi
loc_106320fc:
    call CheckCookie
loc_10632101:
    mov esp, ebp
loc_10632103:
    pop ebp
loc_10632104:
    ret 
FilterCreateFromCPs ENDP
PUBLIC FilterRemapQAnglesToRotation
FilterRemapQAnglesToRotation PROC
loc_10632ae0:
    push ebp
loc_10632ae1:
    mov ebp, esp
loc_10632ae3:
    sub esp, 078h
loc_10632ae9:
    mov eax, dword ptr [SecurityCookie]
loc_10632aee:
    xor eax, ebp
loc_10632af0:
    mov dword ptr [ebp - 4], eax
loc_10632af3:
    push esi
loc_10632af4:
    lea ecx, [ebp - 030h]
loc_10632af7:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_10632b01:
    call StringCtor
loc_10632b06:
    lea ecx, [ebp - 078h]
loc_10632b0c:
    mov dword ptr [ebp - 078h], OFFSET Vtable_b9f5ac
loc_10632b16:
    call GetFilter
loc_10632b1b:
    cmp dword ptr [ebp - 028h], 0
loc_10632b1f:
    mov esi, eax
loc_10632b21:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_10632b2b:
    jl loc_10632b46
loc_10632b2d:
    mov eax, dword ptr [ebp - 030h]
loc_10632b30:
    test eax, eax
loc_10632b32:
    je loc_10632b44
loc_10632b34:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10632b3a:
    mov ecx, dword ptr [ecx]
loc_10632b3c:
    mov edx, dword ptr [ecx]
loc_10632b3e:
    push eax
loc_10632b3f:
    mov eax, dword ptr [edx + 014h]
loc_10632b42:
    call eax
loc_10632b44:
    mov eax, esi
loc_10632b46:
    mov ecx, dword ptr [ebp - 4]
loc_10632b49:
    xor ecx, ebp
loc_10632b4b:
    pop esi
loc_10632b4c:
    call CheckCookie
loc_10632b51:
    mov esp, ebp
loc_10632b53:
    pop ebp
loc_10632b54:
    ret 
FilterRemapQAnglesToRotation ENDP
PUBLIC FilterSetRigidAttachment
FilterSetRigidAttachment PROC
loc_10632ba0:
    push ebp
loc_10632ba1:
    mov ebp, esp
loc_10632ba3:
    sub esp, 07ch
loc_10632ba9:
    mov eax, dword ptr [SecurityCookie]
loc_10632bae:
    xor eax, ebp
loc_10632bb0:
    mov dword ptr [ebp - 4], eax
loc_10632bb3:
    push esi
loc_10632bb4:
    lea ecx, [ebp - 034h]
loc_10632bb7:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_10632bc1:
    call StringCtor
loc_10632bc6:
    lea ecx, [ebp - 07ch]
loc_10632bcc:
    mov dword ptr [ebp - 07ch], OFFSET Vtable_b9f64c
loc_10632bd6:
    call GetFilter
loc_10632bdb:
    cmp dword ptr [ebp - 02ch], 0
loc_10632bdf:
    mov esi, eax
loc_10632be1:
    mov dword ptr [ebp - 07ch], OFFSET BaseVtable
loc_10632beb:
    jl loc_10632c06
loc_10632bed:
    mov eax, dword ptr [ebp - 034h]
loc_10632bf0:
    test eax, eax
loc_10632bf2:
    je loc_10632c04
loc_10632bf4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10632bfa:
    mov ecx, dword ptr [ecx]
loc_10632bfc:
    mov edx, dword ptr [ecx]
loc_10632bfe:
    push eax
loc_10632bff:
    mov eax, dword ptr [edx + 014h]
loc_10632c02:
    call eax
loc_10632c04:
    mov eax, esi
loc_10632c06:
    mov ecx, dword ptr [ebp - 4]
loc_10632c09:
    xor ecx, ebp
loc_10632c0b:
    pop esi
loc_10632c0c:
    call CheckCookie
loc_10632c11:
    mov esp, ebp
loc_10632c13:
    pop ebp
loc_10632c14:
    ret 
FilterSetRigidAttachment ENDP
PUBLIC FilterRadiusFromCPObject
FilterRadiusFromCPObject PROC
loc_10632c60:
    push ebp
loc_10632c61:
    mov ebp, esp
loc_10632c63:
    sub esp, 078h
loc_10632c69:
    mov eax, dword ptr [SecurityCookie]
loc_10632c6e:
    xor eax, ebp
loc_10632c70:
    mov dword ptr [ebp - 4], eax
loc_10632c73:
    push esi
loc_10632c74:
    lea ecx, [ebp - 030h]
loc_10632c77:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_10632c81:
    call StringCtor
loc_10632c86:
    lea ecx, [ebp - 078h]
loc_10632c8c:
    mov dword ptr [ebp - 078h], OFFSET Vtable_b9f6ec
loc_10632c96:
    call GetFilter
loc_10632c9b:
    cmp dword ptr [ebp - 028h], 0
loc_10632c9f:
    mov esi, eax
loc_10632ca1:
    mov dword ptr [ebp - 078h], OFFSET BaseVtable
loc_10632cab:
    jl loc_10632cc6
loc_10632cad:
    mov eax, dword ptr [ebp - 030h]
loc_10632cb0:
    test eax, eax
loc_10632cb2:
    je loc_10632cc4
loc_10632cb4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10632cba:
    mov ecx, dword ptr [ecx]
loc_10632cbc:
    mov edx, dword ptr [ecx]
loc_10632cbe:
    push eax
loc_10632cbf:
    mov eax, dword ptr [edx + 014h]
loc_10632cc2:
    call eax
loc_10632cc4:
    mov eax, esi
loc_10632cc6:
    mov ecx, dword ptr [ebp - 4]
loc_10632cc9:
    xor ecx, ebp
loc_10632ccb:
    pop esi
loc_10632ccc:
    call CheckCookie
loc_10632cd1:
    mov esp, ebp
loc_10632cd3:
    pop ebp
loc_10632cd4:
    ret 
FilterRadiusFromCPObject ENDP
END
