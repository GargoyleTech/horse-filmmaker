.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_3757b0:NEAR
EXTERN fn_499870:NEAR
EXTERN fn_49dd00:NEAR
EXTERN fn_4fcf90:NEAR
EXTERN fn_5518e0:NEAR
EXTERN fn_97b780:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN ref_aadbf4:DWORD
EXTERN ref_aae558:DWORD
EXTERN ref_f21548:DWORD
.code
PUBLIC quaternion_spline
quaternion_spline PROC
L579ce0:
    push ebp
L579ce1:
    mov ebp, esp
L579ce3:
    sub esp, 0a8h
L579ce9:
    mov eax, dword ptr [ref_f21548]
L579cee:
    xor eax, ebp
L579cf0:
    mov dword ptr [ebp - 4], eax
L579cf3:
    mov eax, dword ptr [ebp + 010h]
L579cf6:
    push ebx
L579cf7:
    mov ebx, dword ptr [ebp + 014h]
L579cfa:
    mov dword ptr [ebp - 068h], eax
L579cfd:
    mov eax, dword ptr [eax + 0ch]
L579d00:
    push esi
L579d01:
    mov esi, ecx
L579d03:
    mov dword ptr [ebp - 078h], ebx
L579d06:
    mov dword ptr [ebp - 06ch], eax
L579d09:
    test eax, eax
L579d0b:
    je near ptr L579f48
L579d11:
    mov eax, dword ptr [ebp + 8]
L579d14:
    mov ecx, eax
L579d16:
    mov dword ptr [ebp - 060h], ecx
L579d19:
    cmp eax, dword ptr [ebp + 0ch]
L579d1c:
    jge near ptr L579f48
L579d22:
    shl eax, 4
L579d25:
    mov dword ptr [ebp - 058h], eax
L579d28:
    push edi
L579d29:
    db 08dh,0a4h,024h,0,0,0,0 ; alignment nop
L579d30:
    mov eax, dword ptr [esi + 068h]
L579d33:
    mov edi, dword ptr [eax + ecx*4]
L579d36:
    mov dword ptr [ebp - 064h], edi
L579d39:
    cmp edi, dword ptr [ebx]
L579d3b:
    jle near ptr L579f33
L579d41:
    cmp edi, dword ptr [ebx + 0ch]
L579d44:
    jge near ptr L579f33
L579d4a:
    movss xmm0, dword ptr [ebp + 018h]
L579d4f:
    movss dword ptr [ebp - 05ch], xmm0
L579d54:
    cmp edi, dword ptr [ebx + 4]
L579d57:
    jge short L579d64
L579d59:
    mov ecx, dword ptr [ebx + 4]
L579d5c:
    mov edx, dword ptr [ebx]
L579d5e:
    push 0
L579d60:
    push ecx
L579d61:
    push edx
L579d62:
    jmp short L579d73
L579d64:
    cmp edi, dword ptr [ebx + 8]
L579d67:
    jle short L579d82
L579d69:
    mov eax, dword ptr [ebx + 8]
L579d6c:
    mov ecx, dword ptr [ebx + 0ch]
L579d6f:
    push 0
L579d71:
    push eax
L579d72:
    push ecx
L579d73:
    push edi
L579d74:
    call fn_97b780
L579d79:
    fmul dword ptr [ebp + 018h]
L579d7c:
    add esp, 010h
L579d7f:
    fstp dword ptr [ebp - 05ch]
L579d82:
    mov edx, dword ptr [ebp - 068h]
L579d85:
    mov ecx, dword ptr [edx + 0ch]
L579d88:
    xor eax, eax
L579d8a:
    test ecx, ecx
L579d8c:
    jle short L579d9c
L579d8e:
    mov edx, dword ptr [edx]
L579d90:
    cmp dword ptr [edx], edi
L579d92:
    jge short L579dd4
L579d94:
    inc eax
L579d95:
    add edx, 4
L579d98:
    cmp eax, ecx
L579d9a:
    jl short L579d90
L579d9c:
    lea eax, [ecx - 1]
L579d9f:
    test eax, eax
L579da1:
    js near ptr L579f33
L579da7:
    mov edx, dword ptr [ebp - 06ch]
L579daa:
    add edx, -2
L579dad:
    cmp eax, edx
L579daf:
    jg near ptr L579f33
L579db5:
    mov ecx, dword ptr [ebp - 068h]
L579db8:
    mov ecx, dword ptr [ecx]
L579dba:
    mov edi, dword ptr [ecx + eax*4]
L579dbd:
    mov ebx, dword ptr [ecx + eax*4 + 4]
L579dc1:
    cmp eax, 1
L579dc4:
    jge short L579dd7
L579dc6:
    lea edx, [edi + 07fffffffh]
L579dcc:
    mov dword ptr [ebp - 074h], edx
L579dcf:
    lea edx, [ebp - 074h]
L579dd2:
    jmp short L579ddb
L579dd4:
    dec eax
L579dd5:
    jmp short L579d9f
L579dd7:
    lea edx, [ecx + eax*4 - 4]
L579ddb:
    mov edx, dword ptr [edx]
L579ddd:
    mov dword ptr [ebp - 014h], edx
L579de0:
    mov edx, dword ptr [ebp - 06ch]
L579de3:
    add edx, -3
L579de6:
    cmp eax, edx
L579de8:
    jle short L579df8
L579dea:
    lea eax, [ebx - 07fffffffh]
L579df0:
    mov dword ptr [ebp - 070h], eax
L579df3:
    lea eax, [ebp - 070h]
L579df6:
    jmp short L579dfc
L579df8:
    lea eax, [ecx + eax*4 + 8]
L579dfc:
    mov ecx, dword ptr [eax]
L579dfe:
    mov edx, dword ptr [ebp - 014h]
L579e01:
    mov dword ptr [ebp - 8], ecx
L579e04:
    push edx
L579e05:
    mov ecx, esi
L579e07:
    call fn_5518e0
L579e0c:
    movq xmm0, qword ptr [eax]
L579e10:
    movq qword ptr [ebp - 054h], xmm0
L579e15:
    movq xmm0, qword ptr [eax + 8]
L579e1a:
    push edi
L579e1b:
    mov ecx, esi
L579e1d:
    movq qword ptr [ebp - 04ch], xmm0
L579e22:
    call fn_5518e0
L579e27:
    movq xmm0, qword ptr [eax]
L579e2b:
    movq qword ptr [ebp - 044h], xmm0
L579e30:
    movq xmm0, qword ptr [eax + 8]
L579e35:
    push ebx
L579e36:
    mov ecx, esi
L579e38:
    movq qword ptr [ebp - 03ch], xmm0
L579e3d:
    call fn_5518e0
L579e42:
    movq xmm0, qword ptr [eax]
L579e46:
    movq qword ptr [ebp - 034h], xmm0
L579e4b:
    movq xmm0, qword ptr [eax + 8]
L579e50:
    mov eax, dword ptr [ebp - 8]
L579e53:
    push eax
L579e54:
    mov ecx, esi
L579e56:
    movq qword ptr [ebp - 02ch], xmm0
L579e5b:
    call fn_5518e0
L579e60:
    movq xmm0, qword ptr [eax]
L579e64:
    mov ecx, dword ptr [ebp - 064h]
L579e67:
    push 0
L579e69:
    push ebx
L579e6a:
    movq qword ptr [ebp - 024h], xmm0
L579e6f:
    movq xmm0, qword ptr [eax + 8]
L579e74:
    mov eax, 0101h
L579e79:
    push edi
L579e7a:
    push ecx
L579e7b:
    movq qword ptr [ebp - 01ch], xmm0
L579e80:
    mov dword ptr [ebp - 088h], eax
L579e86:
    mov dword ptr [ebp - 084h], eax
L579e8c:
    mov dword ptr [ebp - 080h], eax
L579e8f:
    mov dword ptr [ebp - 07ch], eax
L579e92:
    call fn_97b780
L579e97:
    fstp dword ptr [ebp - 064h]
L579e9a:
    movss xmm0, dword ptr [ref_aadbf4]
L579ea2:
    movss dword ptr [esp + 0ch], xmm0
L579ea8:
    movss xmm0, dword ptr [ref_aae558]
L579eb0:
    add esp, 8
L579eb3:
    movss dword ptr [esp], xmm0
L579eb8:
    movss xmm0, dword ptr [ebp - 064h]
L579ebd:
    lea edx, [ebp - 088h]
L579ec3:
    push edx
L579ec4:
    lea eax, [ebp - 054h]
L579ec7:
    push eax
L579ec8:
    lea ecx, [ebp - 014h]
L579ecb:
    push ecx
L579ecc:
    push ecx
L579ecd:
    lea edx, [ebp - 0a8h]
L579ed3:
    movss dword ptr [esp], xmm0
L579ed8:
    push edx
L579ed9:
    call fn_4fcf90
L579ede:
    mov edx, dword ptr [esi + 098h]
L579ee4:
    movss xmm0, dword ptr [ebp - 05ch]
L579ee9:
    add edx, dword ptr [ebp - 058h]
L579eec:
    add esp, 01ch
L579eef:
    lea eax, [ebp - 098h]
L579ef5:
    push eax
L579ef6:
    push ecx
L579ef7:
    movss dword ptr [esp], xmm0
L579efc:
    lea ecx, [ebp - 0a8h]
L579f02:
    push ecx
L579f03:
    push edx
L579f04:
    call fn_49dd00
L579f09:
    lea eax, [ebp - 098h]
L579f0f:
    push eax
L579f10:
    call fn_499870
L579f15:
    fstp st(0)
L579f17:
    mov edx, dword ptr [ebp - 060h]
L579f1a:
    add esp, 014h
L579f1d:
    lea ecx, [ebp - 098h]
L579f23:
    push ecx
L579f24:
    push edx
L579f25:
    lea ecx, [esi + 098h]
L579f2b:
    call fn_3757b0
L579f30:
    mov ebx, dword ptr [ebp - 078h]
L579f33:
    mov ecx, dword ptr [ebp - 060h]
L579f36:
    add dword ptr [ebp - 058h], 010h
L579f3a:
    inc ecx
L579f3b:
    mov dword ptr [ebp - 060h], ecx
L579f3e:
    cmp ecx, dword ptr [ebp + 0ch]
L579f41:
    jl near ptr L579d30
L579f47:
    pop edi
L579f48:
    mov ecx, dword ptr [ebp - 4]
L579f4b:
    pop esi
L579f4c:
    xor ecx, ebp
L579f4e:
    pop ebx
L579f4f:
    call @__security_check_cookie@4
L579f54:
    mov esp, ebp
L579f56:
    pop ebp
L579f57:
    ret 018h
quaternion_spline ENDP
END
