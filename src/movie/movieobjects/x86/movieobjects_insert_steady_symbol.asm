; CUtlSymbolLarge log-layer InsertKeysAndSteady.
.686p
.xmm
.model flat
option casemap:none

EXTERN DefaultSymbol:DWORD
EXTERN DefaultSymbolGuard:DWORD

.code
PUBLIC SteadySymbolKeys
SteadySymbolKeys PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push esi
    mov esi, ecx
    mov ecx, dword ptr [ebp + 010h]
    mov eax, dword ptr [esi]
    mov eax, dword ptr [eax + 054h]
    push ecx
    lea edx, [ebp + 010h]
    push edx
    lea ecx, [ebp - 4]
    push ecx
    lea edx, [ebp - 8]
    push edx
    mov edx, dword ptr [ebp + 8]
    lea ecx, [ebp + 8]
    push ecx
    push edx
    mov ecx, esi
    call eax
    mov ecx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebp + 8]
    mov edx, ecx
    sub edx, eax
    cmp edx, 2
    jl short loc_098
    push edi
    mov edi, eax
    cmp eax, ecx
    jge short loc_097
    push ebx
    or ebx, 0ffffffffh
loc_044:
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    je short loc_06a
    test byte ptr [DefaultSymbolGuard], 1
    jne short loc_06a
    or dword ptr [DefaultSymbolGuard], 1
    mov dword ptr [DefaultSymbol], ebx
loc_06a:
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    je short loc_090
    test byte ptr [DefaultSymbolGuard], 1
    jne short loc_090
    or dword ptr [DefaultSymbolGuard], 1
    mov dword ptr [DefaultSymbol], ebx
loc_090:
    inc edi
    cmp edi, dword ptr [ebp + 010h]
    jl short loc_044
    pop ebx
loc_097:
    pop edi
loc_098:
    pop esi
    mov esp, ebp
    pop ebp
    ret 0ch
SteadySymbolKeys ENDP
END
