.686p
.xmm
.model flat
option casemap:none
EXTERN UpdateSelection:PROC
EXTERN VectorDtor:PROC
EXTERN OperatorDelete:PROC
EXTERN UndoBaseVtable:BYTE
EXTERN RefreshLayerReferences:PROC
EXTERN DataModel:DWORD
.code
PUBLIC UndoTimeSelection0
UndoTimeSelection0 PROC
 mov eax,ecx
 mov ecx,[eax+14h]
 test ecx,ecx
 je short undo0_done
 movzx edx,byte ptr [eax+9eh]
 push edx
 movzx edx,byte ptr [eax+9dh]
 push edx
 movzx edx,byte ptr [eax+9ch]
 push edx
 mov edx,[eax+98h]
 push edx
 mov edx,[eax+94h]
 push edx
 lea edx,[eax+70h]
 push edx
 lea edx,[eax+5ch]
 push edx
 add eax,84h
 push eax
 call UpdateSelection
undo0_done:
 ret
UndoTimeSelection0 ENDP
PUBLIC UndoTimeSelection1
UndoTimeSelection1 PROC
 mov eax,ecx
 mov ecx,[eax+14h]
 test ecx,ecx
 je short undo1_done
 movzx edx,byte ptr [eax+5ah]
 push edx
 movzx edx,byte ptr [eax+59h]
 push edx
 movzx edx,byte ptr [eax+58h]
 push edx
 mov edx,[eax+54h]
 push edx
 mov edx,[eax+50h]
 push edx
 lea edx,[eax+2ch]
 push edx
 lea edx,[eax+18h]
 push edx
 add eax,40h
 push eax
 call UpdateSelection
undo1_done:
 ret
UndoTimeSelection1 ENDP
PUBLIC DestroyUndoTimeSelection
DestroyUndoTimeSelection PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,ecx
 lea ecx,[esi+70h]
 call VectorDtor
 lea ecx,[esi+5ch]
 call VectorDtor
 lea ecx,[esi+2ch]
 call VectorDtor
 lea ecx,[esi+18h]
 call VectorDtor
 test byte ptr [ebp+8],1
 mov dword ptr [esi],OFFSET UndoBaseVtable
 je short undo_delete_done
 push esi
 call OperatorDelete
 add esp,4
undo_delete_done:
 mov eax,esi
 pop esi
 pop ebp
 ret 4
DestroyUndoTimeSelection ENDP
PUBLIC UndoFlattenLayers1
UndoFlattenLayers1 PROC
 push esi
 mov esi,ecx
 call RefreshLayerReferences
 mov ecx,DataModel
 mov eax,[ecx]
 mov edx,[esi+14h]
 mov eax,[eax+48h]
 push edx
 call eax
 mov ecx,[esi+20h]
 mov edx,[eax]
 movss xmm0,dword ptr [esi+18h]
 mov edx,[edx+0e4h]
 push ecx
 mov ecx,[esi+1ch]
 push ecx
 push ecx
 mov ecx,eax
 movss dword ptr [esp],xmm0
 call edx
 pop esi
 ret
UndoFlattenLayers1 ENDP
END
