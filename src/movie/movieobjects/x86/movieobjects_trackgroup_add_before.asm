; CDmeTrackGroup::AddTrackBefore; direct SWIG wrapper call at RVA 837f18.
.686p
.model flat
option casemap:none
EXTERN TrackIndex:PROC
EXTERN ElementHandle:PROC
EXTERN InsertBefore:PROC
.code
PUBLIC TrackGroupAddTrackBefore
TrackGroupAddTrackBefore PROC
 push ebp
 mov ebp,esp
 push ebx
 mov ebx,[ebp+8]
 push edi
 push ebx
 mov edi,ecx
 call TrackIndex
 test eax,eax
 jns short done
 mov eax,[ebp+0ch]
 push esi
 test eax,eax
 je short append_index
 push eax
 mov ecx,edi
 call TrackIndex
 mov esi,eax
 jmp short check_index
append_index:
 mov esi,[edi+68h]
check_index:
 test esi,esi
 js short pop_esi
 test ebx,ebx
 je short null_handle
 mov ecx,ebx
 call ElementHandle
 mov [ebp+8],eax
 lea eax,[ebp+8]
 push eax
 push esi
 lea ecx,[edi+5ch]
 call InsertBefore
 pop esi
 pop edi
 pop ebx
 pop ebp
 ret 8
null_handle:
 lea eax,[ebp+8]
 push eax
 push esi
 lea ecx,[edi+5ch]
 mov dword ptr [ebp+8],0ffffffffh
 call InsertBefore
pop_esi:
 pop esi
done:
 pop edi
 pop ebx
 pop ebp
 ret 8
TrackGroupAddTrackBefore ENDP
END
