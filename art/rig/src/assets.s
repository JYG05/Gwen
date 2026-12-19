.section .rdata
.balign 64
.global DragonData
DragonData:
.incbin "dist/model/Dragon.moc3"
.balign 64
.global PngData
PngData:
.incbin "dist/model/Dragon.png"
.global PngEnd
PngEnd:
.balign 64
.global ExtraData
ExtraData:
.incbin "dist/model/Celebration.png"
.global ExtraEnd
ExtraEnd:
.balign 64
.global StellarData
StellarData:
.incbin "dist/model/Stellar.png"
.global StellarEnd
StellarEnd:
