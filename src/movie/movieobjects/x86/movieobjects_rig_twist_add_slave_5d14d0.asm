; CDmeRigTwistConstraintOperator::AddSlave(CDmeDag*, float)
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN EmptyString:BYTE
EXTERN TwistType:DWORD
EXTERN DataModel:DWORD
EXTERN CheckCookie:NEAR
EXTERN GetLocalMatrix:NEAR
EXTERN MatrixAnglesWithScale:NEAR
EXTERN GetHandle:NEAR
EXTERN SetHandle:NEAR
EXTERN SetFloat:NEAR
EXTERN SetQuaternion:NEAR
EXTERN AddToTail:NEAR
.code
PUBLIC RigTwistAddSlave
RigTwistAddSlave PROC
 push ebp
 mov ebp,esp
 sub esp,054h
 mov eax,dword ptr [SecurityCookie]
 xor eax,ebp
 mov dword ptr [ebp-4],eax
 push ebx
 push esi
 push edi
 mov edi,dword ptr [ebp+8]
 mov eax,dword ptr [edi+014h]
 mov ebx,ecx
 mov ecx,dword ptr [ebx+03ch]
 cmp eax,-1
 jne L_name
 mov eax,OFFSET EmptyString
L_name:
 push 0
 push ecx
 push eax
 push ecx
 mov ecx,dword ptr [TwistType]
 mov eax,esp
 mov dword ptr [eax],ecx
 mov ecx,dword ptr [DataModel]
 mov edx,dword ptr [ecx]
 mov eax,dword ptr [edx+040h]
 call eax
 mov ecx,dword ptr [DataModel]
 mov edx,dword ptr [ecx]
 push eax
 mov eax,dword ptr [edx+048h]
 call eax
 mov esi,eax
 test esi,esi
 je L_failure
 push ecx
 mov ecx,dword ptr [TwistType]
 mov eax,esp
 mov dword ptr [eax],ecx
 mov edx,dword ptr [esi]
 mov eax,dword ptr [edx+010h]
 mov ecx,esi
 call eax
 test al,al
 jne L_success
L_failure:
 or eax,-1
 pop edi
 pop esi
 pop ebx
 mov ecx,dword ptr [ebp-4]
 xor ecx,ebp
 call CheckCookie
 mov esp,ebp
 pop ebp
 ret 8
L_success:
 lea ecx,[ebp-034h]
 push ecx
 mov ecx,edi
 call GetLocalMatrix
 lea edx,[ebp-038h]
 push edx
 lea eax,[ebp-054h]
 push eax
 lea ecx,[ebp-048h]
 push ecx
 lea edx,[ebp-034h]
 push edx
 call MatrixAnglesWithScale
 add esp,010h
 test edi,edi
 je L_null
 mov ecx,edi
 call GetHandle
 mov dword ptr [ebp-038h],eax
 jmp L_sethandle
L_null:
 mov dword ptr [ebp-038h],-1
L_sethandle:
 mov ecx,dword ptr [esi+064h]
 lea eax,[ebp-038h]
 push eax
 call SetHandle
 movss xmm0,dword ptr [ebp+0ch]
 lea ecx,[ebp-038h]
 push ecx
 mov ecx,dword ptr [esi+090h]
 movss dword ptr [ebp-038h],xmm0
 call SetFloat
 mov ecx,dword ptr [esi+088h]
 lea edx,[ebp-048h]
 push edx
 call SetQuaternion
 mov ecx,esi
 call GetHandle
 mov dword ptr [ebp-038h],eax
 lea eax,[ebp-038h]
 push eax
 lea ecx,[ebx+0c4h]
 call AddToTail
 mov ecx,dword ptr [ebp-4]
 pop edi
 pop esi
 xor ecx,ebp
 pop ebx
 call CheckCookie
 mov esp,ebp
 pop ebp
 ret 8
RigTwistAddSlave ENDP
END
