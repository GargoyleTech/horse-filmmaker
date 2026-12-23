.686p
.xmm
.model flat
EXTERN particle_manager:DWORD, zero_float:DWORD, one_float:DWORD
.code
PUBLIC sequence_from_model
sequence_from_model PROC
 push ebp
 mov ebp,esp
 sub esp,8
 push ebx
 mov ebx,ecx
 mov eax,[ebx+6ch]
 push esi
 mov esi,[ebp+8]
 mov ecx,[esi+7ch]
 dec ecx
 mov [ebp-4],ebx
 cmp eax,ecx
 jge chosen
 mov ecx,eax
chosen:
 mov edx,[esi+80h]
 lea ecx,[ecx+ecx*4]
 shl ecx,5
 db 083h,07ch,011h,070h,0
 je finish
 mov ecx,particle_manager
 mov ecx,[ecx+13ch]
 mov edx,[ecx]
 push eax
 mov eax,[edx+70h]
 push esi
 call eax
 movss xmm2,dword ptr [ebx+74h]
 movss xmm1,dword ptr [ebx+78h]
 movss xmm4,dword ptr [ebx+7ch]
 movss xmm3,dword ptr [ebx+80h]
 xorps xmm0,xmm0
 ucomiss xmm2,xmm1
 cvtsi2ss xmm0,eax
 lahf
 test ah,44h
 jp interpolate
 subss xmm0,xmm1
 comiss xmm0,zero_float
 jb smaller
 movaps xmm0,xmm3
 jmp result
smaller:
 movaps xmm0,xmm4
 jmp result
interpolate:
 subss xmm1,xmm2
 subss xmm0,xmm2
 divss xmm0,xmm1
 xorps xmm1,xmm1
 comiss xmm1,xmm0
 ja clamp
 movss xmm1,one_float
 comiss xmm0,xmm1
 jbe lerp
clamp:
 movaps xmm0,xmm1
lerp:
 subss xmm3,xmm4
 mulss xmm0,xmm3
 addss xmm0,xmm4
result:
 push edi
 xor edi,edi
 mov [ebp+8],edi
 cmp [esi+44h],edi
 jle loopdone
 jmp loopstart
 db 08dh,0a4h,024h,0,0,0,0,090h
loopstart:
 mov ecx,[ebx+70h]
 mov ebx,[esi+ecx*4+0f8h]
 mov eax,edi
 cdq
 and edx,3
 add eax,edx
 mov edx,edi
 mov edi,[esi+ecx*4+158h]
 sar eax,2
 imul edi,eax
 and edx,3
 add edi,edx
 lea edi,[ebx+edi*4]
 mov ebx,[ebp-4]
 cmp byte ptr [ebx+84h],0
 mov [ebp-8],edi
 je no_initial
 mov edi,[esi+ecx*4+218h]
 imul edi,eax
 add edi,edx
 mov edx,[esi+ecx*4+1b8h]
 mulss xmm0,dword ptr [edx+edi*4]
 mov edi,[ebp-8]
no_initial:
 cmp byte ptr [ebx+85h],0
 je no_current
 mulss xmm0,dword ptr [edi]
no_current:
 mov eax,1
 shl eax,cl
 test eax,4800h
 je write_float
 cvttss2si ecx,xmm0
 xorps xmm1,xmm1
 cvtsi2ss xmm1,ecx
 movss dword ptr [edi],xmm1
 jmp next_particle
write_float:
 movss dword ptr [edi],xmm0
next_particle:
 mov edi,[ebp+8]
 inc edi
 mov [ebp+8],edi
 cmp edi,[esi+44h]
 jl loopstart
loopdone:
 pop edi
finish:
 pop esi
 pop ebx
 mov esp,ebp
 pop ebp
 ret 0ch
sequence_from_model ENDP
END

