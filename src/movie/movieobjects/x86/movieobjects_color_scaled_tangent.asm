; Color typed helper; see paired verification recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN color_subtract:NEAR
EXTERN color_add:NEAR
.code
PUBLIC color_scaled_tangent
color_scaled_tangent PROC
    push ebp
    mov ebp, esp
    push ecx
    push esi
    lea eax, [ebp + 010h]
    push eax
    lea ecx, [ebp + 014h]
    push ecx
    lea edx, [ebp - 4]
    push edx
    call color_subtract
    mov eax, dword ptr [ebp - 4]
    mov esi, dword ptr [ebp + 8]
    lea ecx, [ebp - 4]
    push ecx
    lea edx, [ebp + 0ch]
    push edx
    push esi
    mov dword ptr [ebp - 4], eax
    call color_add
    add esp, 018h
    mov eax, esi
    pop esi
    mov esp, ebp
    pop ebp
    ret 
color_scaled_tangent ENDP
END
