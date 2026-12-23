.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?InsertMultipleBefore@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEHHH@Z:NEAR
EXTERN ?SetMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHHPBVDmeTime_t@@@Z:NEAR
EXTERN ?RemoveMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHH@Z:NEAR
.code
PUBLIC movieobjects_paste_assign_times
movieobjects_paste_assign_times PROC
L4feb00:
    push ebp
L4feb01:
    mov ebp, esp
L4feb03:
    push ebx
L4feb04:
    mov ebx, dword ptr [ebp + 0ch]
L4feb07:
    push esi
L4feb08:
    mov esi, dword ptr [ebp + 010h]
L4feb0b:
    push edi
L4feb0c:
    mov edi, dword ptr [ebp + 018h]
L4feb0f:
    cmp esi, edi
L4feb11:
    jl short L4feb34
L4feb13:
    mov eax, dword ptr [ebp + 014h]
L4feb16:
    mov ecx, dword ptr [ebp + 8]
L4feb19:
    push eax
L4feb1a:
    push edi
L4feb1b:
    push ebx
L4feb1c:
    call ?SetMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHHPBVDmeTime_t@@@Z
L4feb21:
    mov ecx, dword ptr [ebp + 8]
L4feb24:
    sub esi, edi
L4feb26:
    push esi
L4feb27:
    add ebx, edi
L4feb29:
    push ebx
L4feb2a:
    call ?RemoveMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHH@Z
L4feb2f:
    pop edi
L4feb30:
    pop esi
L4feb31:
    pop ebx
L4feb32:
    pop ebp
L4feb33:
    ret 
L4feb34:
    mov ecx, edi
L4feb36:
    sub ecx, esi
L4feb38:
    db 08dh, 014h, 033h
L4feb3b:
    mov esi, dword ptr [ebp + 8]
L4feb3e:
    push ecx
L4feb3f:
    push edx
L4feb40:
    mov ecx, esi
L4feb42:
    call ?InsertMultipleBefore@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEHHH@Z
L4feb47:
    mov eax, dword ptr [ebp + 014h]
L4feb4a:
    push eax
L4feb4b:
    push edi
L4feb4c:
    push ebx
L4feb4d:
    mov ecx, esi
L4feb4f:
    call ?SetMultiple@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHHPBVDmeTime_t@@@Z
L4feb54:
    pop edi
L4feb55:
    pop esi
L4feb56:
    pop ebx
L4feb57:
    pop ebp
L4feb58:
    ret 
movieobjects_paste_assign_times ENDP
END
