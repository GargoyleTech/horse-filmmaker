; Float log operation; see paired verifier.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN float_epsilon:DWORD
.code
PUBLIC float_scaled_tangent
float_scaled_tangent PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [ebp + 01ch]
    fld dword ptr [ebp + 010h]
    fsub dword ptr [ebp + 0ch]
    sub eax, dword ptr [ebp + 018h]
    mov ecx, dword ptr [ebp + 020h]
    mov dword ptr [ebp + 010h], eax
    fild dword ptr [ebp + 010h]
    sub ecx, dword ptr [ebp + 014h]
    fld dword ptr [float_epsilon]
    mov dword ptr [ebp + 010h], ecx
    fmul st(1), st(0)
    fxch st(2)
    fdivrp st(1), st(0)
    fild dword ptr [ebp + 010h]
    fmulp st(2), st(0)
    fmulp st(1), st(0)
    fadd dword ptr [ebp + 8]
    pop ebp
    ret 
float_scaled_tangent ENDP
END
