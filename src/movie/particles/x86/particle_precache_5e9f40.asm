.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN MaterialSystem :DWORD
EXTERN MaterialGroup :DWORD
EXTERN MaterialInit :NEAR
EXTERN ParticleManager :DWORD
EXTERN FindSheet :NEAR
EXTERN Snapshot :NEAR
EXTERN FindSystem :NEAR
EXTERN Fallback :NEAR
EXTERN UniqueEqual :NEAR
.code
PUBLIC ParticlePrecache
ParticlePrecache PROC
loc_105e9f40:
    push ebp
loc_105e9f41:
    mov ebp, esp
loc_105e9f43:
    sub esp, 010h
loc_105e9f46:
    push esi
loc_105e9f47:
    mov esi, ecx
loc_105e9f49:
    mov al, byte ptr [esi + 053eh]
loc_105e9f4f:
    mov dword ptr [ebp - 010h], esi
loc_105e9f52:
    test al, 1
loc_105e9f54:
    jne loc_105ea0e1
loc_105e9f5a:
    or al, 1
loc_105e9f5c:
    mov byte ptr [esi + 053eh], al
loc_105e9f62:
    cmp dword ptr [MaterialSystem], 0
loc_105e9f69:
    push edi
loc_105e9f6a:
    je loc_105e9fcc
loc_105e9f6c:
    push 1
loc_105e9f6e:
    push OFFSET MaterialGroup
loc_105e9f73:
    lea eax, [esi + 0148h]
loc_105e9f79:
    push eax
loc_105e9f7a:
    lea ecx, [esi + 024ch]
loc_105e9f80:
    call MaterialInit
loc_105e9f85:
    mov ecx, dword ptr [ParticleManager]
loc_105e9f8b:
    push esi
loc_105e9f8c:
    call FindSheet
loc_105e9f91:
    mov ecx, dword ptr [esi + 024ch]
loc_105e9f97:
    mov edx, dword ptr [ecx]
loc_105e9f99:
    mov edx, dword ptr [edx + 0b4h]
loc_105e9f9f:
    lea eax, [esi + 0258h]
loc_105e9fa5:
    push eax
loc_105e9fa6:
    lea eax, [esi + 0254h]
loc_105e9fac:
    push eax
loc_105e9fad:
    lea eax, [esi + 0250h]
loc_105e9fb3:
    push eax
loc_105e9fb4:
    call edx
loc_105e9fb6:
    mov ecx, dword ptr [esi + 024ch]
loc_105e9fbc:
    mov eax, dword ptr [ecx]
loc_105e9fbe:
    mov edx, dword ptr [eax + 0b0h]
loc_105e9fc4:
    call edx
loc_105e9fc6:
    fstp dword ptr [esi + 025ch]
loc_105e9fcc:
    mov ecx, dword ptr [ParticleManager]
loc_105e9fd2:
    push esi
loc_105e9fd3:
    call Snapshot
loc_105e9fd8:
    cmp dword ptr [esi + 037ch], 0
loc_105e9fdf:
    jle loc_105ea009
loc_105e9fe1:
    mov ecx, dword ptr [ParticleManager]
loc_105e9fe7:
    lea eax, [esi + 02f9h]
loc_105e9fed:
    push eax
loc_105e9fee:
    call FindSystem
loc_105e9ff3:
    test eax, eax
loc_105e9ff5:
    je loc_105ea009
loc_105e9ff7:
    mov ecx, esi
loc_105e9ff9:
    call Fallback
loc_105e9ffe:
    test eax, eax
loc_105ea000:
    je loc_105ea009
loc_105ea002:
    mov ecx, eax
loc_105ea004:
    call ParticlePrecache
loc_105ea009:
    xor edi, edi
loc_105ea00b:
    cmp dword ptr [esi + 0448h], edi
loc_105ea011:
    jle loc_105ea02f
loc_105ea013:
    mov ecx, dword ptr [esi + 043ch]
loc_105ea019:
    mov ecx, dword ptr [ecx + edi*4]
loc_105ea01c:
    mov edx, dword ptr [ecx]
loc_105ea01e:
    mov eax, dword ptr [edx + 090h]
loc_105ea024:
    call eax
loc_105ea026:
    inc edi
loc_105ea027:
    cmp edi, dword ptr [esi + 0448h]
loc_105ea02d:
    jl loc_105ea013
loc_105ea02f:
    mov eax, dword ptr [esi + 04ach]
loc_105ea035:
    test eax, eax
loc_105ea037:
    jle loc_105ea0e0
loc_105ea03d:
    mov dword ptr [ebp - 4], 0
loc_105ea044:
    mov dword ptr [ebp - 8], eax
loc_105ea047:
    push ebx
loc_105ea048:
    jmp loc_105ea050
loc_105ea04a:
    db 08dh, 09bh, 00h, 00h, 00h, 00h ; lea ebx, [ebx+0], six-byte alignment nop
loc_105ea050:
    mov ebx, dword ptr [esi + 04a0h]
loc_105ea056:
    add ebx, dword ptr [ebp - 4]
loc_105ea059:
    cmp byte ptr [ebx + 014h], 0
loc_105ea05d:
    je loc_105ea08b
loc_105ea05f:
    mov ebx, dword ptr [ebx + 010h]
loc_105ea062:
    mov eax, dword ptr [ParticleManager]
loc_105ea067:
    mov eax, dword ptr [eax + 08ch]
loc_105ea06d:
    cmp ebx, 0ffffh
loc_105ea073:
    je loc_105ea087
loc_105ea075:
    movzx ecx, word ptr [eax + 026h]
loc_105ea079:
    cmp ebx, ecx
loc_105ea07b:
    jge loc_105ea087
loc_105ea07d:
    mov eax, dword ptr [eax]
loc_105ea07f:
    movzx edx, bx
loc_105ea082:
    mov ecx, dword ptr [eax + edx*4]
loc_105ea085:
    jmp loc_105ea0c9
loc_105ea087:
    xor ecx, ecx
loc_105ea089:
    jmp loc_105ea0c9
loc_105ea08b:
    mov ecx, dword ptr [ParticleManager]
loc_105ea091:
    mov edi, dword ptr [ecx + 08ch]
loc_105ea097:
    mov eax, dword ptr [edi + 058h]
loc_105ea09a:
    xor esi, esi
loc_105ea09c:
    mov dword ptr [ebp - 0ch], eax
loc_105ea09f:
    test eax, eax
loc_105ea0a1:
    jle loc_105ea0c2
loc_105ea0a3:
    mov edx, dword ptr [edi + 04ch]
loc_105ea0a6:
    mov eax, dword ptr [edx + esi*4]
loc_105ea0a9:
    add eax, 03e8h
loc_105ea0ae:
    push ebx
loc_105ea0af:
    push eax
loc_105ea0b0:
    call UniqueEqual
loc_105ea0b5:
    add esp, 8
loc_105ea0b8:
    test al, al
loc_105ea0ba:
    jne loc_105ea0e6
loc_105ea0bc:
    inc esi
loc_105ea0bd:
    cmp esi, dword ptr [ebp - 0ch]
loc_105ea0c0:
    jl loc_105ea0a3
loc_105ea0c2:
    xor esi, esi
loc_105ea0c4:
    mov ecx, esi
loc_105ea0c6:
    mov esi, dword ptr [ebp - 010h]
loc_105ea0c9:
    test ecx, ecx
loc_105ea0cb:
    je loc_105ea0d2
loc_105ea0cd:
    call ParticlePrecache
loc_105ea0d2:
    add dword ptr [ebp - 4], 020h
loc_105ea0d6:
    dec dword ptr [ebp - 8]
loc_105ea0d9:
    jne loc_105ea050
loc_105ea0df:
    pop ebx
loc_105ea0e0:
    pop edi
loc_105ea0e1:
    pop esi
loc_105ea0e2:
    mov esp, ebp
loc_105ea0e4:
    pop ebp
loc_105ea0e5:
    ret 
loc_105ea0e6:
    mov eax, dword ptr [edi + 04ch]
loc_105ea0e9:
    mov esi, dword ptr [eax + esi*4]
loc_105ea0ec:
    jmp loc_105ea0c4
ParticlePrecache ENDP
END

