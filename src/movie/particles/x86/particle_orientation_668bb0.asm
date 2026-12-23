.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN VectorAngles :NEAR
EXTERN DegreesToRadians :DWORD
.code
PUBLIC ParticleOrientationRotations
ParticleOrientationRotations PROC
loc_10668bb0:
    push ebp
loc_10668bb1:
    mov ebp, esp
loc_10668bb3:
    sub esp, 024h
loc_10668bb6:
    push ebx
loc_10668bb7:
    push esi
loc_10668bb8:
    mov esi, dword ptr [ebp + 8]
loc_10668bbb:
    mov edx, dword ptr [esi + 07ch]
loc_10668bbe:
    push edi
loc_10668bbf:
    mov edi, ecx
loc_10668bc1:
    mov ecx, dword ptr [edi + 06ch]
loc_10668bc4:
    dec edx
loc_10668bc5:
    mov eax, ecx
loc_10668bc7:
    cmp ecx, edx
loc_10668bc9:
    jl loc_10668bcd
loc_10668bcb:
    mov eax, edx
loc_10668bcd:
    mov ebx, dword ptr [esi + 080h]
loc_10668bd3:
    lea eax, [eax + eax*4]
loc_10668bd6:
    shl eax, 5
loc_10668bd9:
    movss xmm0, dword ptr [ebx + eax + 018h]
loc_10668bdf:
    lea eax, [ebx + eax + 018h]
loc_10668be3:
    movss dword ptr [ebp - 024h], xmm0
loc_10668be8:
    movss xmm0, dword ptr [eax + 4]
loc_10668bed:
    movss dword ptr [ebp - 020h], xmm0
loc_10668bf2:
    movss xmm0, dword ptr [eax + 8]
loc_10668bf7:
    movss dword ptr [ebp - 01ch], xmm0
loc_10668bfc:
    cmp ecx, edx
loc_10668bfe:
    jl loc_10668c02
loc_10668c00:
    mov ecx, edx
loc_10668c02:
    lea ecx, [ecx + ecx*4]
loc_10668c05:
    shl ecx, 5
loc_10668c08:
    movss xmm0, dword ptr [ebx + ecx + 024h]
loc_10668c0e:
    lea eax, [ebx + ecx + 024h]
loc_10668c12:
    movss dword ptr [ebp - 018h], xmm0
loc_10668c17:
    movss xmm0, dword ptr [eax + 4]
loc_10668c1c:
    movss dword ptr [ebp - 014h], xmm0
loc_10668c21:
    movss xmm0, dword ptr [eax + 8]
loc_10668c26:
    lea edx, [ebp - 0ch]
loc_10668c29:
    push edx
loc_10668c2a:
    lea eax, [ebp - 018h]
loc_10668c2d:
    push eax
loc_10668c2e:
    lea ecx, [ebp - 024h]
loc_10668c31:
    push ecx
loc_10668c32:
    movss dword ptr [ebp - 010h], xmm0
loc_10668c37:
    call VectorAngles
loc_10668c3c:
    movss xmm0, dword ptr [edi + 070h]
loc_10668c41:
    movss xmm1, dword ptr [edi + 074h]
loc_10668c46:
    movss xmm2, dword ptr [edi + 078h]
loc_10668c4b:
    movss xmm3, dword ptr [DegreesToRadians]
loc_10668c53:
    addss xmm0, dword ptr [ebp - 0ch]
loc_10668c58:
    addss xmm1, dword ptr [ebp - 8]
loc_10668c5d:
    addss xmm2, dword ptr [ebp - 4]
loc_10668c62:
    xor edi, edi
loc_10668c64:
    add esp, 0ch
loc_10668c67:
    mulss xmm0, xmm3
loc_10668c6b:
    mulss xmm1, xmm3
loc_10668c6f:
    mulss xmm2, xmm3
loc_10668c73:
    movss dword ptr [ebp - 0ch], xmm0
loc_10668c78:
    movss dword ptr [ebp - 8], xmm1
loc_10668c7d:
    movss dword ptr [ebp - 4], xmm2
loc_10668c82:
    cmp dword ptr [esi + 044h], edi
loc_10668c85:
    jle loc_10668cf8
loc_10668c87:
    mov ebx, dword ptr [esi + 0128h]
loc_10668c8d:
    mov eax, edi
loc_10668c8f:
    cdq 
loc_10668c90:
    and edx, 3
loc_10668c93:
    add eax, edx
loc_10668c95:
    mov edx, dword ptr [esi + 0188h]
loc_10668c9b:
    sar eax, 2
loc_10668c9e:
    imul edx, eax
loc_10668ca1:
    mov ecx, edi
loc_10668ca3:
    and ecx, 3
loc_10668ca6:
    add edx, ecx
loc_10668ca8:
    lea edx, [ebx + edx*4]
loc_10668cab:
    mov ebx, dword ptr [esi + 0108h]
loc_10668cb1:
    mov dword ptr [ebp + 8], edx
loc_10668cb4:
    mov edx, dword ptr [esi + 0168h]
loc_10668cba:
    movss xmm0, dword ptr [ebp - 0ch]
loc_10668cbf:
    imul edx, eax
loc_10668cc2:
    add edx, ecx
loc_10668cc4:
    lea edx, [ebx + edx*4]
loc_10668cc7:
    mov ebx, dword ptr [esi + 01a8h]
loc_10668ccd:
    imul ebx, eax
loc_10668cd0:
    mov eax, dword ptr [esi + 0148h]
loc_10668cd6:
    add ebx, ecx
loc_10668cd8:
    mov ecx, dword ptr [ebp + 8]
loc_10668cdb:
    movss dword ptr [eax + ebx*4], xmm0
loc_10668ce0:
    movss xmm0, dword ptr [ebp - 8]
loc_10668ce5:
    movss dword ptr [ecx], xmm0
loc_10668ce9:
    movss xmm0, dword ptr [ebp - 4]
loc_10668cee:
    inc edi
loc_10668cef:
    movss dword ptr [edx], xmm0
loc_10668cf3:
    cmp edi, dword ptr [esi + 044h]
loc_10668cf6:
    jl loc_10668c87
loc_10668cf8:
    pop edi
loc_10668cf9:
    pop esi
loc_10668cfa:
    pop ebx
loc_10668cfb:
    mov esp, ebp
loc_10668cfd:
    pop ebp
loc_10668cfe:
    ret 0ch
ParticleOrientationRotations ENDP
END

