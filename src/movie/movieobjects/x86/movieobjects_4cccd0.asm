.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD
.code
PUBLIC finish_recording_callbacks
finish_recording_callbacks PROC
    push ebp
    mov ebp, esp
    sub esp, 8
    push edi
    mov edi, dword ptr [ebp + 8]
    test edi, edi
    je near ptr L104ccd65
    cmp dword ptr [edi + 070h], 0
    je near ptr L104ccd65
    mov ecx, dword ptr [DataModel]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f4h]
    call edx
    mov ecx, dword ptr [DataModel]
    mov byte ptr [ebp - 4], al
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0f0h]
    push 0
    call edx
    mov eax, dword ptr [edi + 04ch]
    test eax, eax
    jle L104ccd51
    push ebx
    push esi
    xor esi, esi
    mov ebx, eax
    mov edi, edi
L104ccd20:
    mov eax, dword ptr [edi + 040h]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [esi + eax]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    je L104ccd46
    add eax, -4
    je L104ccd46
    push eax
    mov eax, dword ptr [edi + 070h]
    call eax
    add esp, 4
L104ccd46:
    add esi, 0150h
    dec ebx
    jne L104ccd20
    pop esi
    pop ebx
L104ccd51:
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 4]
    mov edx, dword ptr [edx + 0f0h]
    push eax
    call edx
L104ccd65:
    pop edi
    mov esp, ebp
    pop ebp
    ret 
finish_recording_callbacks ENDP
END
