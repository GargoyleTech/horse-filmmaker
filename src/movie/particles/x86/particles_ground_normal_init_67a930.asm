.686p
.xmm
.model flat
EXTERN invalid_vec:DWORD, basis_quaternion:PROC
.code
PUBLIC ground_normal_init
ground_normal_init PROC
 push ebp
 mov ebp, esp
 movss xmm0, invalid_vec
 sub esp, 034h
 push esi
 mov esi, dword ptr [ebp + 0ch]
 movss dword ptr [esi], xmm0
 movss xmm0, invalid_vec+4
 movss dword ptr [esi + 4], xmm0
 movss xmm0, invalid_vec+8
 push edi
 mov edi, dword ptr [ebp + 8]
 movss dword ptr [esi + 8], xmm0
 fld dword ptr [edi + 034h]
 fstp dword ptr [esi + 02ch]
 mov eax, dword ptr [ecx + 0104h]
 mov ecx, dword ptr [edi + 07ch]
 dec ecx
 mov edx, eax
 cmp eax, ecx
 jl L67a97c
 mov edx, ecx
L67a97c:
 mov edi, dword ptr [edi + 080h]
 lea edx, [edx + edx*4]
 shl edx, 5
 movss xmm0, dword ptr [edi + edx + 018h]
 lea edx, [edi + edx + 018h]
 movss dword ptr [ebp - 024h], xmm0
 movss xmm0, dword ptr [edx + 4]
 movss dword ptr [ebp - 020h], xmm0
 movss xmm0, dword ptr [edx + 8]
 movss dword ptr [ebp - 01ch], xmm0
 mov edx, eax
 cmp eax, ecx
 jl L67a9b3
 mov edx, ecx
L67a9b3:
 lea edx, [edx + edx*4]
 shl edx, 5
 movss xmm0, dword ptr [edi + edx + 030h]
 lea edx, [edi + edx + 030h]
 movss dword ptr [ebp - 018h], xmm0
 movss xmm0, dword ptr [edx + 4]
 movss dword ptr [ebp - 014h], xmm0
 movss xmm0, dword ptr [edx + 8]
 movss dword ptr [ebp - 010h], xmm0
 cmp eax, ecx
 jl L67a9e2
 mov eax, ecx
L67a9e2:
 lea eax, [eax + eax*4]
 shl eax, 5
 movss xmm0, dword ptr [edi + eax + 024h]
 lea eax, [edi + eax + 024h]
 movss dword ptr [ebp - 0ch], xmm0
 movss xmm0, dword ptr [eax + 4]
 lea ecx, [ebp - 034h]
 push ecx
 movss dword ptr [ebp - 8], xmm0
 movss xmm0, dword ptr [eax + 8]
 lea edx, [ebp - 0ch]
 push edx
 lea eax, [ebp - 018h]
 push eax
 lea ecx, [ebp - 024h]
 push ecx
 movss dword ptr [ebp - 4], xmm0
 call basis_quaternion
 movq xmm0, qword ptr [ebp - 034h]
 movq xmm1, qword ptr [ebp - 02ch]
 add esp, 010h
 movq qword ptr [esi + 0ch], xmm0
 movq qword ptr [esi + 01ch], xmm0
 pop edi
 movq qword ptr [esi + 014h], xmm1
 movq qword ptr [esi + 024h], xmm1
 pop esi
 mov esp, ebp
 pop ebp
 ret 8
ground_normal_init ENDP
END

