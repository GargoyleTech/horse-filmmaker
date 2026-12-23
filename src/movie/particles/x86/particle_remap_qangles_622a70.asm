.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN DegreesToRadians:DWORD
.code
PUBLIC RemapQAnglesToRotation
RemapQAnglesToRotation PROC
loc_10622a70:
    push ebp
loc_10622a71:
    mov ebp, esp
loc_10622a73:
    mov eax, dword ptr [ecx + 070h]
loc_10622a76:
    mov ecx, dword ptr [ebp + 8]
loc_10622a79:
    mov edx, dword ptr [ecx + 07ch]
loc_10622a7c:
    dec edx
loc_10622a7d:
    sub esp, 0ch
loc_10622a80:
    cmp eax, edx
loc_10622a82:
    jl loc_10622a86
loc_10622a84:
    mov eax, edx
loc_10622a86:
    movss xmm3, dword ptr [DegreesToRadians]
loc_10622a8e:
    lea eax, [eax + eax*4]
loc_10622a91:
    shl eax, 5
loc_10622a94:
    add eax, dword ptr [ecx + 080h]
loc_10622a9a:
    cmp dword ptr [ebp + 010h], 0
loc_10622a9e:
    movq xmm0, qword ptr [eax]
loc_10622aa2:
    mov eax, dword ptr [eax + 8]
loc_10622aa5:
    movq qword ptr [ebp - 0ch], xmm0
loc_10622aaa:
    movss xmm0, dword ptr [ebp - 0ch]
loc_10622aaf:
    movss xmm1, dword ptr [ebp - 8]
loc_10622ab4:
    mov dword ptr [ebp - 4], eax
loc_10622ab7:
    movss xmm2, dword ptr [ebp - 4]
loc_10622abc:
    mulss xmm0, xmm3
loc_10622ac0:
    mulss xmm1, xmm3
loc_10622ac4:
    mulss xmm2, xmm3
loc_10622ac8:
    je loc_10622b39
loc_10622aca:
    push ebx
loc_10622acb:
    push esi
loc_10622acc:
    mov esi, dword ptr [ebp + 0ch]
loc_10622acf:
    push edi
loc_10622ad0:
    mov edi, dword ptr [ecx + 0188h]
loc_10622ad6:
    mov ebx, dword ptr [ecx + 0128h]
loc_10622adc:
    mov eax, esi
loc_10622ade:
    cdq 
loc_10622adf:
    and edx, 3
loc_10622ae2:
    add eax, edx
loc_10622ae4:
    sar eax, 2
loc_10622ae7:
    imul edi, eax
loc_10622aea:
    mov edx, esi
loc_10622aec:
    and edx, 3
loc_10622aef:
    add edi, edx
loc_10622af1:
    lea edi, [ebx + edi*4]
loc_10622af4:
    mov ebx, dword ptr [ecx + 0108h]
loc_10622afa:
    mov dword ptr [ebp + 8], edi
loc_10622afd:
    mov edi, dword ptr [ecx + 0168h]
loc_10622b03:
    dec dword ptr [ebp + 010h]
loc_10622b06:
    imul edi, eax
loc_10622b09:
    add edi, edx
loc_10622b0b:
    lea edi, [ebx + edi*4]
loc_10622b0e:
    mov ebx, dword ptr [ecx + 01a8h]
loc_10622b14:
    imul ebx, eax
loc_10622b17:
    mov eax, dword ptr [ebp + 8]
loc_10622b1a:
    add ebx, edx
loc_10622b1c:
    mov edx, dword ptr [ecx + 0148h]
loc_10622b22:
    movss dword ptr [edx + ebx*4], xmm0
loc_10622b27:
    inc esi
loc_10622b28:
    cmp dword ptr [ebp + 010h], 0
loc_10622b2c:
    movss dword ptr [eax], xmm1
loc_10622b30:
    movss dword ptr [edi], xmm2
loc_10622b34:
    jne loc_10622ad0
loc_10622b36:
    pop edi
loc_10622b37:
    pop esi
loc_10622b38:
    pop ebx
loc_10622b39:
    mov esp, ebp
loc_10622b3b:
    pop ebp
loc_10622b3c:
    ret 014h
RemapQAnglesToRotation ENDP
END
