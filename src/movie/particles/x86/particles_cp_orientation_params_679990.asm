.686p
.xmm
.model flat
.code
PUBLIC cp_orientation_params
cp_orientation_params PROC
 mov eax, dword ptr [ecx + 070h]
 cmp eax, 03fh
 jg L6799a5
 test eax, eax
 jns L6799a0
 xor edx, edx
 jmp L6799ae
L6799a0:
 cmp eax, 03fh
 jle L6799ac
L6799a5:
 mov edx, 03fh
 jmp L6799ae
L6799ac:
 mov edx, eax
L6799ae:
 mov eax, dword ptr [ecx + 074h]
 mov dword ptr [ecx + 070h], edx
 cmp eax, 03fh
 jg L6799d2
 test eax, eax
 jns L6799cd
 xor eax, eax
 cmp eax, edx
 mov dword ptr [ecx + 074h], eax
 setne al
 mov byte ptr [ecx + 06dh], al
 ret 4
L6799cd:
 cmp eax, 03fh
 jle L6799d7
L6799d2:
 mov eax, 03fh
L6799d7:
 cmp eax, edx
 mov dword ptr [ecx + 074h], eax
 setne al
 mov byte ptr [ecx + 06dh], al
 ret 4
cp_orientation_params ENDP
END
