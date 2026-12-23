.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z:NEAR
EXTERN ??XDmeTime_t@@QAE?AV0@M@Z:NEAR
EXTERN __real@3ff0000000000000:DWORD
EXTERN __mask@@AbsFloat@:DWORD
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@H@@QBEABHH@Z@4HA:DWORD
.code
PUBLIC ?InsertKeysAndSteady@?$CDmeTypedLogLayer@H@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z
?InsertKeysAndSteady@?$CDmeTypedLogLayer@H@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z PROC
L51de70:
    push ebp
L51de71:
    mov ebp, esp
L51de73:
    sub esp, 038h
L51de76:
    push esi
L51de77:
    push edi
L51de78:
    mov edi, ecx
L51de7a:
    mov ecx, dword ptr [ebp + 010h]
L51de7d:
    mov eax, dword ptr [edi]
L51de7f:
    mov eax, dword ptr [eax + 054h]
L51de82:
    push ecx
L51de83:
    lea edx, [ebp + 010h]
L51de86:
    push edx
L51de87:
    lea ecx, [ebp - 018h]
L51de8a:
    push ecx
L51de8b:
    lea edx, [ebp - 01ch]
L51de8e:
    push edx
L51de8f:
    mov edx, dword ptr [ebp + 8]
L51de92:
    lea ecx, [ebp + 8]
L51de95:
    push ecx
L51de96:
    push edx
L51de97:
    mov ecx, edi
L51de99:
    mov dword ptr [ebp - 8], edi
L51de9c:
    call eax
L51de9e:
    mov eax, dword ptr [ebp + 010h]
L51dea1:
    mov esi, dword ptr [ebp + 8]
L51dea4:
    mov ecx, eax
L51dea6:
    sub ecx, esi
L51dea8:
    cmp ecx, 2
L51deab:
    jl near ptr L51e066
L51deb1:
    xorps xmm0, xmm0
L51deb4:
    movsd qword ptr [ebp - 028h], xmm0
L51deb9:
    cmp esi, eax
L51debb:
    jge near ptr L51e066
L51dec1:
    push ebx
L51dec2:
    mov edx, dword ptr [edi]
L51dec4:
    mov eax, dword ptr [edx + 0d0h]
L51deca:
    mov ecx, edi
L51decc:
    call eax
L51dece:
    test al, al
L51ded0:
    jne short L51dedd
L51ded2:
    mov ecx, dword ptr [edi + 098h]
L51ded8:
    lea ebx, [ecx + esi*4]
L51dedb:
    jmp short L51dee2
L51dedd:
    mov ebx, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@H@@QBEABHH@Z@4HA
L51dee2:
    mov edx, dword ptr [edi]
L51dee4:
    mov eax, dword ptr [edx + 0d0h]
L51deea:
    mov ecx, edi
L51deec:
    call eax
L51deee:
    test al, al
L51def0:
    jne short L51defe
L51def2:
    mov ecx, dword ptr [edi + 098h]
L51def8:
    lea eax, [ecx + esi*4 + 4]
L51defc:
    jmp short L51df03
L51defe:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@H@@QBEABHH@Z@4HA
L51df03:
    mov edx, dword ptr [ebx]
L51df05:
    sub edx, dword ptr [eax]
L51df07:
    mov ecx, dword ptr [ebp + 010h]
L51df0a:
    xorps xmm0, xmm0
L51df0d:
    cvtsi2ss xmm0, edx
L51df11:
    andps xmm0, xmmword ptr [__mask@@AbsFloat@]
L51df18:
    xorps xmm1, xmm1
L51df1b:
    inc esi
L51df1c:
    cvtss2sd xmm1, xmm0
L51df20:
    addsd xmm1, qword ptr [ebp - 028h]
L51df25:
    movsd qword ptr [ebp - 028h], xmm1
L51df2a:
    cmp esi, ecx
L51df2c:
    jl short L51dec2
L51df2e:
    xorps xmm0, xmm0
L51df31:
    ucomisd xmm1, xmm0
L51df35:
    lahf 
L51df36:
    test ah, 044h
L51df39:
    jnp near ptr L51e065
L51df3f:
    mov eax, dword ptr [edi + 068h]
L51df42:
    mov edx, dword ptr [ebp + 8]
L51df45:
    mov esi, dword ptr [eax + edx*4]
L51df48:
    mov eax, dword ptr [eax + ecx*4]
L51df4b:
    lea ebx, [edi + 068h]
L51df4e:
    sub eax, esi
L51df50:
    mov dword ptr [ebp - 010h], esi
L51df53:
    lea esi, [edx + 1]
L51df56:
    mov dword ptr [ebp - 0ch], eax
L51df59:
    movsd qword ptr [ebp - 030h], xmm0
L51df5e:
    cmp esi, ecx
L51df60:
    jge near ptr L51e05c
L51df66:
    movsd xmm0, qword ptr [__real@3ff0000000000000]
L51df6e:
    divsd xmm0, xmm1
L51df72:
    movsd qword ptr [ebp - 038h], xmm0
L51df77:
    jmp short L51df80
L51df79:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L51df80:
    mov eax, dword ptr [edi]
L51df82:
    mov edx, dword ptr [eax + 0d0h]
L51df88:
    mov ecx, edi
L51df8a:
    call edx
L51df8c:
    test al, al
L51df8e:
    jne short L51df9f
L51df90:
    mov eax, dword ptr [edi + 098h]
L51df96:
    lea ecx, [eax + esi*4 - 4]
L51df9a:
    mov dword ptr [ebp - 4], ecx
L51df9d:
    jmp short L51dfa6
L51df9f:
    mov dword ptr [ebp - 4], OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@H@@QBEABHH@Z@4HA
L51dfa6:
    mov edx, dword ptr [edi]
L51dfa8:
    mov eax, dword ptr [edx + 0d0h]
L51dfae:
    mov ecx, edi
L51dfb0:
    call eax
L51dfb2:
    test al, al
L51dfb4:
    jne short L51dfc1
L51dfb6:
    mov ecx, dword ptr [edi + 098h]
L51dfbc:
    lea eax, [ecx + esi*4]
L51dfbf:
    jmp short L51dfc6
L51dfc1:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@H@@QBEABHH@Z@4HA
L51dfc6:
    mov edx, dword ptr [ebp - 4]
L51dfc9:
    mov ecx, dword ptr [edx]
L51dfcb:
    sub ecx, dword ptr [eax]
L51dfcd:
    movsd xmm1, qword ptr [ebp - 038h]
L51dfd2:
    mov edx, dword ptr [ebp - 0ch]
L51dfd5:
    xorps xmm0, xmm0
L51dfd8:
    cvtsi2ss xmm0, ecx
L51dfdc:
    andps xmm0, xmmword ptr [__mask@@AbsFloat@]
L51dfe3:
    cvtss2sd xmm0, xmm0
L51dfe7:
    addsd xmm0, qword ptr [ebp - 030h]
L51dfec:
    push ecx
L51dfed:
    movsd qword ptr [ebp - 030h], xmm0
L51dff2:
    mulsd xmm1, xmm0
L51dff6:
    lea eax, [ebp - 020h]
L51dff9:
    lea ecx, [ebp - 4]
L51dffc:
    cvtpd2ps xmm0, xmm1
L51e000:
    movss dword ptr [esp], xmm0
L51e005:
    push eax
L51e006:
    mov dword ptr [ebp - 4], edx
L51e009:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L51e00e:
    mov ecx, dword ptr [ebx]
L51e010:
    mov edx, dword ptr [ebp - 4]
L51e013:
    sub edx, dword ptr [ecx + esi*4]
L51e016:
    movss xmm0, dword ptr [ebp + 0ch]
L51e01b:
    add edx, dword ptr [ebp - 010h]
L51e01e:
    lea edi, [ecx + esi*4]
L51e021:
    push ecx
L51e022:
    lea eax, [ebp - 024h]
L51e025:
    movss dword ptr [esp], xmm0
L51e02a:
    push eax
L51e02b:
    lea ecx, [ebp - 4]
L51e02e:
    mov dword ptr [ebp - 4], edx
L51e031:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L51e036:
    mov edi, dword ptr [edi]
L51e038:
    add edi, dword ptr [ebp - 4]
L51e03b:
    lea edx, [ebp - 014h]
L51e03e:
    push edx
L51e03f:
    push esi
L51e040:
    mov ecx, ebx
L51e042:
    mov dword ptr [ebp - 014h], edi
L51e045:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L51e04a:
    mov ecx, dword ptr [ebp + 010h]
L51e04d:
    mov edi, dword ptr [ebp - 8]
L51e050:
    inc esi
L51e051:
    cmp esi, ecx
L51e053:
    jl near ptr L51df80
L51e059:
    mov edx, dword ptr [ebp + 8]
L51e05c:
    push ecx
L51e05d:
    push edx
L51e05e:
    mov ecx, edi
L51e060:
    call ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z
L51e065:
    pop ebx
L51e066:
    pop edi
L51e067:
    pop esi
L51e068:
    mov esp, ebp
L51e06a:
    pop ebp
L51e06b:
    ret 0ch
?InsertKeysAndSteady@?$CDmeTypedLogLayer@H@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z ENDP
END
