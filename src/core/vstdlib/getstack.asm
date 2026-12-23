; Return caller's RSP immediately before CALL, excluding its pushed return address.
.code
GetStackPtr64 PROC
    lea rax,[rsp+8]
    ret
GetStackPtr64 ENDP
END
