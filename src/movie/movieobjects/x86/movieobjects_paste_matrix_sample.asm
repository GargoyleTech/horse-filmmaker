.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?MatrixSetIdentity@@YAXAAVVMatrix@@@Z:NEAR
EXTERN ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z:NEAR
EXTERN movieobjects_paste_default_matrix:DWORD
EXTERN movieobjects_paste_default_matrix_guard:DWORD
.code
PUBLIC movieobjects_paste_sample_matrix
movieobjects_paste_sample_matrix PROC
L504e30:
    push ebp
L504e31:
    mov ebp, esp
L504e33:
    mov edx, dword ptr [ebp + 018h]
L504e36:
    mov eax, dword ptr [edx + 0ch]
L504e39:
    push esi
L504e3a:
    push edi
L504e3b:
    test eax, eax
L504e3d:
    jne short L504e74
L504e3f:
    mov eax, 1
L504e44:
    test byte ptr [movieobjects_paste_default_matrix_guard], al
L504e4a:
    jne short L504e52
L504e4c:
    or dword ptr [movieobjects_paste_default_matrix_guard], eax
L504e52:
    push OFFSET movieobjects_paste_default_matrix
L504e57:
    call ?MatrixSetIdentity@@YAXAAVVMatrix@@@Z
L504e5c:
    mov eax, dword ptr [ebp + 8]
L504e5f:
    add esp, 4
L504e62:
    mov esi, OFFSET movieobjects_paste_default_matrix
L504e67:
    mov ecx, 010h
L504e6c:
    mov edi, eax
L504e6e:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L504e70:
    pop edi
L504e71:
    pop esi
L504e72:
    pop ebp
L504e73:
    ret 
L504e74:
    mov esi, dword ptr [ebp + 010h]
L504e77:
    test esi, esi
L504e79:
    jns short L504e90
L504e7b:
    mov eax, dword ptr [ebp + 01ch]
L504e7e:
    mov esi, dword ptr [eax]
L504e80:
    mov eax, dword ptr [ebp + 8]
L504e83:
    mov ecx, 010h
L504e88:
    mov edi, eax
L504e8a:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L504e8c:
    pop edi
L504e8d:
    pop esi
L504e8e:
    pop ebp
L504e8f:
    ret 
L504e90:
    mov ecx, dword ptr [ebp + 014h]
L504e93:
    cmp ecx, eax
L504e95:
    jl short L504eb3
L504e97:
    mov ecx, dword ptr [ebp + 01ch]
L504e9a:
    mov edx, dword ptr [ecx]
L504e9c:
    shl eax, 6
L504e9f:
    db 08dh, 074h, 010h, 0c0h
L504ea3:
    mov eax, dword ptr [ebp + 8]
L504ea6:
    mov ecx, 010h
L504eab:
    mov edi, eax
L504ead:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L504eaf:
    pop edi
L504eb0:
    pop esi
L504eb1:
    pop ebp
L504eb2:
    ret 
L504eb3:
    mov eax, dword ptr [edx]
L504eb5:
    mov ecx, dword ptr [eax + ecx*4]
L504eb8:
    mov edx, dword ptr [eax + esi*4]
L504ebb:
    mov eax, dword ptr [ebp + 0ch]
L504ebe:
    push 0
L504ec0:
    push ecx
L504ec1:
    push edx
L504ec2:
    push eax
L504ec3:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L504ec8:
    fstp st(0)
L504eca:
    mov ecx, dword ptr [ebp + 01ch]
L504ecd:
    mov eax, dword ptr [ebp + 8]
L504ed0:
    shl esi, 6
L504ed3:
    add esp, 010h
L504ed6:
    add esi, dword ptr [ecx]
L504ed8:
    mov ecx, 010h
L504edd:
    mov edi, eax
L504edf:
    rep movsd dword ptr es:[edi], dword ptr [esi]
L504ee1:
    pop edi
L504ee2:
    pop esi
L504ee3:
    pop ebp
L504ee4:
    ret 
movieobjects_paste_sample_matrix ENDP
END
