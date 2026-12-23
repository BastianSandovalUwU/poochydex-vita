   .section .rodata.embedded_music, "a", %progbits
   .balign 4

   .global embedded_music
embedded_music:
   .incbin "music.ogg"

   .global embedded_music_end
embedded_music_end:

   .section .note.GNU-stack, "", %progbits
