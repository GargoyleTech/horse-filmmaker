.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN BaseVtable:DWORD
EXTERN ClassVtable:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN StringCtor:NEAR
EXTERN GetFilter:NEAR
EXTERN CheckCookie:NEAR
.code
PUBLIC FilterBox
FilterBox PROC
loc_105f2a10:
    push ebp
loc_105f2a11:
    mov ebp, esp
loc_105f2a13:
    sub esp, 08ch
loc_105f2a19:
    mov eax, dword ptr [SecurityCookie]
loc_105f2a1e:
    xor eax, ebp
loc_105f2a20:
    mov dword ptr [ebp - 4], eax
loc_105f2a23:
    push esi
loc_105f2a24:
    lea ecx, [ebp - 044h]
loc_105f2a27:
    mov dword ptr [ebp - 08ch], OFFSET BaseVtable
loc_105f2a31:
    call StringCtor
loc_105f2a36:
    lea ecx, [ebp - 08ch]
loc_105f2a3c:
    mov dword ptr [ebp - 08ch], OFFSET ClassVtable
loc_105f2a46:
    call GetFilter
loc_105f2a4b:
    cmp dword ptr [ebp - 03ch], 0
loc_105f2a4f:
    mov esi, eax
loc_105f2a51:
    mov dword ptr [ebp - 08ch], OFFSET BaseVtable
loc_105f2a5b:
    jl loc_105f2a76
loc_105f2a5d:
    mov eax, dword ptr [ebp - 044h]
loc_105f2a60:
    test eax, eax
loc_105f2a62:
    je loc_105f2a74
loc_105f2a64:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_105f2a6a:
    mov ecx, dword ptr [ecx]
loc_105f2a6c:
    mov edx, dword ptr [ecx]
loc_105f2a6e:
    push eax
loc_105f2a6f:
    mov eax, dword ptr [edx + 014h]
loc_105f2a72:
    call eax
loc_105f2a74:
    mov eax, esi
loc_105f2a76:
    mov ecx, dword ptr [ebp - 4]
loc_105f2a79:
    xor ecx, ebp
loc_105f2a7b:
    pop esi
loc_105f2a7c:
    call CheckCookie
loc_105f2a81:
    mov esp, ebp
loc_105f2a83:
    pop ebp
loc_105f2a84:
    ret 
FilterBox ENDP
END
