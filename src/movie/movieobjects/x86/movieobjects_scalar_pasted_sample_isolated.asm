.686p
.xmm
.model flat
option casemap:none
EXTERN FloatFallback:DWORD
EXTERN BoolFallback:BYTE
EXTERN IntFallback:DWORD
EXTERN TimeFraction:PROC
.code
PUBLIC SamplePastedFloat
SamplePastedFloat PROC
 push ebp
 mov ebp,esp
 mov edx,[ebp+14h]
 push esi
 mov esi,[edx+0ch]
 test esi,esi
 jne short float_nonempty
 xorps xmm0,xmm0
 fldz
 movss dword ptr [FloatFallback],xmm0
 pop esi
 pop ebp
 ret
float_nonempty:
 mov ecx,[ebp+0ch]
 test ecx,ecx
 jns short float_after_left
 mov eax,[ebp+18h]
 mov ecx,[eax]
 fld dword ptr [ecx]
 pop esi
 pop ebp
 ret
float_after_left:
 mov eax,[ebp+10h]
 cmp eax,esi
 jl short float_between
 mov edx,[ebp+18h]
 mov eax,[edx]
 fld dword ptr [eax+esi*4-4]
 pop esi
 pop ebp
 ret
float_between:
 push edi
 lea esi,[eax*4]
 mov eax,[edx]
 lea edi,[ecx*4]
 db 08bh,00ch,030h
 db 08bh,014h,007h
 mov eax,[ebp+8]
 push 0
 push ecx
 push edx
 push eax
 call TimeFraction
 fld1
 mov ecx,[ebp+18h]
 db 0d8h,0e1h
 mov eax,[ecx]
 add esp,10h
 db 0d8h,00ch,007h
 pop edi
 db 0d9h,004h,006h
 pop esi
 fmulp st(2),st
 faddp st(1),st
 pop ebp
 ret
SamplePastedFloat ENDP
PUBLIC SamplePastedBool
SamplePastedBool PROC
 push ebp
 mov ebp,esp
 mov edx,[ebp+14h]
 mov eax,[edx+0ch]
 test eax,eax
 jne short bool_nonempty
 mov byte ptr [BoolFallback],al
 xor al,al
 pop ebp
 ret
bool_nonempty:
 push esi
 mov esi,[ebp+0ch]
 test esi,esi
 jns short bool_after_left
 mov eax,[ebp+18h]
 mov ecx,[eax]
 mov al,[ecx]
 pop esi
 pop ebp
 ret
bool_after_left:
 mov ecx,[ebp+10h]
 cmp ecx,eax
 jl short bool_between
 mov edx,[ebp+18h]
 mov ecx,[edx]
 db 08ah,044h,001h,0ffh
 pop esi
 pop ebp
 ret
bool_between:
 mov eax,[edx]
 mov edx,[eax+ecx*4]
 mov eax,[eax+esi*4]
 mov ecx,[ebp+8]
 push 0
 push edx
 push eax
 push ecx
 call TimeFraction
 fstp st(0)
 mov edx,[ebp+18h]
 mov eax,[edx]
 db 08ah,004h,030h
 add esp,10h
 pop esi
 pop ebp
 ret
SamplePastedBool ENDP
PUBLIC SamplePastedInt
SamplePastedInt PROC
 push ebp
 mov ebp,esp
 mov eax,[ebp+14h]
 push esi
 mov esi,[eax+0ch]
 test esi,esi
 jne short int_nonempty
 mov dword ptr [IntFallback],esi
 xor eax,eax
 pop esi
 pop ebp
 ret
int_nonempty:
 mov edx,[ebp+0ch]
 test edx,edx
 jns short int_after_left
 mov eax,[ebp+18h]
 mov ecx,[eax]
 mov eax,[ecx]
 pop esi
 pop ebp
 ret
int_after_left:
 mov ecx,[ebp+10h]
 cmp ecx,esi
 jl short int_between
 mov edx,[ebp+18h]
 mov eax,[edx]
 mov eax,[eax+esi*4-4]
 pop esi
 pop ebp
 ret
int_between:
 mov eax,[eax]
 mov ecx,[eax+ecx*4]
 push 0
 lea esi,[edx*4]
 db 08bh,014h,006h
 mov eax,[ebp+8]
 push ecx
 push edx
 push eax
 call TimeFraction
 fstp st(0)
 mov ecx,[ebp+18h]
 mov eax,[ecx]
 db 08bh,004h,030h
 add esp,10h
 pop esi
 pop ebp
 ret
SamplePastedInt ENDP
END

