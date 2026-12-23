; Wrapper-anchored MovieObjects methods.
.686p
.xmm
.model flat
option casemap:none
.code
PUBLIC FilmRemoteMaterial
FilmRemoteMaterial PROC
 cmp dword ptr [ecx+1d8h],0
 jne short rm_present
 xor eax,eax
 ret
rm_present:
 mov ecx,[ecx+1d8h]
 mov eax,[ecx]
 mov edx,[eax+5ch]
 jmp edx
FilmRemoteMaterial ENDP
PUBLIC FilmRemoteTexCoords
FilmRemoteTexCoords PROC
 push ebp
 mov ebp,esp
 cmp dword ptr [ecx+1d8h],0
 jne short tc_present
 xorps xmm0,xmm0
 mov eax,[ebp+8]
 mov ecx,[ebp+0ch]
 movss dword ptr [eax],xmm0
 movss dword ptr [ecx],xmm0
 pop ebp
 ret 8
tc_present:
 mov ecx,[ecx+1d8h]
 mov edx,[ecx]
 mov edx,[edx+64h]
 pop ebp
 jmp edx
FilmRemoteTexCoords ENDP
PUBLIC DestroySampleCopy
DestroySampleCopy PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,[ebp+8]
 mov ecx,[esi]
 test ecx,ecx
 je short sc_clear
 mov eax,[ecx]
 mov edx,[eax]
 push 1
 call edx
sc_clear:
 mov dword ptr [esi],0
 pop esi
 pop ebp
 ret
DestroySampleCopy ENDP
END
