.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN DegreeDouble :DWORD
EXTERN Epsilon :DWORD
EXTERN Three :DWORD
EXTERN Half :DWORD
EXTERN Atan2 :NEAR
EXTERN Pi :DWORD
.code
PUBLIC ParticleOrientationYaw
ParticleOrientationYaw PROC
loc_10670980:
    push ebx
loc_10670981:
    mov ebx, esp
loc_10670983:
    sub esp, 8
loc_10670986:
    and esp, 0fffffff0h
loc_10670989:
    add esp, 4
loc_1067098c:
    push ebp
loc_1067098d:
    mov ebp, dword ptr [ebx + 4]
loc_10670990:
    mov dword ptr [esp + 4], ebp
loc_10670994:
    mov ebp, esp
loc_10670996:
    sub esp, 028h
loc_10670999:
    push esi
loc_1067099a:
    mov esi, dword ptr [ebx + 8]
loc_1067099d:
    push edi
loc_1067099e:
    mov edi, ecx
loc_106709a0:
    mov ecx, dword ptr [esi + 07ch]
loc_106709a3:
    movss xmm0, dword ptr [edi + 078h]
loc_106709a8:
    mov eax, dword ptr [edi + 06ch]
loc_106709ab:
    cvtps2pd xmm0, xmm0
loc_106709ae:
    mulsd xmm0, qword ptr [DegreeDouble]
loc_106709b6:
    dec ecx
loc_106709b7:
    cvtpd2ps xmm0, xmm0
loc_106709bb:
    mov dword ptr [ebp - 8], edi
loc_106709be:
    movss dword ptr [ebp - 4], xmm0
loc_106709c3:
    cmp eax, ecx
loc_106709c5:
    jl loc_106709c9
loc_106709c7:
    mov eax, ecx
loc_106709c9:
    mov ecx, dword ptr [esi + 080h]
loc_106709cf:
    lea eax, [eax + eax*4]
loc_106709d2:
    shl eax, 5
loc_106709d5:
    movss xmm1, dword ptr [ecx + eax + 018h]
loc_106709db:
    movss xmm2, dword ptr [ecx + eax + 01ch]
loc_106709e1:
    movss xmm3, dword ptr [ecx + eax + 020h]
loc_106709e7:
    mulss xmm3, xmm3
loc_106709eb:
    lea eax, [ecx + eax + 018h]
loc_106709ef:
    movaps xmm0, xmm1
loc_106709f2:
    mulss xmm0, xmm1
loc_106709f6:
    addss xmm0, dword ptr [Epsilon]
loc_106709fe:
    movaps xmm4, xmm2
loc_10670a01:
    mulss xmm4, xmm2
loc_10670a05:
    addss xmm0, xmm4
loc_10670a09:
    addss xmm0, xmm3
loc_10670a0d:
    xorps xmm3, xmm3
loc_10670a10:
    movss xmm3, xmm0
loc_10670a14:
    rsqrtss xmm3, xmm3
loc_10670a18:
    movaps xmmword ptr [ebp - 020h], xmm3
loc_10670a1c:
    movss xmm3, dword ptr [ebp - 020h]
loc_10670a21:
    mulss xmm3, xmm0
loc_10670a25:
    mulss xmm3, dword ptr [ebp - 020h]
loc_10670a2a:
    movss xmm0, dword ptr [Three]
loc_10670a32:
    subss xmm0, xmm3
loc_10670a36:
    movss xmm3, dword ptr [ebp - 020h]
loc_10670a3b:
    mulss xmm3, dword ptr [Half]
loc_10670a43:
    mulss xmm0, xmm3
loc_10670a47:
    movaps xmm3, xmm0
loc_10670a4a:
    mulss xmm3, xmm1
loc_10670a4e:
    mulss xmm0, xmm2
loc_10670a52:
    cvtps2pd xmm0, xmm0
loc_10670a55:
    cvtps2pd xmm1, xmm3
loc_10670a58:
    call Atan2
loc_10670a5d:
    movss xmm1, dword ptr [edi + 07ch]
loc_10670a62:
    mulss xmm1, dword ptr [ebx + 0ch]
loc_10670a67:
    cvtsd2ss xmm0, xmm0
loc_10670a6b:
    cvtss2sd xmm0, xmm0
loc_10670a6f:
    addsd xmm0, qword ptr [Pi]
loc_10670a77:
    xor ecx, ecx
loc_10670a79:
    cvtsd2ss xmm0, xmm0
loc_10670a7d:
    addss xmm0, dword ptr [ebp - 4]
loc_10670a82:
    cmp dword ptr [esi + 044h], ecx
loc_10670a85:
    jle loc_10670ad3
loc_10670a87:
    jmp loc_10670a93
loc_10670a89:
    db 08dh, 0a4h, 024h, 00h, 00h, 00h, 00h ; seven-byte alignment nop
loc_10670a90:
    mov edi, dword ptr [ebp - 8]
loc_10670a93:
    mov edi, dword ptr [edi + 074h]
loc_10670a96:
    mov eax, ecx
loc_10670a98:
    cdq 
loc_10670a99:
    and edx, 3
loc_10670a9c:
    add eax, edx
loc_10670a9e:
    sar eax, 2
loc_10670aa1:
    imul eax, dword ptr [esi + edi*4 + 0158h]
loc_10670aa9:
    mov edx, ecx
loc_10670aab:
    and edx, 3
loc_10670aae:
    add eax, edx
loc_10670ab0:
    mov edx, dword ptr [esi + edi*4 + 0f8h]
loc_10670ab7:
    lea eax, [edx + eax*4]
loc_10670aba:
    movaps xmm3, xmm0
loc_10670abd:
    subss xmm3, dword ptr [eax]
loc_10670ac1:
    mulss xmm3, xmm1
loc_10670ac5:
    addss xmm3, dword ptr [eax]
loc_10670ac9:
    inc ecx
loc_10670aca:
    movss dword ptr [eax], xmm3
loc_10670ace:
    cmp ecx, dword ptr [esi + 044h]
loc_10670ad1:
    jl loc_10670a90
loc_10670ad3:
    pop edi
loc_10670ad4:
    pop esi
loc_10670ad5:
    mov esp, ebp
loc_10670ad7:
    pop ebp
loc_10670ad8:
    mov esp, ebx
loc_10670ada:
    pop ebx
loc_10670adb:
    ret 0ch
ParticleOrientationYaw ENDP
END


