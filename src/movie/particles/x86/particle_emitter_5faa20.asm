.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN UpdateEmission:NEAR
.code
PUBLIC InstantEmitterRestart
InstantEmitterRestart PROC
loc_105faa20:
    push ebp
loc_105faa21:
    mov ebp, esp
loc_105faa23:
    cmp byte ptr [ebp + 010h], 0
loc_105faa27:
    push ebx
loc_105faa28:
    mov ebx, ecx
loc_105faa2a:
    jne loc_105faa70
loc_105faa2c:
    push esi
loc_105faa2d:
    mov esi, dword ptr [ebp + 8]
loc_105faa30:
    cmp byte ptr [esi + 06fh], 0
loc_105faa34:
    push edi
loc_105faa35:
    mov edi, dword ptr [ebp + 0ch]
loc_105faa38:
    je loc_105faa44
loc_105faa3a:
    cmp byte ptr [edi + 8], 0
loc_105faa3e:
    je loc_105faa44
loc_105faa40:
    xor al, al
loc_105faa42:
    jmp loc_105faa49
loc_105faa44:
    mov eax, 1
loc_105faa49:
    push eax
loc_105faa4a:
    push edi
loc_105faa4b:
    push esi
loc_105faa4c:
    call UpdateEmission
loc_105faa51:
    mov eax, dword ptr [ebx]
loc_105faa53:
    movss xmm0, dword ptr [esi + 034h]
loc_105faa58:
    mov edx, dword ptr [eax + 08ch]
loc_105faa5e:
    push edi
loc_105faa5f:
    push esi
loc_105faa60:
    push ecx
loc_105faa61:
    mov ecx, ebx
loc_105faa63:
    movss dword ptr [esp], xmm0
loc_105faa68:
    call edx
loc_105faa6a:
    mov byte ptr [edi + 014h], 1
loc_105faa6e:
    pop edi
loc_105faa6f:
    pop esi
loc_105faa70:
    pop ebx
loc_105faa71:
    pop ebp
loc_105faa72:
    ret 0ch
InstantEmitterRestart ENDP
END
