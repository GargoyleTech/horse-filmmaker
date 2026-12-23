.686p
.model flat
option casemap:none
EXTERN AddNull:PROC
EXTERN Serialize:PROC
EXTERN FindKeyRange:PROC
.code
PUBLIC RecordingSetPresetValue
RecordingSetPresetValue PROC
 push ebp
 mov ebp,esp
 mov ecx,[ecx+4]
 xor edx,edx
 cmp ecx,edx
 je short preset_exit
 mov eax,[ebp+8]
 mov eax,[eax+0c4h]
 cmp eax,-1
 je short preset_exit
 imul eax,eax,150h
 add eax,[ecx+40h]
 mov ecx,[ebp+10h]
 push edi
 mov edi,[ebp+0ch]
 mov [eax+13ch],edi
 mov [eax+140h],ecx
 cmp edi,edx
 je short preset_pop
 movzx ecx,word ptr [edi+10h]
 and ecx,1fh
 add ecx,-0fh
 cmp ecx,0dh
 jbe short preset_pop
 push esi
 lea esi,[eax+10ch]
 mov ecx,esi
 mov [esi+0ch],edx
 mov [esi+10h],edx
 mov byte ptr [esi+14h],dl
 mov [esi+20h],edx
 mov dword ptr [esi+1ch],0ffffffffh
 call AddNull
 push esi
 mov ecx,edi
 call Serialize
 pop esi
preset_pop:
 pop edi
preset_exit:
 pop ebp
 ret 0ch
RecordingSetPresetValue ENDP
PUBLIC LogRemoveKeysInsideRange
LogRemoveKeysInsideRange PROC
 push ebp
 mov ebp,esp
 push ecx
 cmp byte ptr [ebp+10h],0
 push esi
 mov esi,ecx
 je short key_range
 mov eax,[ebp+8]
 cmp eax,80000001h
 je short next_edge
 mov edx,[esi]
 push 0
 push eax
 mov eax,[edx+7ch]
 call eax
next_edge:
 mov eax,[ebp+0ch]
 cmp eax,7fffffffh
 je short key_range
 mov edx,[esi]
 push 0
 push eax
 mov eax,[edx+7ch]
 mov ecx,esi
 call eax
key_range:
 mov eax,[ebp+0ch]
 mov ecx,[ebp+8]
 lea edx,[ebp+10h]
 push edx
 lea edx,[ebp-4]
 push edx
 dec eax
 inc ecx
 push eax
 push ecx
 mov ecx,esi
 call FindKeyRange
 mov eax,[ebp+10h]
 test eax,eax
 jle short key_done
 mov edx,[esi]
 mov edx,[edx+8ch]
 push eax
 mov eax,[ebp-4]
 push eax
 mov ecx,esi
 call edx
key_done:
 pop esi
 mov esp,ebp
 pop ebp
 ret 0ch
LogRemoveKeysInsideRange ENDP
END
