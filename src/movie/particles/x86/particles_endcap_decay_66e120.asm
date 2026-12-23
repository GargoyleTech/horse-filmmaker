.686p
.xmm
.model flat
EXTERN four_zeros:OWORD
.code
PUBLIC endcap_decay
endcap_decay PROC
 push ebp
 mov ebp, esp
 mov eax, dword ptr [ebp + 8]
 sub esp, 010h
 cmp byte ptr [eax + 071h], 0
 je L66e26e
 movss xmm0, dword ptr [eax + 034h]
 subss xmm0, dword ptr [eax + 038h]
 mov edx, dword ptr [eax + 030h]
 mov ecx, dword ptr [eax + 015ch]
 xorps xmm2, xmm2
 movss xmm2, xmm0
 add edx, edx
 movaps xmm0, xmm2
 movss xmm2, dword ptr [eax + 038h]
 push edi
 mov edi, dword ptr [eax + 0fch]
 add edx, edx
 shr ecx, 2
 movaps xmm1, xmm2
 shufps xmm0, xmm0, 0
 shufps xmm1, xmm1, 0
 mov dword ptr [ebp - 010h], edi
 test edx, edx
 jle L66e26d
 dec edx
 shl ecx, 4
 shr edx, 2
 inc edx
 push esi
 subps xmm0, xmm1
 movaps xmm2, xmm0
 mov dword ptr [ebp - 8], ecx
 mov esi, 2
 mov dword ptr [ebp - 4], edx
 jmp L66e1a0
 db 08dh,0a4h,024h,0,0,0,0
 db 08dh,064h,024h,0
L66e1a0:
 movaps xmm0, xmmword ptr [edi]
 movaps xmm1, xmm0
 cmpleps xmm0, four_zeros
 cmpleps xmm1, xmm2
 orps xmm1, xmm0
 movmskps ecx, xmm1
 mov dword ptr [ebp + 8], ecx
 test ecx, ecx
 je L66e257
 test cl, 1
 je L66e1e9
 mov edx, dword ptr [eax + 0390h]
 mov edi, dword ptr [eax + 0394h]
 lea ecx, [esi - 2]
 and ecx, 0ffffffh
 mov dword ptr [edi + edx*4], ecx
 inc dword ptr [eax + 0390h]
 mov ecx, dword ptr [ebp + 8]
L66e1e9:
 test cl, 2
 je L66e20f
 mov edx, dword ptr [eax + 0390h]
 mov edi, dword ptr [eax + 0394h]
 lea ecx, [esi - 1]
 and ecx, 0ffffffh
 mov dword ptr [edi + edx*4], ecx
 inc dword ptr [eax + 0390h]
 mov ecx, dword ptr [ebp + 8]
L66e20f:
 test cl, 4
 je L66e234
 mov edx, dword ptr [eax + 0390h]
 mov edi, dword ptr [eax + 0394h]
 mov ecx, esi
 and ecx, 0ffffffh
 mov dword ptr [edi + edx*4], ecx
 inc dword ptr [eax + 0390h]
 mov ecx, dword ptr [ebp + 8]
L66e234:
 test cl, 8
 je L66e257
 mov edx, dword ptr [eax + 0390h]
 mov edi, dword ptr [eax + 0394h]
 lea ecx, [esi + 1]
 and ecx, 0ffffffh
 mov dword ptr [edi + edx*4], ecx
 inc dword ptr [eax + 0390h]
L66e257:
 mov edi, dword ptr [ebp - 010h]
 add edi, dword ptr [ebp - 8]
 add esi, 4
 dec dword ptr [ebp - 4]
 mov dword ptr [ebp - 010h], edi
 jne L66e1a0
 pop esi
L66e26d:
 pop edi
L66e26e:
 mov esp, ebp
 pop ebp
 ret 0ch
endcap_decay ENDP
END
