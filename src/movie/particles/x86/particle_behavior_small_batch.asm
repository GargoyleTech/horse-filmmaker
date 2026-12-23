.686p
.model flat
OPTION CASEMAP:NONE
EXTERN __allshl:NEAR
.code
PUBLIC PhyllotaxisNonPositionalMask
PhyllotaxisNonPositionalMask PROC
 mov ecx, dword ptr [ecx+78h]
 cmp ecx, -1
 je no_mask
 mov eax, 1
 xor edx, edx
 jmp __allshl
no_mask:
 xor eax, eax
 xor edx, edx
 ret
PhyllotaxisNonPositionalMask ENDP
PUBLIC PositionWarpRestart
PositionWarpRestart PROC
 push ebp
 mov ebp, esp
 mov eax, dword ptr [ebp+8]
 fld dword ptr [eax+34h]
 mov ecx, dword ptr [ebp+0ch]
 fstp dword ptr [ecx]
 mov eax, dword ptr [eax+44h]
 mov dword ptr [ecx+4], eax
 pop ebp
 ret 8
PositionWarpRestart ENDP
PUBLIC SnapshotMultipleOverride
SnapshotMultipleOverride PROC
 xor eax, eax
 cmp dword ptr [ecx+78h], 2
 sete al
 ret
SnapshotMultipleOverride ENDP
END
