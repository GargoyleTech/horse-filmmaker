; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
MatrixAdd TEXTEQU <??HVMatrix@@QBE?AV0@ABV0@@Z>
EXTERN MatrixAdd:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
SecurityCookie TEXTEQU <___security_cookie>
EXTERN SecurityCookie:DWORD
.code
PUBLIC _MovieObjectsMatrixTangent
_MovieObjectsMatrixTangent PROC
L10504CB0:
    push ebp
L10504CB1:
    mov ebp, esp
L10504CB3:
    sub esp, 084h
L10504CB9:
    mov eax, dword ptr [SecurityCookie]
L10504CBE:
    xor eax, ebp
L10504CC0:
    mov dword ptr [ebp - 4], eax
L10504CC3:
    push ebx
L10504CC4:
    push esi
L10504CC5:
    push edi
L10504CC6:
    movss xmm0, dword ptr [ebp + 08ch]
L10504CCE:
    subss xmm0, dword ptr [ebp + 04ch]
L10504CD3:
    movss dword ptr [ebp - 044h], xmm0
L10504CD8:
    movss xmm0, dword ptr [ebp + 090h]
L10504CE0:
    subss xmm0, dword ptr [ebp + 050h]
L10504CE5:
    movss dword ptr [ebp - 040h], xmm0
L10504CEA:
    movss xmm0, dword ptr [ebp + 094h]
L10504CF2:
    subss xmm0, dword ptr [ebp + 054h]
L10504CF7:
    movss dword ptr [ebp - 03ch], xmm0
L10504CFC:
    movss xmm0, dword ptr [ebp + 098h]
L10504D04:
    subss xmm0, dword ptr [ebp + 058h]
L10504D09:
    movss dword ptr [ebp - 038h], xmm0
L10504D0E:
    movss xmm0, dword ptr [ebp + 09ch]
L10504D16:
    subss xmm0, dword ptr [ebp + 05ch]
L10504D1B:
    movss dword ptr [ebp - 034h], xmm0
L10504D20:
    movss xmm0, dword ptr [ebp + 0a0h]
L10504D28:
    subss xmm0, dword ptr [ebp + 060h]
L10504D2D:
    movss dword ptr [ebp - 030h], xmm0
L10504D32:
    movss xmm0, dword ptr [ebp + 0a4h]
L10504D3A:
    subss xmm0, dword ptr [ebp + 064h]
L10504D3F:
    movss dword ptr [ebp - 02ch], xmm0
L10504D44:
    movss xmm0, dword ptr [ebp + 0a8h]
L10504D4C:
    subss xmm0, dword ptr [ebp + 068h]
L10504D51:
    movss dword ptr [ebp - 028h], xmm0
L10504D56:
    movss xmm0, dword ptr [ebp + 0ach]
L10504D5E:
    subss xmm0, dword ptr [ebp + 06ch]
L10504D63:
    movss dword ptr [ebp - 024h], xmm0
L10504D68:
    movss xmm0, dword ptr [ebp + 0b0h]
L10504D70:
    subss xmm0, dword ptr [ebp + 070h]
L10504D75:
    movss dword ptr [ebp - 020h], xmm0
L10504D7A:
    movss xmm0, dword ptr [ebp + 0b4h]
L10504D82:
    subss xmm0, dword ptr [ebp + 074h]
L10504D87:
    movss dword ptr [ebp - 01ch], xmm0
L10504D8C:
    movss xmm0, dword ptr [ebp + 0b8h]
L10504D94:
    subss xmm0, dword ptr [ebp + 078h]
L10504D99:
    movss dword ptr [ebp - 018h], xmm0
L10504D9E:
    movss xmm0, dword ptr [ebp + 0bch]
L10504DA6:
    subss xmm0, dword ptr [ebp + 07ch]
L10504DAB:
    movss dword ptr [ebp - 014h], xmm0
L10504DB0:
    movss xmm0, dword ptr [ebp + 0c0h]
L10504DB8:
    subss xmm0, dword ptr [ebp + 080h]
L10504DC0:
    mov ebx, dword ptr [ebp + 8]
L10504DC3:
    movss dword ptr [ebp - 010h], xmm0
L10504DC8:
    movss xmm0, dword ptr [ebp + 0c4h]
L10504DD0:
    subss xmm0, dword ptr [ebp + 084h]
L10504DD8:
    movss dword ptr [ebp - 0ch], xmm0
L10504DDD:
    movss xmm0, dword ptr [ebp + 0c8h]
L10504DE5:
    subss xmm0, dword ptr [ebp + 088h]
L10504DED:
    lea eax, [ebp - 084h]
L10504DF3:
    movss dword ptr [ebp - 8], xmm0
L10504DF8:
    mov ecx, 010h
L10504DFD:
    lea esi, [ebp - 044h]
L10504E00:
    lea edi, [ebp - 084h]
L10504E06:
    push eax
L10504E07:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10504E09:
    push ebx
L10504E0A:
    lea ecx, [ebp + 0ch]
L10504E0D:
    call MatrixAdd
L10504E12:
    mov ecx, dword ptr [ebp - 4]
L10504E15:
    pop edi
L10504E16:
    pop esi
L10504E17:
    mov eax, ebx
L10504E19:
    xor ecx, ebp
L10504E1B:
    pop ebx
L10504E1C:
    call CheckCookie
L10504E21:
    mov esp, ebp
L10504E23:
    pop ebp
L10504E24:
    ret 
_MovieObjectsMatrixTangent ENDP
END
