; bool_pasted typed log operation, reconstructed x86 instructions.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_25f0c0:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN fn_4feb00:NEAR
EXTERN fn_4fece0:NEAR
EXTERN fn_504a70:NEAR
EXTERN fn_5166e0:NEAR
EXTERN fn_51d280:NEAR
EXTERN fn_974fe0:NEAR
EXTERN fn_97b780:NEAR
EXTERN fn_a38ec0:NEAR
EXTERN security_cookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC bool_pasted
bool_pasted PROC
    push ebp
    mov ebp, esp
    sub esp, 054h
    push esi
    mov esi, ecx
    mov eax, dword ptr [esi + 074h]
    push edi
    xor edi, edi
    mov dword ptr [ebp - 8], esi
    mov dword ptr [ebp - 024h], eax
    cmp eax, edi
    je near ptr L_5544fd
    mov eax, dword ptr [ebp + 0ch]
    push ebx
    mov ebx, dword ptr [eax + 0ch]
    mov dword ptr [ebp - 020h], ebx
    cmp ebx, edi
    je near ptr L_5544fc
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    lea eax, [ebx*4]
    push eax
    mov dword ptr [ebp - 03ch], ebx
    mov dword ptr [ebp - 038h], edi
    call edx
    mov dword ptr [ebp - 040h], eax
    mov dword ptr [ebp - 030h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push ebx
    mov dword ptr [ebp - 034h], edi
    mov dword ptr [ebp - 050h], ebx
    mov dword ptr [ebp - 04ch], edi
    call eax
    mov ecx, dword ptr [ebp + 8]
    mov edx, dword ptr [ecx]
    mov ebx, eax
    push edx
    mov ecx, esi
    mov dword ptr [ebp - 054h], ebx
    mov dword ptr [ebp - 048h], edi
    mov dword ptr [ebp - 044h], ebx
    call fn_5166e0
    mov ecx, dword ptr [ebp + 8]
    mov edi, eax
    mov dword ptr [ebp - 018h], eax
    test edi, edi
    js short L_554308
    mov eax, dword ptr [esi + 068h]
    mov edx, dword ptr [eax + edi*4]
    cmp edx, dword ptr [ecx]
    jge short L_55430c
L_554308:
    inc edi
    mov dword ptr [ebp - 018h], edi
L_55430c:
    xor edx, edx
    mov dword ptr [ebp - 0ch], edi
    mov dword ptr [ebp - 014h], edx
    jmp short L_554320
L_554316:
    mov edx, dword ptr [ebp - 014h]
L_554319:
    mov esi, dword ptr [ebp - 8]
    mov edi, dword ptr [ebp - 018h]
    nop 
L_554320:
    mov eax, dword ptr [ebp - 0ch]
    cmp eax, dword ptr [ebp - 024h]
    jl short L_55434f
    cmp edx, dword ptr [ebp - 020h]
    jge near ptr L_5544aa
    mov dword ptr [ebp - 028h], 07fffffffh
    lea eax, [ebp - 028h]
L_55433b:
    mov edi, dword ptr [eax]
    mov dword ptr [ebp - 010h], edi
    cmp edx, dword ptr [ebp - 020h]
    jge short L_554357
    mov eax, dword ptr [ebp + 0ch]
    mov eax, dword ptr [eax]
    lea eax, [eax + edx*4]
    jmp short L_554361
L_55434f:
    mov esi, dword ptr [esi + 068h]
    lea eax, [esi + eax*4]
    jmp short L_55433b
L_554357:
    mov dword ptr [ebp - 02ch], 07fffffffh
    lea eax, [ebp - 02ch]
L_554361:
    mov esi, dword ptr [eax]
    mov dword ptr [ebp - 01ch], esi
    lea eax, [ebp - 010h]
    cmp edi, esi
    jl short L_554370
    lea eax, [ebp - 01ch]
L_554370:
    mov edi, dword ptr [eax]
    cmp edi, dword ptr [ecx]
    jl near ptr L_554489
    cmp edi, dword ptr [ecx + 0ch]
    jg near ptr L_5544a7
    cmp edi, dword ptr [ecx + 4]
    jge short L_55438f
    mov edx, dword ptr [ecx + 4]
    mov eax, dword ptr [ecx]
    jmp short L_55439a
L_55438f:
    cmp edi, dword ptr [ecx + 8]
    jle short L_5543a9
    mov edx, dword ptr [ecx + 8]
    mov eax, dword ptr [ecx + 0ch]
L_55439a:
    push 0
    push edx
    push eax
    push edi
    call fn_97b780
    fstp st(0)
    add esp, 010h
L_5543a9:
    mov ecx, dword ptr [ebp - 8]
    cmp dword ptr [ebp - 010h], esi
    jg short L_5543c2
    mov edx, dword ptr [ecx + 098h]
    mov eax, dword ptr [ebp - 0ch]
    mov cl, byte ptr [edx + eax]
    mov byte ptr [ebp - 1], cl
    jmp short L_5543cd
L_5543c2:
    push edi
    call fn_51d280
    mov dl, byte ptr [eax]
    mov byte ptr [ebp - 1], dl
L_5543cd:
    cmp esi, dword ptr [ebp - 010h]
    jle short L_5543e9
    mov eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [ebp + 0ch]
    push eax
    mov eax, dword ptr [ebp - 014h]
    push ecx
    push eax
    dec eax
    push eax
    push edi
    call fn_504a70
    add esp, 014h
L_5543e9:
    mov eax, dword ptr [ebp - 034h]
    mov ecx, dword ptr [ebp - 03ch]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L_554407
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 040h]
    call fn_2bdbd0
    mov eax, dword ptr [ebp - 034h]
L_554407:
    mov ecx, dword ptr [ebp - 040h]
    inc eax
    mov dword ptr [ebp - 034h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 030h], ecx
    test eax, eax
    jle short L_554430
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
L_554430:
    lea eax, [ecx + esi*4]
    test eax, eax
    je short L_554439
    mov dword ptr [eax], edi
L_554439:
    mov eax, dword ptr [ebp - 048h]
    mov ecx, dword ptr [ebp - 050h]
    lea edx, [eax + 1]
    mov esi, eax
    cmp edx, ecx
    jle short L_55445a
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 054h]
    call fn_25f0c0
    mov eax, dword ptr [ebp - 048h]
    mov ebx, dword ptr [ebp - 054h]
L_55445a:
    inc eax
    mov dword ptr [ebp - 048h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 044h], ebx
    test eax, eax
    jle short L_554477
    push eax
    lea ecx, [ebx + esi]
    push ecx
    inc ecx
    push ecx
    call fn_974fe0
    add esp, 0ch
L_554477:
    lea eax, [ebx + esi]
    mov esi, dword ptr [ebp - 01ch]
    test eax, eax
    je short L_554486
    mov cl, byte ptr [ebp - 1]
    mov byte ptr [eax], cl
L_554486:
    mov ecx, dword ptr [ebp + 8]
L_554489:
    mov eax, dword ptr [ebp - 010h]
    cmp esi, eax
    jl short L_55449b
    inc dword ptr [ebp - 0ch]
    cmp esi, eax
    jg near ptr L_554316
L_55449b:
    mov edx, dword ptr [ebp - 014h]
    inc edx
    mov dword ptr [ebp - 014h], edx
    jmp near ptr L_554319
L_5544a7:
    mov edi, dword ptr [ebp - 018h]
L_5544aa:
    mov eax, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp - 040h]
    xor edx, edx
    dec eax
    test eax, eax
    setle dl
    lea esi, [edx - 1]
    mov edx, dword ptr [ebp - 8]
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
    mov ecx, dword ptr [ebp - 8]
    push eax
    push ebx
    push esi
    add ecx, 098h
    push edi
    push ecx
    call fn_4fece0
    add esp, 028h
    lea ecx, [ebp - 054h]
    call fn_a38ec0
    lea ecx, [ebp - 040h]
    call fn_a38ec0
L_5544fc:
    pop ebx
L_5544fd:
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    ret 014h
bool_pasted ENDP
END

