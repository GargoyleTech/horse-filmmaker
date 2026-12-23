.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?InsertMultipleBefore@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEHHH@Z:NEAR
EXTERN ?SetMultiple@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHHPBVColor@@@Z:NEAR
EXTERN ?RemoveMultiple@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHH@Z:NEAR
.code
PUBLIC movieobjects_paste_assign_color
movieobjects_paste_assign_color PROC
L4fed40:
    push ebp
L4fed41:
    mov ebp, esp
L4fed43:
    push ebx
L4fed44:
    mov ebx, dword ptr [ebp + 0ch]
L4fed47:
    push esi
L4fed48:
    mov esi, dword ptr [ebp + 010h]
L4fed4b:
    push edi
L4fed4c:
    mov edi, dword ptr [ebp + 018h]
L4fed4f:
    cmp esi, edi
L4fed51:
    jl short L4fed74
L4fed53:
    mov eax, dword ptr [ebp + 014h]
L4fed56:
    mov ecx, dword ptr [ebp + 8]
L4fed59:
    push eax
L4fed5a:
    push edi
L4fed5b:
    push ebx
L4fed5c:
    call ?SetMultiple@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHHPBVColor@@@Z
L4fed61:
    mov ecx, dword ptr [ebp + 8]
L4fed64:
    sub esi, edi
L4fed66:
    push esi
L4fed67:
    add ebx, edi
L4fed69:
    push ebx
L4fed6a:
    call ?RemoveMultiple@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHH@Z
L4fed6f:
    pop edi
L4fed70:
    pop esi
L4fed71:
    pop ebx
L4fed72:
    pop ebp
L4fed73:
    ret 
L4fed74:
    mov ecx, edi
L4fed76:
    sub ecx, esi
L4fed78:
    db 08dh, 014h, 033h
L4fed7b:
    mov esi, dword ptr [ebp + 8]
L4fed7e:
    push ecx
L4fed7f:
    push edx
L4fed80:
    mov ecx, esi
L4fed82:
    call ?InsertMultipleBefore@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEHHH@Z
L4fed87:
    mov eax, dword ptr [ebp + 014h]
L4fed8a:
    push eax
L4fed8b:
    push edi
L4fed8c:
    push ebx
L4fed8d:
    mov ecx, esi
L4fed8f:
    call ?SetMultiple@?$CDmaArrayBase@VColor@@V?$CDmaDataInternal@V?$CUtlVector@VColor@@V?$CUtlMemory@VColor@@H@@@@@@@@QAEXHHPBVColor@@@Z
L4fed94:
    pop edi
L4fed95:
    pop esi
L4fed96:
    pop ebx
L4fed97:
    pop ebp
L4fed98:
    ret 
movieobjects_paste_assign_color ENDP
END
