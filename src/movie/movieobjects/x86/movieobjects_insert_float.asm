; Float log operation; see paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN time_vector_grow:NEAR
EXTERN vector_memmove:NEAR
.code
PUBLIC float_insert_multiple
float_insert_multiple PROC
    push ebp
    mov ebp, esp
    push ecx
    push esi
    push edi
    mov edi, dword ptr [ebp + 0ch]
    mov esi, ecx
    test edi, edi
    jne short L001A
    mov eax, dword ptr [ebp + 8]
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    ret 0ch
L001A:
    mov eax, dword ptr [esi + 0ch]
    mov ecx, dword ptr [esi + 4]
    lea edx, [edi + eax]
    cmp edx, ecx
    jle short L0033
    sub eax, ecx
    add eax, edi
    push eax
    mov ecx, esi
    call time_vector_grow
L0033:
    add dword ptr [esi + 0ch], edi
    mov eax, dword ptr [esi + 0ch]
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [esi]
    sub eax, edx
    sub eax, edi
    mov dword ptr [esi + 010h], ecx
    test eax, eax
    jle short L0067
    test edi, edi
    jle short L0067
    add eax, eax
    add eax, eax
    push eax
    lea eax, [ecx + edx*4]
    add edx, edi
    push eax
    lea ecx, [ecx + edx*4]
    push ecx
    call vector_memmove
    mov edx, dword ptr [ebp + 8]
    add esp, 0ch
L0067:
    mov ecx, dword ptr [ebp + 010h]
    test ecx, ecx
    je near ptr L011A
    push ebx
    xor ebx, ebx
    cmp edi, 4
    jl short L00F4
    add ecx, 8
    mov dword ptr [ebp + 0ch], ecx
    lea ecx, [edi - 4]
    shr ecx, 2
    inc ecx
    lea ebx, [ecx*4]
    lea eax, [edx*4]
    mov dword ptr [ebp - 4], ebx
L0098:
    mov edx, dword ptr [esi]
    add edx, eax
    je short L00A9
    mov ebx, dword ptr [ebp + 0ch]
    fld dword ptr [ebx - 8]
    mov ebx, dword ptr [ebp - 4]
    fstp dword ptr [edx]
L00A9:
    mov edx, dword ptr [esi]
    lea edx, [edx + eax + 4]
    test edx, edx
    je short L00BE
    mov ebx, dword ptr [ebp + 0ch]
    fld dword ptr [ebx - 4]
    mov ebx, dword ptr [ebp - 4]
    fstp dword ptr [edx]
L00BE:
    mov edx, dword ptr [esi]
    lea edx, [edx + eax + 8]
    test edx, edx
    je short L00D2
    mov ebx, dword ptr [ebp + 0ch]
    fld dword ptr [ebx]
    mov ebx, dword ptr [ebp - 4]
    fstp dword ptr [edx]
L00D2:
    mov edx, dword ptr [esi]
    lea edx, [edx + eax + 0ch]
    test edx, edx
    je short L00E7
    mov ebx, dword ptr [ebp + 0ch]
    fld dword ptr [ebx + 4]
    mov ebx, dword ptr [ebp - 4]
    fstp dword ptr [edx]
L00E7:
    add dword ptr [ebp + 0ch], 010h
    add eax, 010h
    dec ecx
    jne short L0098
    mov edx, dword ptr [ebp + 8]
L00F4:
    cmp ebx, edi
    jge short L0119
    lea ecx, [edx + ebx]
    add ecx, ecx
    add ecx, ecx
    nop 
L0100:
    mov eax, dword ptr [esi]
    add eax, ecx
    je short L0111
    mov edx, dword ptr [ebp + 010h]
    fld dword ptr [edx + ebx*4]
    mov edx, dword ptr [ebp + 8]
    fstp dword ptr [eax]
L0111:
    inc ebx
    add ecx, 4
    cmp ebx, edi
    jl short L0100
L0119:
    pop ebx
L011A:
    pop edi
    mov eax, edx
    pop esi
    mov esp, ebp
    pop ebp
    ret 0ch
float_insert_multiple ENDP
END
