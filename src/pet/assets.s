# Embedded artwork from the verified v0.1.3.6 resource block (byte offset, length).
.section .rdata
.balign 64
.global DragonData
DragonData:
.incbin "check/art.bin", 0, 24320192
.balign 64
.global PngData
PngData:
.incbin "check/art.bin", 24320192, 4142324
.global PngEnd
PngEnd:
.balign 64
.global ExtraData
ExtraData:
.incbin "check/art.bin", 28462528, 3052494
.global ExtraEnd
ExtraEnd:
.balign 64
.global StellarData
StellarData:
.incbin "check/art.bin", 31515072, 625170
.global StellarEnd
StellarEnd:
