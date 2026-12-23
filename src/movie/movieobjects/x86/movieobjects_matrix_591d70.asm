; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
InsertMatrix TEXTEQU <?InsertBefore@?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@QAEHHABVVMatrix@@@Z>
EXTERN InsertMatrix:NEAR
GrowMatrix TEXTEQU <?Grow@?$CUtlMemory@VVMatrix@@H@@QAEXH@Z>
EXTERN GrowMatrix:NEAR
GrowTime TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTime:NEAR
InsertMultiple TEXTEQU <?InsertMultipleBefore@?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@QAEHHH@Z>
EXTERN InsertMultiple:NEAR
SwapMatrix TEXTEQU <?SwapArray@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXAAV?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@Z>
EXTERN SwapMatrix:NEAR
MatrixAssign TEXTEQU <??4VMatrix@@QAEAAV0@ABV0@@Z>
EXTERN MatrixAssign:NEAR
MatrixTangent TEXTEQU <_MovieObjectsMatrixTangent>
EXTERN MatrixTangent:NEAR
GetKey TEXTEQU <?GetKeyValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@H@Z>
EXTERN GetKey:NEAR
GetMatrix TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z>
EXTERN GetMatrix:NEAR
MatrixBezier TEXTEQU <_MovieObjectsMatrixBezier>
EXTERN MatrixBezier:NEAR
SetAllKeys TEXTEQU <?SetAllKeys@?$CDmeTypedLogLayer@VVMatrix@@@@QAEXABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@Z>
EXTERN SetAllKeys:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
MulTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
EXTERN MulTime:NEAR
Fraction TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN Fraction:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
DestroyMatrix TEXTEQU <??1?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@QAE@XZ>
EXTERN DestroyMatrix:NEAR
DestroyTime TEXTEQU <??1?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAE@XZ>
EXTERN DestroyTime:NEAR
SecurityCookie TEXTEQU <___security_cookie>
EXTERN SecurityCookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
literal_a8bba0 SEGMENT DWORD READONLY 'DATA'
__real@3fe0000000000000 DQ 03FE0000000000000h
literal_a8bba0 ENDS
literal_a8c508 SEGMENT DWORD READONLY 'DATA'
__real@40400000 DD 040400000h
literal_a8c508 ENDS
literal_aa53a0 SEGMENT DWORD READONLY 'DATA'
__real@3fd5555560000000 DQ 03FD5555560000000h
literal_aa53a0 ENDS
literal_b916f8 SEGMENT DWORD READONLY 'DATA'
__real@3fe5555560000000 DQ 03FE5555560000000h
literal_b916f8 ENDS
literal_b91700 SEGMENT DWORD READONLY 'DATA'
__real@3fd5555540000000 DQ 03FD5555540000000h
literal_b91700 ENDS
literal_b91708 SEGMENT DWORD READONLY 'DATA'
__real@3fe5555550000000 DQ 03FE5555550000000h
literal_b91708 ENDS
.code
PUBLIC _MovieObjectsMatrixSmoothDelete
_MovieObjectsMatrixSmoothDelete PROC
L10591D70:
    push ebp
L10591D71:
    mov ebp, esp
L10591D73:
    sub esp, 0334h
L10591D79:
    mov eax, dword ptr [SecurityCookie]
L10591D7E:
    xor eax, ebp
L10591D80:
    mov dword ptr [ebp - 4], eax
L10591D83:
    mov edx, dword ptr [ebp + 8]
L10591D86:
    mov ecx, dword ptr [ebp + 014h]
L10591D89:
    mov eax, dword ptr [ebp + 018h]
L10591D8C:
    push ebx
L10591D8D:
    mov ebx, dword ptr [ebp + 010h]
L10591D90:
    push esi
L10591D91:
    push edi
L10591D92:
    mov dword ptr [ebp - 02a0h], edx
L10591D98:
    mov dword ptr [ebp - 02f0h], ecx
L10591D9E:
    mov dword ptr [ebp - 02ech], eax
L10591DA4:
    test ebx, ebx
L10591DA6:
    je near ptr L10592A51
L10591DAC:
    test ecx, ecx
L10591DAE:
    je near ptr L10592A51
L10591DB4:
    cmp dword ptr [ebx + 074h], 2
L10591DB8:
    jl near ptr L10592A51
L10591DBE:
    cmp byte ptr [edx + 044h], 0
L10591DC2:
    je short L10591DEB
L10591DC4:
    cmp byte ptr [edx + 045h], 0
L10591DC8:
    je short L10591DEB
L10591DCA:
    test eax, eax
L10591DCC:
    je short L10591DD0
L10591DCE:
    mov ebx, eax
L10591DD0:
    mov eax, dword ptr [ecx]
L10591DD2:
    mov edx, dword ptr [eax + 038h]
L10591DD5:
    push ebx
L10591DD6:
    call edx
L10591DD8:
    pop edi
L10591DD9:
    pop esi
L10591DDA:
    pop ebx
L10591DDB:
    mov ecx, dword ptr [ebp - 4]
L10591DDE:
    xor ecx, ebp
L10591DE0:
    call CheckCookie
L10591DE5:
    mov esp, ebp
L10591DE7:
    pop ebp
L10591DE8:
    ret 01ch
L10591DEB:
    mov ecx, edx
L10591DED:
    mov eax, dword ptr [ecx]
L10591DEF:
    add ecx, 0ch
L10591DF2:
    mov dword ptr [ebp - 02b0h], ecx
L10591DF8:
    mov ecx, dword ptr [ecx]
L10591DFA:
    mov dword ptr [ebp - 02bch], eax
L10591E00:
    add eax, dword ptr [ebp + 01ch]
L10591E03:
    mov dword ptr [ebp - 02b4h], ecx
L10591E09:
    push eax
L10591E0A:
    mov ecx, ebx
L10591E0C:
    call GetMatrix
L10591E11:
    mov esi, eax
L10591E13:
    mov eax, dword ptr [ebp + 01ch]
L10591E16:
    add eax, dword ptr [ebp - 02b4h]
L10591E1C:
    mov ecx, 010h
L10591E21:
    lea edi, [ebp - 0258h]
L10591E27:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10591E29:
    push eax
L10591E2A:
    mov ecx, ebx
L10591E2C:
    call GetMatrix
L10591E31:
    mov esi, eax
L10591E33:
    mov eax, dword ptr [ebp - 02a0h]
L10591E39:
    add eax, 4
L10591E3C:
    mov dword ptr [ebp - 02a4h], eax
L10591E42:
    mov eax, dword ptr [eax]
L10591E44:
    add eax, dword ptr [ebp + 01ch]
L10591E47:
    mov ecx, 010h
L10591E4C:
    lea edi, [ebp - 0218h]
L10591E52:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10591E54:
    push eax
L10591E55:
    mov ecx, ebx
L10591E57:
    call GetMatrix
L10591E5C:
    mov esi, eax
L10591E5E:
    mov eax, dword ptr [ebp - 02a0h]
L10591E64:
    add eax, 8
L10591E67:
    mov dword ptr [ebp - 02d4h], eax
L10591E6D:
    mov eax, dword ptr [eax]
L10591E6F:
    add eax, dword ptr [ebp + 01ch]
L10591E72:
    mov ecx, 010h
L10591E77:
    lea edi, [ebp - 01d8h]
L10591E7D:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10591E7F:
    push eax
L10591E80:
    mov ecx, ebx
L10591E82:
    call GetMatrix
L10591E87:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L10591E8D:
    mov esi, eax
L10591E8F:
    mov ecx, 010h
L10591E94:
    lea edi, [ebp - 0298h]
L10591E9A:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10591E9C:
    mov ecx, dword ptr [edx]
L10591E9E:
    mov eax, dword ptr [ecx]
L10591EA0:
    mov edx, dword ptr [eax + 4]
L10591EA3:
    mov edi, 8
L10591EA8:
    xor esi, esi
L10591EAA:
    push 020h
L10591EAC:
    mov dword ptr [ebp - 02cch], edi
L10591EB2:
    mov dword ptr [ebp - 02c8h], esi
L10591EB8:
    call edx
L10591EBA:
    mov dword ptr [ebp - 02d0h], eax
L10591EC0:
    mov dword ptr [ebp - 02c0h], eax
L10591EC6:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L10591ECB:
    mov ecx, dword ptr [eax]
L10591ECD:
    mov edx, dword ptr [ecx]
L10591ECF:
    mov eax, dword ptr [edx + 4]
L10591ED2:
    push 0200h
L10591ED7:
    mov dword ptr [ebp - 02c4h], esi
L10591EDD:
    mov dword ptr [ebp - 02e4h], edi
L10591EE3:
    mov dword ptr [ebp - 02e0h], esi
L10591EE9:
    call eax
L10591EEB:
    mov ecx, dword ptr [ebp + 0ch]
L10591EEE:
    movss xmm0, dword ptr [__real@40400000]
L10591EF6:
    push ecx
L10591EF7:
    lea edx, [ebp - 029ch]
L10591EFD:
    mov dword ptr [ebp - 02f4h], ecx
L10591F03:
    movss dword ptr [esp], xmm0
L10591F08:
    push edx
L10591F09:
    lea ecx, [ebp - 02f4h]
L10591F0F:
    mov dword ptr [ebp - 02e8h], eax
L10591F15:
    mov dword ptr [ebp - 02dch], esi
L10591F1B:
    mov dword ptr [ebp - 02d8h], eax
L10591F21:
    call MulTime
L10591F26:
    mov eax, dword ptr [ebp - 02a4h]
L10591F2C:
    mov ecx, dword ptr [eax]
L10591F2E:
    mov edx, dword ptr [ebp - 02a0h]
L10591F34:
    cmp ecx, dword ptr [edx]
L10591F36:
    jle near ptr L10592312
L10591F3C:
    mov eax, edx
L10591F3E:
    cmp byte ptr [eax + 044h], 0
L10591F42:
    jne near ptr L10592312
L10591F48:
    mov eax, dword ptr [ebp - 02bch]
L10591F4E:
    mov edx, dword ptr [ebp + 0ch]
L10591F51:
    lea ecx, [eax + 2]
L10591F54:
    lea eax, [edx + eax - 1]
L10591F58:
    mov dword ptr [ebp - 02ach], eax
L10591F5E:
    cmp eax, ecx
L10591F60:
    jg short L10591F68
L10591F62:
    mov dword ptr [ebp - 02ach], ecx
L10591F68:
    lea eax, [ebp - 02ach]
L10591F6E:
    mov eax, dword ptr [eax]
L10591F70:
    mov dword ptr [ebp - 02ach], eax
L10591F76:
    mov eax, dword ptr [ebp - 02bch]
L10591F7C:
    inc eax
L10591F7D:
    add eax, dword ptr [ebp + 01ch]
L10591F80:
    mov ecx, ebx
L10591F82:
    push eax
L10591F83:
    call GetMatrix
L10591F88:
    mov esi, eax
L10591F8A:
    mov eax, dword ptr [ebp - 02ach]
L10591F90:
    add eax, dword ptr [ebp + 01ch]
L10591F93:
    mov ecx, 010h
L10591F98:
    lea edi, [ebp - 0334h]
L10591F9E:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10591FA0:
    push eax
L10591FA1:
    mov ecx, ebx
L10591FA3:
    call GetMatrix
L10591FA8:
    mov edx, dword ptr [ebp - 02a0h]
L10591FAE:
    movd xmm1, dword ptr [edx]
L10591FB2:
    mov ecx, 010h
L10591FB7:
    mov esi, eax
L10591FB9:
    lea edi, [ebp - 0198h]
L10591FBF:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10591FC1:
    mov ecx, dword ptr [ebp - 02a4h]
L10591FC7:
    movd xmm0, dword ptr [ecx]
L10591FCB:
    mov ecx, dword ptr [ebp - 02f4h]
L10591FD1:
    add ecx, dword ptr [ebp - 02bch]
L10591FD7:
    cvtdq2pd xmm0, xmm0
L10591FDB:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L10591FE3:
    cvtdq2pd xmm1, xmm1
L10591FE7:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L10591FEF:
    addsd xmm0, xmm1
L10591FF3:
    cvttsd2si edx, xmm0
L10591FF7:
    mov dword ptr [ebp - 02b8h], edx
L10591FFD:
    cmp edx, ecx
L10591FFF:
    jge short L10592009
L10592001:
    lea ecx, [ebp - 02b8h]
L10592007:
    jmp short L10592015
L10592009:
    mov dword ptr [ebp - 02a8h], ecx
L1059200F:
    lea ecx, [ebp - 02a8h]
L10592015:
    mov ecx, dword ptr [ecx]
L10592017:
    mov edx, dword ptr [ebp - 02ach]
L1059201D:
    push ecx
L1059201E:
    push edx
L1059201F:
    mov edx, dword ptr [ebp - 02bch]
L10592025:
    mov dword ptr [ebp - 02a8h], ecx
L1059202B:
    lea ecx, [edx + 1]
L1059202E:
    push ecx
L1059202F:
    push edx
L10592030:
    sub esp, 040h
L10592033:
    mov edi, esp
L10592035:
    mov esi, eax
L10592037:
    sub esp, 040h
L1059203A:
    mov ecx, 010h
L1059203F:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592041:
    mov edi, esp
L10592043:
    mov ecx, 010h
L10592048:
    lea esi, [ebp - 0334h]
L1059204E:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592050:
    sub esp, 040h
L10592053:
    lea eax, [ebp - 0158h]
L10592059:
    mov edi, esp
L1059205B:
    mov ecx, 010h
L10592060:
    lea esi, [ebp - 0258h]
L10592066:
    push eax
L10592067:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592069:
    call MatrixTangent
L1059206E:
    mov ecx, dword ptr [ebp - 02b8h]
L10592074:
    add esp, 0d4h
L1059207A:
    cmp dword ptr [ebp - 02a8h], ecx
L10592080:
    jge near ptr L10592121
L10592086:
    mov edx, dword ptr [ebp - 02a0h]
L1059208C:
    mov eax, dword ptr [edx + 018h]
L1059208F:
    add eax, dword ptr [ebp - 02a8h]
L10592095:
    cmp ecx, eax
L10592097:
    jge short L105920A1
L10592099:
    lea eax, [ebp - 02b8h]
L1059209F:
    jmp short L105920AD
L105920A1:
    mov dword ptr [ebp - 029ch], eax
L105920A7:
    lea eax, [ebp - 029ch]
L105920AD:
    mov eax, dword ptr [eax]
L105920AF:
    mov ecx, dword ptr [ebp - 02bch]
L105920B5:
    mov edx, dword ptr [ebp - 02ach]
L105920BB:
    push eax
L105920BC:
    push edx
L105920BD:
    mov dword ptr [ebp - 029ch], eax
L105920C3:
    lea eax, [ecx + 1]
L105920C6:
    push eax
L105920C7:
    push ecx
L105920C8:
    sub esp, 040h
L105920CB:
    mov edi, esp
L105920CD:
    sub esp, 040h
L105920D0:
    mov ecx, 010h
L105920D5:
    lea esi, [ebp - 0198h]
L105920DB:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105920DD:
    mov edi, esp
L105920DF:
    mov ecx, 010h
L105920E4:
    lea esi, [ebp - 0334h]
L105920EA:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105920EC:
    sub esp, 040h
L105920EF:
    lea eax, [ebp - 0198h]
L105920F5:
    mov edi, esp
L105920F7:
    mov ecx, 010h
L105920FC:
    lea esi, [ebp - 0258h]
L10592102:
    push eax
L10592103:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592105:
    call MatrixTangent
L1059210A:
    mov eax, dword ptr [ebp - 029ch]
L10592110:
    add eax, dword ptr [ebp + 01ch]
L10592113:
    add esp, 0d4h
L10592119:
    push eax
L1059211A:
    mov ecx, ebx
L1059211C:
    call GetMatrix
L10592121:
    mov eax, dword ptr [ebp - 02bch]
L10592127:
    mov esi, dword ptr [ebp - 02a0h]
L1059212D:
    mov ecx, dword ptr [ebp - 02a8h]
L10592133:
    mov edx, dword ptr [ebp - 02a4h]
L10592139:
    mov dword ptr [ebp - 014h], eax
L1059213C:
    mov al, byte ptr [esi + 045h]
L1059213F:
    mov dword ptr [ebp - 010h], ecx
L10592142:
    test al, al
L10592144:
    je short L1059217C
L10592146:
    movd xmm0, dword ptr [edx]
L1059214A:
    movd xmm1, dword ptr [esi]
L1059214E:
    cvtdq2pd xmm0, xmm0
L10592152:
    mulsd xmm0, qword ptr [__real@3fe5555560000000]
L1059215A:
    cvtdq2pd xmm1, xmm1
L1059215E:
    mulsd xmm1, qword ptr [__real@3fd5555540000000]
L10592166:
    addsd xmm0, xmm1
L1059216A:
    cvttsd2si ecx, xmm0
L1059216E:
    mov dword ptr [ebp - 029ch], ecx
L10592174:
    lea ecx, [ebp - 029ch]
L1059217A:
    jmp short L1059217E
L1059217C:
    mov ecx, edx
L1059217E:
    mov ecx, dword ptr [ecx]
L10592180:
    mov dword ptr [ebp - 0ch], ecx
L10592183:
    test al, al
L10592185:
    je short L1059218B
L10592187:
    mov eax, edx
L10592189:
    jmp short L105921BD
L1059218B:
    mov eax, dword ptr [ebp - 02d4h]
L10592191:
    movd xmm0, dword ptr [eax]
L10592195:
    movd xmm1, dword ptr [edx]
L10592199:
    cvtdq2pd xmm0, xmm0
L1059219D:
    cvtdq2pd xmm1, xmm1
L105921A1:
    addsd xmm0, xmm1
L105921A5:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L105921AD:
    cvttsd2si ecx, xmm0
L105921B1:
    mov dword ptr [ebp - 029ch], ecx
L105921B7:
    lea eax, [ebp - 029ch]
L105921BD:
    mov edx, dword ptr [eax]
L105921BF:
    lea eax, [ebp - 0258h]
L105921C5:
    push eax
L105921C6:
    lea ecx, [ebp - 0118h]
L105921CC:
    mov dword ptr [ebp - 8], edx
L105921CF:
    call MatrixAssign
L105921D4:
    lea ecx, [ebp - 0158h]
L105921DA:
    push ecx
L105921DB:
    lea ecx, [ebp - 0d8h]
L105921E1:
    call MatrixAssign
L105921E6:
    lea edx, [ebp - 01d8h]
L105921EC:
    push edx
L105921ED:
    lea ecx, [ebp - 098h]
L105921F3:
    call MatrixAssign
L105921F8:
    cmp byte ptr [esi + 045h], 0
L105921FC:
    je short L10592206
L105921FE:
    lea eax, [ebp - 01d8h]
L10592204:
    jmp short L1059221F
L10592206:
    mov ecx, 010h
L1059220B:
    lea esi, [ebp - 01d8h]
L10592211:
    lea edi, [ebp - 0198h]
L10592217:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592219:
    lea eax, [ebp - 0198h]
L1059221F:
    push eax
L10592220:
    lea ecx, [ebp - 058h]
L10592223:
    call MatrixAssign
L10592228:
    cmp byte ptr [ebp + 020h], 0
L1059222C:
    jne short L10592258
L1059222E:
    lea eax, [ebp - 02e8h]
L10592234:
    push eax
L10592235:
    lea ecx, [ebp - 02d0h]
L1059223B:
    push ecx
L1059223C:
    mov ecx, dword ptr [ebp + 0ch]
L1059223F:
    lea edx, [ebp - 0118h]
L10592245:
    push edx
L10592246:
    lea eax, [ebp - 014h]
L10592249:
    push eax
L1059224A:
    push ecx
L1059224B:
    call MatrixBezier
L10592250:
    add esp, 014h
L10592253:
    jmp near ptr L1059235A
L10592258:
    mov eax, dword ptr [ebp - 02d0h]
L1059225E:
    mov edx, 4
L10592263:
    mov dword ptr [ebp - 02c4h], edx
L10592269:
    mov dword ptr [ebp - 02c0h], eax
L1059226F:
    test eax, eax
L10592271:
    je short L1059227B
L10592273:
    mov ecx, dword ptr [ebp - 02bch]
L10592279:
    mov dword ptr [eax], ecx
L1059227B:
    lea ecx, [eax + 4]
L1059227E:
    test ecx, ecx
L10592280:
    je short L1059228A
L10592282:
    mov esi, dword ptr [ebp - 02a8h]
L10592288:
    mov dword ptr [ecx], esi
L1059228A:
    lea ecx, [eax + 8]
L1059228D:
    test ecx, ecx
L1059228F:
    je short L10592296
L10592291:
    mov esi, dword ptr [ebp - 0ch]
L10592294:
    mov dword ptr [ecx], esi
L10592296:
    add eax, 0ch
L10592299:
    je short L105922A0
L1059229B:
    mov ecx, dword ptr [ebp - 8]
L1059229E:
    mov dword ptr [eax], ecx
L105922A0:
    mov eax, dword ptr [ebp - 02e8h]
L105922A6:
    mov dword ptr [ebp - 02dch], edx
L105922AC:
    mov dword ptr [ebp - 02d8h], eax
L105922B2:
    test eax, eax
L105922B4:
    je short L105922C5
L105922B6:
    mov ecx, 010h
L105922BB:
    lea esi, [ebp - 0118h]
L105922C1:
    mov edi, eax
L105922C3:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105922C5:
    lea edi, [eax + 040h]
L105922C8:
    test edi, edi
L105922CA:
    je short L105922DF
L105922CC:
    mov eax, dword ptr [ebp - 02e8h]
L105922D2:
    mov ecx, 010h
L105922D7:
    lea esi, [ebp - 0d8h]
L105922DD:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105922DF:
    lea edi, [eax + 080h]
L105922E5:
    test edi, edi
L105922E7:
    je short L105922FC
L105922E9:
    mov eax, dword ptr [ebp - 02e8h]
L105922EF:
    mov ecx, 010h
L105922F4:
    lea esi, [ebp - 098h]
L105922FA:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105922FC:
    lea edi, [eax + 0c0h]
L10592302:
    test edi, edi
L10592304:
    je short L1059235A
L10592306:
    mov ecx, 010h
L1059230B:
    lea esi, [ebp - 058h]
L1059230E:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592310:
    jmp short L1059235A
L10592312:
    mov eax, dword ptr [ebp - 02d0h]
L10592318:
    mov dword ptr [ebp - 02c4h], 1
L10592322:
    mov dword ptr [ebp - 02c0h], eax
L10592328:
    test eax, eax
L1059232A:
    je short L10592334
L1059232C:
    mov edx, dword ptr [ebp - 02bch]
L10592332:
    mov dword ptr [eax], edx
L10592334:
    mov eax, dword ptr [ebp - 02a0h]
L1059233A:
    cmp byte ptr [eax + 044h], 0
L1059233E:
    lea eax, [ebp - 0298h]
L10592344:
    jne short L1059234C
L10592346:
    lea eax, [ebp - 0258h]
L1059234C:
    push eax
L1059234D:
    push 0
L1059234F:
    lea ecx, [ebp - 02e8h]
L10592355:
    call InsertMatrix
L1059235A:
    mov ecx, dword ptr [ebp - 02b0h]
L10592360:
    mov edx, dword ptr [ecx]
L10592362:
    mov eax, dword ptr [ebp - 02d4h]
L10592368:
    cmp edx, dword ptr [eax]
L1059236A:
    jle near ptr L10592805
L10592370:
    mov ecx, dword ptr [ebp - 02a0h]
L10592376:
    cmp byte ptr [ecx + 045h], 0
L1059237A:
    jne near ptr L10592805
L10592380:
    mov eax, dword ptr [ebp - 02b4h]
L10592386:
    lea ecx, [eax - 2]
L10592389:
    sub eax, dword ptr [ebp + 0ch]
L1059238C:
    inc eax
L1059238D:
    mov dword ptr [ebp - 029ch], eax
L10592393:
    cmp eax, ecx
L10592395:
    jl short L1059239D
L10592397:
    mov dword ptr [ebp - 029ch], ecx
L1059239D:
    lea eax, [ebp - 029ch]
L105923A3:
    mov edx, dword ptr [eax]
L105923A5:
    mov eax, dword ptr [ebp - 02b4h]
L105923AB:
    dec eax
L105923AC:
    add eax, dword ptr [ebp + 01ch]
L105923AF:
    mov ecx, ebx
L105923B1:
    push eax
L105923B2:
    mov dword ptr [ebp - 02ach], edx
L105923B8:
    call GetMatrix
L105923BD:
    mov esi, eax
L105923BF:
    mov eax, dword ptr [ebp - 02ach]
L105923C5:
    add eax, dword ptr [ebp + 01ch]
L105923C8:
    mov ecx, 010h
L105923CD:
    lea edi, [ebp - 0334h]
L105923D3:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105923D5:
    push eax
L105923D6:
    mov ecx, ebx
L105923D8:
    call GetMatrix
L105923DD:
    mov edx, dword ptr [ebp - 02d4h]
L105923E3:
    movd xmm1, dword ptr [edx]
L105923E7:
    mov ecx, 010h
L105923EC:
    mov esi, eax
L105923EE:
    lea edi, [ebp - 0158h]
L105923F4:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105923F6:
    mov ecx, dword ptr [ebp - 02b0h]
L105923FC:
    movd xmm0, dword ptr [ecx]
L10592400:
    mov ecx, dword ptr [ebp - 02b4h]
L10592406:
    sub ecx, dword ptr [ebp - 02f4h]
L1059240C:
    cvtdq2pd xmm0, xmm0
L10592410:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L10592418:
    cvtdq2pd xmm1, xmm1
L1059241C:
    mulsd xmm1, qword ptr [__real@3fd5555560000000]
L10592424:
    addsd xmm0, xmm1
L10592428:
    cvttsd2si edx, xmm0
L1059242C:
    mov dword ptr [ebp - 02a8h], edx
L10592432:
    cmp edx, ecx
L10592434:
    jle short L1059243E
L10592436:
    lea ecx, [ebp - 02a8h]
L1059243C:
    jmp short L1059244A
L1059243E:
    mov dword ptr [ebp - 029ch], ecx
L10592444:
    lea ecx, [ebp - 029ch]
L1059244A:
    mov ecx, dword ptr [ecx]
L1059244C:
    mov edx, dword ptr [ebp - 02b4h]
L10592452:
    push ecx
L10592453:
    mov dword ptr [ebp - 02b8h], ecx
L10592459:
    mov ecx, dword ptr [ebp - 02ach]
L1059245F:
    push ecx
L10592460:
    lea ecx, [edx - 1]
L10592463:
    push ecx
L10592464:
    push edx
L10592465:
    sub esp, 040h
L10592468:
    mov edi, esp
L1059246A:
    mov esi, eax
L1059246C:
    sub esp, 040h
L1059246F:
    mov ecx, 010h
L10592474:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592476:
    mov edi, esp
L10592478:
    mov ecx, 010h
L1059247D:
    lea esi, [ebp - 0334h]
L10592483:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592485:
    sub esp, 040h
L10592488:
    lea edx, [ebp - 0198h]
L1059248E:
    mov edi, esp
L10592490:
    mov ecx, 010h
L10592495:
    lea esi, [ebp - 0218h]
L1059249B:
    push edx
L1059249C:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1059249E:
    call MatrixTangent
L105924A3:
    mov eax, dword ptr [ebp - 02a8h]
L105924A9:
    add esp, 0d4h
L105924AF:
    cmp dword ptr [ebp - 02b8h], eax
L105924B5:
    jle near ptr L1059255A
L105924BB:
    mov eax, dword ptr [ebp - 02b8h]
L105924C1:
    mov ecx, dword ptr [ebp - 02a0h]
L105924C7:
    sub eax, dword ptr [ecx + 018h]
L105924CA:
    cmp dword ptr [ebp - 02a8h], eax
L105924D0:
    jle short L105924DA
L105924D2:
    lea eax, [ebp - 02a8h]
L105924D8:
    jmp short L105924E6
L105924DA:
    mov dword ptr [ebp - 029ch], eax
L105924E0:
    lea eax, [ebp - 029ch]
L105924E6:
    mov eax, dword ptr [eax]
L105924E8:
    mov ecx, dword ptr [ebp - 02b4h]
L105924EE:
    mov edx, dword ptr [ebp - 02ach]
L105924F4:
    push eax
L105924F5:
    push edx
L105924F6:
    mov dword ptr [ebp - 029ch], eax
L105924FC:
    lea eax, [ecx - 1]
L105924FF:
    push eax
L10592500:
    push ecx
L10592501:
    sub esp, 040h
L10592504:
    mov edi, esp
L10592506:
    sub esp, 040h
L10592509:
    mov ecx, 010h
L1059250E:
    lea esi, [ebp - 0158h]
L10592514:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592516:
    mov edi, esp
L10592518:
    mov ecx, 010h
L1059251D:
    lea esi, [ebp - 0334h]
L10592523:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592525:
    sub esp, 040h
L10592528:
    lea eax, [ebp - 0158h]
L1059252E:
    mov edi, esp
L10592530:
    mov ecx, 010h
L10592535:
    lea esi, [ebp - 0218h]
L1059253B:
    push eax
L1059253C:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1059253E:
    call MatrixTangent
L10592543:
    mov eax, dword ptr [ebp - 029ch]
L10592549:
    add eax, dword ptr [ebp + 01ch]
L1059254C:
    add esp, 0d4h
L10592552:
    push eax
L10592553:
    mov ecx, ebx
L10592555:
    call GetMatrix
L1059255A:
    mov eax, dword ptr [ebp - 02a0h]
L10592560:
    mov cl, byte ptr [eax + 044h]
L10592563:
    mov eax, dword ptr [ebp - 02d4h]
L10592569:
    test cl, cl
L1059256B:
    je short L10592571
L1059256D:
    mov edx, eax
L1059256F:
    jmp short L105925A3
L10592571:
    mov edx, dword ptr [ebp - 02a4h]
L10592577:
    movd xmm1, dword ptr [edx]
L1059257B:
    movd xmm0, dword ptr [eax]
L1059257F:
    cvtdq2pd xmm0, xmm0
L10592583:
    cvtdq2pd xmm1, xmm1
L10592587:
    addsd xmm0, xmm1
L1059258B:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L10592593:
    cvttsd2si edx, xmm0
L10592597:
    mov dword ptr [ebp - 029ch], edx
L1059259D:
    lea edx, [ebp - 029ch]
L105925A3:
    mov edx, dword ptr [edx]
L105925A5:
    mov dword ptr [ebp - 014h], edx
L105925A8:
    test cl, cl
L105925AA:
    je short L105925E6
L105925AC:
    mov edx, dword ptr [ebp - 02b0h]
L105925B2:
    movd xmm1, dword ptr [eax]
L105925B6:
    movd xmm0, dword ptr [edx]
L105925BA:
    cvtdq2pd xmm0, xmm0
L105925BE:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L105925C6:
    cvtdq2pd xmm1, xmm1
L105925CA:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L105925D2:
    addsd xmm0, xmm1
L105925D6:
    cvttsd2si eax, xmm0
L105925DA:
    mov dword ptr [ebp - 029ch], eax
L105925E0:
    lea eax, [ebp - 029ch]
L105925E6:
    mov edx, dword ptr [eax]
L105925E8:
    mov eax, dword ptr [ebp - 02b8h]
L105925EE:
    mov dword ptr [ebp - 010h], edx
L105925F1:
    mov edx, dword ptr [ebp - 02b4h]
L105925F7:
    mov dword ptr [ebp - 0ch], eax
L105925FA:
    mov dword ptr [ebp - 8], edx
L105925FD:
    test cl, cl
L105925FF:
    je short L10592609
L10592601:
    lea eax, [ebp - 0298h]
L10592607:
    jmp short L10592622
L10592609:
    mov ecx, 010h
L1059260E:
    lea esi, [ebp - 01d8h]
L10592614:
    lea edi, [ebp - 0158h]
L1059261A:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1059261C:
    lea eax, [ebp - 0158h]
L10592622:
    push eax
L10592623:
    lea ecx, [ebp - 0118h]
L10592629:
    call MatrixAssign
L1059262E:
    lea eax, [ebp - 0298h]
L10592634:
    push eax
L10592635:
    lea ecx, [ebp - 0d8h]
L1059263B:
    call MatrixAssign
L10592640:
    lea ecx, [ebp - 0198h]
L10592646:
    push ecx
L10592647:
    lea ecx, [ebp - 098h]
L1059264D:
    call MatrixAssign
L10592652:
    lea edx, [ebp - 0218h]
L10592658:
    push edx
L10592659:
    lea ecx, [ebp - 058h]
L1059265C:
    call MatrixAssign
L10592661:
    cmp byte ptr [ebp + 020h], 0
L10592665:
    jne short L10592691
L10592667:
    lea eax, [ebp - 02e8h]
L1059266D:
    push eax
L1059266E:
    lea ecx, [ebp - 02d0h]
L10592674:
    push ecx
L10592675:
    mov ecx, dword ptr [ebp + 0ch]
L10592678:
    lea edx, [ebp - 0118h]
L1059267E:
    push edx
L1059267F:
    lea eax, [ebp - 014h]
L10592682:
    push eax
L10592683:
    push ecx
L10592684:
    call MatrixBezier
L10592689:
    add esp, 014h
L1059268C:
    jmp near ptr L105928A4
L10592691:
    mov eax, dword ptr [ebp - 02c4h]
L10592697:
    mov ecx, dword ptr [ebp - 02cch]
L1059269D:
    lea ebx, [eax + 4]
L105926A0:
    mov edi, eax
L105926A2:
    cmp ebx, ecx
L105926A4:
    jle short L105926BD
L105926A6:
    sub eax, ecx
L105926A8:
    add eax, 4
L105926AB:
    push eax
L105926AC:
    lea ecx, [ebp - 02d0h]
L105926B2:
    call GrowTime
L105926B7:
    mov eax, dword ptr [ebp - 02c4h]
L105926BD:
    mov esi, dword ptr [ebp - 02d0h]
L105926C3:
    add eax, 4
L105926C6:
    mov dword ptr [ebp - 02c4h], eax
L105926CC:
    sub eax, edi
L105926CE:
    sub eax, 4
L105926D1:
    mov dword ptr [ebp - 02c0h], esi
L105926D7:
    test eax, eax
L105926D9:
    jle short L105926F3
L105926DB:
    lea edx, [eax*4]
L105926E2:
    push edx
L105926E3:
    lea eax, [esi + edi*4]
L105926E6:
    push eax
L105926E7:
    lea ecx, [esi + ebx*4]
L105926EA:
    push ecx
L105926EB:
    call MoveBytes
L105926F0:
    add esp, 0ch
L105926F3:
    lea eax, [esi + edi*4]
L105926F6:
    test eax, eax
L105926F8:
    je short L105926FF
L105926FA:
    mov edx, dword ptr [ebp - 014h]
L105926FD:
    mov dword ptr [eax], edx
L105926FF:
    add eax, 4
L10592702:
    je short L10592709
L10592704:
    mov ecx, dword ptr [ebp - 010h]
L10592707:
    mov dword ptr [eax], ecx
L10592709:
    lea eax, [esi + edi*4 + 8]
L1059270D:
    test eax, eax
L1059270F:
    je short L10592719
L10592711:
    mov edx, dword ptr [ebp - 02b8h]
L10592717:
    mov dword ptr [eax], edx
L10592719:
    lea esi, [esi + edi*4 + 0ch]
L1059271D:
    test esi, esi
L1059271F:
    je short L10592729
L10592721:
    mov eax, dword ptr [ebp - 02b4h]
L10592727:
    mov dword ptr [esi], eax
L10592729:
    mov eax, dword ptr [ebp - 02dch]
L1059272F:
    mov ecx, dword ptr [ebp - 02e4h]
L10592735:
    lea edi, [eax + 4]
L10592738:
    mov esi, eax
L1059273A:
    mov dword ptr [ebp - 02b0h], esi
L10592740:
    cmp edi, ecx
L10592742:
    jle short L1059275B
L10592744:
    sub eax, ecx
L10592746:
    add eax, 4
L10592749:
    push eax
L1059274A:
    lea ecx, [ebp - 02e8h]
L10592750:
    call GrowMatrix
L10592755:
    mov eax, dword ptr [ebp - 02dch]
L1059275B:
    mov ebx, dword ptr [ebp - 02e8h]
L10592761:
    add eax, 4
L10592764:
    mov dword ptr [ebp - 02dch], eax
L1059276A:
    sub eax, esi
L1059276C:
    sub eax, 4
L1059276F:
    mov dword ptr [ebp - 02d8h], ebx
L10592775:
    test eax, eax
L10592777:
    jle short L10592793
L10592779:
    mov ecx, esi
L1059277B:
    shl eax, 6
L1059277E:
    shl ecx, 6
L10592781:
    push eax
L10592782:
    add ecx, ebx
L10592784:
    shl edi, 6
L10592787:
    push ecx
L10592788:
    add edi, ebx
L1059278A:
    push edi
L1059278B:
    call MoveBytes
L10592790:
    add esp, 0ch
L10592793:
    mov eax, esi
L10592795:
    shl eax, 6
L10592798:
    add eax, ebx
L1059279A:
    je short L105927B1
L1059279C:
    mov ecx, 010h
L105927A1:
    lea esi, [ebp - 0118h]
L105927A7:
    mov edi, eax
L105927A9:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105927AB:
    mov esi, dword ptr [ebp - 02b0h]
L105927B1:
    lea edi, [eax + 040h]
L105927B4:
    test edi, edi
L105927B6:
    je short L105927CB
L105927B8:
    mov ecx, 010h
L105927BD:
    lea esi, [ebp - 0d8h]
L105927C3:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105927C5:
    mov esi, dword ptr [ebp - 02b0h]
L105927CB:
    lea edi, [esi + 2]
L105927CE:
    shl edi, 6
L105927D1:
    add edi, ebx
L105927D3:
    je short L105927E8
L105927D5:
    mov ecx, 010h
L105927DA:
    lea esi, [ebp - 098h]
L105927E0:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L105927E2:
    mov esi, dword ptr [ebp - 02b0h]
L105927E8:
    lea edi, [esi + 3]
L105927EB:
    shl edi, 6
L105927EE:
    add edi, ebx
L105927F0:
    je near ptr L105928A4
L105927F6:
    mov ecx, 010h
L105927FB:
    lea esi, [ebp - 058h]
L105927FE:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592800:
    jmp near ptr L105928A4
L10592805:
    mov eax, dword ptr [ebp - 02c4h]
L1059280B:
    lea ecx, [eax + 1]
L1059280E:
    mov esi, eax
L10592810:
    cmp ecx, dword ptr [ebp - 02cch]
L10592816:
    jle short L10592833
L10592818:
    mov edx, eax
L1059281A:
    sub edx, dword ptr [ebp - 02cch]
L10592820:
    lea ecx, [ebp - 02d0h]
L10592826:
    inc edx
L10592827:
    push edx
L10592828:
    call GrowTime
L1059282D:
    mov eax, dword ptr [ebp - 02c4h]
L10592833:
    mov ecx, dword ptr [ebp - 02d0h]
L10592839:
    inc eax
L1059283A:
    mov dword ptr [ebp - 02c4h], eax
L10592840:
    sub eax, esi
L10592842:
    dec eax
L10592843:
    mov dword ptr [ebp - 02c0h], ecx
L10592849:
    test eax, eax
L1059284B:
    jle short L10592864
L1059284D:
    add eax, eax
L1059284F:
    mov edx, ecx
L10592851:
    add eax, eax
L10592853:
    lea ecx, [edx + esi*4]
L10592856:
    push eax
L10592857:
    push ecx
L10592858:
    add ecx, 4
L1059285B:
    push ecx
L1059285C:
    call MoveBytes
L10592861:
    add esp, 0ch
L10592864:
    mov ecx, dword ptr [ebp - 02d0h]
L1059286A:
    lea eax, [ecx + esi*4]
L1059286D:
    test eax, eax
L1059286F:
    je short L10592879
L10592871:
    mov edx, dword ptr [ebp - 02b4h]
L10592877:
    mov dword ptr [eax], edx
L10592879:
    mov eax, dword ptr [ebp - 02a0h]
L1059287F:
    cmp byte ptr [eax + 045h], 0
L10592883:
    lea eax, [ebp - 01d8h]
L10592889:
    jne short L10592891
L1059288B:
    lea eax, [ebp - 0218h]
L10592891:
    mov ecx, dword ptr [ebp - 02dch]
L10592897:
    push eax
L10592898:
    push ecx
L10592899:
    lea ecx, [ebp - 02e8h]
L1059289F:
    call InsertMatrix
L105928A4:
    cmp dword ptr [ebp - 02ech], 0
L105928AB:
    je near ptr L10592A22
L105928B1:
    cmp byte ptr [ebp + 020h], 0
L105928B5:
    jne near ptr L10592A22
L105928BB:
    mov eax, dword ptr [ebp - 02ech]
L105928C1:
    mov ecx, dword ptr [ebp - 02f0h]
L105928C7:
    mov esi, dword ptr [eax + 074h]
L105928CA:
    mov edx, dword ptr [ecx]
L105928CC:
    push eax
L105928CD:
    mov eax, dword ptr [edx + 038h]
L105928D0:
    mov dword ptr [ebp - 029ch], esi
L105928D6:
    xor edi, edi
L105928D8:
    xor ebx, ebx
L105928DA:
    call eax
L105928DC:
    cmp dword ptr [ebp - 02c4h], edi
L105928E2:
    jle near ptr L10592A3B
L105928E8:
    push esi
L105928E9:
    push edi
L105928EA:
    lea ecx, [ebp - 018h]
L105928ED:
    mov dword ptr [ebp - 018h], edi
L105928F0:
    mov dword ptr [ebp - 014h], edi
L105928F3:
    mov dword ptr [ebp - 010h], edi
L105928F6:
    mov dword ptr [ebp - 8], edi
L105928F9:
    mov dword ptr [ebp - 0ch], edi
L105928FC:
    call InsertMultiple
L10592901:
    mov dword ptr [ebp - 02b0h], edi
L10592907:
    cmp esi, edi
L10592909:
    jle near ptr L10592A03
L1059290F:
    mov esi, dword ptr [ebp - 02d0h]
L10592915:
    mov dword ptr [ebp - 02a4h], edi
L1059291B:
    jmp short L10592920
L1059291D:
    ALIGN 16
L10592920:
    mov ecx, dword ptr [ebp - 02ech]
L10592926:
    mov edx, dword ptr [ecx + 068h]
L10592929:
    mov ecx, dword ptr [edx + edi*4]
L1059292C:
    mov eax, dword ptr [esi]
L1059292E:
    mov edx, dword ptr [ebp - 02c4h]
L10592934:
    cmp ecx, eax
L10592936:
    jle short L1059294A
L10592938:
    cmp ebx, edx
L1059293A:
    jge short L1059294A
L1059293C:
    ALIGN 16
L10592940:
    cmp ecx, dword ptr [esi + ebx*4]
L10592943:
    jle short L1059294A
L10592945:
    inc ebx
L10592946:
    cmp ebx, edx
L10592948:
    jl short L10592940
L1059294A:
    test ebx, ebx
L1059294C:
    jle short L105929A9
L1059294E:
    cmp ebx, edx
L10592950:
    jge short L105929A7
L10592952:
    mov eax, dword ptr [ebp - 02d0h]
L10592958:
    mov edx, dword ptr [eax + ebx*4]
L1059295B:
    mov eax, dword ptr [eax + ebx*4 - 4]
L1059295F:
    push 1
L10592961:
    push edx
L10592962:
    push eax
L10592963:
    push ecx
L10592964:
    call Fraction
L10592969:
    fstp st(0)
L1059296B:
    mov edx, dword ptr [ebp - 02e8h]
L10592971:
    mov ecx, ebx
L10592973:
    shl ecx, 6
L10592976:
    lea esi, [edx + ecx - 040h]
L1059297A:
    mov ecx, 010h
L1059297F:
    lea edi, [ebp - 0158h]
L10592985:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L10592987:
    mov ecx, dword ptr [ebp - 018h]
L1059298A:
    add ecx, dword ptr [ebp - 02a4h]
L10592990:
    add esp, 010h
L10592993:
    lea eax, [ebp - 0158h]
L10592999:
    push eax
L1059299A:
    call MatrixAssign
L1059299F:
    mov edi, dword ptr [ebp - 02b0h]
L105929A5:
    jmp short L105929E3
L105929A7:
    test ebx, ebx
L105929A9:
    jne short L105929C6
L105929AB:
    cmp ecx, eax
L105929AD:
    jne short L105929C6
L105929AF:
    mov ecx, dword ptr [ebp - 018h]
L105929B2:
    mov eax, dword ptr [ebp - 02e8h]
L105929B8:
    add ecx, dword ptr [ebp - 02a4h]
L105929BE:
    push eax
L105929BF:
    call MatrixAssign
L105929C4:
    jmp short L105929E9
L105929C6:
    mov esi, dword ptr [ebp - 018h]
L105929C9:
    mov ecx, dword ptr [ebp - 02ech]
L105929CF:
    add esi, dword ptr [ebp - 02a4h]
L105929D5:
    push edi
L105929D6:
    call GetKey
L105929DB:
    push eax
L105929DC:
    mov ecx, esi
L105929DE:
    call MatrixAssign
L105929E3:
    mov esi, dword ptr [ebp - 02d0h]
L105929E9:
    add dword ptr [ebp - 02a4h], 040h
L105929F0:
    inc edi
L105929F1:
    mov dword ptr [ebp - 02b0h], edi
L105929F7:
    cmp edi, dword ptr [ebp - 029ch]
L105929FD:
    jl near ptr L10592920
L10592A03:
    mov ecx, dword ptr [ebp - 02f0h]
L10592A09:
    lea edx, [ebp - 018h]
L10592A0C:
    push edx
L10592A0D:
    add ecx, 098h
L10592A13:
    call SwapMatrix
L10592A18:
    lea ecx, [ebp - 018h]
L10592A1B:
    call DestroyMatrix
L10592A20:
    jmp short L10592A3B
L10592A22:
    lea eax, [ebp - 02e8h]
L10592A28:
    push eax
L10592A29:
    lea ecx, [ebp - 02d0h]
L10592A2F:
    push ecx
L10592A30:
    mov ecx, dword ptr [ebp - 02f0h]
L10592A36:
    call SetAllKeys
L10592A3B:
    lea ecx, [ebp - 02e8h]
L10592A41:
    call DestroyMatrix
L10592A46:
    lea ecx, [ebp - 02d0h]
L10592A4C:
    call DestroyTime
L10592A51:
    mov ecx, dword ptr [ebp - 4]
L10592A54:
    pop edi
L10592A55:
    pop esi
L10592A56:
    xor ecx, ebp
L10592A58:
    pop ebx
L10592A59:
    call CheckCookie
L10592A5E:
    mov esp, ebp
L10592A60:
    pop ebp
L10592A61:
    ret 01ch
_MovieObjectsMatrixSmoothDelete ENDP
END
