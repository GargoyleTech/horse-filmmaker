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
EXTERN Vtable_ba7bfc:DWORD
.code
PUBLIC RenderModelsDefinitionFilter
RenderModelsDefinitionFilter PROC
loc_10692db0:
    push ebp
loc_10692db1:
    mov ebp, esp
loc_10692db3:
    sub esp, 02dch
loc_10692db9:
    mov eax, dword ptr [SecurityCookie]
loc_10692dbe:
    xor eax, ebp
loc_10692dc0:
    mov dword ptr [ebp - 4], eax
loc_10692dc3:
    push esi
loc_10692dc4:
    lea ecx, [ebp - 0294h]
loc_10692dc7:
    mov dword ptr [ebp - 02dch], OFFSET BaseVtable
loc_10692dd1:
    call StringCtor
loc_10692dd6:
    lea ecx, [ebp - 02dch]
loc_10692ddc:
    mov dword ptr [ebp - 02dch], OFFSET Vtable_ba7bfc
loc_10692de6:
    call GetFilter
loc_10692deb:
    cmp dword ptr [ebp - 028ch], 0
loc_10692def:
    mov esi, eax
loc_10692df1:
    mov dword ptr [ebp - 02dch], OFFSET BaseVtable
loc_10692dfb:
    jl loc_10692e16
loc_10692dfd:
    mov eax, dword ptr [ebp - 0294h]
loc_10692e00:
    test eax, eax
loc_10692e02:
    je loc_10692e14
loc_10692e04:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10692e0a:
    mov ecx, dword ptr [ecx]
loc_10692e0c:
    mov edx, dword ptr [ecx]
loc_10692e0e:
    push eax
loc_10692e0f:
    mov eax, dword ptr [edx + 014h]
loc_10692e12:
    call eax
loc_10692e14:
    mov eax, esi
loc_10692e16:
    mov ecx, dword ptr [ebp - 4]
loc_10692e19:
    xor ecx, ebp
loc_10692e1b:
    pop esi
loc_10692e1c:
    call CheckCookie
loc_10692e21:
    mov esp, ebp
loc_10692e23:
    pop ebp
loc_10692e24:
    ret 
RenderModelsDefinitionFilter ENDP
END
