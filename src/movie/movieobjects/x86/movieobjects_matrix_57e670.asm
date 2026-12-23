; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
InsertMatrix TEXTEQU <?InsertBefore@?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@QAEHHABVVMatrix@@@Z>
EXTERN InsertMatrix:NEAR
GrowTime TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTime:NEAR
SetMatrix TEXTEQU <?Set@?$CDmaArrayBase@VVMatrix@@V?$CDmaDataInternal@V?$CUtlVector@VVMatrix@@V?$CUtlMemory@VVMatrix@@H@@@@@@@@QAEXHABVVMatrix@@@Z>
EXTERN SetMatrix:NEAR
MatrixAssign TEXTEQU <??4VMatrix@@QAEAAV0@ABV0@@Z>
EXTERN MatrixAssign:NEAR
MatrixTangent TEXTEQU <_MovieObjectsMatrixTangent>
EXTERN MatrixTangent:NEAR
GetMatrix TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVMatrix@@@@QBEABVVMatrix@@VDmeTime_t@@@Z>
EXTERN GetMatrix:NEAR
MatrixBezier TEXTEQU <_MovieObjectsMatrixBezier>
EXTERN MatrixBezier:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
MulTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
EXTERN MulTime:NEAR
Fraction TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN Fraction:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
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
PUBLIC _MovieObjectsMatrixRoundFilter
_MovieObjectsMatrixRoundFilter PROC
L1057E670:
    push ebp
L1057E671:
    mov ebp, esp
L1057E673:
    sub esp, 0330h
L1057E679:
    mov eax, dword ptr [SecurityCookie]
L1057E67E:
    xor eax, ebp
L1057E680:
    mov dword ptr [ebp - 4], eax
L1057E683:
    mov eax, dword ptr [ebp + 0ch]
L1057E686:
    sub eax, dword ptr [ebp + 8]
L1057E689:
    push ebx
L1057E68A:
    mov ebx, dword ptr [ebp + 014h]
L1057E68D:
    push esi
L1057E68E:
    inc eax
L1057E68F:
    push edi
L1057E690:
    mov edi, ecx
L1057E692:
    mov dword ptr [ebp - 02b0h], edi
L1057E698:
    mov dword ptr [ebp - 02f0h], eax
L1057E69E:
    cmp eax, 2
L1057E6A1:
    jle near ptr L1057F037
L1057E6A7:
    cmp dword ptr [ebx], 080000001h
L1057E6AD:
    lea esi, [ebx + 0ch]
L1057E6B0:
    sete al
L1057E6B3:
    cmp dword ptr [esi], 07fffffffh
L1057E6B9:
    mov byte ptr [ebp - 02a1h], al
L1057E6BF:
    sete cl
L1057E6C2:
    mov dword ptr [ebp - 02ach], esi
L1057E6C8:
    mov byte ptr [ebp - 02a2h], cl
L1057E6CE:
    test al, al
L1057E6D0:
    je short L1057E6DA
L1057E6D2:
    test cl, cl
L1057E6D4:
    jne near ptr L1057F037
L1057E6DA:
    mov eax, dword ptr [ebx]
L1057E6DC:
    push eax
L1057E6DD:
    mov ecx, edi
L1057E6DF:
    call GetMatrix
L1057E6E4:
    push eax
L1057E6E5:
    lea ecx, [ebp - 0118h]
L1057E6EB:
    call MatrixAssign
L1057E6F0:
    mov ecx, dword ptr [ebx + 4]
L1057E6F3:
    lea eax, [ebx + 4]
L1057E6F6:
    push ecx
L1057E6F7:
    mov ecx, edi
L1057E6F9:
    mov dword ptr [ebp - 02b8h], eax
L1057E6FF:
    call GetMatrix
L1057E704:
    push eax
L1057E705:
    lea ecx, [ebp - 0d8h]
L1057E70B:
    call MatrixAssign
L1057E710:
    mov edx, dword ptr [ebx + 8]
L1057E713:
    lea eax, [ebx + 8]
L1057E716:
    push edx
L1057E717:
    mov ecx, edi
L1057E719:
    mov dword ptr [ebp - 02a8h], eax
L1057E71F:
    call GetMatrix
L1057E724:
    push eax
L1057E725:
    lea ecx, [ebp - 098h]
L1057E72B:
    call MatrixAssign
L1057E730:
    mov eax, dword ptr [esi]
L1057E732:
    push eax
L1057E733:
    mov ecx, edi
L1057E735:
    call GetMatrix
L1057E73A:
    push eax
L1057E73B:
    lea ecx, [ebp - 058h]
L1057E73E:
    call MatrixAssign
L1057E743:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1057E749:
    mov ecx, dword ptr [ecx]
L1057E74B:
    mov edx, dword ptr [ecx]
L1057E74D:
    mov eax, dword ptr [edx + 4]
L1057E750:
    push 020h
L1057E752:
    mov dword ptr [ebp - 02cch], 8
L1057E75C:
    mov dword ptr [ebp - 02c8h], 0
L1057E766:
    call eax
L1057E768:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1057E76E:
    mov ecx, dword ptr [ecx]
L1057E770:
    mov edx, dword ptr [ecx]
L1057E772:
    mov esi, eax
L1057E774:
    xor eax, eax
L1057E776:
    mov dword ptr [ebp - 02c4h], eax
L1057E77C:
    mov dword ptr [ebp - 02e4h], eax
L1057E782:
    mov eax, dword ptr [edx + 4]
L1057E785:
    push 0200h
L1057E78A:
    mov dword ptr [ebp - 02d0h], esi
L1057E790:
    mov dword ptr [ebp - 02c0h], esi
L1057E796:
    mov dword ptr [ebp - 02e8h], 8
L1057E7A0:
    call eax
L1057E7A2:
    mov ecx, dword ptr [ebp + 010h]
L1057E7A5:
    movss xmm0, dword ptr [__real@40400000]
L1057E7AD:
    push ecx
L1057E7AE:
    lea edx, [ebp - 029ch]
L1057E7B4:
    mov dword ptr [ebp - 02d8h], ecx
L1057E7BA:
    movss dword ptr [esp], xmm0
L1057E7BF:
    push edx
L1057E7C0:
    lea ecx, [ebp - 02d8h]
L1057E7C6:
    mov dword ptr [ebp - 02ech], eax
L1057E7CC:
    mov dword ptr [ebp - 02e0h], 0
L1057E7D6:
    mov dword ptr [ebp - 02dch], eax
L1057E7DC:
    call MulTime
L1057E7E1:
    mov eax, dword ptr [ebx]
L1057E7E3:
    mov ecx, dword ptr [ebp - 02b8h]
L1057E7E9:
    cmp dword ptr [ecx], eax
L1057E7EB:
    jle near ptr L1057EAE9
L1057E7F1:
    mov edx, dword ptr [ebp + 010h]
L1057E7F4:
    lea ecx, [eax + 1]
L1057E7F7:
    lea eax, [edx + eax - 1]
L1057E7FB:
    lea edx, [ecx + 1]
L1057E7FE:
    mov dword ptr [ebp - 02bch], ecx
L1057E804:
    mov dword ptr [ebp - 02a0h], eax
L1057E80A:
    cmp eax, edx
L1057E80C:
    jg short L1057E814
L1057E80E:
    mov dword ptr [ebp - 02a0h], edx
L1057E814:
    lea eax, [ebp - 02a0h]
L1057E81A:
    mov eax, dword ptr [eax]
L1057E81C:
    push ecx
L1057E81D:
    mov ecx, edi
L1057E81F:
    mov dword ptr [ebp - 02b4h], eax
L1057E825:
    call GetMatrix
L1057E82A:
    mov esi, eax
L1057E82C:
    mov ecx, 010h
L1057E831:
    lea edi, [ebp - 0330h]
L1057E837:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E839:
    mov ecx, dword ptr [ebp - 02b4h]
L1057E83F:
    push ecx
L1057E840:
    mov ecx, dword ptr [ebp - 02b0h]
L1057E846:
    call GetMatrix
L1057E84B:
    mov edx, dword ptr [ebp - 02b8h]
L1057E851:
    movd xmm1, dword ptr [edx]
L1057E855:
    mov ecx, 010h
L1057E85A:
    mov esi, eax
L1057E85C:
    lea edi, [ebp - 0298h]
L1057E862:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E864:
    mov ecx, dword ptr [ebx]
L1057E866:
    xorps xmm0, xmm0
L1057E869:
    cvtsi2sd xmm0, ecx
L1057E86D:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L1057E875:
    add ecx, dword ptr [ebp - 02d8h]
L1057E87B:
    cvtdq2pd xmm1, xmm1
L1057E87F:
    mulsd xmm1, qword ptr [__real@3fd5555560000000]
L1057E887:
    addsd xmm0, xmm1
L1057E88B:
    cvttsd2si edx, xmm0
L1057E88F:
    mov dword ptr [ebp - 02d4h], edx
L1057E895:
    cmp edx, ecx
L1057E897:
    jge short L1057E8A1
L1057E899:
    lea ecx, [ebp - 02d4h]
L1057E89F:
    jmp short L1057E8AD
L1057E8A1:
    mov dword ptr [ebp - 02a0h], ecx
L1057E8A7:
    lea ecx, [ebp - 02a0h]
L1057E8AD:
    mov ecx, dword ptr [ecx]
L1057E8AF:
    mov edx, dword ptr [ebp - 02bch]
L1057E8B5:
    push ecx
L1057E8B6:
    mov dword ptr [ebp - 02a0h], ecx
L1057E8BC:
    mov ecx, dword ptr [ebp - 02b4h]
L1057E8C2:
    push ecx
L1057E8C3:
    mov ecx, dword ptr [ebx]
L1057E8C5:
    push edx
L1057E8C6:
    push ecx
L1057E8C7:
    sub esp, 040h
L1057E8CA:
    mov edi, esp
L1057E8CC:
    mov esi, eax
L1057E8CE:
    sub esp, 040h
L1057E8D1:
    mov ecx, 010h
L1057E8D6:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E8D8:
    mov edi, esp
L1057E8DA:
    mov ecx, 010h
L1057E8DF:
    lea esi, [ebp - 0330h]
L1057E8E5:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E8E7:
    sub esp, 040h
L1057E8EA:
    lea edx, [ebp - 0258h]
L1057E8F0:
    mov edi, esp
L1057E8F2:
    mov ecx, 010h
L1057E8F7:
    lea esi, [ebp - 0118h]
L1057E8FD:
    push edx
L1057E8FE:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E900:
    call MatrixTangent
L1057E905:
    mov eax, dword ptr [ebp - 02a0h]
L1057E90B:
    mov ecx, dword ptr [ebp - 02d4h]
L1057E911:
    add esp, 0d4h
L1057E917:
    cmp eax, ecx
L1057E919:
    jge near ptr L1057E9B4
L1057E91F:
    add eax, dword ptr [ebp + 010h]
L1057E922:
    cmp ecx, eax
L1057E924:
    jge short L1057E92E
L1057E926:
    lea eax, [ebp - 02d4h]
L1057E92C:
    jmp short L1057E93A
L1057E92E:
    mov dword ptr [ebp - 029ch], eax
L1057E934:
    lea eax, [ebp - 029ch]
L1057E93A:
    mov eax, dword ptr [eax]
L1057E93C:
    mov ecx, dword ptr [ebp - 02bch]
L1057E942:
    mov edx, dword ptr [ebx]
L1057E944:
    push eax
L1057E945:
    mov dword ptr [ebp - 029ch], eax
L1057E94B:
    mov eax, dword ptr [ebp - 02b4h]
L1057E951:
    push eax
L1057E952:
    push ecx
L1057E953:
    push edx
L1057E954:
    sub esp, 040h
L1057E957:
    mov edi, esp
L1057E959:
    sub esp, 040h
L1057E95C:
    mov ecx, 010h
L1057E961:
    lea esi, [ebp - 0298h]
L1057E967:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E969:
    mov edi, esp
L1057E96B:
    mov ecx, 010h
L1057E970:
    lea esi, [ebp - 0330h]
L1057E976:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E978:
    sub esp, 040h
L1057E97B:
    lea eax, [ebp - 0298h]
L1057E981:
    mov edi, esp
L1057E983:
    mov ecx, 010h
L1057E988:
    lea esi, [ebp - 0118h]
L1057E98E:
    push eax
L1057E98F:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057E991:
    call MatrixTangent
L1057E996:
    mov ecx, dword ptr [ebp - 029ch]
L1057E99C:
    add esp, 0d4h
L1057E9A2:
    push ecx
L1057E9A3:
    mov ecx, dword ptr [ebp - 02b0h]
L1057E9A9:
    call GetMatrix
L1057E9AE:
    mov eax, dword ptr [ebp - 02a0h]
L1057E9B4:
    mov ecx, dword ptr [ebx]
L1057E9B6:
    mov bl, byte ptr [ebp - 02a2h]
L1057E9BC:
    mov dword ptr [ebp - 014h], ecx
L1057E9BF:
    mov dword ptr [ebp - 010h], eax
L1057E9C2:
    test bl, bl
L1057E9C4:
    je short L1057EA01
L1057E9C6:
    mov eax, dword ptr [ebp - 02b8h]
L1057E9CC:
    movd xmm1, dword ptr [eax]
L1057E9D0:
    xorps xmm0, xmm0
L1057E9D3:
    cvtsi2sd xmm0, ecx
L1057E9D7:
    mulsd xmm0, qword ptr [__real@3fd5555540000000]
L1057E9DF:
    cvtdq2pd xmm1, xmm1
L1057E9E3:
    mulsd xmm1, qword ptr [__real@3fe5555560000000]
L1057E9EB:
    addsd xmm0, xmm1
L1057E9EF:
    cvttsd2si edx, xmm0
L1057E9F3:
    mov dword ptr [ebp - 029ch], edx
L1057E9F9:
    lea ecx, [ebp - 029ch]
L1057E9FF:
    jmp short L1057EA09
L1057EA01:
    mov ecx, dword ptr [ebp - 02b8h]
L1057EA07:
    mov eax, ecx
L1057EA09:
    mov ecx, dword ptr [ecx]
L1057EA0B:
    mov dword ptr [ebp - 0ch], ecx
L1057EA0E:
    test bl, bl
L1057EA10:
    jne short L1057EA44
L1057EA12:
    mov edx, dword ptr [ebp - 02a8h]
L1057EA18:
    movd xmm1, dword ptr [eax]
L1057EA1C:
    movd xmm0, dword ptr [edx]
L1057EA20:
    cvtdq2pd xmm0, xmm0
L1057EA24:
    cvtdq2pd xmm1, xmm1
L1057EA28:
    addsd xmm0, xmm1
L1057EA2C:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L1057EA34:
    cvttsd2si eax, xmm0
L1057EA38:
    mov dword ptr [ebp - 029ch], eax
L1057EA3E:
    lea eax, [ebp - 029ch]
L1057EA44:
    mov ecx, dword ptr [eax]
L1057EA46:
    lea edx, [ebp - 0118h]
L1057EA4C:
    mov dword ptr [ebp - 8], ecx
L1057EA4F:
    push edx
L1057EA50:
    lea ecx, [ebp - 0218h]
L1057EA56:
    call MatrixAssign
L1057EA5B:
    lea eax, [ebp - 0258h]
L1057EA61:
    push eax
L1057EA62:
    lea ecx, [ebp - 01d8h]
L1057EA68:
    call MatrixAssign
L1057EA6D:
    lea ecx, [ebp - 0d8h]
L1057EA73:
    push ecx
L1057EA74:
    lea ecx, [ebp - 0198h]
L1057EA7A:
    call MatrixAssign
L1057EA7F:
    test bl, bl
L1057EA81:
    je short L1057EA8B
L1057EA83:
    lea eax, [ebp - 0d8h]
L1057EA89:
    jmp short L1057EAA4
L1057EA8B:
    mov ecx, 010h
L1057EA90:
    lea esi, [ebp - 0d8h]
L1057EA96:
    lea edi, [ebp - 0298h]
L1057EA9C:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EA9E:
    lea eax, [ebp - 0298h]
L1057EAA4:
    push eax
L1057EAA5:
    lea ecx, [ebp - 0158h]
L1057EAAB:
    call MatrixAssign
L1057EAB0:
    lea edx, [ebp - 02ech]
L1057EAB6:
    push edx
L1057EAB7:
    lea eax, [ebp - 02d0h]
L1057EABD:
    push eax
L1057EABE:
    mov eax, dword ptr [ebp + 010h]
L1057EAC1:
    lea ecx, [ebp - 0218h]
L1057EAC7:
    push ecx
L1057EAC8:
    lea edx, [ebp - 014h]
L1057EACB:
    push edx
L1057EACC:
    push eax
L1057EACD:
    call MatrixBezier
L1057EAD2:
    mov esi, dword ptr [ebp - 02d0h]
L1057EAD8:
    mov edi, dword ptr [ebp - 02b0h]
L1057EADE:
    mov ebx, dword ptr [ebp - 02c4h]
L1057EAE4:
    add esp, 014h
L1057EAE7:
    jmp short L1057EB23
L1057EAE9:
    mov ebx, 1
L1057EAEE:
    mov dword ptr [ebp - 02c4h], ebx
L1057EAF4:
    mov dword ptr [ebp - 02c0h], esi
L1057EAFA:
    test esi, esi
L1057EAFC:
    je short L1057EB00
L1057EAFE:
    mov dword ptr [esi], eax
L1057EB00:
    cmp byte ptr [ebp - 02a1h], 0
L1057EB07:
    lea eax, [ebp - 098h]
L1057EB0D:
    jne short L1057EB15
L1057EB0F:
    lea eax, [ebp - 0118h]
L1057EB15:
    push eax
L1057EB16:
    push 0
L1057EB18:
    lea ecx, [ebp - 02ech]
L1057EB1E:
    call InsertMatrix
L1057EB23:
    mov ecx, dword ptr [ebp - 02ach]
L1057EB29:
    mov eax, dword ptr [ecx]
L1057EB2B:
    mov edx, dword ptr [ebp - 02a8h]
L1057EB31:
    cmp eax, dword ptr [edx]
L1057EB33:
    jle near ptr L1057EE27
L1057EB39:
    lea ecx, [eax - 1]
L1057EB3C:
    sub eax, dword ptr [ebp + 010h]
L1057EB3F:
    lea edx, [ecx - 1]
L1057EB42:
    inc eax
L1057EB43:
    mov dword ptr [ebp - 02a0h], ecx
L1057EB49:
    mov dword ptr [ebp - 029ch], eax
L1057EB4F:
    cmp eax, edx
L1057EB51:
    jl short L1057EB59
L1057EB53:
    mov dword ptr [ebp - 029ch], edx
L1057EB59:
    lea eax, [ebp - 029ch]
L1057EB5F:
    mov ebx, dword ptr [eax]
L1057EB61:
    push ecx
L1057EB62:
    mov ecx, edi
L1057EB64:
    call GetMatrix
L1057EB69:
    mov esi, eax
L1057EB6B:
    mov ecx, 010h
L1057EB70:
    lea edi, [ebp - 0330h]
L1057EB76:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EB78:
    mov ecx, dword ptr [ebp - 02b0h]
L1057EB7E:
    push ebx
L1057EB7F:
    call GetMatrix
L1057EB84:
    mov edx, dword ptr [ebp - 02a8h]
L1057EB8A:
    movd xmm0, dword ptr [edx]
L1057EB8E:
    mov ecx, 010h
L1057EB93:
    mov esi, eax
L1057EB95:
    lea edi, [ebp - 0258h]
L1057EB9B:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EB9D:
    mov esi, dword ptr [ebp - 02ach]
L1057EBA3:
    mov ecx, dword ptr [esi]
L1057EBA5:
    xorps xmm1, xmm1
L1057EBA8:
    cvtdq2pd xmm0, xmm0
L1057EBAC:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L1057EBB4:
    cvtsi2sd xmm1, ecx
L1057EBB8:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L1057EBC0:
    sub ecx, dword ptr [ebp - 02d8h]
L1057EBC6:
    addsd xmm0, xmm1
L1057EBCA:
    cvttsd2si edx, xmm0
L1057EBCE:
    mov dword ptr [ebp - 02b4h], edx
L1057EBD4:
    cmp edx, ecx
L1057EBD6:
    jle short L1057EBE0
L1057EBD8:
    lea ecx, [ebp - 02b4h]
L1057EBDE:
    jmp short L1057EBEC
L1057EBE0:
    mov dword ptr [ebp - 029ch], ecx
L1057EBE6:
    lea ecx, [ebp - 029ch]
L1057EBEC:
    mov ecx, dword ptr [ecx]
L1057EBEE:
    mov edx, dword ptr [esi]
L1057EBF0:
    push ecx
L1057EBF1:
    mov dword ptr [ebp - 02bch], ecx
L1057EBF7:
    mov ecx, dword ptr [ebp - 02a0h]
L1057EBFD:
    push ebx
L1057EBFE:
    push ecx
L1057EBFF:
    push edx
L1057EC00:
    sub esp, 040h
L1057EC03:
    mov edi, esp
L1057EC05:
    mov esi, eax
L1057EC07:
    sub esp, 040h
L1057EC0A:
    mov ecx, 010h
L1057EC0F:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EC11:
    mov edi, esp
L1057EC13:
    mov ecx, 010h
L1057EC18:
    lea esi, [ebp - 0330h]
L1057EC1E:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EC20:
    sub esp, 040h
L1057EC23:
    lea eax, [ebp - 0298h]
L1057EC29:
    mov edi, esp
L1057EC2B:
    mov ecx, 010h
L1057EC30:
    lea esi, [ebp - 058h]
L1057EC33:
    push eax
L1057EC34:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EC36:
    call MatrixTangent
L1057EC3B:
    mov esi, dword ptr [ebp - 02bch]
L1057EC41:
    mov ecx, dword ptr [ebp - 02b4h]
L1057EC47:
    add esp, 0d4h
L1057EC4D:
    cmp esi, ecx
L1057EC4F:
    jle near ptr L1057ECEB
L1057EC55:
    mov eax, esi
L1057EC57:
    sub eax, dword ptr [ebp + 010h]
L1057EC5A:
    cmp ecx, eax
L1057EC5C:
    jle short L1057EC66
L1057EC5E:
    lea eax, [ebp - 02b4h]
L1057EC64:
    jmp short L1057EC72
L1057EC66:
    mov dword ptr [ebp - 029ch], eax
L1057EC6C:
    lea eax, [ebp - 029ch]
L1057EC72:
    mov eax, dword ptr [eax]
L1057EC74:
    mov ecx, dword ptr [ebp - 02a0h]
L1057EC7A:
    push eax
L1057EC7B:
    push ebx
L1057EC7C:
    mov ebx, dword ptr [ebp - 02ach]
L1057EC82:
    mov edx, dword ptr [ebx]
L1057EC84:
    push ecx
L1057EC85:
    push edx
L1057EC86:
    sub esp, 040h
L1057EC89:
    mov edi, esp
L1057EC8B:
    sub esp, 040h
L1057EC8E:
    mov ecx, 010h
L1057EC93:
    lea esi, [ebp - 0258h]
L1057EC99:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EC9B:
    mov edi, esp
L1057EC9D:
    mov dword ptr [ebp - 029ch], eax
L1057ECA3:
    mov ecx, 010h
L1057ECA8:
    lea esi, [ebp - 0330h]
L1057ECAE:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057ECB0:
    sub esp, 040h
L1057ECB3:
    lea eax, [ebp - 0258h]
L1057ECB9:
    mov edi, esp
L1057ECBB:
    mov ecx, 010h
L1057ECC0:
    lea esi, [ebp - 058h]
L1057ECC3:
    push eax
L1057ECC4:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057ECC6:
    call MatrixTangent
L1057ECCB:
    mov ecx, dword ptr [ebp - 029ch]
L1057ECD1:
    add esp, 0d4h
L1057ECD7:
    push ecx
L1057ECD8:
    mov ecx, dword ptr [ebp - 02b0h]
L1057ECDE:
    call GetMatrix
L1057ECE3:
    mov esi, dword ptr [ebp - 02bch]
L1057ECE9:
    jmp short L1057ECF1
L1057ECEB:
    mov ebx, dword ptr [ebp - 02ach]
L1057ECF1:
    mov al, byte ptr [ebp - 02a1h]
L1057ECF7:
    test al, al
L1057ECF9:
    je short L1057ED05
L1057ECFB:
    mov ecx, dword ptr [ebp - 02a8h]
L1057ED01:
    mov edx, ecx
L1057ED03:
    jmp short L1057ED43
L1057ED05:
    mov edx, dword ptr [ebp - 02a8h]
L1057ED0B:
    mov ecx, dword ptr [ebp - 02b8h]
L1057ED11:
    movd xmm0, dword ptr [edx]
L1057ED15:
    movd xmm1, dword ptr [ecx]
L1057ED19:
    mov ecx, dword ptr [ebp - 02a8h]
L1057ED1F:
    cvtdq2pd xmm0, xmm0
L1057ED23:
    cvtdq2pd xmm1, xmm1
L1057ED27:
    addsd xmm0, xmm1
L1057ED2B:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L1057ED33:
    cvttsd2si edx, xmm0
L1057ED37:
    mov dword ptr [ebp - 029ch], edx
L1057ED3D:
    lea edx, [ebp - 029ch]
L1057ED43:
    mov edx, dword ptr [edx]
L1057ED45:
    mov dword ptr [ebp - 014h], edx
L1057ED48:
    test al, al
L1057ED4A:
    je short L1057ED80
L1057ED4C:
    movd xmm0, dword ptr [ecx]
L1057ED50:
    movd xmm1, dword ptr [ebx]
L1057ED54:
    cvtdq2pd xmm0, xmm0
L1057ED58:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L1057ED60:
    cvtdq2pd xmm1, xmm1
L1057ED64:
    mulsd xmm1, qword ptr [__real@3fd5555560000000]
L1057ED6C:
    addsd xmm0, xmm1
L1057ED70:
    cvttsd2si ecx, xmm0
L1057ED74:
    mov dword ptr [ebp - 029ch], ecx
L1057ED7A:
    lea ecx, [ebp - 029ch]
L1057ED80:
    mov edx, dword ptr [ecx]
L1057ED82:
    mov ecx, dword ptr [ebx]
L1057ED84:
    mov dword ptr [ebp - 010h], edx
L1057ED87:
    mov dword ptr [ebp - 0ch], esi
L1057ED8A:
    mov dword ptr [ebp - 8], ecx
L1057ED8D:
    test al, al
L1057ED8F:
    je short L1057ED99
L1057ED91:
    lea eax, [ebp - 098h]
L1057ED97:
    jmp short L1057EDB2
L1057ED99:
    mov ecx, 010h
L1057ED9E:
    lea esi, [ebp - 0d8h]
L1057EDA4:
    lea edi, [ebp - 0258h]
L1057EDAA:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EDAC:
    lea eax, [ebp - 0258h]
L1057EDB2:
    push eax
L1057EDB3:
    lea ecx, [ebp - 0218h]
L1057EDB9:
    call MatrixAssign
L1057EDBE:
    lea edx, [ebp - 098h]
L1057EDC4:
    push edx
L1057EDC5:
    lea ecx, [ebp - 01d8h]
L1057EDCB:
    call MatrixAssign
L1057EDD0:
    lea eax, [ebp - 0298h]
L1057EDD6:
    push eax
L1057EDD7:
    lea ecx, [ebp - 0198h]
L1057EDDD:
    call MatrixAssign
L1057EDE2:
    lea ecx, [ebp - 058h]
L1057EDE5:
    push ecx
L1057EDE6:
    lea ecx, [ebp - 0158h]
L1057EDEC:
    call MatrixAssign
L1057EDF1:
    lea edx, [ebp - 02ech]
L1057EDF7:
    push edx
L1057EDF8:
    lea eax, [ebp - 02d0h]
L1057EDFE:
    push eax
L1057EDFF:
    mov eax, dword ptr [ebp + 010h]
L1057EE02:
    lea ecx, [ebp - 0218h]
L1057EE08:
    push ecx
L1057EE09:
    lea edx, [ebp - 014h]
L1057EE0C:
    push edx
L1057EE0D:
    push eax
L1057EE0E:
    call MatrixBezier
L1057EE13:
    mov esi, dword ptr [ebp - 02d0h]
L1057EE19:
    mov edi, dword ptr [ebp - 02b0h]
L1057EE1F:
    add esp, 014h
L1057EE22:
    jmp near ptr L1057EEBE
L1057EE27:
    mov eax, dword ptr [ebp - 02cch]
L1057EE2D:
    lea edx, [ebx + 1]
L1057EE30:
    mov ecx, ebx
L1057EE32:
    mov dword ptr [ebp - 02a0h], ecx
L1057EE38:
    cmp edx, eax
L1057EE3A:
    jle short L1057EE5D
L1057EE3C:
    sub ebx, eax
L1057EE3E:
    inc ebx
L1057EE3F:
    push ebx
L1057EE40:
    lea ecx, [ebp - 02d0h]
L1057EE46:
    call GrowTime
L1057EE4B:
    mov ebx, dword ptr [ebp - 02c4h]
L1057EE51:
    mov esi, dword ptr [ebp - 02d0h]
L1057EE57:
    mov ecx, dword ptr [ebp - 02a0h]
L1057EE5D:
    inc ebx
L1057EE5E:
    mov eax, ebx
L1057EE60:
    sub eax, ecx
L1057EE62:
    dec eax
L1057EE63:
    mov dword ptr [ebp - 02c4h], ebx
L1057EE69:
    test eax, eax
L1057EE6B:
    jle short L1057EE88
L1057EE6D:
    add eax, eax
L1057EE6F:
    add eax, eax
L1057EE71:
    lea ecx, [esi + ecx*4]
L1057EE74:
    push eax
L1057EE75:
    push ecx
L1057EE76:
    add ecx, 4
L1057EE79:
    push ecx
L1057EE7A:
    call MoveBytes
L1057EE7F:
    mov ecx, dword ptr [ebp - 02a0h]
L1057EE85:
    add esp, 0ch
L1057EE88:
    lea ecx, [esi + ecx*4]
L1057EE8B:
    test ecx, ecx
L1057EE8D:
    je short L1057EE99
L1057EE8F:
    mov edx, dword ptr [ebp - 02ach]
L1057EE95:
    mov eax, dword ptr [edx]
L1057EE97:
    mov dword ptr [ecx], eax
L1057EE99:
    cmp byte ptr [ebp - 02a2h], 0
L1057EEA0:
    lea eax, [ebp - 0d8h]
L1057EEA6:
    jne short L1057EEAB
L1057EEA8:
    lea eax, [ebp - 058h]
L1057EEAB:
    mov ecx, dword ptr [ebp - 02e0h]
L1057EEB1:
    push eax
L1057EEB2:
    push ecx
L1057EEB3:
    lea ecx, [ebp - 02ech]
L1057EEB9:
    call InsertMatrix
L1057EEBE:
    mov eax, dword ptr [ebp - 02f0h]
L1057EEC4:
    xor ebx, ebx
L1057EEC6:
    mov dword ptr [ebp - 018h], ebx
L1057EEC9:
    test eax, eax
L1057EECB:
    je short L1057EEE3
L1057EECD:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L1057EED3:
    mov ecx, dword ptr [edx]
L1057EED5:
    mov edx, dword ptr [ecx]
L1057EED7:
    shl eax, 6
L1057EEDA:
    push eax
L1057EEDB:
    mov eax, dword ptr [edx + 4]
L1057EEDE:
    call eax
L1057EEE0:
    mov dword ptr [ebp - 018h], eax
L1057EEE3:
    mov eax, dword ptr [ebp + 8]
L1057EEE6:
    mov edx, eax
L1057EEE8:
    mov dword ptr [ebp - 02ach], edx
L1057EEEE:
    cmp eax, dword ptr [ebp + 0ch]
L1057EEF1:
    jg near ptr L1057EFE0
L1057EEF7:
    shl eax, 6
L1057EEFA:
    mov dword ptr [ebp - 02a8h], eax
L1057EF00:
    mov ecx, dword ptr [edi + 068h]
L1057EF03:
    mov eax, dword ptr [ecx + edx*4]
L1057EF06:
    mov ecx, dword ptr [ebp - 02c4h]
L1057EF0C:
    cmp eax, dword ptr [esi]
L1057EF0E:
    jle short L1057EF1E
L1057EF10:
    cmp ebx, ecx
L1057EF12:
    jge short L1057EF1E
L1057EF14:
    cmp eax, dword ptr [esi + ebx*4]
L1057EF17:
    jle short L1057EF1E
L1057EF19:
    inc ebx
L1057EF1A:
    cmp ebx, ecx
L1057EF1C:
    jl short L1057EF14
L1057EF1E:
    test ebx, ebx
L1057EF20:
    jle short L1057EF6F
L1057EF22:
    cmp ebx, ecx
L1057EF24:
    jge short L1057EF6D
L1057EF26:
    mov edx, dword ptr [esi + ebx*4]
L1057EF29:
    mov ecx, dword ptr [esi + ebx*4 - 4]
L1057EF2D:
    push 1
L1057EF2F:
    push edx
L1057EF30:
    push ecx
L1057EF31:
    push eax
L1057EF32:
    call Fraction
L1057EF37:
    fstp st(0)
L1057EF39:
    mov esi, dword ptr [edi + 098h]
L1057EF3F:
    lea eax, [edi + 098h]
L1057EF45:
    add esp, 010h
L1057EF48:
    add esi, dword ptr [ebp - 02a8h]
L1057EF4E:
    mov ecx, 010h
L1057EF53:
    lea edi, [ebp - 0258h]
L1057EF59:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EF5B:
    mov ecx, dword ptr [ebp - 02ach]
L1057EF61:
    lea edx, [ebp - 0258h]
L1057EF67:
    push edx
L1057EF68:
    push ecx
L1057EF69:
    mov ecx, eax
L1057EF6B:
    jmp short L1057EFB2
L1057EF6D:
    test ebx, ebx
L1057EF6F:
    jne short L1057EFC9
L1057EF71:
    cmp eax, dword ptr [esi]
L1057EF73:
    jne short L1057EFC9
L1057EF75:
    cmp dword ptr [ebp + 01ch], 0
L1057EF79:
    jne short L1057EF89
L1057EF7B:
    mov edi, dword ptr [edi + 098h]
L1057EF81:
    add edi, dword ptr [ebp - 02a8h]
L1057EF87:
    jmp short L1057EF8F
L1057EF89:
    mov edi, dword ptr [ebp - 02ech]
L1057EF8F:
    mov esi, edi
L1057EF91:
    mov ecx, 010h
L1057EF96:
    lea edi, [ebp - 0258h]
L1057EF9C:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L1057EF9E:
    mov ecx, dword ptr [ebp - 02b0h]
L1057EFA4:
    lea eax, [ebp - 0258h]
L1057EFAA:
    push eax
L1057EFAB:
    push edx
L1057EFAC:
    add ecx, 098h
L1057EFB2:
    call SetMatrix
L1057EFB7:
    mov edx, dword ptr [ebp - 02ach]
L1057EFBD:
    mov edi, dword ptr [ebp - 02b0h]
L1057EFC3:
    mov esi, dword ptr [ebp - 02d0h]
L1057EFC9:
    add dword ptr [ebp - 02a8h], 040h
L1057EFD0:
    inc edx
L1057EFD1:
    mov dword ptr [ebp - 02ach], edx
L1057EFD7:
    cmp edx, dword ptr [ebp + 0ch]
L1057EFDA:
    jle near ptr L1057EF00
L1057EFE0:
    mov eax, dword ptr [ebp - 018h]
L1057EFE3:
    test eax, eax
L1057EFE5:
    je short L1057EFF7
L1057EFE7:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1057EFED:
    mov ecx, dword ptr [ecx]
L1057EFEF:
    mov edx, dword ptr [ecx]
L1057EFF1:
    push eax
L1057EFF2:
    mov eax, dword ptr [edx + 014h]
L1057EFF5:
    call eax
L1057EFF7:
    cmp dword ptr [ebp - 02e4h], 0
L1057EFFE:
    jl short L1057F01A
L1057F000:
    mov eax, dword ptr [ebp - 02ech]
L1057F006:
    test eax, eax
L1057F008:
    je short L1057F01A
L1057F00A:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1057F010:
    mov ecx, dword ptr [ecx]
L1057F012:
    mov edx, dword ptr [ecx]
L1057F014:
    push eax
L1057F015:
    mov eax, dword ptr [edx + 014h]
L1057F018:
    call eax
L1057F01A:
    cmp dword ptr [ebp - 02c8h], 0
L1057F021:
    jl short L1057F037
L1057F023:
    test esi, esi
L1057F025:
    je short L1057F037
L1057F027:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1057F02D:
    mov ecx, dword ptr [ecx]
L1057F02F:
    mov edx, dword ptr [ecx]
L1057F031:
    mov eax, dword ptr [edx + 014h]
L1057F034:
    push esi
L1057F035:
    call eax
L1057F037:
    mov ecx, dword ptr [ebp - 4]
L1057F03A:
    pop edi
L1057F03B:
    pop esi
L1057F03C:
    xor ecx, ebp
L1057F03E:
    pop ebx
L1057F03F:
    call CheckCookie
L1057F044:
    mov esp, ebp
L1057F046:
    pop ebp
L1057F047:
    ret 018h
_MovieObjectsMatrixRoundFilter ENDP
END
