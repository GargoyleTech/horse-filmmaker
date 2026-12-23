.686p
.model flat
option casemap:none
EXTERN Channels:DWORD
EXTERN ChannelRight:DWORD
EXTERN ChannelLeft:DWORD
EXTERN TransformType:DWORD
EXTERN RightValue:BYTE
EXTERN GetChannel:PROC
EXTERN FindTarget:PROC
EXTERN GetDag:PROC
EXTERN HasAttribute:PROC
.code
PUBLIC GetTargetAttributeForControl
GetTargetAttributeForControl PROC
 push ebp
 mov ebp,esp
 mov ecx,[ebp+8]
 test ecx,ecx
 jne short attr_control
 xor eax,eax
 pop ebp
 ret
attr_control:
 mov eax,[ebp+0ch]
 mov eax,Channels[eax*4]
 push eax
 call GetChannel
 push eax
 call FindTarget
 add esp,4
 pop ebp
 ret
GetTargetAttributeForControl ENDP
PUBLIC GetTargetElementForControl
GetTargetElementForControl PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,[ebp+8]
 test esi,esi
 je short check_attribute
 push ecx
 mov ecx,TransformType
 mov eax,esp
 mov [eax],ecx
 mov edx,[esi]
 mov eax,[edx+10h]
 mov ecx,esi
 call eax
 test al,al
 je short check_attribute
 mov ecx,esi
 pop esi
 pop ebp
 jmp GetDag
check_attribute:
 push 0
 push OFFSET RightValue
 mov ecx,esi
 call HasAttribute
 test al,al
 je short left_default
 test esi,esi
 je short not_found
 mov ecx,ChannelLeft
 push ecx
 mov ecx,esi
 call GetChannel
 push eax
 call FindTarget
 add esp,4
 test eax,eax
 jne short found
 mov edx,ChannelRight
 push edx
lookup_channel:
 mov ecx,esi
 call GetChannel
 push eax
 call FindTarget
 add esp,4
 test eax,eax
 je short not_found
found:
 mov eax,[eax+8]
 pop esi
 pop ebp
 ret
left_default:
 test esi,esi
 je short not_found
 mov eax,Channels
 push eax
 jmp short lookup_channel
not_found:
 xor eax,eax
 pop esi
 pop ebp
 ret
GetTargetElementForControl ENDP
END
