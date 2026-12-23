.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ShiftLeft64:NEAR
.code
PUBLIC ParticleMaxSimTime
ParticleMaxSimTime PROC
loc_105e3f30:
    push ebp
loc_105e3f31:
    mov ebp, esp
loc_105e3f33:
    push ecx
loc_105e3f34:
    mov eax, dword ptr [ecx + 060h]
loc_105e3f37:
    movss xmm0, dword ptr [ecx + 054h]
loc_105e3f3c:
    movss xmm1, dword ptr [eax + 03c8h]
loc_105e3f44:
    movss xmm2, dword ptr [eax + 03bch]
loc_105e3f4c:
    addss xmm1, xmm0
loc_105e3f50:
    comiss xmm2, xmm1
loc_105e3f53:
    jbe loc_105e3f64
loc_105e3f55:
    movaps xmm0, xmm2
loc_105e3f58:
    movss dword ptr [ebp - 4], xmm0
loc_105e3f5d:
    fld dword ptr [ebp - 4]
loc_105e3f60:
    mov esp, ebp
loc_105e3f62:
    pop ebp
loc_105e3f63:
    ret 
loc_105e3f64:
    movss xmm1, dword ptr [eax + 03c8h]
loc_105e3f6c:
    addss xmm1, xmm0
loc_105e3f70:
    movss dword ptr [ebp - 4], xmm1
loc_105e3f75:
    fld dword ptr [ebp - 4]
loc_105e3f78:
    mov esp, ebp
loc_105e3f7a:
    pop ebp
loc_105e3f7b:
    ret 
ParticleMaxSimTime ENDP
PUBLIC ParticleReadCPMask
ParticleReadCPMask PROC
loc_105f2490:
    push ebx
loc_105f2491:
    push esi
loc_105f2492:
    mov ebx, ecx
loc_105f2494:
    mov ecx, dword ptr [ebx + 074h]
loc_105f2497:
    push edi
loc_105f2498:
    mov eax, 1
loc_105f249d:
    xor edx, edx
loc_105f249f:
    call ShiftLeft64
loc_105f24a4:
    mov ecx, dword ptr [ebx + 078h]
loc_105f24a7:
    mov esi, eax
loc_105f24a9:
    mov edi, edx
loc_105f24ab:
    cmp ecx, -1
loc_105f24ae:
    je loc_105f24c0
loc_105f24b0:
    mov eax, 1
loc_105f24b5:
    xor edx, edx
loc_105f24b7:
    call ShiftLeft64
loc_105f24bc:
    or eax, esi
loc_105f24be:
    or edx, edi
loc_105f24c0:
    pop edi
loc_105f24c1:
    pop esi
loc_105f24c2:
    pop ebx
loc_105f24c3:
    ret 
ParticleReadCPMask ENDP
PUBLIC ParticlePathAttrMask
ParticlePathAttrMask PROC
loc_105f24d0:
    mov ecx, dword ptr [ecx + 094h]
loc_105f24d6:
    mov eax, 1
loc_105f24db:
    shl eax, cl
loc_105f24dd:
    or eax, 0101h
loc_105f24e2:
    ret 
ParticlePathAttrMask ENDP
END
