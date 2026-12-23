.686p
.model flat
option casemap:none
EXTERN DataModel:DWORD
EXTERN SelectionToChild:PROC
EXTERN SelectionFromChild:PROC
EXTERN SetBool:PROC
EXTERN SetInt:PROC
EXTERN StackRemove:PROC
EXTERN StackAdd:PROC
EXTERN ParentClip:PROC
EXTERN StackOptimize:PROC
EXTERN OperateChannels:PROC
EXTERN RemoveChannels:PROC
EXTERN FlattenLayers:PROC
EXTERN SecurityCookie:DWORD
EXTERN BaseTransform:PROC
EXTERN MatrixAngles:PROC
EXTERN @__security_check_cookie@4:PROC
.code
PUBLIC ClipSelectionToChild
ClipSelectionToChild PROC
 push ebp
 mov ebp,esp
 mov eax,[ecx+78h]
 mov ecx,DataModel
 mov edx,[ecx]
 mov edx,[edx+48h]
 push eax
 call edx
 test eax,eax
 je short to_end
 mov ecx,eax
 pop ebp
 jmp SelectionToChild
to_end:
 pop ebp
 ret 8
ClipSelectionToChild ENDP
PUBLIC ClipSelectionFromChild
ClipSelectionFromChild PROC
 push ebp
 mov ebp,esp
 mov eax,[ecx+78h]
 mov ecx,DataModel
 mov edx,[ecx]
 mov edx,[edx+48h]
 push eax
 call edx
 test eax,eax
 je short from_end
 mov ecx,eax
 pop ebp
 jmp SelectionFromChild
from_end:
 pop ebp
 ret 8
ClipSelectionFromChild ENDP
PUBLIC IntCurveSetEdge
IntCurveSetEdge PROC
 push ebp
 mov ebp,esp
 push ecx
 push esi
 push edi
 mov esi,ecx
 mov ecx,[esi+78h]
 lea eax,[ebp-4]
 push eax
 mov byte ptr [ebp-4],1
 call SetBool
 mov edi,[ebp+8]
 lea ecx,[ebp+0ch]
 push ecx
 mov ecx,[esi+edi*8+80h]
 call SetBool
 mov edx,[ebp+10h]
 mov ecx,[esi+edi*8+90h]
 push edx
 call SetInt
 mov ecx,[esi+edi*8+0a0h]
 lea eax,[ebp+14h]
 push eax
 call SetInt
 pop edi
 pop esi
 mov esp,ebp
 pop ebp
 ret 10h
IntCurveSetEdge ENDP
PUBLIC ClipStackBuild
ClipStackBuild PROC
 push ebp
 mov ebp,esp
 push esi
 push edi
 mov edi,ecx
 call StackRemove
 mov esi,[ebp+8]
 test esi,esi
 je short stack_done
stack_loop:
 push esi
 mov ecx,edi
 call StackAdd
 mov ecx,esi
 call ParentClip
 mov esi,eax
 test esi,esi
 jne short stack_loop
stack_done:
 pop edi
 pop esi
 pop ebp
 ret 4
ClipStackBuild ENDP
PUBLIC ClipStackGetTimeScale
ClipStackGetTimeScale PROC
 push esi
 mov esi,ecx
 cmp byte ptr [esi+28h],0
 jne short scale_ready
 call StackOptimize
scale_ready:
 fld qword ptr [esi+20h]
 pop esi
 ret
ClipStackGetTimeScale ENDP
PUBLIC CompleteModification
CompleteModification PROC
 push esi
 mov esi,ecx
 mov eax,[esi+4]
 push edi
 push eax
 call OperateChannels
 mov ecx,[esi+4]
 xor edi,edi
 push edi
 push ecx
 mov ecx,esi
 call RemoveChannels
 mov edx,[esi+4]
 push edx
 mov ecx,esi
 call FlattenLayers
 mov [esi+4],edi
 mov [esi+58h],edi
 mov [esi+5ch],edi
 mov [esi+6ch],edi
 pop edi
 pop esi
 ret
CompleteModification ENDP
PUBLIC ConstraintBaseWorldValues
ConstraintBaseWorldValues PROC
 push ebp
 mov ebp,esp
 sub esp,38h
 mov eax,SecurityCookie
 xor eax,ebp
 mov [ebp-4],eax
 push esi
 mov esi,[ebp+8]
 push edi
 mov edi,[ebp+0ch]
 lea eax,[ebp-34h]
 push eax
 call BaseTransform
 lea ecx,[ebp-38h]
 push ecx
 push esi
 lea edx,[ebp-34h]
 push edi
 push edx
 call MatrixAngles
 mov ecx,[ebp-4]
 add esp,10h
 pop edi
 xor ecx,ebp
 pop esi
 call @__security_check_cookie@4
 mov esp,ebp
 pop ebp
 ret 8
ConstraintBaseWorldValues ENDP
END
