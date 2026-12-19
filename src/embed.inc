# Default builds follow each local file's actual size. Only an explicit
# -ResourceZip build uses the fixed offsets in the verified v0.1.3.6 block.
.macro gwen_asset path, offset, length
.ifdef GWEN_RELEASE_ART
    .incbin "check/art.bin", \offset, \length
.else
    .incbin "\path"
.endif
.endm
