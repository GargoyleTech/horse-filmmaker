; Vector pasted-sample interpolation helper.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN TimeFraction:NEAR
EXTERN ZeroInitialized:DWORD
EXTERN ZeroZ:DWORD
EXTERN ZeroXY:DWORD
EXTERN ZeroY:DWORD
EXTERN FloatOne:DWORD
.code
PUBLIC VectorSamplePasted
VectorSamplePasted PROC
    push     ebp
    mov      ebp, esp
    mov      ecx, dword ptr [ebp + 018h]
    mov      eax, dword ptr [ecx + 0ch]
    test     eax, eax
    jne      SHORT L_504875
    mov      eax, 1
    test     byte ptr [ZeroInitialized], al
    jne      SHORT L_504840
    or       dword ptr [ZeroInitialized], eax
L_504840:
    xorps    xmm0, xmm0
    mov      eax, dword ptr [ebp + 8]
    movss    dword ptr [ZeroZ], xmm0
    mov      ecx, dword ptr [ZeroZ]
    movss    dword ptr [ZeroXY], xmm0
    movss    dword ptr [ZeroY], xmm0
    movq     xmm0, qword ptr [ZeroXY]
    movq     qword ptr [eax], xmm0
    mov      dword ptr [eax + 8], ecx
    pop      ebp
    ret      
L_504875:
    push     edi
    mov      edi, dword ptr [ebp + 010h]
    test     edi, edi
    jns      SHORT L_504896
    mov      edx, dword ptr [ebp + 01ch]
    mov      ecx, dword ptr [edx]
    movq     xmm0, qword ptr [ecx]
    mov      eax, dword ptr [ebp + 8]
    mov      ecx, dword ptr [ecx + 8]
    movq     qword ptr [eax], xmm0
    mov      dword ptr [eax + 8], ecx
    pop      edi
    pop      ebp
    ret      
L_504896:
    push     esi
    mov      esi, dword ptr [ebp + 014h]
    cmp      esi, eax
    jl       SHORT L_5048c1
    lea      edx, [eax + eax*2]
    mov      eax, dword ptr [ebp + 01ch]
    mov      ecx, dword ptr [eax]
    mov      eax, dword ptr [ebp + 8]
    movq     xmm0, qword ptr [ecx + edx*4 - 0ch]
    lea      ecx, [ecx + edx*4 - 0ch]
    mov      edx, dword ptr [ecx + 8]
    pop      esi
    movq     qword ptr [eax], xmm0
    mov      dword ptr [eax + 8], edx
    pop      edi
    pop      ebp
    ret      
L_5048c1:
    mov      eax, dword ptr [ecx]
    mov      ecx, dword ptr [eax + esi*4]
    mov      edx, dword ptr [eax + edi*4]
    mov      eax, dword ptr [ebp + 0ch]
    push     0
    push     ecx
    push     edx
    push     eax
    call     TimeFraction
    fstp     dword ptr [ebp + 018h]
    mov      ecx, dword ptr [ebp + 01ch]
    mov      ecx, dword ptr [ecx]
    movss    xmm3, dword ptr [ebp + 018h]
    movss    xmm0, dword ptr [FloatOne]
    lea      edx, [esi + esi*2]
    movss    xmm1, dword ptr [ecx + edx*4 + 4]
    movss    xmm2, dword ptr [ecx + edx*4 + 8]
    lea      eax, [ecx + edx*4]
    lea      edx, [edi + edi*2]
    movss    xmm4, dword ptr [ecx + edx*4]
    movss    xmm5, dword ptr [ecx + edx*4 + 4]
    movss    xmm6, dword ptr [ecx + edx*4 + 8]
    subss    xmm0, xmm3
    lea      ecx, [ecx + edx*4]
    mulss    xmm5, xmm0
    mulss    xmm6, xmm0
    mulss    xmm4, xmm0
    movss    xmm0, dword ptr [eax]
    mov      eax, dword ptr [ebp + 8]
    add      esp, 010h
    mulss    xmm0, xmm3
    mulss    xmm1, xmm3
    mulss    xmm2, xmm3
    pop      esi
    addss    xmm0, xmm4
    addss    xmm1, xmm5
    addss    xmm2, xmm6
    movss    dword ptr [eax], xmm0
    movss    dword ptr [eax + 4], xmm1
    movss    dword ptr [eax + 8], xmm2
    pop      edi
    pop      ebp
    ret      
VectorSamplePasted ENDP
END
