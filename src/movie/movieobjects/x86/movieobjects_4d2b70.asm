.686p
.model flat
OPTION CASEMAP:NONE
EXTERN __imp__g_pMemAlloc:DWORD, GameModelType:DWORD
EXTERN Referrers:NEAR, VectorDtor:NEAR, GetTransform:NEAR
.code
PUBLIC transform_referrer_query
transform_referrer_query PROC
    push ebp
    mov ebp, esp
    sub esp, 018h
    mov eax, dword ptr [__imp__g_pMemAlloc]
    push ebx
    push esi
    mov esi, ecx
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 4]
    push edi
    xor ebx, ebx
    push 010h
    mov dword ptr [ebp - 014h], 4
    mov dword ptr [ebp - 010h], ebx
    call eax
    push ebx
    push ebx
    push ecx
    mov dword ptr [ebp - 018h], eax
    mov dword ptr [ebp - 8], eax
    mov eax, esp
    lea ecx, [ebp - 018h]
    push esi
    push ecx
    mov dword ptr [ebp - 0ch], ebx
    mov dword ptr [eax], 0ffffffffh
    call Referrers
    mov edi, dword ptr [ebp - 0ch]
    lea esi, [edi - 1]
    add esp, 014h
    cmp esi, ebx
    mov ebx, dword ptr [ebp - 018h]
    jl L104d2c01
    lea edx, [ebx + edi*4 - 4]
    mov dword ptr [ebp - 4], edx
    db 08dh, 064h, 024h, 00h
L104d2bd0:
    mov ecx, dword ptr [ebx + esi*4]
    mov edx, dword ptr [GameModelType]
    push ecx
    mov eax, esp
    mov dword ptr [eax], edx
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 010h]
    call edx
    test al, al
    je L104d2bfe
    test edi, edi
    jle L104d2bfe
    dec edi
    cmp esi, edi
    je L104d2bfa
    mov eax, dword ptr [ebp - 4]
    mov ecx, dword ptr [eax]
    mov dword ptr [ebx + esi*4], ecx
L104d2bfa:
    sub dword ptr [ebp - 4], 4
L104d2bfe:
    dec esi
    jns L104d2bd0
L104d2c01:
    cmp edi, 1
    jge L104d2c29
    cmp dword ptr [ebp - 010h], 0
    jl L104d2c20
    test ebx, ebx
    je L104d2c20
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 014h]
    push ebx
    call edx
L104d2c20:
    xor eax, eax
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L104d2c29:
    mov ebx, dword ptr [ebx]
    push 0
    push 0
    push ecx
    mov eax, esp
    mov dword ptr [eax], 0ffffffffh
    lea eax, [ebp - 018h]
    push ebx
    push eax
    mov dword ptr [ebp - 0ch], 0
    call Referrers
    add esp, 014h
    cmp dword ptr [ebp - 0ch], 1
    jge L104d2c63
    lea ecx, [ebp - 018h]
    call VectorDtor
    xor eax, eax
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
L104d2c63:
    mov ecx, dword ptr [ebp - 018h]
    mov ecx, dword ptr [ecx]
    call GetTransform
    lea ecx, [ebp - 018h]
    mov esi, eax
    call VectorDtor
    pop edi
    mov eax, esi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
transform_referrer_query ENDP
END
