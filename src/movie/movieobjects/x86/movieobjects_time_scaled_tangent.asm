; DmeTime_t helper; see paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN time_tick_seconds:DWORD
.code
PUBLIC time_scaled_tangent
time_scaled_tangent PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 014h]
    sub eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [ebp + 020h]
    sub ecx, dword ptr [ebp + 01ch]
    xorps xmm1, xmm1
    cvtsi2ss xmm1, eax
    mov eax, dword ptr [ebp + 024h]
    sub eax, dword ptr [ebp + 018h]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ecx
    mulss xmm2, dword ptr [time_tick_seconds]
    divss xmm1, xmm2
    cvttss2si edx, xmm1
    xorps xmm2, xmm2
    xorps xmm1, xmm1
    cvtsi2ss xmm1, edx
    cvtsi2ss xmm2, eax
    mulss xmm2, dword ptr [time_tick_seconds]
    mov eax, dword ptr [ebp + 8]
    mulss xmm1, xmm2
    cvttss2si edx, xmm1
    add edx, dword ptr [ebp + 0ch]
    mov dword ptr [eax], edx
    pop ebp
    ret
time_scaled_tangent ENDP
END
