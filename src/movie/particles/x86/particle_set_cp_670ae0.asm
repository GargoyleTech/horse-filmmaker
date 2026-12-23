.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN GetTransform:NEAR
EXTERN VectorTransform:NEAR
EXTERN CheckCookie:NEAR
.code
PUBLIC ParticleSetToCP
ParticleSetToCP PROC
loc_10670ae0:
    push ebp
loc_10670ae1:
    mov ebp, esp
loc_10670ae3:
    sub esp, 054h
loc_10670ae6:
    mov eax, dword ptr [SecurityCookie]
loc_10670aeb:
    xor eax, ebp
loc_10670aed:
    mov dword ptr [ebp - 4], eax
loc_10670af0:
    push esi
loc_10670af1:
    mov esi, dword ptr [ebp + 8]
loc_10670af4:
    mov eax, 0aaaaaaabh
loc_10670af9:
    mul dword ptr [esi + 0158h]
loc_10670aff:
    shr edx, 3
loc_10670b02:
    mov dword ptr [ebp - 050h], edx
loc_10670b05:
    mov eax, 0aaaaaaabh
loc_10670b0a:
    mul dword ptr [esi + 0160h]
loc_10670b10:
    mov eax, dword ptr [esi + 0100h]
loc_10670b16:
    shr edx, 3
loc_10670b19:
    cmp byte ptr [ecx + 07ch], 0
loc_10670b1d:
    push edi
loc_10670b1e:
    mov edi, dword ptr [esi + 0f8h]
loc_10670b24:
    mov dword ptr [ebp - 038h], ecx
loc_10670b27:
    mov dword ptr [ebp - 03ch], edx
loc_10670b2a:
    mov dword ptr [ebp - 040h], eax
loc_10670b2d:
    je loc_10670b69
loc_10670b2f:
    mov ecx, dword ptr [ecx + 06ch]
loc_10670b32:
    lea eax, [ebp - 034h]
loc_10670b35:
    push eax
loc_10670b36:
    push ecx
loc_10670b37:
    mov ecx, esi
loc_10670b39:
    call GetTransform
loc_10670b3e:
    mov eax, dword ptr [ebp - 038h]
loc_10670b41:
    lea edx, [ebp - 04ch]
loc_10670b44:
    push edx
loc_10670b45:
    lea ecx, [ebp - 034h]
loc_10670b48:
    add eax, 070h
loc_10670b4b:
    push ecx
loc_10670b4c:
    push eax
loc_10670b4d:
    call VectorTransform
loc_10670b52:
    movss xmm0, dword ptr [ebp - 04ch]
loc_10670b57:
    movss xmm1, dword ptr [ebp - 048h]
loc_10670b5c:
    movss xmm2, dword ptr [ebp - 044h]
loc_10670b61:
    mov eax, dword ptr [ebp - 040h]
loc_10670b64:
    add esp, 0ch
loc_10670b67:
    jmp loc_10670bc2
loc_10670b69:
    mov edx, dword ptr [ecx + 06ch]
loc_10670b6c:
    mov dword ptr [ebp - 038h], edx
loc_10670b6f:
    mov edx, dword ptr [esi + 07ch]
loc_10670b72:
    dec edx
loc_10670b73:
    cmp dword ptr [ebp - 038h], edx
loc_10670b76:
    jge loc_10670b7b
loc_10670b78:
    mov edx, dword ptr [ebp - 038h]
loc_10670b7b:
    movss xmm1, dword ptr [ecx + 074h]
loc_10670b80:
    movss xmm2, dword ptr [ecx + 078h]
loc_10670b85:
    lea edx, [edx + edx*4]
loc_10670b88:
    shl edx, 5
loc_10670b8b:
    add edx, dword ptr [esi + 080h]
loc_10670b91:
    xorps xmm3, xmm3
loc_10670b94:
    movss xmm0, dword ptr [edx]
loc_10670b98:
    addss xmm0, dword ptr [ecx + 070h]
loc_10670b9d:
    addss xmm1, dword ptr [edx + 4]
loc_10670ba2:
    addss xmm2, dword ptr [edx + 8]
loc_10670ba7:
    movss xmm3, xmm0
loc_10670bab:
    movaps xmm0, xmm3
loc_10670bae:
    xorps xmm3, xmm3
loc_10670bb1:
    movss xmm3, xmm1
loc_10670bb5:
    movaps xmm1, xmm3
loc_10670bb8:
    xorps xmm3, xmm3
loc_10670bbb:
    movss xmm3, xmm2
loc_10670bbf:
    movaps xmm2, xmm3
loc_10670bc2:
    mov ecx, dword ptr [ebp - 050h]
loc_10670bc5:
    mov edx, dword ptr [ebp - 03ch]
loc_10670bc8:
    mov esi, dword ptr [esi + 030h]
loc_10670bcb:
    lea ecx, [ecx + ecx*2]
loc_10670bce:
    lea edx, [edx + edx*2]
loc_10670bd1:
    shl ecx, 4
loc_10670bd4:
    shufps xmm2, xmm2, 0
loc_10670bd8:
    shufps xmm1, xmm1, 0
loc_10670bdc:
    shufps xmm0, xmm0, 0
loc_10670be0:
    shl edx, 4
loc_10670be3:
    movaps xmmword ptr [edi], xmm0
loc_10670be6:
    movaps xmmword ptr [edi + 010h], xmm1
loc_10670bea:
    movaps xmmword ptr [edi + 020h], xmm2
loc_10670bee:
    movaps xmmword ptr [eax], xmm0
loc_10670bf1:
    movaps xmmword ptr [eax + 010h], xmm1
loc_10670bf5:
    movaps xmmword ptr [eax + 020h], xmm2
loc_10670bf9:
    add edi, ecx
loc_10670bfb:
    add eax, edx
loc_10670bfd:
    dec esi
loc_10670bfe:
    jne loc_10670be3
loc_10670c00:
    mov ecx, dword ptr [ebp - 4]
loc_10670c03:
    pop edi
loc_10670c04:
    xor ecx, ebp
loc_10670c06:
    pop esi
loc_10670c07:
    call CheckCookie
loc_10670c0c:
    mov esp, ebp
loc_10670c0e:
    pop ebp
loc_10670c0f:
    ret 0ch
ParticleSetToCP ENDP
END
