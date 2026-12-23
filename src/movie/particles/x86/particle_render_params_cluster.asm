.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN Inverse255:DWORD
.code
PUBLIC DeferredLightParams
DeferredLightParams PROC
 movzx eax,byte ptr [ecx+0bch]
 movss xmm0,dword ptr [Inverse255]
 xorps xmm1,xmm1
 cvtsi2ss xmm1,eax
 mulss xmm1,xmm0
 movss dword ptr [ecx+0c0h],xmm1
 movzx edx,byte ptr [ecx+0bdh]
 xorps xmm1,xmm1
 cvtsi2ss xmm1,edx
 mulss xmm1,xmm0
 movss dword ptr [ecx+0c4h],xmm1
 movzx eax,byte ptr [ecx+0beh]
 xorps xmm1,xmm1
 cvtsi2ss xmm1,eax
 mulss xmm1,xmm0
 movss dword ptr [ecx+0c8h],xmm1
 ret 4
DeferredLightParams ENDP
PUBLIC TrailParams
TrailParams PROC
 push ebp
 mov ebp,esp
 fld dword ptr [ecx+0b8h]
 mov eax,[ebp+8]
 fstp dword ptr [eax+2f4h]
 cmp byte ptr [ecx+0c1h],0
 sete cl
 mov [eax+2f8h],cl
 pop ebp
 ret 4
TrailParams ENDP
PUBLIC DeferredLightRenderFlag
DeferredLightRenderFlag PROC
 push ebp
 mov ebp,esp
 mov eax,[ebp+14h]
 mov byte ptr [eax+404h],1
 pop ebp
 ret 10h
DeferredLightRenderFlag ENDP
END
