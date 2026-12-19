.include "src/embed.inc"
.section .rdata
.balign 64
.global DragonData
DragonData:
gwen_asset art/model/Dragon.moc3, 0, 24320192
.balign 64
.global PngData
PngData:
gwen_asset art/model/Dragon.png, 24320192, 4142324
.global PngEnd
PngEnd:
.balign 64
.global ExtraData
ExtraData:
gwen_asset art/model/Celebration.png, 28462528, 3052494
.global ExtraEnd
ExtraEnd:
.balign 64
.global StellarData
StellarData:
gwen_asset art/model/Stellar.png, 31515072, 625170
.global StellarEnd
StellarEnd:
