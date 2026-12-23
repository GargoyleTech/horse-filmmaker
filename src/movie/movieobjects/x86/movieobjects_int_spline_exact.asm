; int_spline typed log operation, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_36ebf0:NEAR
EXTERN fn_51e120:NEAR
EXTERN fn_97b780:NEAR
EXTERN fn_a0e353:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC int_spline
int_spline PROC
    push ebp
    mov ebp, esp
    sub esp, 034h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 010h]
    push ebx
    mov ebx, dword ptr [ebp + 014h]
    mov dword ptr [ebp - 01ch], eax
    mov eax, dword ptr [eax + 0ch]
    push esi
    mov esi, ecx
    mov dword ptr [ebp - 02ch], ebx
    mov dword ptr [ebp - 020h], eax
    test eax, eax
    je near ptr L_5561e9
    mov eax, dword ptr [ebp + 8]
    mov ecx, eax
    mov dword ptr [ebp - 018h], eax
    cmp eax, dword ptr [ebp + 0ch]
    jge near ptr L_5561e9
    push edi
L_5560b0:
    mov eax, dword ptr [esi + 068h]
    add ecx, ecx
    add ecx, ecx
    mov edi, dword ptr [eax + ecx]
    mov dword ptr [ebp - 030h], edi
    cmp edi, dword ptr [ebx]
    jle near ptr L_5561d8
    cmp edi, dword ptr [ebx + 0ch]
    jge near ptr L_5561d8
    cmp edi, dword ptr [ebx + 4]
    jge short L_5560de
    mov ecx, dword ptr [ebx + 4]
    mov edx, dword ptr [ebx]
    push 0
    push ecx
    push edx
    jmp short L_5560ed
L_5560de:
    cmp edi, dword ptr [ebx + 8]
    jle short L_5560f8
    mov eax, dword ptr [ebx + 8]
    mov ecx, dword ptr [ebx + 0ch]
    push 0
    push eax
    push ecx
L_5560ed:
    push edi
    call fn_97b780
    fstp st(0)
    add esp, 010h
L_5560f8:
    mov edx, dword ptr [ebp - 01ch]
    mov ecx, dword ptr [edx + 0ch]
    xor eax, eax
    test ecx, ecx
    jle short L_556112
    mov edx, dword ptr [edx]
L_556106:
    cmp dword ptr [edx], edi
    jge short L_55614a
    inc eax
    add edx, 4
    cmp eax, ecx
    jl short L_556106
L_556112:
    lea eax, [ecx - 1]
L_556115:
    test eax, eax
    js near ptr L_5561d8
    mov edx, dword ptr [ebp - 020h]
    add edx, -2
    cmp eax, edx
    jg near ptr L_5561d8
    mov ecx, dword ptr [ebp - 01ch]
    mov ecx, dword ptr [ecx]
    mov edi, dword ptr [ecx + eax*4]
    mov ebx, dword ptr [ecx + eax*4 + 4]
    cmp eax, 1
    jge short L_55614d
    lea edx, [edi + 07fffffffh]
    mov dword ptr [ebp - 034h], edx
    lea edx, [ebp - 034h]
    jmp short L_556151
L_55614a:
    dec eax
    jmp short L_556115
L_55614d:
    lea edx, [ecx + eax*4 - 4]
L_556151:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 014h], edx
    mov edx, dword ptr [ebp - 020h]
    add edx, -3
    cmp eax, edx
    jle short L_55616e
    lea eax, [ebx - 07fffffffh]
    mov dword ptr [ebp - 024h], eax
    lea eax, [ebp - 024h]
    jmp short L_556172
L_55616e:
    lea eax, [ecx + eax*4 + 8]
L_556172:
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ebp - 014h]
    mov dword ptr [ebp - 8], ecx
    push edx
    mov ecx, esi
    call fn_51e120
    push edi
    mov ecx, esi
    call fn_51e120
    push ebx
    mov ecx, esi
    call fn_51e120
    mov eax, dword ptr [ebp - 8]
    push eax
    mov ecx, esi
    call fn_51e120
    mov ecx, dword ptr [ebp - 030h]
    push 0
    push ebx
    push edi
    push ecx
    call fn_97b780
    fstp st(0)
    mov edx, dword ptr [ebp - 018h]
    mov eax, dword ptr [esi + 098h]
    add edx, edx
    lea ecx, [esi + 098h]
    add edx, edx
    mov edx, dword ptr [edx + eax]
    add esp, 010h
    lea eax, [ebp - 028h]
    mov dword ptr [ebp - 028h], edx
    mov edx, dword ptr [ebp - 018h]
    push eax
    push edx
    call fn_36ebf0
    mov ebx, dword ptr [ebp - 02ch]
L_5561d8:
    mov ecx, dword ptr [ebp - 018h]
    inc ecx
    mov dword ptr [ebp - 018h], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jl near ptr L_5560b0
    pop edi
L_5561e9:
    mov ecx, dword ptr [ebp - 4]
    pop esi
    xor ecx, ebp
    pop ebx
    call fn_a0e353
    mov esp, ebp
    pop ebp
    ret 018h
int_spline ENDP
END

