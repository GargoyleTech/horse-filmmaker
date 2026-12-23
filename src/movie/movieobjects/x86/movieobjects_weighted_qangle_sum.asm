.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?QuaternionAverageExponential@@YAXAAVQuaternion@@HPBV1@PBM@Z:NEAR
EXTERN ?AngleQuaternion@@YAXABVQAngle@@AAVQuaternion@@@Z:NEAR
EXTERN ?QuaternionAngles@@YAXABVQuaternion@@AAVQAngle@@@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __alloca_probe_16:NEAR
EXTERN __real@3f800000:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC movieobjects_weighted_qangle_sum
movieobjects_weighted_qangle_sum PROC
L4fc7f0:
    push ebp
L4fc7f1:
    mov ebp, esp
L4fc7f3:
    sub esp, 034h
L4fc7f6:
    mov eax, dword ptr [___security_cookie]
L4fc7fb:
    xor eax, ebp
L4fc7fd:
    mov dword ptr [ebp - 4], eax
L4fc800:
    push ebx
L4fc801:
    mov ebx, dword ptr [ebp + 014h]
L4fc804:
    push esi
L4fc805:
    push edi
L4fc806:
    test ebx, ebx
L4fc808:
    jg short L4fc832
L4fc80a:
    mov eax, dword ptr [ebp + 8]
L4fc80d:
    xorps xmm0, xmm0
L4fc810:
    movss dword ptr [eax], xmm0
L4fc814:
    movss dword ptr [eax + 4], xmm0
L4fc819:
    movss dword ptr [eax + 8], xmm0
L4fc81e:
    lea esp, [ebp - 040h]
L4fc821:
    pop edi
L4fc822:
    pop esi
L4fc823:
    pop ebx
L4fc824:
    mov ecx, dword ptr [ebp - 4]
L4fc827:
    xor ecx, ebp
L4fc829:
    call @__security_check_cookie@4
L4fc82e:
    mov esp, ebp
L4fc830:
    pop ebp
L4fc831:
    ret 
L4fc832:
    mov eax, ebx
L4fc834:
    shl eax, 4
L4fc837:
    add eax, 0fh
L4fc83a:
    and eax, 0fffffff0h
L4fc83d:
    call __alloca_probe_16
L4fc842:
    mov esi, esp
L4fc844:
    mov dword ptr [ebp - 8], esi
L4fc847:
    test ebx, ebx
L4fc849:
    jle short L4fc8c5
L4fc84b:
    mov edi, dword ptr [ebp + 0ch]
L4fc84e:
    mov edi, edi
L4fc850:
    push esi
L4fc851:
    push edi
L4fc852:
    call ?AngleQuaternion@@YAXABVQAngle@@AAVQuaternion@@@Z
L4fc857:
    add esp, 8
L4fc85a:
    add esi, 010h
L4fc85d:
    add edi, 0ch
L4fc860:
    dec ebx
L4fc861:
    jne short L4fc850
L4fc863:
    mov eax, dword ptr [ebp + 010h]
L4fc866:
    mov ecx, dword ptr [ebp - 8]
L4fc869:
    mov edx, dword ptr [ebp + 014h]
L4fc86c:
    push eax
L4fc86d:
    push ecx
L4fc86e:
    push edx
L4fc86f:
    lea eax, [ebp - 034h]
L4fc872:
    push eax
L4fc873:
    call ?QuaternionAverageExponential@@YAXAAVQuaternion@@HPBV1@PBM@Z
L4fc878:
    movq xmm0, qword ptr [ebp - 034h]
L4fc87d:
    movq qword ptr [ebp - 018h], xmm0
L4fc882:
    movq xmm0, qword ptr [ebp - 02ch]
L4fc887:
    add esp, 010h
L4fc88a:
    movq qword ptr [ebp - 010h], xmm0
L4fc88f:
    lea ecx, [ebp - 024h]
L4fc892:
    push ecx
L4fc893:
    lea edx, [ebp - 018h]
L4fc896:
    push edx
L4fc897:
    call ?QuaternionAngles@@YAXABVQuaternion@@AAVQAngle@@@Z
L4fc89c:
    mov eax, dword ptr [ebp + 8]
L4fc89f:
    movq xmm0, qword ptr [ebp - 024h]
L4fc8a4:
    mov ecx, dword ptr [ebp - 01ch]
L4fc8a7:
    movq qword ptr [eax], xmm0
L4fc8ab:
    add esp, 8
L4fc8ae:
    mov dword ptr [eax + 8], ecx
L4fc8b1:
    lea esp, [ebp - 040h]
L4fc8b4:
    pop edi
L4fc8b5:
    pop esi
L4fc8b6:
    pop ebx
L4fc8b7:
    mov ecx, dword ptr [ebp - 4]
L4fc8ba:
    xor ecx, ebp
L4fc8bc:
    call @__security_check_cookie@4
L4fc8c1:
    mov esp, ebp
L4fc8c3:
    pop ebp
L4fc8c4:
    ret 
L4fc8c5:
    xorps xmm0, xmm0
L4fc8c8:
    movss dword ptr [ebp - 018h], xmm0
L4fc8cd:
    movss dword ptr [ebp - 014h], xmm0
L4fc8d2:
    movss dword ptr [ebp - 010h], xmm0
L4fc8d7:
    movss xmm0, dword ptr [__real@3f800000]
L4fc8df:
    movss dword ptr [ebp - 0ch], xmm0
L4fc8e4:
    jmp short L4fc88f
movieobjects_weighted_qangle_sum ENDP
END
