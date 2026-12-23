.686p
.model flat
OPTION CASEMAP:NONE
EXTERN __allshl:NEAR
.code
PUBLIC OrientationReadControlPoints
OrientationReadControlPoints PROC
 push ebx
 push esi
 mov esi,ecx
 mov ecx,[esi+70h]
 push edi
 mov eax,1
 xor edx,edx
 call __allshl
 cmp byte ptr [esi+6ch],0
 mov edi,eax
 mov ebx,edx
 jne done_orientation
 mov ecx,[esi+74h]
 mov eax,1
 xor edx,edx
 call __allshl
 or eax,edi
 or edx,ebx
done_orientation:
 pop edi
 pop esi
 pop ebx
 ret
OrientationReadControlPoints ENDP
PUBLIC GroundNormalReadControlPoints
GroundNormalReadControlPoints PROC
 push ebx
 push esi
 mov esi,ecx
 mov ecx,[esi+108h]
 push edi
 mov eax,1
 xor edx,edx
 call __allshl
 mov ecx,[esi+104h]
 mov edi,eax
 mov ebx,edx
 mov eax,1
 xor edx,edx
 call __allshl
 or eax,edi
 pop edi
 pop esi
 or edx,ebx
 pop ebx
 ret
GroundNormalReadControlPoints ENDP
END
