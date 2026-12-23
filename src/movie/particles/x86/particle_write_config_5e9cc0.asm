.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN BeginContext:NEAR
EXTERN CreateElement:NEAR
EXTERN SetLookupFlag:NEAR
EXTERN SerializeDMX:NEAR
EXTERN CleanupDMX:NEAR
EXTERN EndContext:NEAR
.code
PUBLIC WriteParticleConfigByName
WriteParticleConfigByName PROC
loc_105e9cc0:
    push ebp
loc_105e9cc1:
    mov ebp, esp
loc_105e9cc3:
    push ebx
loc_105e9cc4:
    push esi
loc_105e9cc5:
    push edi
loc_105e9cc6:
    mov edi, ecx
loc_105e9cc8:
    call BeginContext
loc_105e9ccd:
    mov eax, dword ptr [ebp + 8]
loc_105e9cd0:
    push eax
loc_105e9cd1:
    mov ecx, edi
loc_105e9cd3:
    call CreateElement
loc_105e9cd8:
    mov ecx, dword ptr [ebp + 010h]
loc_105e9cdb:
    push ecx
loc_105e9cdc:
    mov esi, eax
loc_105e9cde:
    push esi
loc_105e9cdf:
    mov ecx, edi
loc_105e9ce1:
    call SetLookupFlag
loc_105e9ce6:
    mov edx, dword ptr [ebp + 0ch]
loc_105e9ce9:
    push 0
loc_105e9ceb:
    push esi
loc_105e9cec:
    push edx
loc_105e9ced:
    call SerializeDMX
loc_105e9cf2:
    push esi
loc_105e9cf3:
    mov bl, al
loc_105e9cf5:
    call CleanupDMX
loc_105e9cfa:
    push 1
loc_105e9cfc:
    call EndContext
loc_105e9d01:
    add esp, 014h
loc_105e9d04:
    pop edi
loc_105e9d05:
    pop esi
loc_105e9d06:
    mov al, bl
loc_105e9d08:
    pop ebx
loc_105e9d09:
    pop ebp
loc_105e9d0a:
    ret 0ch
WriteParticleConfigByName ENDP
END
