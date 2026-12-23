.686p
.model flat
OPTION CASEMAP:NONE
EXTERN LayerName:DWORD, CreateLayer:NEAR
.code
PUBLIC create_temp_layer
create_temp_layer PROC
 push esi
 push edi
 push 0
 push -1
 push OFFSET LayerName
 mov edi, ecx
 call CreateLayer
 mov esi, eax
 add esp, 0ch
 test esi, esi
 je done
 mov eax, dword ptr [esi]
 mov edx, dword ptr [eax+0b8h]
 push edi
 mov ecx, esi
 call edx
 mov eax, esi
done:
 pop edi
 pop esi
 ret
create_temp_layer ENDP
END
