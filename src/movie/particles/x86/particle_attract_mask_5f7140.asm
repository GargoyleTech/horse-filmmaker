.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ShiftLeft64:NEAR
.code
PUBLIC AttractControlPointMask
AttractControlPointMask PROC
loc_105f7140:
    push ebx
loc_105f7141:
    push esi
loc_105f7142:
    mov ebx, ecx
loc_105f7144:
    mov ecx, dword ptr [ebx + 080h]
loc_105f714a:
    push edi
loc_105f714b:
    mov eax, 1
loc_105f7150:
    xor edx, edx
loc_105f7152:
    call ShiftLeft64
loc_105f7157:
    mov ecx, dword ptr [ebx + 084h]
loc_105f715d:
    mov esi, eax
loc_105f715f:
    mov edi, edx
loc_105f7161:
    cmp ecx, -1
loc_105f7164:
    je loc_105f7176
loc_105f7166:
    mov eax, 1
loc_105f716b:
    xor edx, edx
loc_105f716d:
    call ShiftLeft64
loc_105f7172:
    or eax, esi
loc_105f7174:
    or edx, edi
loc_105f7176:
    pop edi
loc_105f7177:
    pop esi
loc_105f7178:
    pop ebx
loc_105f7179:
    ret 
AttractControlPointMask ENDP
END
