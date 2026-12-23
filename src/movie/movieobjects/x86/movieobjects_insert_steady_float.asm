.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z:NEAR
EXTERN ??XDmeTime_t@@QAE?AV0@M@Z:NEAR
EXTERN __real@3ff0000000000000:DWORD
EXTERN __mask@@AbsFloat@:DWORD
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@M@@QBEABMH@Z@4MA:DWORD
.code
PUBLIC ?InsertKeysAndSteady@?$CDmeTypedLogLayer@M@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z
?InsertKeysAndSteady@?$CDmeTypedLogLayer@M@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z PROC
L51ac10:
    push ebp
L51ac11:
    mov ebp, esp
L51ac13:
    sub esp, 038h
L51ac16:
    push esi
L51ac17:
    push edi
L51ac18:
    mov edi, ecx
L51ac1a:
    mov ecx, dword ptr [ebp + 010h]
L51ac1d:
    mov eax, dword ptr [edi]
L51ac1f:
    mov eax, dword ptr [eax + 054h]
L51ac22:
    push ecx
L51ac23:
    lea edx, [ebp + 010h]
L51ac26:
    push edx
L51ac27:
    lea ecx, [ebp - 018h]
L51ac2a:
    push ecx
L51ac2b:
    lea edx, [ebp - 01ch]
L51ac2e:
    push edx
L51ac2f:
    mov edx, dword ptr [ebp + 8]
L51ac32:
    lea ecx, [ebp + 8]
L51ac35:
    push ecx
L51ac36:
    push edx
L51ac37:
    mov ecx, edi
L51ac39:
    mov dword ptr [ebp - 8], edi
L51ac3c:
    call eax
L51ac3e:
    mov eax, dword ptr [ebp + 010h]
L51ac41:
    mov esi, dword ptr [ebp + 8]
L51ac44:
    mov ecx, eax
L51ac46:
    sub ecx, esi
L51ac48:
    cmp ecx, 2
L51ac4b:
    jl near ptr L51adfa
L51ac51:
    xorps xmm0, xmm0
L51ac54:
    movsd qword ptr [ebp - 028h], xmm0
L51ac59:
    cmp esi, eax
L51ac5b:
    jge near ptr L51adfa
L51ac61:
    push ebx
L51ac62:
    mov edx, dword ptr [edi]
L51ac64:
    mov eax, dword ptr [edx + 0d0h]
L51ac6a:
    mov ecx, edi
L51ac6c:
    call eax
L51ac6e:
    test al, al
L51ac70:
    jne short L51ac7d
L51ac72:
    mov ecx, dword ptr [edi + 098h]
L51ac78:
    lea ebx, [ecx + esi*4]
L51ac7b:
    jmp short L51ac82
L51ac7d:
    mov ebx, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@M@@QBEABMH@Z@4MA
L51ac82:
    mov edx, dword ptr [edi]
L51ac84:
    mov eax, dword ptr [edx + 0d0h]
L51ac8a:
    mov ecx, edi
L51ac8c:
    call eax
L51ac8e:
    test al, al
L51ac90:
    jne short L51ac9e
L51ac92:
    mov ecx, dword ptr [edi + 098h]
L51ac98:
    lea eax, [ecx + esi*4 + 4]
L51ac9c:
    jmp short L51aca3
L51ac9e:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@M@@QBEABMH@Z@4MA
L51aca3:
    movss xmm0, dword ptr [ebx]
L51aca7:
    subss xmm0, dword ptr [eax]
L51acab:
    andps xmm0, xmmword ptr [__mask@@AbsFloat@]
L51acb2:
    mov ecx, dword ptr [ebp + 010h]
L51acb5:
    xorps xmm1, xmm1
L51acb8:
    inc esi
L51acb9:
    cvtss2sd xmm1, xmm0
L51acbd:
    addsd xmm1, qword ptr [ebp - 028h]
L51acc2:
    movsd qword ptr [ebp - 028h], xmm1
L51acc7:
    cmp esi, ecx
L51acc9:
    jl short L51ac62
L51accb:
    xorps xmm0, xmm0
L51acce:
    ucomisd xmm1, xmm0
L51acd2:
    lahf 
L51acd3:
    test ah, 044h
L51acd6:
    jnp near ptr L51adf9
L51acdc:
    mov eax, dword ptr [edi + 068h]
L51acdf:
    mov edx, dword ptr [ebp + 8]
L51ace2:
    mov esi, dword ptr [eax + edx*4]
L51ace5:
    mov eax, dword ptr [eax + ecx*4]
L51ace8:
    lea ebx, [edi + 068h]
L51aceb:
    sub eax, esi
L51aced:
    mov dword ptr [ebp - 010h], esi
L51acf0:
    lea esi, [edx + 1]
L51acf3:
    mov dword ptr [ebp - 0ch], eax
L51acf6:
    movsd qword ptr [ebp - 030h], xmm0
L51acfb:
    cmp esi, ecx
L51acfd:
    jge near ptr L51adf0
L51ad03:
    movsd xmm0, qword ptr [__real@3ff0000000000000]
L51ad0b:
    divsd xmm0, xmm1
L51ad0f:
    movsd qword ptr [ebp - 038h], xmm0
L51ad14:
    mov edx, dword ptr [edi]
L51ad16:
    mov eax, dword ptr [edx + 0d0h]
L51ad1c:
    mov ecx, edi
L51ad1e:
    call eax
L51ad20:
    test al, al
L51ad22:
    jne short L51ad33
L51ad24:
    mov ecx, dword ptr [edi + 098h]
L51ad2a:
    lea edx, [ecx + esi*4 - 4]
L51ad2e:
    mov dword ptr [ebp - 4], edx
L51ad31:
    jmp short L51ad3a
L51ad33:
    mov dword ptr [ebp - 4], OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@M@@QBEABMH@Z@4MA
L51ad3a:
    mov eax, dword ptr [edi]
L51ad3c:
    mov edx, dword ptr [eax + 0d0h]
L51ad42:
    mov ecx, edi
L51ad44:
    call edx
L51ad46:
    test al, al
L51ad48:
    jne short L51ad55
L51ad4a:
    mov eax, dword ptr [edi + 098h]
L51ad50:
    lea eax, [eax + esi*4]
L51ad53:
    jmp short L51ad5a
L51ad55:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@M@@QBEABMH@Z@4MA
L51ad5a:
    mov ecx, dword ptr [ebp - 4]
L51ad5d:
    movss xmm0, dword ptr [ecx]
L51ad61:
    subss xmm0, dword ptr [eax]
L51ad65:
    andps xmm0, xmmword ptr [__mask@@AbsFloat@]
L51ad6c:
    movsd xmm1, qword ptr [ebp - 038h]
L51ad71:
    mov edx, dword ptr [ebp - 0ch]
L51ad74:
    cvtss2sd xmm0, xmm0
L51ad78:
    addsd xmm0, qword ptr [ebp - 030h]
L51ad7d:
    movsd qword ptr [ebp - 030h], xmm0
L51ad82:
    mulsd xmm1, xmm0
L51ad86:
    push ecx
L51ad87:
    xorps xmm0, xmm0
L51ad8a:
    cvtpd2ps xmm0, xmm1
L51ad8e:
    lea eax, [ebp - 020h]
L51ad91:
    movss dword ptr [esp], xmm0
L51ad96:
    push eax
L51ad97:
    lea ecx, [ebp - 4]
L51ad9a:
    mov dword ptr [ebp - 4], edx
L51ad9d:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L51ada2:
    mov ecx, dword ptr [ebx]
L51ada4:
    mov edx, dword ptr [ebp - 4]
L51ada7:
    sub edx, dword ptr [ecx + esi*4]
L51adaa:
    movss xmm0, dword ptr [ebp + 0ch]
L51adaf:
    add edx, dword ptr [ebp - 010h]
L51adb2:
    lea edi, [ecx + esi*4]
L51adb5:
    push ecx
L51adb6:
    lea eax, [ebp - 024h]
L51adb9:
    movss dword ptr [esp], xmm0
L51adbe:
    push eax
L51adbf:
    lea ecx, [ebp - 4]
L51adc2:
    mov dword ptr [ebp - 4], edx
L51adc5:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L51adca:
    mov edi, dword ptr [edi]
L51adcc:
    add edi, dword ptr [ebp - 4]
L51adcf:
    lea edx, [ebp - 014h]
L51add2:
    push edx
L51add3:
    push esi
L51add4:
    mov ecx, ebx
L51add6:
    mov dword ptr [ebp - 014h], edi
L51add9:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L51adde:
    mov ecx, dword ptr [ebp + 010h]
L51ade1:
    mov edi, dword ptr [ebp - 8]
L51ade4:
    inc esi
L51ade5:
    cmp esi, ecx
L51ade7:
    jl near ptr L51ad14
L51aded:
    mov edx, dword ptr [ebp + 8]
L51adf0:
    push ecx
L51adf1:
    push edx
L51adf2:
    mov ecx, edi
L51adf4:
    call ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z
L51adf9:
    pop ebx
L51adfa:
    pop edi
L51adfb:
    pop esi
L51adfc:
    mov esp, ebp
L51adfe:
    pop ebp
L51adff:
    ret 0ch
?InsertKeysAndSteady@?$CDmeTypedLogLayer@M@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z ENDP
END
