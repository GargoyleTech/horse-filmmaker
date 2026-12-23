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
EXTERN ParticleAlloc:NEAR
EXTERN CopyUniqueId:NEAR
EXTERN Vtable_ba7abc:DWORD
EXTERN Vtable_ba7bfc:DWORD
EXTERN Vtable_ba7c9c:DWORD
EXTERN Vtable_ba7e84:DWORD
.code
PUBLIC CreateRenderBlobs
CreateRenderBlobs PROC
loc_10692bc0:
    push ebp
loc_10692bc1:
    mov ebp, esp
loc_10692bc3:
    push esi
loc_10692bc4:
    push edi
loc_10692bc5:
    push 0b0h
loc_10692bca:
    mov edi, ecx
loc_10692bcc:
    call ParticleAlloc
loc_10692bd1:
    mov esi, eax
loc_10692bd3:
    add esp, 4
loc_10692bd6:
    test esi, esi
loc_10692bd8:
    je loc_10692bf0
loc_10692bda:
    lea ecx, [esi + 048h]
loc_10692bdd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10692be3:
    call StringCtor
loc_10692be8:
    mov dword ptr [esi], OFFSET Vtable_ba7abc
loc_10692bee:
    jmp loc_10692bf2
loc_10692bf0:
    xor esi, esi
loc_10692bf2:
    mov ecx, dword ptr [ebp + 8]
loc_10692bf5:
    lea eax, [esi + 05ch]
loc_10692bf8:
    push eax
loc_10692bf9:
    push ecx
loc_10692bfa:
    mov dword ptr [esi + 058h], edi
loc_10692bfd:
    call CopyUniqueId
loc_10692c02:
    add esp, 8
loc_10692c05:
    pop edi
loc_10692c06:
    mov eax, esi
loc_10692c08:
    pop esi
loc_10692c09:
    pop ebp
loc_10692c0a:
    ret 4
CreateRenderBlobs ENDP
PUBLIC FilterRenderBlobs
FilterRenderBlobs PROC
loc_10692c10:
    push ebp
loc_10692c11:
    mov ebp, esp
loc_10692c13:
    sub esp, 0b4h
loc_10692c19:
    mov eax, dword ptr [SecurityCookie]
loc_10692c1e:
    xor eax, ebp
loc_10692c20:
    mov dword ptr [ebp - 4], eax
loc_10692c23:
    push esi
loc_10692c24:
    lea ecx, [ebp - 06ch]
loc_10692c27:
    mov dword ptr [ebp - 0b4h], OFFSET BaseVtable
loc_10692c31:
    call StringCtor
loc_10692c36:
    lea ecx, [ebp - 0b4h]
loc_10692c3c:
    mov dword ptr [ebp - 0b4h], OFFSET Vtable_ba7abc
loc_10692c46:
    call GetFilter
loc_10692c4b:
    cmp dword ptr [ebp - 064h], 0
loc_10692c4f:
    mov esi, eax
loc_10692c51:
    mov dword ptr [ebp - 0b4h], OFFSET BaseVtable
loc_10692c5b:
    jl loc_10692c76
loc_10692c5d:
    mov eax, dword ptr [ebp - 06ch]
loc_10692c60:
    test eax, eax
loc_10692c62:
    je loc_10692c74
loc_10692c64:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10692c6a:
    mov ecx, dword ptr [ecx]
loc_10692c6c:
    mov edx, dword ptr [ecx]
loc_10692c6e:
    push eax
loc_10692c6f:
    mov eax, dword ptr [edx + 014h]
loc_10692c72:
    call eax
loc_10692c74:
    mov eax, esi
loc_10692c76:
    mov ecx, dword ptr [ebp - 4]
loc_10692c79:
    xor ecx, ebp
loc_10692c7b:
    pop esi
loc_10692c7c:
    call CheckCookie
loc_10692c81:
    mov esp, ebp
loc_10692c83:
    pop ebp
loc_10692c84:
    ret 
FilterRenderBlobs ENDP
PUBLIC CreateRenderModels
CreateRenderModels PROC
loc_10692d60:
    push ebp
loc_10692d61:
    mov ebp, esp
loc_10692d63:
    push esi
loc_10692d64:
    push edi
loc_10692d65:
    push 02d8h
loc_10692d6a:
    mov edi, ecx
loc_10692d6c:
    call ParticleAlloc
loc_10692d71:
    mov esi, eax
loc_10692d73:
    add esp, 4
loc_10692d76:
    test esi, esi
loc_10692d78:
    je loc_10692d90
loc_10692d7a:
    lea ecx, [esi + 048h]
loc_10692d7d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10692d83:
    call StringCtor
loc_10692d88:
    mov dword ptr [esi], OFFSET Vtable_ba7bfc
loc_10692d8e:
    jmp loc_10692d92
loc_10692d90:
    xor esi, esi
loc_10692d92:
    mov ecx, dword ptr [ebp + 8]
loc_10692d95:
    lea eax, [esi + 05ch]
loc_10692d98:
    push eax
loc_10692d99:
    push ecx
loc_10692d9a:
    mov dword ptr [esi + 058h], edi
loc_10692d9d:
    call CopyUniqueId
loc_10692da2:
    add esp, 8
loc_10692da5:
    pop edi
loc_10692da6:
    mov eax, esi
loc_10692da8:
    pop esi
loc_10692da9:
    pop ebp
loc_10692daa:
    ret 4
CreateRenderModels ENDP
PUBLIC CreateRenderProjected
CreateRenderProjected PROC
loc_10692e30:
    push ebp
loc_10692e31:
    mov ebp, esp
loc_10692e33:
    push esi
loc_10692e34:
    push edi
loc_10692e35:
    push 0a8h
loc_10692e3a:
    mov edi, ecx
loc_10692e3c:
    call ParticleAlloc
loc_10692e41:
    mov esi, eax
loc_10692e43:
    add esp, 4
loc_10692e46:
    test esi, esi
loc_10692e48:
    je loc_10692e60
loc_10692e4a:
    lea ecx, [esi + 048h]
loc_10692e4d:
    mov dword ptr [esi], OFFSET BaseVtable
loc_10692e53:
    call StringCtor
loc_10692e58:
    mov dword ptr [esi], OFFSET Vtable_ba7c9c
loc_10692e5e:
    jmp loc_10692e62
loc_10692e60:
    xor esi, esi
loc_10692e62:
    mov ecx, dword ptr [ebp + 8]
loc_10692e65:
    lea eax, [esi + 05ch]
loc_10692e68:
    push eax
loc_10692e69:
    push ecx
loc_10692e6a:
    mov dword ptr [esi + 058h], edi
loc_10692e6d:
    call CopyUniqueId
loc_10692e72:
    add esp, 8
loc_10692e75:
    pop edi
loc_10692e76:
    mov eax, esi
loc_10692e78:
    pop esi
loc_10692e79:
    pop ebp
loc_10692e7a:
    ret 4
CreateRenderProjected ENDP
PUBLIC FilterRenderProjected
FilterRenderProjected PROC
loc_10692e80:
    push ebp
loc_10692e81:
    mov ebp, esp
loc_10692e83:
    sub esp, 0ach
loc_10692e89:
    mov eax, dword ptr [SecurityCookie]
loc_10692e8e:
    xor eax, ebp
loc_10692e90:
    mov dword ptr [ebp - 4], eax
loc_10692e93:
    push esi
loc_10692e94:
    lea ecx, [ebp - 064h]
loc_10692e97:
    mov dword ptr [ebp - 0ach], OFFSET BaseVtable
loc_10692ea1:
    call StringCtor
loc_10692ea6:
    lea ecx, [ebp - 0ach]
loc_10692eac:
    mov dword ptr [ebp - 0ach], OFFSET Vtable_ba7c9c
loc_10692eb6:
    call GetFilter
loc_10692ebb:
    cmp dword ptr [ebp - 05ch], 0
loc_10692ebf:
    mov esi, eax
loc_10692ec1:
    mov dword ptr [ebp - 0ach], OFFSET BaseVtable
loc_10692ecb:
    jl loc_10692ee6
loc_10692ecd:
    mov eax, dword ptr [ebp - 064h]
loc_10692ed0:
    test eax, eax
loc_10692ed2:
    je loc_10692ee4
loc_10692ed4:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_10692eda:
    mov ecx, dword ptr [ecx]
loc_10692edc:
    mov edx, dword ptr [ecx]
loc_10692ede:
    push eax
loc_10692edf:
    mov eax, dword ptr [edx + 014h]
loc_10692ee2:
    call eax
loc_10692ee4:
    mov eax, esi
loc_10692ee6:
    mov ecx, dword ptr [ebp - 4]
loc_10692ee9:
    xor ecx, ebp
loc_10692eeb:
    pop esi
loc_10692eec:
    call CheckCookie
loc_10692ef1:
    mov esp, ebp
loc_10692ef3:
    pop ebp
loc_10692ef4:
    ret 
FilterRenderProjected ENDP
PUBLIC CreateRenderScreenShake
CreateRenderScreenShake PROC
loc_106930c0:
    push ebp
loc_106930c1:
    mov ebp, esp
loc_106930c3:
    push esi
loc_106930c4:
    push edi
loc_106930c5:
    push 0c4h
loc_106930ca:
    mov edi, ecx
loc_106930cc:
    call ParticleAlloc
loc_106930d1:
    mov esi, eax
loc_106930d3:
    add esp, 4
loc_106930d6:
    test esi, esi
loc_106930d8:
    je loc_106930f0
loc_106930da:
    lea ecx, [esi + 048h]
loc_106930dd:
    mov dword ptr [esi], OFFSET BaseVtable
loc_106930e3:
    call StringCtor
loc_106930e8:
    mov dword ptr [esi], OFFSET Vtable_ba7e84
loc_106930ee:
    jmp loc_106930f2
loc_106930f0:
    xor esi, esi
loc_106930f2:
    mov ecx, dword ptr [ebp + 8]
loc_106930f5:
    lea eax, [esi + 05ch]
loc_106930f8:
    push eax
loc_106930f9:
    push ecx
loc_106930fa:
    mov dword ptr [esi + 058h], edi
loc_106930fd:
    call CopyUniqueId
loc_10693102:
    add esp, 8
loc_10693105:
    pop edi
loc_10693106:
    mov eax, esi
loc_10693108:
    pop esi
loc_10693109:
    pop ebp
loc_1069310a:
    ret 4
CreateRenderScreenShake ENDP
PUBLIC FilterRenderScreenShake
FilterRenderScreenShake PROC
loc_10693110:
    push ebp
loc_10693111:
    mov ebp, esp
loc_10693113:
    sub esp, 0c8h
loc_10693119:
    mov eax, dword ptr [SecurityCookie]
loc_1069311e:
    xor eax, ebp
loc_10693120:
    mov dword ptr [ebp - 4], eax
loc_10693123:
    push esi
loc_10693124:
    lea ecx, [ebp - 080h]
loc_10693127:
    mov dword ptr [ebp - 0c8h], OFFSET BaseVtable
loc_10693131:
    call StringCtor
loc_10693136:
    lea ecx, [ebp - 0c8h]
loc_1069313c:
    mov dword ptr [ebp - 0c8h], OFFSET Vtable_ba7e84
loc_10693146:
    call GetFilter
loc_1069314b:
    cmp dword ptr [ebp - 078h], 0
loc_1069314f:
    mov esi, eax
loc_10693151:
    mov dword ptr [ebp - 0c8h], OFFSET BaseVtable
loc_1069315b:
    jl loc_10693176
loc_1069315d:
    mov eax, dword ptr [ebp - 080h]
loc_10693160:
    test eax, eax
loc_10693162:
    je loc_10693174
loc_10693164:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
loc_1069316a:
    mov ecx, dword ptr [ecx]
loc_1069316c:
    mov edx, dword ptr [ecx]
loc_1069316e:
    push eax
loc_1069316f:
    mov eax, dword ptr [edx + 014h]
loc_10693172:
    call eax
loc_10693174:
    mov eax, esi
loc_10693176:
    mov ecx, dword ptr [ebp - 4]
loc_10693179:
    xor ecx, ebp
loc_1069317b:
    pop esi
loc_1069317c:
    call CheckCookie
loc_10693181:
    mov esp, ebp
loc_10693183:
    pop ebp
loc_10693184:
    ret 
FilterRenderScreenShake ENDP
END
