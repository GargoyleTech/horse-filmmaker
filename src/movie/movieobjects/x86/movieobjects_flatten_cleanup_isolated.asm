.686p
.model flat
option casemap:none
EXTERN FlattenVtable:BYTE
EXTERN UndoBaseVtable:BYTE
EXTERN PurgeHandles:PROC
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN DataModel:DWORD
EXTERN Unref:PROC
EXTERN OperatorDelete:PROC
EXTERN FlattenCleanup:PROC
.code
PUBLIC FlattenCleanupBody
FlattenCleanupBody PROC
 push edi
 mov edi,ecx
 mov dword ptr [edi],OFFSET FlattenVtable
 mov ecx,[edi+3ch]
 test ecx,ecx
 je short no_copy
 mov eax,[ecx]
 mov edx,[eax]
 push 1
 call edx
no_copy:
 push esi
 lea ecx,[edi+28h]
 mov dword ptr [edi+3ch],0
 call PurgeHandles
 cmp dword ptr [edi+30h],0
 jl short handles_done
 mov eax,[edi+28h]
 test eax,eax
 je short clear_handles
 mov ecx,__imp__g_pMemAlloc
 mov ecx,[ecx]
 mov edx,[ecx]
 push eax
 mov eax,[edx+14h]
 call eax
 mov dword ptr [edi+28h],0
clear_handles:
 mov dword ptr [edi+2ch],0
handles_done:
 cmp dword ptr [DataModel],0
 lea ecx,[edi+14h]
 pop esi
 je short no_unref
 mov edx,[ecx]
 push 0
 push edx
 call Unref
no_unref:
 mov dword ptr [edi],OFFSET UndoBaseVtable
 pop edi
 ret
FlattenCleanupBody ENDP
PUBLIC DestroyFlattenUndo
DestroyFlattenUndo PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,ecx
 call FlattenCleanup
 test byte ptr [ebp+8],1
 je short destroy_done
 push esi
 call OperatorDelete
 add esp,4
destroy_done:
 mov eax,esi
 pop esi
 pop ebp
 ret 4
DestroyFlattenUndo ENDP
END
