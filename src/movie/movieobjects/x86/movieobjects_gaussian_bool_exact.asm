; bool log Gaussian filter reconstructed as x86 mnemonics.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN alloca_probe:NEAR
EXTERN check_cookie:NEAR
EXTERN generate_kernel:NEAR
EXTERN grow_bool:NEAR
EXTERN set_bool:NEAR
EXTERN vector_memmove:NEAR
EXTERN vector_memset:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN kernel_table:DWORD
EXTERN kernel_table_end:DWORD
.code
PUBLIC gaussian_bool
gaussian_bool PROC
    push ebp
    mov ebp, esp
    sub esp, 038h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0cch]
    push ebx
    push esi
    push edi
    mov dword ptr [ebp - 030h], ecx
    call edx
    mov ebx, dword ptr [ebp + 010h]
    mov eax, ebx
    imul eax, ebx
    lea eax, [eax*4 + kernel_table]
    mov dword ptr [ebp - 014h], eax
    cmp eax, OFFSET kernel_table_end
    jb short L_555a5b
    lea esi, [ebx + ebx + 1]
    lea eax, [esi*4 + 0fh]
    and eax, 0fffffff0h
    call alloca_probe
    mov eax, esp
    push esi
    push eax
    mov dword ptr [ebp - 014h], eax
    call generate_kernel
    add esp, 8
L_555a5b:
    mov eax, dword ptr [ebp + 0ch]
    mov edi, dword ptr [ebp + 8]
    xor esi, esi
    sub eax, edi
    inc eax
    mov dword ptr [ebp - 028h], esi
    mov dword ptr [ebp - 024h], eax
    mov dword ptr [ebp - 020h], esi
    je short L_555a84
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 4]
    call eax
    mov dword ptr [ebp - 028h], eax
L_555a84:
    mov ecx, dword ptr [ebp - 028h]
    lea eax, [ebx + ebx + 1]
    lea eax, [eax*4 + 0fh]
    and eax, 0fffffff0h
    mov dword ptr [ebp - 01ch], esi
    mov dword ptr [ebp - 018h], ecx
    call alloca_probe
    mov esi, esp
    cmp edi, dword ptr [ebp + 0ch]
    jg near ptr L_555ca7
    lea edx, [ebx + edi]
    mov ebx, edi
    sub ebx, dword ptr [ebp + 010h]
    mov dword ptr [ebp - 0ch], edx
    mov dword ptr [ebp - 034h], ebx
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment nop
L_555ac0:
    mov eax, dword ptr [ebp - 030h]
    mov ecx, dword ptr [eax + 098h]
    lea eax, [ebx + ecx]
    mov dword ptr [ebp - 038h], eax
    mov eax, dword ptr [ebp + 010h]
    lea eax, [eax + eax + 1]
    mov dword ptr [ebp - 02ch], eax
    mov eax, dword ptr [ebp + 0ch]
    cmp ebx, edi
    jl short L_555ae8
    cmp edx, eax
    jle near ptr L_555c2b
L_555ae8:
    cmp ebx, eax
    jle short L_555af0
    mov edi, eax
    jmp short L_555af6
L_555af0:
    cmp ebx, edi
    jl short L_555af6
    mov edi, ebx
L_555af6:
    mov eax, dword ptr [ebp + 0ch]
    cmp edx, eax
    jg short L_555b06
    mov eax, dword ptr [ebp + 8]
    cmp edx, eax
    jl short L_555b06
    mov eax, edx
L_555b06:
    sub eax, edi
    add ecx, edi
    inc eax
    mov dword ptr [ebp - 038h], ecx
    lea ecx, [eax*4]
    push ecx
    push 0
    push esi
    mov dword ptr [ebp - 02ch], eax
    call vector_memset
    add esp, 0ch
    mov edx, ebx
    cmp ebx, dword ptr [ebp - 0ch]
    jg near ptr L_555c2b
    mov eax, dword ptr [ebp - 0ch]
    sub eax, ebx
    inc eax
    cmp eax, 4
    jl near ptr L_555bf3
    mov ecx, dword ptr [ebp - 014h]
    add ebx, 2
    mov dword ptr [ebp - 010h], ebx
    add ecx, 8
L_555b4a:
    mov ebx, dword ptr [ebp + 0ch]
    cmp edx, ebx
    jle short L_555b55
    mov eax, ebx
    jmp short L_555b5e
L_555b55:
    mov eax, dword ptr [ebp + 8]
    cmp edx, eax
    jl short L_555b5e
    mov eax, edx
L_555b5e:
    movss xmm0, dword ptr [ecx - 8]
    sub eax, edi
    addss xmm0, dword ptr [esi + eax*4]
    movss dword ptr [esi + eax*4], xmm0
    mov eax, dword ptr [ebp - 010h]
    dec eax
    cmp eax, ebx
    jg short L_555b7e
    mov ebx, dword ptr [ebp + 8]
    cmp eax, ebx
    jge short L_555b80
L_555b7e:
    mov eax, ebx
L_555b80:
    movss xmm0, dword ptr [ecx - 4]
    mov ebx, dword ptr [ebp - 010h]
    sub eax, edi
    addss xmm0, dword ptr [esi + eax*4]
    movss dword ptr [esi + eax*4], xmm0
    mov eax, dword ptr [ebp + 0ch]
    cmp ebx, eax
    jg short L_555ba4
    mov eax, dword ptr [ebp + 8]
    cmp ebx, eax
    jl short L_555ba4
    mov eax, ebx
L_555ba4:
    movss xmm0, dword ptr [ecx]
    sub eax, edi
    addss xmm0, dword ptr [esi + eax*4]
    movss dword ptr [esi + eax*4], xmm0
    lea eax, [ebx + 1]
    mov ebx, dword ptr [ebp + 0ch]
    cmp eax, ebx
    jg short L_555bc5
    mov ebx, dword ptr [ebp + 8]
    cmp eax, ebx
    jge short L_555bc7
L_555bc5:
    mov eax, ebx
L_555bc7:
    movss xmm0, dword ptr [ecx + 4]
    add dword ptr [ebp - 010h], 4
    sub eax, edi
    addss xmm0, dword ptr [esi + eax*4]
    movss dword ptr [esi + eax*4], xmm0
    mov eax, dword ptr [ebp - 0ch]
    add edx, 4
    add eax, -3
    add ecx, 010h
    cmp edx, eax
    jle near ptr L_555b4a
    mov ebx, dword ptr [ebp - 034h]
L_555bf3:
    cmp edx, dword ptr [ebp - 0ch]
    jg short L_555c2b
    mov eax, dword ptr [ebp - 014h]
    mov ecx, edx
    sub ecx, ebx
    lea ecx, [eax + ecx*4]
L_555c02:
    mov eax, dword ptr [ebp + 0ch]
    cmp edx, eax
    jg short L_555c12
    mov eax, dword ptr [ebp + 8]
    cmp edx, eax
    jl short L_555c12
    mov eax, edx
L_555c12:
    sub eax, edi
    movss xmm0, dword ptr [esi + eax*4]
    addss xmm0, dword ptr [ecx]
    inc edx
    add ecx, 4
    movss dword ptr [esi + eax*4], xmm0
    cmp edx, dword ptr [ebp - 0ch]
    jle short L_555c02
L_555c2b:
    cmp dword ptr [ebp - 02ch], 0
    jg short L_555c37
    mov byte ptr [ebp - 5], 0
    jmp short L_555c3f
L_555c37:
    mov ecx, dword ptr [ebp - 038h]
    mov dl, byte ptr [ecx]
    mov byte ptr [ebp - 5], dl
L_555c3f:
    mov edi, dword ptr [ebp - 01ch]
    mov ecx, dword ptr [ebp - 024h]
    mov eax, edi
    lea edx, [eax + 1]
    cmp edx, ecx
    jle short L_555c5d
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 028h]
    call grow_bool
    mov eax, dword ptr [ebp - 01ch]
L_555c5d:
    mov ecx, dword ptr [ebp - 028h]
    mov edx, dword ptr [ebp - 0ch]
    inc eax
    mov dword ptr [ebp - 01ch], eax
    sub eax, edi
    dec eax
    mov dword ptr [ebp - 018h], ecx
    test eax, eax
    jle short L_555c85
    add ecx, edi
    push eax
    push ecx
    inc ecx
    push ecx
    call vector_memmove
    mov edx, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp - 028h]
    add esp, 0ch
L_555c85:
    add edi, ecx
    je short L_555c8e
    mov al, byte ptr [ebp - 5]
    mov byte ptr [edi], al
L_555c8e:
    mov ecx, dword ptr [ebp + 010h]
    mov edi, dword ptr [ebp + 8]
    inc ebx
    inc edx
    add ecx, ebx
    mov dword ptr [ebp - 034h], ebx
    mov dword ptr [ebp - 0ch], edx
    cmp ecx, dword ptr [ebp + 0ch]
    jle near ptr L_555ac0
L_555ca7:
    mov esi, edi
    cmp edi, dword ptr [ebp + 0ch]
    jg short L_555ce5
    mov edi, dword ptr [ebp + 014h]
L_555cb1:
    mov ecx, dword ptr [ebp - 030h]
    mov edx, dword ptr [ecx + 068h]
    mov eax, dword ptr [edx + esi*4]
    cmp eax, dword ptr [edi]
    jl short L_555cdf
    cmp eax, dword ptr [edi + 0ch]
    jg short L_555cdf
    mov eax, dword ptr [ecx + 098h]
    mov al, byte ptr [esi + eax]
    add ecx, 098h
    lea edx, [ebp - 5]
    push edx
    push esi
    mov byte ptr [ebp - 5], al
    call set_bool
L_555cdf:
    inc esi
    cmp esi, dword ptr [ebp + 0ch]
    jle short L_555cb1
L_555ce5:
    cmp dword ptr [ebp - 020h], 0
    jl short L_555d02
    mov eax, dword ptr [ebp - 028h]
    test eax, eax
    je short L_555d02
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L_555d02:
    lea esp, [ebp - 044h]
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 018h
gaussian_bool ENDP
END


