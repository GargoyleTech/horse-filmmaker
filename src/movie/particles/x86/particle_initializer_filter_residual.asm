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
EXTERN Vtable_b9d794:DWORD
EXTERN Vtable_b9de8c:DWORD
EXTERN Vtable_b9e42c:DWORD
.code
PUBLIC FilterAddVectorToVector
FilterAddVectorToVector PROC
loc_106306c0:
    push ebp
loc_106306c1:
    mov ebp, esp
loc_106306c3:
    sub esp, 088h
loc_106306c9:
    mov eax, dword ptr [SecurityCookie]
loc_106306ce:
    xor eax, ebp
loc_106306d0:
    mov dword ptr [ebp - 4], eax
loc_106306d3:
    push esi
loc_106306d4:
    lea ecx, [ebp - 040h]
loc_106306d7:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_106306e1:
    call StringCtor
loc_106306e6:
    lea ecx, [ebp - 088h]
loc_106306ec:
    mov dword ptr [ebp - 088h], OFFSET Vtable_b9d794
loc_106306f6:
    call GetFilter
loc_106306fb:
    cmp dword ptr [ebp - 038h], 0
loc_106306ff:
    mov esi, eax
loc_10630701:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1063070b:
    jl loc_10630726
loc_1063070d:
    mov eax, dword ptr [ebp - 040h]
loc_10630710:
    test eax, eax
loc_10630712:
    je loc_10630724
loc_10630714:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063071a:
    mov ecx, dword ptr [ecx]
loc_1063071c:
    mov edx, dword ptr [ecx]
loc_1063071e:
    push eax
loc_1063071f:
    mov eax, dword ptr [edx + 014h]
loc_10630722:
    call eax
loc_10630724:
    mov eax, esi
loc_10630726:
    mov ecx, dword ptr [ebp - 4]
loc_10630729:
    xor ecx, ebp
loc_1063072b:
    pop esi
loc_1063072c:
    call CheckCookie
loc_10630731:
    mov esp, ebp
loc_10630733:
    pop ebp
loc_10630734:
    ret 
FilterAddVectorToVector ENDP
PUBLIC FilterSequenceFromCP
FilterSequenceFromCP PROC
loc_10630fd0:
    push ebp
loc_10630fd1:
    mov ebp, esp
loc_10630fd3:
    sub esp, 088h
loc_10630fd9:
    mov eax, dword ptr [SecurityCookie]
loc_10630fde:
    xor eax, ebp
loc_10630fe0:
    mov dword ptr [ebp - 4], eax
loc_10630fe3:
    push esi
loc_10630fe4:
    lea ecx, [ebp - 040h]
loc_10630fe7:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_10630ff1:
    call StringCtor
loc_10630ff6:
    lea ecx, [ebp - 088h]
loc_10630ffc:
    mov dword ptr [ebp - 088h], OFFSET Vtable_b9de8c
loc_10631006:
    call GetFilter
loc_1063100b:
    cmp dword ptr [ebp - 038h], 0
loc_1063100f:
    mov esi, eax
loc_10631011:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_1063101b:
    jl loc_10631036
loc_1063101d:
    mov eax, dword ptr [ebp - 040h]
loc_10631020:
    test eax, eax
loc_10631022:
    je loc_10631034
loc_10631024:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1063102a:
    mov ecx, dword ptr [ecx]
loc_1063102c:
    mov edx, dword ptr [ecx]
loc_1063102e:
    push eax
loc_1063102f:
    mov eax, dword ptr [edx + 014h]
loc_10631032:
    call eax
loc_10631034:
    mov eax, esi
loc_10631036:
    mov ecx, dword ptr [ebp - 4]
loc_10631039:
    xor ecx, ebp
loc_1063103b:
    pop esi
loc_1063103c:
    call CheckCookie
loc_10631041:
    mov esp, ebp
loc_10631043:
    pop ebp
loc_10631044:
    ret 
FilterSequenceFromCP ENDP
PUBLIC FilterVelocityFromCP
FilterVelocityFromCP PROC
loc_10631590:
    push ebp
loc_10631591:
    mov ebp, esp
loc_10631593:
    sub esp, 088h
loc_10631599:
    mov eax, dword ptr [SecurityCookie]
loc_1063159e:
    xor eax, ebp
loc_106315a0:
    mov dword ptr [ebp - 4], eax
loc_106315a3:
    push esi
loc_106315a4:
    lea ecx, [ebp - 040h]
loc_106315a7:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_106315b1:
    call StringCtor
loc_106315b6:
    lea ecx, [ebp - 088h]
loc_106315bc:
    mov dword ptr [ebp - 088h], OFFSET Vtable_b9e42c
loc_106315c6:
    call GetFilter
loc_106315cb:
    cmp dword ptr [ebp - 038h], 0
loc_106315cf:
    mov esi, eax
loc_106315d1:
    mov dword ptr [ebp - 088h], OFFSET BaseVtable
loc_106315db:
    jl loc_106315f6
loc_106315dd:
    mov eax, dword ptr [ebp - 040h]
loc_106315e0:
    test eax, eax
loc_106315e2:
    je loc_106315f4
loc_106315e4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_106315ea:
    mov ecx, dword ptr [ecx]
loc_106315ec:
    mov edx, dword ptr [ecx]
loc_106315ee:
    push eax
loc_106315ef:
    mov eax, dword ptr [edx + 014h]
loc_106315f2:
    call eax
loc_106315f4:
    mov eax, esi
loc_106315f6:
    mov ecx, dword ptr [ebp - 4]
loc_106315f9:
    xor ecx, ebp
loc_106315fb:
    pop esi
loc_106315fc:
    call CheckCookie
loc_10631601:
    mov esp, ebp
loc_10631603:
    pop ebp
loc_10631604:
    ret 
FilterVelocityFromCP ENDP
END
