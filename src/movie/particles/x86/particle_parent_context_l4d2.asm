.686p
.xmm
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC ParentParticlesInitializeContext
ParentParticlesInitializeContext PROC
 push ebp
 mov ebp,esp
 mov eax,[ebp+0ch]
 xorps xmm0,xmm0
 movss dword ptr [eax],xmm0
 pop ebp
 ret 8
ParentParticlesInitializeContext ENDP
END
