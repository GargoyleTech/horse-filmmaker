; C_INIT_RemapInitialDirectionToCPToVector::InitNewParticlesBlock, RVA 0x62bae0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN build_rotation_axis:NEAR
EXTERN four_vectors_rotate:NEAR
EXTERN check_cookie:NEAR
EXTERN float_epsilon:DWORD
EXTERN four_halves:DWORD
EXTERN four_threes:DWORD
EXTERN double_small_dt:DWORD
EXTERN float_zero:DWORD
EXTERN security_cookie:DWORD
.code
PUBLIC remap_initial_direction_block
remap_initial_direction_block PROC
L62bae0:
    push ebx
L62bae1:
    mov ebx, esp
L62bae3:
    sub esp, 8
L62bae6:
    and esp, 0fffffff0h
L62bae9:
    add esp, 4
L62baec:
    push ebp
L62baed:
    mov ebp, dword ptr [ebx + 4]
L62baf0:
    mov dword ptr [esp + 4], ebp
L62baf4:
    mov ebp, esp
L62baf6:
    sub esp, 0f8h
L62bafc:
    mov eax, dword ptr [security_cookie]
L62bb01:
    xor eax, ebp
L62bb03:
    mov dword ptr [ebp - 4], eax
L62bb06:
    push esi
L62bb07:
    mov esi, ecx
L62bb09:
    mov ecx, dword ptr [ebx + 8]
L62bb0c:
    mov eax, 0aaaaaaabh
L62bb11:
    mul dword ptr [ecx + 0158h]
L62bb17:
    shr edx, 3
L62bb1a:
    mov dword ptr [ebp - 03ch], esi
L62bb1d:
    mov esi, dword ptr [esi + 074h]
L62bb20:
    mov dword ptr [ebp - 044h], edx
L62bb23:
    mov eax, 0aaaaaaabh
L62bb28:
    mul dword ptr [ecx + esi*4 + 0158h]
L62bb2f:
    mov eax, dword ptr [ecx + 030h]
L62bb32:
    mov esi, dword ptr [ecx + esi*4 + 0f8h]
L62bb39:
    push edi
L62bb3a:
    mov edi, dword ptr [ecx + 0f8h]
L62bb40:
    mov dword ptr [ebp - 038h], ecx
L62bb43:
    lea ecx, [ebp - 034h]
L62bb46:
    mov dword ptr [ebp - 040h], eax
L62bb49:
    mov eax, dword ptr [ebp - 03ch]
L62bb4c:
    movss xmm0, dword ptr [eax + 07ch]
L62bb51:
    push ecx
L62bb52:
    push ecx
L62bb53:
    sub eax, -080h
L62bb56:
    shr edx, 3
L62bb59:
    movss dword ptr [esp], xmm0
L62bb5e:
    push eax
L62bb5f:
    mov dword ptr [ebp - 04ch], edx
L62bb62:
    call build_rotation_axis
L62bb67:
    mov ecx, dword ptr [ebp - 038h]
L62bb6a:
    mov edx, dword ptr [ebp - 03ch]
L62bb6d:
    mov ecx, dword ptr [ecx + 07ch]
L62bb70:
    mov eax, dword ptr [edx + 070h]
L62bb73:
    dec ecx
L62bb74:
    add esp, 0ch
L62bb77:
    cmp eax, ecx
L62bb79:
    jl short L62bb7d
L62bb7b:
    mov eax, ecx
L62bb7d:
    mov ecx, dword ptr [ebp - 038h]
L62bb80:
    lea eax, [eax + eax*4]
L62bb83:
    shl eax, 5
L62bb86:
    add eax, dword ptr [ecx + 080h]
L62bb8c:
    cmp byte ptr [edx + 08ch], 0
L62bb93:
    movss xmm0, dword ptr [eax]
L62bb97:
    shufps xmm0, xmm0, 0
L62bb9b:
    movaps xmmword ptr [ebp - 0f0h], xmm0
L62bba2:
    movss xmm0, dword ptr [eax + 4]
L62bba7:
    shufps xmm0, xmm0, 0
L62bbab:
    movaps xmmword ptr [ebp - 0e0h], xmm0
L62bbb2:
    movss xmm0, dword ptr [eax + 8]
L62bbb7:
    shufps xmm0, xmm0, 0
L62bbbb:
    movaps xmmword ptr [ebp - 0d0h], xmm0
L62bbc2:
    movss xmm0, dword ptr [float_zero]
L62bbca:
    movaps xmm1, xmm0
L62bbcd:
    shufps xmm1, xmm0, 0
L62bbd1:
    shufps xmm0, xmm0, 0
L62bbd5:
    movaps xmmword ptr [ebp - 0b0h], xmm0
L62bbdc:
    movaps xmmword ptr [ebp - 0c0h], xmm1
L62bbe3:
    movss xmm1, dword ptr [float_epsilon]
L62bbeb:
    xorps xmm0, xmm0
L62bbee:
    movss xmm0, xmm1
L62bbf2:
    shufps xmm0, xmm0, 0
L62bbf6:
    movaps xmmword ptr [ebp - 0a0h], xmm0
L62bbfd:
    je near ptr L62bcf7
L62bc03:
    mov eax, dword ptr [ebp - 04ch]
L62bc06:
    movss xmm0, dword ptr [edx + 078h]
L62bc0b:
    lea eax, [eax + eax*2]
L62bc0e:
    shl eax, 4
L62bc11:
    mov dword ptr [ebp - 038h], eax
L62bc14:
    mov eax, dword ptr [ebp - 044h]
L62bc17:
    lea eax, [eax + eax*2]
L62bc1a:
    shl eax, 4
L62bc1d:
    shufps xmm0, xmm0, 0
L62bc21:
    movaps xmmword ptr [ebp - 090h], xmm0
L62bc28:
    mov dword ptr [ebp - 03ch], eax
L62bc2b:
    movaps xmm0, xmmword ptr [edi]
L62bc2e:
    movaps xmm1, xmmword ptr [edi + 010h]
L62bc32:
    movaps xmm2, xmmword ptr [edi + 020h]
L62bc36:
    subps xmm0, xmmword ptr [ebp - 0f0h]
L62bc3d:
    subps xmm1, xmmword ptr [ebp - 0e0h]
L62bc44:
    subps xmm2, xmmword ptr [ebp - 0d0h]
L62bc4b:
    lea edx, [ebp - 034h]
L62bc4e:
    push edx
L62bc4f:
    lea ecx, [ebp - 080h]
L62bc52:
    movaps xmmword ptr [ebp - 080h], xmm0
L62bc56:
    movaps xmmword ptr [ebp - 070h], xmm1
L62bc5a:
    movaps xmmword ptr [ebp - 060h], xmm2
L62bc5e:
    call four_vectors_rotate
L62bc63:
    movaps xmm3, xmmword ptr [ebp - 080h]
L62bc67:
    addps xmm3, xmmword ptr [ebp - 0c0h]
L62bc6e:
    movaps xmm0, xmmword ptr [ebp - 070h]
L62bc72:
    addps xmm0, xmmword ptr [ebp - 0b0h]
L62bc79:
    movaps xmm1, xmmword ptr [ebp - 060h]
L62bc7d:
    addps xmm1, xmmword ptr [ebp - 0a0h]
L62bc84:
    add edi, dword ptr [ebp - 03ch]
L62bc87:
    movaps xmm2, xmm0
L62bc8a:
    mulps xmm2, xmm0
L62bc8d:
    movaps xmm4, xmm3
L62bc90:
    mulps xmm4, xmm3
L62bc93:
    addps xmm2, xmm4
L62bc96:
    movaps xmm4, xmm1
L62bc99:
    mulps xmm4, xmm1
L62bc9c:
    addps xmm2, xmm4
L62bc9f:
    rsqrtps xmm4, xmm2
L62bca2:
    movaps xmm5, xmm4
L62bca5:
    mulps xmm5, xmm4
L62bca8:
    mulps xmm5, xmm2
L62bcab:
    movaps xmm2, xmmword ptr [four_threes]
L62bcb2:
    subps xmm2, xmm5
L62bcb5:
    mulps xmm2, xmm4
L62bcb8:
    mulps xmm2, xmmword ptr [four_halves]
L62bcbf:
    movaps xmm4, xmm2
L62bcc2:
    mulps xmm0, xmm2
L62bcc5:
    mulps xmm1, xmm2
L62bcc8:
    movaps xmm2, xmmword ptr [ebp - 090h]
L62bccf:
    mulps xmm4, xmm3
L62bcd2:
    mulps xmm4, xmm2
L62bcd5:
    mulps xmm0, xmm2
L62bcd8:
    mulps xmm1, xmm2
L62bcdb:
    movaps xmmword ptr [esi], xmm4
L62bcde:
    movaps xmmword ptr [esi + 010h], xmm0
L62bce2:
    movaps xmmword ptr [esi + 020h], xmm1
L62bce6:
    add esi, dword ptr [ebp - 038h]
L62bce9:
    dec dword ptr [ebp - 040h]
L62bcec:
    jne near ptr L62bc2b
L62bcf2:
    jmp near ptr L62bddc
L62bcf7:
    movss xmm1, dword ptr [ecx + 04ch]
L62bcfc:
    movsd xmm0, qword ptr [double_small_dt]
L62bd04:
    cvtps2pd xmm2, xmm1
L62bd07:
    comisd xmm0, xmm2
L62bd0b:
    ja short L62bd13
L62bd0d:
    xorps xmm0, xmm0
L62bd10:
    cvtps2pd xmm0, xmm1
L62bd13:
    mov eax, dword ptr [ebp - 04ch]
L62bd16:
    movss xmm1, dword ptr [edx + 078h]
L62bd1b:
    lea eax, [eax + eax*2]
L62bd1e:
    shl eax, 4
L62bd21:
    cvtps2pd xmm1, xmm1
L62bd24:
    divsd xmm1, xmm0
L62bd28:
    mov dword ptr [ebp - 038h], eax
L62bd2b:
    mov eax, dword ptr [ebp - 044h]
L62bd2e:
    cvtpd2ps xmm0, xmm1
L62bd32:
    xorps xmm1, xmm1
L62bd35:
    movss xmm1, xmm0
L62bd39:
    lea eax, [eax + eax*2]
L62bd3c:
    movaps xmm0, xmm1
L62bd3f:
    shl eax, 4
L62bd42:
    shufps xmm0, xmm0, 0
L62bd46:
    movaps xmmword ptr [ebp - 090h], xmm0
L62bd4d:
    mov dword ptr [ebp - 03ch], eax
L62bd50:
    movaps xmm0, xmmword ptr [edi]
L62bd53:
    subps xmm0, xmmword ptr [ebp - 0f0h]
L62bd5a:
    movaps xmm3, xmmword ptr [ebp - 0c0h]
L62bd61:
    movaps xmm1, xmmword ptr [edi + 010h]
L62bd65:
    subps xmm1, xmmword ptr [ebp - 0e0h]
L62bd6c:
    movaps xmm2, xmmword ptr [edi + 020h]
L62bd70:
    subps xmm2, xmmword ptr [ebp - 0d0h]
L62bd77:
    addps xmm3, xmm0
L62bd7a:
    movaps xmm0, xmmword ptr [ebp - 0b0h]
L62bd81:
    addps xmm0, xmm1
L62bd84:
    movaps xmmword ptr [ebp - 070h], xmm0
L62bd88:
    movaps xmm0, xmmword ptr [ebp - 0a0h]
L62bd8f:
    lea eax, [ebp - 034h]
L62bd92:
    addps xmm0, xmm2
L62bd95:
    push eax
L62bd96:
    lea ecx, [ebp - 080h]
L62bd99:
    movaps xmmword ptr [ebp - 080h], xmm3
L62bd9d:
    movaps xmmword ptr [ebp - 060h], xmm0
L62bda1:
    call four_vectors_rotate
L62bda6:
    movaps xmm3, xmmword ptr [ebp - 090h]
L62bdad:
    movaps xmm0, xmmword ptr [ebp - 080h]
L62bdb1:
    movaps xmm1, xmmword ptr [ebp - 070h]
L62bdb5:
    movaps xmm2, xmmword ptr [ebp - 060h]
L62bdb9:
    add edi, dword ptr [ebp - 03ch]
L62bdbc:
    mulps xmm0, xmm3
L62bdbf:
    mulps xmm1, xmm3
L62bdc2:
    mulps xmm2, xmm3
L62bdc5:
    movaps xmmword ptr [esi], xmm0
L62bdc8:
    movaps xmmword ptr [esi + 010h], xmm1
L62bdcc:
    movaps xmmword ptr [esi + 020h], xmm2
L62bdd0:
    add esi, dword ptr [ebp - 038h]
L62bdd3:
    dec dword ptr [ebp - 040h]
L62bdd6:
    jne near ptr L62bd50
L62bddc:
    mov ecx, dword ptr [ebp - 4]
L62bddf:
    pop edi
L62bde0:
    xor ecx, ebp
L62bde2:
    pop esi
L62bde3:
    call check_cookie
L62bde8:
    mov esp, ebp
L62bdea:
    pop ebp
L62bdeb:
    mov esp, ebx
L62bded:
    pop ebx
L62bdee:
    ret 014h
remap_initial_direction_block ENDP
END
