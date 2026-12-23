.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ??$Interpolate@VColor@@@@YA?AVColor@@MABV0@0W4LogComponents_t@@@Z:NEAR
EXTERN ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z:NEAR
EXTERN movieobjects_paste_default_color:DWORD
EXTERN movieobjects_paste_default_color_guard:DWORD
.code
PUBLIC movieobjects_paste_sample_color
movieobjects_paste_sample_color PROC
L504be0:
    push ebp
L504be1:
    mov ebp, esp
L504be3:
    mov edx, dword ptr [ebp + 018h]
L504be6:
    push ebx
L504be7:
    push esi
L504be8:
    mov esi, dword ptr [edx + 0ch]
L504beb:
    xor ebx, ebx
L504bed:
    cmp esi, ebx
L504bef:
    jne short L504c23
L504bf1:
    mov eax, 1
L504bf6:
    test byte ptr [movieobjects_paste_default_color_guard], al
L504bfc:
    jne short L504c0a
L504bfe:
    or dword ptr [movieobjects_paste_default_color_guard], eax
L504c04:
    mov dword ptr [movieobjects_paste_default_color], ebx
L504c0a:
    mov eax, dword ptr [ebp + 8]
L504c0d:
    mov dword ptr [movieobjects_paste_default_color], 0ff000000h
L504c17:
    mov ecx, dword ptr [movieobjects_paste_default_color]
L504c1d:
    pop esi
L504c1e:
    mov dword ptr [eax], ecx
L504c20:
    pop ebx
L504c21:
    pop ebp
L504c22:
    ret 
L504c23:
    mov ecx, dword ptr [ebp + 010h]
L504c26:
    cmp ecx, ebx
L504c28:
    jge short L504c3a
L504c2a:
    mov edx, dword ptr [ebp + 01ch]
L504c2d:
    mov eax, dword ptr [edx]
L504c2f:
    mov ecx, dword ptr [eax]
L504c31:
    mov eax, dword ptr [ebp + 8]
L504c34:
    pop esi
L504c35:
    mov dword ptr [eax], ecx
L504c37:
    pop ebx
L504c38:
    pop ebp
L504c39:
    ret 
L504c3a:
    mov eax, dword ptr [ebp + 014h]
L504c3d:
    cmp eax, esi
L504c3f:
    jl short L504c53
L504c41:
    mov edx, dword ptr [ebp + 01ch]
L504c44:
    mov eax, dword ptr [edx]
L504c46:
    mov ecx, dword ptr [eax + esi*4 - 4]
L504c4a:
    mov eax, dword ptr [ebp + 8]
L504c4d:
    pop esi
L504c4e:
    mov dword ptr [eax], ecx
L504c50:
    pop ebx
L504c51:
    pop ebp
L504c52:
    ret 
L504c53:
    push edi
L504c54:
    lea esi, [eax*4]
L504c5b:
    mov eax, dword ptr [edx]
L504c5d:
    db 08bh, 014h, 030h
L504c60:
    lea edi, [ecx*4]
L504c67:
    db 08bh, 004h, 007h
L504c6a:
    mov ecx, dword ptr [ebp + 0ch]
L504c6d:
    push ebx
L504c6e:
    push edx
L504c6f:
    push eax
L504c70:
    push ecx
L504c71:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L504c76:
    fstp dword ptr [ebp + 018h]
L504c79:
    mov edx, dword ptr [ebp + 01ch]
L504c7c:
    mov eax, dword ptr [edx]
L504c7e:
    movss xmm0, dword ptr [ebp + 018h]
L504c83:
    add esp, 010h
L504c86:
    push 7
L504c88:
    add esi, eax
L504c8a:
    push esi
L504c8b:
    mov esi, dword ptr [ebp + 8]
L504c8e:
    add edi, eax
L504c90:
    push edi
L504c91:
    push ecx
L504c92:
    movss dword ptr [esp], xmm0
L504c97:
    push esi
L504c98:
    call ??$Interpolate@VColor@@@@YA?AVColor@@MABV0@0W4LogComponents_t@@@Z
L504c9d:
    add esp, 014h
L504ca0:
    pop edi
L504ca1:
    mov eax, esi
L504ca3:
    pop esi
L504ca4:
    pop ebx
L504ca5:
    pop ebp
L504ca6:
    ret 
movieobjects_paste_sample_color ENDP
END
