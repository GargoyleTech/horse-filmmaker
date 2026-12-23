; Reconstructed particle operator.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN vector_origin_z:DWORD
EXTERN vector_origin:QWORD
EXTERN get_transform:NEAR
EXTERN vector_transform:NEAR
EXTERN set_control_point:NEAR
EXTERN check_cookie:NEAR
.code
PUBLIC particle_single_cp_position_64f710
particle_single_cp_position_64f710 PROC
 push ebp
 mov ebp, esp
 sub esp, 040h
 mov eax, dword ptr [security_cookie]
 xor eax, ebp
 mov dword ptr [ebp - 4], eax
 mov eax, dword ptr [ebp + 010h]
 push esi
 mov esi, ecx
 cmp byte ptr [esi + 06dh], 0
 push edi
 mov edi, dword ptr [ebp + 8]
 je short L64f738
 cmp byte ptr [eax], 0
 jne short L64f793
 mov byte ptr [eax], 1
L64f738:
 cmp byte ptr [esi + 06ch], 0
 jne short L64f784
 mov ecx, dword ptr [esi + 080h]
 lea eax, [ebp - 034h]
 push eax
 push ecx
 mov ecx, edi
 call get_transform
 mov edx, dword ptr [vector_origin_z]
 movq xmm0, qword ptr [vector_origin]
 lea eax, [ebp - 040h]
 push eax
 lea ecx, [ebp - 034h]
 mov dword ptr [ebp - 038h], edx
 push ecx
 lea edx, [esi + 074h]
 push edx
 movq qword ptr [ebp - 040h], xmm0
 call vector_transform
 mov ecx, dword ptr [esi + 070h]
 add esp, 0ch
 lea eax, [ebp - 040h]
 push eax
 push ecx
 jmp short L64f78c
L64f784:
 mov eax, dword ptr [esi + 070h]
 lea edx, [esi + 074h]
 push edx
 push eax
L64f78c:
 mov ecx, edi
 call set_control_point
L64f793:
 mov ecx, dword ptr [ebp - 4]
 pop edi
 xor ecx, ebp
 pop esi
 call check_cookie
 mov esp, ebp
 pop ebp
 ret 0ch
particle_single_cp_position_64f710 ENDP
END
