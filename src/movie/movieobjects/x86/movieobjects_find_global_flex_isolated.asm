; CDmeGameModel::FindGlobalFlexControllerByName.
.686p
.model flat
option casemap:none
EXTERN DataModel:DWORD
EXTERN ControllerType:DWORD
.code
PUBLIC FindGlobalFlexControllerByName
FindGlobalFlexControllerByName PROC
 push ebp
 mov ebp,esp
 push ecx
 mov edx,[ebp+8]
 push ebx
 push esi
 push edi
 mov ebx,ecx
 mov ecx,DataModel
 mov eax,[ecx]
 mov eax,[eax+0c8h]
 push edx
 lea edx,[ebp+8]
 push edx
 call eax
 mov eax,[ebx+0ach]
 xor edi,edi
 mov [ebp-4],eax
 test eax,eax
 jle short not_found
next_item:
 mov ecx,[ebx+0a0h]
 mov eax,[ecx+edi*4]
 mov ecx,DataModel
 mov edx,[ecx]
 push eax
 mov eax,[edx+48h]
 call eax
 mov esi,eax
 test esi,esi
 je short advance
 push ecx
 mov ecx,ControllerType
 mov eax,esp
 mov [eax],ecx
 mov edx,[esi]
 mov eax,[edx+10h]
 mov ecx,esi
 call eax
 test al,al
 je short advance
 lea eax,[esi-4]
 test eax,eax
 je short advance
 mov ecx,[eax+18h]
 cmp ecx,[ebp+8]
 je short finish
advance:
 inc edi
 cmp edi,[ebp-4]
 jl short next_item
not_found:
 xor eax,eax
finish:
 pop edi
 pop esi
 pop ebx
 mov esp,ebp
 pop ebp
 ret 4
FindGlobalFlexControllerByName ENDP
END
