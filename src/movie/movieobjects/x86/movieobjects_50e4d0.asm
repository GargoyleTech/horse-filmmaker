.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD, LogLayerType:DWORD
.code
PUBLIC resample_typed_log
resample_typed_log PROC
    push ebp
    mov ebp, esp
    push ecx
    push ebx
    push esi
    mov esi, ecx
    mov ebx, dword ptr [esi + 068h]
    push edi
    xor edi, edi
    mov dword ptr [ebp - 4], esi
    test ebx, ebx
    jle L1050e563
L1050e4e5:
    test edi, edi
    jns L1050e4ed
    xor ecx, ecx
    jmp L1050e528
L1050e4ed:
    mov eax, dword ptr [esi + 05ch]
    mov eax, dword ptr [eax + edi*4]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je L1050e523
    push ecx
    mov ecx, dword ptr [LogLayerType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    je L1050e523
    mov ecx, esi
    jmp L1050e525
L1050e523:
    xor ecx, ecx
L1050e525:
    mov esi, dword ptr [ebp - 4]
L1050e528:
    mov eax, dword ptr [ebp + 028h]
    movsd xmm0, qword ptr [ebp + 010h]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 0a4h]
    push eax
    mov eax, dword ptr [ebp + 024h]
    push eax
    mov eax, dword ptr [ebp + 020h]
    push eax
    mov eax, dword ptr [ebp + 01ch]
    push eax
    mov eax, dword ptr [ebp + 018h]
    push eax
    sub esp, 010h
    movsd qword ptr [esp + 8], xmm0
    movsd xmm0, qword ptr [ebp + 8]
    movsd qword ptr [esp], xmm0
    call edx
    inc edi
    cmp edi, ebx
    jl L1050e4e5
L1050e563:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 024h
resample_typed_log ENDP
END
