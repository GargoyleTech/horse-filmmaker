.686p
.xmm
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC AttractCPInitParams
AttractCPInitParams PROC
loc_105f7180:
    mov eax, dword ptr [ecx + 088h]
loc_105f7186:
    cmp eax, 2
loc_105f7189:
    jle loc_105f7199
loc_105f718b:
    mov eax, 2
loc_105f7190:
    mov dword ptr [ecx + 088h], eax
loc_105f7196:
    ret 4
loc_105f7199:
    xor edx, edx
loc_105f719b:
    test eax, eax
loc_105f719d:
    sets dl
loc_105f71a0:
    dec edx
loc_105f71a1:
    and eax, edx
loc_105f71a3:
    mov dword ptr [ecx + 088h], eax
loc_105f71a9:
    ret 4
AttractCPInitParams ENDP
END
