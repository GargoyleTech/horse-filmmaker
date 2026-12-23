.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN OriginX:DWORD
EXTERN OriginY:DWORD
EXTERN OriginZ:DWORD
EXTERN GetCPAtTime:NEAR
EXTERN RenderWireSphere:NEAR
.code
PUBLIC ConstrainDistanceDebug
ConstrainDistanceDebug PROC
loc_105eec60:
    push ebp
loc_105eec61:
    mov ebp, esp
loc_105eec63:
    sub esp, 0ch
loc_105eec66:
    push esi
loc_105eec67:
    mov esi, ecx
loc_105eec69:
    cmp byte ptr [esi + 088h], 0
loc_105eec70:
    je loc_105eec8c
loc_105eec72:
    movss xmm2, dword ptr [OriginX]
loc_105eec7a:
    movss xmm1, dword ptr [OriginY]
loc_105eec82:
    movss xmm0, dword ptr [OriginZ]
loc_105eec8a:
    jmp loc_105eecb6
loc_105eec8c:
    mov edx, dword ptr [esi + 074h]
loc_105eec8f:
    lea eax, [ebp - 0ch]
loc_105eec92:
    push eax
loc_105eec93:
    push ecx
loc_105eec94:
    mov ecx, dword ptr [ebp + 8]
loc_105eec97:
    movss xmm0, dword ptr [ecx + 034h]
loc_105eec9c:
    movss dword ptr [esp], xmm0
loc_105eeca1:
    push edx
loc_105eeca2:
    call GetCPAtTime
loc_105eeca7:
    movss xmm0, dword ptr [ebp - 4]
loc_105eecac:
    movss xmm1, dword ptr [ebp - 8]
loc_105eecb1:
    movss xmm2, dword ptr [ebp - 0ch]
loc_105eecb6:
    movss xmm3, dword ptr [esi + 07ch]
loc_105eecbb:
    push 0
loc_105eecbd:
    mov dword ptr [ebp + 8], 0ff00c0c0h
loc_105eecc4:
    mov eax, dword ptr [ebp + 8]
loc_105eecc7:
    push eax
loc_105eecc8:
    addss xmm3, xmm2
loc_105eeccc:
    movss xmm2, dword ptr [esi + 080h]
loc_105eecd4:
    push 8
loc_105eecd6:
    addss xmm2, xmm1
loc_105eecda:
    movss xmm1, dword ptr [esi + 084h]
loc_105eece2:
    push 010h
loc_105eece4:
    push ecx
loc_105eece5:
    addss xmm1, xmm0
loc_105eece9:
    movss xmm0, dword ptr [esi + 06ch]
loc_105eecee:
    lea ecx, [ebp - 0ch]
loc_105eecf1:
    movss dword ptr [esp], xmm0
loc_105eecf6:
    push ecx
loc_105eecf7:
    movss dword ptr [ebp - 0ch], xmm3
loc_105eecfc:
    movss dword ptr [ebp - 8], xmm2
loc_105eed01:
    movss dword ptr [ebp - 4], xmm1
loc_105eed06:
    call RenderWireSphere
loc_105eed0b:
    movss xmm0, dword ptr [esi + 070h]
loc_105eed10:
    add esp, 018h
loc_105eed13:
    push 0
loc_105eed15:
    mov dword ptr [ebp + 8], 0ff008080h
loc_105eed1c:
    mov edx, dword ptr [ebp + 8]
loc_105eed1f:
    push edx
loc_105eed20:
    push 8
loc_105eed22:
    push 010h
loc_105eed24:
    push ecx
loc_105eed25:
    lea eax, [ebp - 0ch]
loc_105eed28:
    movss dword ptr [esp], xmm0
loc_105eed2d:
    push eax
loc_105eed2e:
    call RenderWireSphere
loc_105eed33:
    add esp, 018h
loc_105eed36:
    pop esi
loc_105eed37:
    mov esp, ebp
loc_105eed39:
    pop ebp
loc_105eed3a:
    ret 4
ConstrainDistanceDebug ENDP
END
