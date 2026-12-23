; CDmeCamera::GetViewProjectionInverse.
.686p
.xmm
.model flat
option casemap:none

EXTERN SecurityCookie:DWORD
EXTERN Pi:DWORD
EXTERN Inverse360:DWORD
EXTERN FloatOne:DWORD
EXTERN NegativeOne:DWORD
EXTERN GetViewMatrix:PROC
EXTERN SseTan:PROC
EXTERN Memset:PROC
EXTERN MatrixMultiply:PROC
EXTERN MatrixInverseGeneral:PROC
EXTERN MatrixInverseTR:PROC
EXTERN CheckCookie:PROC

.code
PUBLIC CameraViewProjectionInverse
CameraViewProjectionInverse PROC
    push     ebp
    mov      ebp, esp
    sub      esp, 0d0h
    mov      eax, dword ptr [SecurityCookie]
    xor      eax, ebp
    mov      dword ptr [ebp - 4], eax
    push     esi
    push     edi
    mov      edi, dword ptr [ebp + 8]
    push     0
    lea      eax, [ebp - 0c4h]
    push     eax
    mov      esi, ecx
    call     GetViewMatrix
    movss    xmm0, dword ptr [esi + 0a8h]
    movss    dword ptr [ebp - 0d0h], xmm0
    movss    xmm0, dword ptr [esi + 0b0h]
    movss    dword ptr [ebp - 0c8h], xmm0
    movss    xmm0, dword ptr [esi + 0a0h]
    cvtps2pd xmm0, xmm0
    mulsd    xmm0, qword ptr [Pi]
    mulsd    xmm0, qword ptr [Inverse360]
    call     SseTan
    push     40h
    lea      ecx, [ebp - 44h]
    push     0
    cvtsd2ss xmm0, xmm0
    push     ecx
    movss    dword ptr [ebp - 0cch], xmm0
    call     Memset
    movss    xmm1, dword ptr [FloatOne]
    movss    xmm0, dword ptr [ebp - 0cch]
    movd     xmm3, dword ptr [ebp + 10h]
    movaps   xmm2, xmm1
    divss    xmm2, xmm0
    movss    dword ptr [ebp - 44h], xmm2
    movd     xmm2, dword ptr [ebp + 0ch]
    cvtdq2ps xmm3, xmm3
    cvtdq2ps xmm2, xmm2
    divss    xmm2, xmm3
    divss    xmm0, xmm2
    divss    xmm1, xmm0
    movss    xmm0, dword ptr [ebp - 0c8h]
    movss    dword ptr [ebp - 30h], xmm1
    movss    xmm1, dword ptr [ebp - 0d0h]
    lea      edx, [ebp - 84h]
    subss    xmm1, xmm0
    movaps   xmm3, xmm0
    mulss    xmm0, dword ptr [ebp - 0d0h]
    push     edx
    lea      eax, [ebp - 0c4h]
    divss    xmm3, xmm1
    push     eax
    lea      ecx, [ebp - 44h]
    movss    dword ptr [ebp - 1ch], xmm3
    movss    xmm3, dword ptr [NegativeOne]
    divss    xmm0, xmm1
    push     ecx
    movss    dword ptr [ebp - 0ch], xmm3
    movss    dword ptr [ebp - 18h], xmm0
    call     MatrixMultiply
    lea      edx, [ebp - 84h]
    push     edi
    push     edx
    call     MatrixInverseGeneral
    add      esp, 20h
    test     al, al
    jne      short branch_137
    lea      eax, [ebp - 84h]
    push     edi
    push     eax
    call     MatrixInverseTR
    add      esp, 8
branch_137:
    mov      ecx, dword ptr [ebp - 4]
    pop      edi
    xor      ecx, ebp
    pop      esi
    call     CheckCookie
    mov      esp, ebp
    pop      ebp
    ret      0ch
CameraViewProjectionInverse ENDP
END
