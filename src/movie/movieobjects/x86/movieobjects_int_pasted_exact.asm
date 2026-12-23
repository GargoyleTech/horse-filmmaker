; int_pasted typed log operation, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_2bdbd0:NEAR
EXTERN fn_4feb00:NEAR
EXTERN fn_4febc0:NEAR
EXTERN fn_504b30:NEAR
EXTERN fn_5166e0:NEAR
EXTERN fn_51e120:NEAR
EXTERN fn_974fe0:NEAR
EXTERN fn_97b780:NEAR
EXTERN fn_a38ec0:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC int_pasted
int_pasted PROC
    push ebp
    mov ebp, esp
    sub esp, 054h
    push edi
    mov edi, ecx
    mov eax, dword ptr [edi + 074h]
    mov dword ptr [ebp - 4], edi
    mov dword ptr [ebp - 024h], eax
    test eax, eax
    je near ptr L_5564a0
    mov eax, dword ptr [ebp + 0ch]
    push ebx
    mov ebx, dword ptr [eax + 0ch]
    mov dword ptr [ebp - 01ch], ebx
    test ebx, ebx
    je near ptr L_55649f
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push esi
    lea esi, [ebx*4]
    push esi
    mov dword ptr [ebp - 03ch], ebx
    mov dword ptr [ebp - 038h], 0
    call eax
    xor ecx, ecx
    mov dword ptr [ebp - 034h], ecx
    mov dword ptr [ebp - 04ch], ecx
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov dword ptr [ebp - 040h], eax
    mov dword ptr [ebp - 030h], eax
    mov eax, dword ptr [edx + 4]
    push esi
    mov dword ptr [ebp - 050h], ebx
    call eax
    mov esi, dword ptr [ebp + 8]
    mov ecx, dword ptr [esi]
    mov ebx, eax
    push ecx
    mov ecx, edi
    mov dword ptr [ebp - 054h], ebx
    mov dword ptr [ebp - 048h], 0
    mov dword ptr [ebp - 044h], ebx
    call fn_5166e0
    mov edi, eax
    mov dword ptr [ebp - 014h], eax
    test edi, edi
    js short L_5562a0
    mov edx, ecx
    mov eax, dword ptr [edx + 068h]
    mov ecx, dword ptr [eax + edi*4]
    cmp ecx, dword ptr [esi]
    jge short L_5562a4
L_5562a0:
    inc edi
    mov dword ptr [ebp - 014h], edi
L_5562a4:
    xor ecx, ecx
    mov dword ptr [ebp - 8], edi
    mov dword ptr [ebp - 010h], ecx
    jmp short L_5562b6
    mov edi, edi
L_5562b0:
    mov ecx, dword ptr [ebp - 010h]
L_5562b3:
    mov edi, dword ptr [ebp - 014h]
L_5562b6:
    mov eax, dword ptr [ebp - 8]
    cmp eax, dword ptr [ebp - 024h]
    jl short L_5562e5
    cmp ecx, dword ptr [ebp - 01ch]
    jge near ptr L_55644c
    mov dword ptr [ebp - 028h], 07fffffffh
    lea eax, [ebp - 028h]
L_5562d1:
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 0ch], edx
    cmp ecx, dword ptr [ebp - 01ch]
    jge short L_5562f0
    mov eax, dword ptr [ebp + 0ch]
    mov eax, dword ptr [eax]
    lea eax, [eax + ecx*4]
    jmp short L_5562fa
L_5562e5:
    mov edx, dword ptr [ebp - 4]
    mov edx, dword ptr [edx + 068h]
    lea eax, [edx + eax*4]
    jmp short L_5562d1
L_5562f0:
    mov dword ptr [ebp - 02ch], 07fffffffh
    lea eax, [ebp - 02ch]
L_5562fa:
    mov esi, dword ptr [eax]
    mov dword ptr [ebp - 018h], esi
    lea eax, [ebp - 0ch]
    cmp edx, esi
    jl short L_556309
    lea eax, [ebp - 018h]
L_556309:
    mov edi, dword ptr [eax]
    mov eax, dword ptr [ebp + 8]
    cmp edi, dword ptr [eax]
    jl near ptr L_55642b
    cmp edi, dword ptr [eax + 0ch]
    jg near ptr L_556449
    cmp edi, dword ptr [eax + 4]
    jge short L_55632b
    mov ecx, dword ptr [eax + 4]
    mov edx, dword ptr [eax]
    jmp short L_556336
L_55632b:
    cmp edi, dword ptr [eax + 8]
    jle short L_556345
    mov ecx, dword ptr [eax + 8]
    mov edx, dword ptr [eax + 0ch]
L_556336:
    push 0
    push ecx
    push edx
    push edi
    call fn_97b780
    fstp st(0)
    add esp, 010h
L_556345:
    cmp dword ptr [ebp - 0ch], esi
    jg short L_55635e
    mov eax, dword ptr [ebp - 4]
    mov ecx, dword ptr [eax + 098h]
    mov edx, dword ptr [ebp - 8]
    mov eax, dword ptr [ecx + edx*4]
    mov dword ptr [ebp - 020h], eax
    jmp short L_55636c
L_55635e:
    mov ecx, dword ptr [ebp - 4]
    push edi
    call fn_51e120
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp - 020h], ecx
L_55636c:
    cmp esi, dword ptr [ebp - 0ch]
    jle short L_556388
    mov edx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebp + 0ch]
    push edx
    push eax
    mov eax, dword ptr [ebp - 010h]
    push eax
    dec eax
    push eax
    push edi
    call fn_504b30
    add esp, 014h
L_556388:
    mov eax, dword ptr [ebp - 034h]
    mov ecx, dword ptr [ebp - 03ch]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L_5563a6
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 040h]
    call fn_2bdbd0
    mov eax, dword ptr [ebp - 034h]
L_5563a6:
    mov ecx, dword ptr [ebp - 040h]
    inc eax
    mov dword ptr [ebp - 034h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 030h], ecx
    test eax, eax
    jle short L_5563cf
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call fn_974fe0
    mov ecx, dword ptr [ebp - 040h]
    add esp, 0ch
L_5563cf:
    lea eax, [ecx + esi*4]
    test eax, eax
    je short L_5563d8
    mov dword ptr [eax], edi
L_5563d8:
    mov eax, dword ptr [ebp - 048h]
    mov ecx, dword ptr [ebp - 050h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L_5563f9
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 054h]
    call fn_2bdbd0
    mov eax, dword ptr [ebp - 048h]
    mov ebx, dword ptr [ebp - 054h]
L_5563f9:
    inc eax
    mov dword ptr [ebp - 048h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 044h], ebx
    test eax, eax
    jle short L_55641c
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call fn_974fe0
    add esp, 0ch
L_55641c:
    lea eax, [ebx + esi*4]
    mov esi, dword ptr [ebp - 018h]
    test eax, eax
    je short L_55642b
    mov ecx, dword ptr [ebp - 020h]
    mov dword ptr [eax], ecx
L_55642b:
    mov eax, dword ptr [ebp - 0ch]
    cmp esi, eax
    jl short L_55643d
    inc dword ptr [ebp - 8]
    cmp esi, eax
    jg near ptr L_5562b0
L_55643d:
    mov ecx, dword ptr [ebp - 010h]
    inc ecx
    mov dword ptr [ebp - 010h], ecx
    jmp near ptr L_5562b3
L_556449:
    mov edi, dword ptr [ebp - 014h]
L_55644c:
    mov eax, dword ptr [ebp - 8]
    mov ecx, dword ptr [ebp - 040h]
    xor edx, edx
    dec eax
    test eax, eax
    setle dl
    lea esi, [edx - 1]
    mov edx, dword ptr [ebp - 4]
    and esi, eax
    mov eax, dword ptr [ebp - 034h]
    push eax
    push ecx
    sub esi, edi
    inc esi
    push esi
    add edx, 068h
    push edi
    push edx
    call fn_4feb00
    mov eax, dword ptr [ebp - 048h]
    mov ecx, dword ptr [ebp - 4]
    push eax
    push ebx
    push esi
    add ecx, 098h
    push edi
    push ecx
    call fn_4febc0
    add esp, 028h
    lea ecx, [ebp - 054h]
    call fn_a38ec0
    lea ecx, [ebp - 040h]
    call fn_a38ec0
    pop esi
L_55649f:
    pop ebx
L_5564a0:
    pop edi
    mov esp, ebp
    pop ebp
    ret 014h
int_pasted ENDP
END
