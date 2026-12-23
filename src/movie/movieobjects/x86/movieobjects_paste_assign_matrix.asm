.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?InsertMultipleBefore@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEHHH@Z:NEAR
EXTERN ?SetMultiple@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHHPBVVMatrix@@@Z:NEAR
EXTERN ?RemoveMultiple@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHH@Z:NEAR
.code
PUBLIC movieobjects_paste_assign_matrix
movieobjects_paste_assign_matrix PROC
L4feda0:
    push ebp
L4feda1:
    mov ebp, esp
L4feda3:
    push ebx
L4feda4:
    mov ebx, dword ptr [ebp + 0ch]
L4feda7:
    push esi
L4feda8:
    mov esi, dword ptr [ebp + 010h]
L4fedab:
    push edi
L4fedac:
    mov edi, dword ptr [ebp + 018h]
L4fedaf:
    cmp esi, edi
L4fedb1:
    jl short L4fedd4
L4fedb3:
    mov eax, dword ptr [ebp + 014h]
L4fedb6:
    mov ecx, dword ptr [ebp + 8]
L4fedb9:
    push eax
L4fedba:
    push edi
L4fedbb:
    push ebx
L4fedbc:
    call ?SetMultiple@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHHPBVVMatrix@@@Z
L4fedc1:
    mov ecx, dword ptr [ebp + 8]
L4fedc4:
    sub esi, edi
L4fedc6:
    push esi
L4fedc7:
    add ebx, edi
L4fedc9:
    push ebx
L4fedca:
    call ?RemoveMultiple@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHH@Z
L4fedcf:
    pop edi
L4fedd0:
    pop esi
L4fedd1:
    pop ebx
L4fedd2:
    pop ebp
L4fedd3:
    ret 
L4fedd4:
    mov ecx, edi
L4fedd6:
    sub ecx, esi
L4fedd8:
    db 08dh, 014h, 033h
L4feddb:
    mov esi, dword ptr [ebp + 8]
L4fedde:
    push ecx
L4feddf:
    push edx
L4fede0:
    mov ecx, esi
L4fede2:
    call ?InsertMultipleBefore@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEHHH@Z
L4fede7:
    mov eax, dword ptr [ebp + 014h]
L4fedea:
    push eax
L4fedeb:
    push edi
L4fedec:
    push ebx
L4feded:
    mov ecx, esi
L4fedef:
    call ?SetMultiple@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHHPBVVMatrix@@@Z
L4fedf4:
    pop edi
L4fedf5:
    pop esi
L4fedf6:
    pop ebx
L4fedf7:
    pop ebp
L4fedf8:
    ret 
movieobjects_paste_assign_matrix ENDP
END
