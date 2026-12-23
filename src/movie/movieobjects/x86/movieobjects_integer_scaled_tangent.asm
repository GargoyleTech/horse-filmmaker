.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN float_tick_seconds:DWORD
EXTERN float_negative_tick_seconds:DWORD

.code
PUBLIC integer_scaled_tangent
integer_scaled_tangent PROC

; Compute the scaled tangent from adjacent integer samples.
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 10h]
    sub eax, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [ebp + 1ch]
    sub ecx, dword ptr [ebp + 18h]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, eax
    mov eax, dword ptr [ebp + 20h]
    sub eax, dword ptr [ebp + 14h]
    xorps xmm1, xmm1
    cvtsi2ss xmm1, ecx
    mulss xmm1, dword ptr [float_negative_tick_seconds]
    divss xmm0, xmm1
    cvttss2si edx, xmm0
    xorps xmm1, xmm1
    cvtsi2ss xmm1, eax
    mulss xmm1, dword ptr [float_tick_seconds]
    mov eax, dword ptr [ebp + 8]
    xorps xmm0, xmm0
    cvtsi2ss xmm0, edx
    mulss xmm0, xmm1
    cvttss2si ecx, xmm0
    sub eax, ecx
    pop ebp
    ret
integer_scaled_tangent ENDP
END
