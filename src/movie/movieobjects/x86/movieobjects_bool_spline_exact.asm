; bool_spline typed log operation, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_3705d0:NEAR
EXTERN fn_51d280:NEAR
EXTERN fn_97b780:NEAR
EXTERN fn_a0e353:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC bool_spline
bool_spline PROC
    push ebp
    mov ebp, esp
    sub esp, 034h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 010h]
    push ebx
    mov ebx, dword ptr [ebp + 014h]
    mov dword ptr [ebp - 020h], eax
    mov eax, dword ptr [eax + 0ch]
    push esi
    mov esi, ecx
    mov dword ptr [ebp - 02ch], ebx
    mov dword ptr [ebp - 024h], eax
    test eax, eax
    je near ptr L_55425e
    mov eax, dword ptr [ebp + 8]
    mov ecx, eax
    mov dword ptr [ebp - 01ch], eax
    cmp eax, dword ptr [ebp + 0ch]
    jge near ptr L_55425e
    push edi
L_554130:
    mov eax, dword ptr [esi + 068h]
    mov edi, dword ptr [eax + ecx*4]
    mov dword ptr [ebp - 030h], edi
    cmp edi, dword ptr [ebx]
    jle near ptr L_55424d
    cmp edi, dword ptr [ebx + 0ch]
    jge near ptr L_55424d
    cmp edi, dword ptr [ebx + 4]
    jge short L_55415a
    mov ecx, dword ptr [ebx + 4]
    mov edx, dword ptr [ebx]
    push 0
    push ecx
    push edx
    jmp short L_554169
L_55415a:
    cmp edi, dword ptr [ebx + 8]
    jle short L_554174
    mov eax, dword ptr [ebx + 8]
    mov ecx, dword ptr [ebx + 0ch]
    push 0
    push eax
    push ecx
L_554169:
    push edi
    call fn_97b780
    fstp st(0)
    add esp, 010h
L_554174:
    mov edx, dword ptr [ebp - 020h]
    mov ecx, dword ptr [edx + 0ch]
    xor eax, eax
    test ecx, ecx
    jle short L_55418e
    mov edx, dword ptr [edx]
L_554182:
    cmp dword ptr [edx], edi
    jge short L_5541c6
    inc eax
    add edx, 4
    cmp eax, ecx
    jl short L_554182
L_55418e:
    lea eax, [ecx - 1]
L_554191:
    test eax, eax
    js near ptr L_55424d
    mov edx, dword ptr [ebp - 024h]
    add edx, -2
    cmp eax, edx
    jg near ptr L_55424d
    mov ecx, dword ptr [ebp - 020h]
    mov ecx, dword ptr [ecx]
    mov edi, dword ptr [ecx + eax*4]
    mov ebx, dword ptr [ecx + eax*4 + 4]
    cmp eax, 1
    jge short L_5541c9
    lea edx, [edi + 07fffffffh]
    mov dword ptr [ebp - 028h], edx
    lea edx, [ebp - 028h]
    jmp short L_5541cd
L_5541c6:
    dec eax
    jmp short L_554191
L_5541c9:
    lea edx, [ecx + eax*4 - 4]
L_5541cd:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 014h], edx
    mov edx, dword ptr [ebp - 024h]
    add edx, -3
    cmp eax, edx
    jle short L_5541ea
    lea eax, [ebx - 07fffffffh]
    mov dword ptr [ebp - 034h], eax
    lea eax, [ebp - 034h]
    jmp short L_5541ee
L_5541ea:
    lea eax, [ecx + eax*4 + 8]
L_5541ee:
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ebp - 014h]
    mov dword ptr [ebp - 8], ecx
    push edx
    mov ecx, esi
    call fn_51d280
    push edi
    mov ecx, esi
    call fn_51d280
    push ebx
    mov ecx, esi
    call fn_51d280
    mov eax, dword ptr [ebp - 8]
    push eax
    mov ecx, esi
    call fn_51d280
    mov ecx, dword ptr [ebp - 030h]
    push 0
    push ebx
    push edi
    push ecx
    call fn_97b780
    fstp st(0)
    mov eax, dword ptr [esi + 098h]
    mov edx, dword ptr [ebp - 01ch]
    mov al, byte ptr [edx + eax]
    lea ecx, [esi + 098h]
    add esp, 010h
    mov byte ptr [ebp - 015h], al
    lea eax, [ebp - 015h]
    push eax
    push edx
    call fn_3705d0
    mov ebx, dword ptr [ebp - 02ch]
L_55424d:
    mov ecx, dword ptr [ebp - 01ch]
    inc ecx
    mov dword ptr [ebp - 01ch], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jl near ptr L_554130
    pop edi
L_55425e:
    mov ecx, dword ptr [ebp - 4]
    pop esi
    xor ecx, ebp
    pop ebx
    call fn_a0e353
    mov esp, ebp
    pop ebp
    ret 018h
bool_spline ENDP
END

