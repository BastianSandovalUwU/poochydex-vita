   .section .rodata.embedded_certificates, "a", %progbits
   .balign 4

   .global embedded_certificates
embedded_certificates:
   .incbin "cacert.pem"

   .global embedded_certificates_end
embedded_certificates_end:

   .section .note.GNU-stack, "", %progbits
