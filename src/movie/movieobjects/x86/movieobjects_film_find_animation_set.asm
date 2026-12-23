; CDmeFilmClip::FindAnimationSet, anchored by its generated wrapper.
.686p
.model flat
option casemap:none
EXTERN FindIndex:PROC
EXTERN DataModel:DWORD
EXTERN AnimationSetType:DWORD
.code
PUBLIC FilmFindAnimationSet
FilmFindAnimationSet PROC
 push ebp
 mov ebp,esp
 mov eax,[ebp+8]
 push esi
 push eax
 mov esi,ecx
 call FindIndex
 test eax,eax
 js short no_result
 mov ecx,[esi+158h]
 mov eax,[ecx+eax*4]
 mov ecx,DataModel
 mov edx,[ecx]
 push eax
 mov eax,[edx+48h]
 call eax
 mov esi,eax
 test esi,esi
 je short no_result
 push ecx
 mov ecx,AnimationSetType
 mov eax,esp
 mov [eax],ecx
 mov edx,[esi]
 mov eax,[edx+10h]
 mov ecx,esi
 call eax
 test al,al
 je short no_result
 mov eax,esi
 pop esi
 pop ebp
 ret 4
no_result:
 xor eax,eax
 pop esi
 pop ebp
 ret 4
FilmFindAnimationSet ENDP
END
