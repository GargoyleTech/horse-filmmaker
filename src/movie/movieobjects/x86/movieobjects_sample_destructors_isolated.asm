.686p
.model flat
option casemap:none
EXTERN BaseVtable:BYTE
EXTERN VectorDtor:PROC
EXTERN OperatorDelete:PROC
.code
PUBLIC DestroyLogLayerSampleData
DestroyLogLayerSampleData PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,ecx
 lea ecx,[esi+18h]
 mov dword ptr [esi],OFFSET BaseVtable
 call VectorDtor
 lea ecx,[esi+4]
 call VectorDtor
 test byte ptr [ebp+8],1
 je short base_done
 push esi
 call OperatorDelete
 add esp,4
base_done:
 mov eax,esi
 pop esi
 pop ebp
 ret 4
DestroyLogLayerSampleData ENDP
PUBLIC DestroyTypedLogLayerSampleData
DestroyTypedLogLayerSampleData PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,ecx
 lea ecx,[esi+2ch]
 call VectorDtor
 lea ecx,[esi+18h]
 mov dword ptr [esi],OFFSET BaseVtable
 call VectorDtor
 lea ecx,[esi+4]
 call VectorDtor
 test byte ptr [ebp+8],1
 je short typed_done
 push esi
 call OperatorDelete
 add esp,4
typed_done:
 mov eax,esi
 pop esi
 pop ebp
 ret 4
DestroyTypedLogLayerSampleData ENDP
END
