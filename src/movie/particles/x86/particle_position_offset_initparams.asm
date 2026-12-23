.686p
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC PositionOffsetInitParams
PositionOffsetInitParams PROC
 mov eax,[ecx+88h]
 cmp eax,3fh
 jg limit_max
 test eax,eax
 jns recheck
 xor eax,eax
 mov [ecx+88h],eax
 ret 4
recheck:
 cmp eax,3fh
 jle store_value
limit_max:
 mov eax,3fh
store_value:
 mov [ecx+88h],eax
 ret 4
PositionOffsetInitParams ENDP
END
