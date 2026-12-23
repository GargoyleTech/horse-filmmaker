.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN AngleQuaternion:NEAR
EXTERN QuaternionMatrix:NEAR
EXTERN MatrixVectors:NEAR
EXTERN GetTransform:NEAR
EXTERN MatrixQuaternion:NEAR
EXTERN QuaternionMult:NEAR
EXTERN SetOrientation:NEAR
EXTERN CheckCookie:NEAR
.code
PUBLIC ParticleSetCPOrientation
ParticleSetCPOrientation PROC
loc_10650930:
    push ebp
loc_10650931:
    mov ebp, esp
loc_10650933:
    sub esp, 0b8h
loc_10650939:
    mov eax, dword ptr [SecurityCookie]
loc_1065093e:
    xor eax, ebp
loc_10650940:
    mov dword ptr [ebp - 4], eax
loc_10650943:
    push ebx
loc_10650944:
    mov ebx, dword ptr [ebp + 010h]
loc_10650947:
    push esi
loc_10650948:
    mov esi, ecx
loc_1065094a:
    cmp byte ptr [esi + 06ch], 0
loc_1065094e:
    push edi
loc_1065094f:
    mov edi, dword ptr [ebp + 8]
loc_10650952:
    je loc_106509a3
loc_10650954:
    lea eax, [ebp - 098h]
loc_1065095a:
    push eax
loc_1065095b:
    push ebx
loc_1065095c:
    call AngleQuaternion
loc_10650961:
    mov esi, dword ptr [esi + 070h]
loc_10650964:
    lea ecx, [ebp - 034h]
loc_10650967:
    push ecx
loc_10650968:
    lea edx, [ebp - 098h]
loc_1065096e:
    push edx
loc_1065096f:
    call QuaternionMatrix
loc_10650974:
    lea eax, [ebp - 07ch]
loc_10650977:
    push eax
loc_10650978:
    lea ecx, [ebp - 088h]
loc_1065097e:
    push ecx
loc_1065097f:
    lea edx, [ebp - 070h]
loc_10650982:
    push edx
loc_10650983:
    lea eax, [ebp - 034h]
loc_10650986:
    push eax
loc_10650987:
    call MatrixVectors
loc_1065098c:
    add esp, 020h
loc_1065098f:
    lea ecx, [ebp - 07ch]
loc_10650992:
    push ecx
loc_10650993:
    lea edx, [ebp - 088h]
loc_10650999:
    push edx
loc_1065099a:
    lea eax, [ebp - 070h]
loc_1065099d:
    push eax
loc_1065099e:
    jmp loc_10650a30
loc_106509a3:
    cmp byte ptr [esi + 06dh], 0
loc_106509a7:
    je loc_10650a38
loc_106509ad:
    mov edx, dword ptr [esi + 074h]
loc_106509b0:
    lea ecx, [ebp - 034h]
loc_106509b3:
    push ecx
loc_106509b4:
    push edx
loc_106509b5:
    mov ecx, edi
loc_106509b7:
    call GetTransform
loc_106509bc:
    lea eax, [ebp - 0a8h]
loc_106509c2:
    push eax
loc_106509c3:
    lea ecx, [ebp - 034h]
loc_106509c6:
    push ecx
loc_106509c7:
    call MatrixQuaternion
loc_106509cc:
    lea edx, [ebp - 098h]
loc_106509d2:
    push edx
loc_106509d3:
    push ebx
loc_106509d4:
    call AngleQuaternion
loc_106509d9:
    lea eax, [ebp - 0b8h]
loc_106509df:
    push eax
loc_106509e0:
    lea ecx, [ebp - 098h]
loc_106509e6:
    push ecx
loc_106509e7:
    lea edx, [ebp - 0a8h]
loc_106509ed:
    push edx
loc_106509ee:
    call QuaternionMult
loc_106509f3:
    mov esi, dword ptr [esi + 070h]
loc_106509f6:
    lea eax, [ebp - 064h]
loc_106509f9:
    push eax
loc_106509fa:
    lea ecx, [ebp - 0b8h]
loc_10650a00:
    push ecx
loc_10650a01:
    call QuaternionMatrix
loc_10650a06:
    lea edx, [ebp - 070h]
loc_10650a09:
    push edx
loc_10650a0a:
    lea eax, [ebp - 088h]
loc_10650a10:
    push eax
loc_10650a11:
    lea ecx, [ebp - 07ch]
loc_10650a14:
    push ecx
loc_10650a15:
    lea edx, [ebp - 064h]
loc_10650a18:
    push edx
loc_10650a19:
    call MatrixVectors
loc_10650a1e:
    add esp, 034h
loc_10650a21:
    lea eax, [ebp - 070h]
loc_10650a24:
    push eax
loc_10650a25:
    lea ecx, [ebp - 088h]
loc_10650a2b:
    push ecx
loc_10650a2c:
    lea edx, [ebp - 07ch]
loc_10650a2f:
    push edx
loc_10650a30:
    push esi
loc_10650a31:
    mov ecx, edi
loc_10650a33:
    call SetOrientation
loc_10650a38:
    mov ecx, dword ptr [ebp - 4]
loc_10650a3b:
    pop edi
loc_10650a3c:
    pop esi
loc_10650a3d:
    xor ecx, ebp
loc_10650a3f:
    pop ebx
loc_10650a40:
    call CheckCookie
loc_10650a45:
    mov esp, ebp
loc_10650a47:
    pop ebp
loc_10650a48:
    ret 0ch
ParticleSetCPOrientation ENDP
END
