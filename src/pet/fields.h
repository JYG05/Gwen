constexpr int RigMeshCount=35, RigParamCount=48;
constexpr int BaseParams=27, GridRows=32, GridCols=4;
constexpr float gaze[][3]={{415.00f,293.00f,-0.16200f},{420.00f,389.00f,-0.15300f},{368.00f,408.00f,-0.49100f},{394.00f,322.00f,-0.44200f},{419.00f,400.00f,-0.15500f},{418.00f,362.00f,-0.09200f},{416.00f,260.00f,-0.27400f}};
constexpr int modelPose[]={0,0,0,0,0,0,0,0,0,1,1,2,3,3,3,3,4,5,6,6,6,6,6,6,6,6,0,0,0,0,0,0,0,0,0};
constexpr int RigPage=10;
constexpr int RigBell=24;
constexpr int RigClapper=25;
constexpr int RigKickingFoot=22;
constexpr int RigChimeWingL=18;
constexpr int RigChimeWingR=19;
constexpr int RigWingL=0;
constexpr int RigWingR=1;
constexpr int RigTail=2;
constexpr int RigChimeTail=20;
constexpr int RigPatWingL=12;
constexpr int RigPatWingR=13;
constexpr int RigPatTail=14;
constexpr int RigSkin=4;
constexpr int RigLashesL=6;
constexpr int RigLashesR=8;
constexpr int RigLiningL=26;
constexpr int RigMantleL=28;
constexpr int RigMantleR=29;
constexpr int RigInstrument=34;
constexpr int RigPalmGlow=30;
struct HeadKnot { int a,b,c; float u,v; };
constexpr int RigStand=3;
constexpr HeadKnot HeadStand[]={
 {184,183,128,0.43902439f,0.12610340f},
 {143,142,87,0.34756098f,0.52963430f},
 {149,150,205,0.42682927f,0.47288777f},
 {543,544,599,0.03658537f,0.82471627f},
 {935,934,879,0.63414634f,0.29382093f},
 {1104,1103,1048,0.42682927f,0.08575032f},
 {1212,1213,1268,0.08536585f,0.45397226f},
 {1265,1266,1321,0.33536585f,0.52332913f},
 {1319,1320,1375,0.05487805f,0.86002522f},
 {1372,1373,1428,0.50609756f,0.39470366f},
 {1426,1425,1370,0.10975610f,0.73896595f},
 {1368,1367,1312,0.45731707f,0.47414880f},
 {1253,1254,1309,0.39634146f,0.59016393f},
 {1250,1251,1306,0.31097561f,0.32282472f},
 {1192,1191,1136,0.30487805f,0.08070618f},
 {913,912,857,0.63414634f,0.29382093f},
 {631,632,687,0.15853659f,0.36191677f},
};
constexpr int RigRead=9;
constexpr HeadKnot HeadRead[]={
 {721,722,785,0.28229665f,0.65550239f},
 {278,277,214,0.09569378f,0.08133971f},
 {222,221,158,0.05741627f,0.68899522f},
 {234,235,298,0.80382775f,0.01435407f},
 {940,941,1004,0.51196172f,0.06698565f},
 {1389,1388,1325,0.08612440f,0.90430622f},
 {1519,1520,1583,0.12440191f,0.21052632f},
 {1643,1644,1707,0.40669856f,0.52153110f},
 {1769,1768,1705,0.70813397f,0.07177033f},
 {1892,1893,1956,0.47368421f,0.23923445f},
 {2017,2016,1953,0.14354067f,0.65550239f},
 {1950,1951,2014,0.14354067f,0.44497608f},
 {1883,1884,1947,0.22966507f,0.64114833f},
 {1816,1817,1880,0.71770335f,0.23444976f},
 {1683,1684,1747,0.09090909f,0.72727273f},
 {1364,1365,1428,0.49760766f,0.30143541f},
 {1044,1043,980,0.70813397f,0.22488038f},
};
constexpr int RigSleep=11;
constexpr HeadKnot HeadSleep[]={
 {527,526,475,0.45215311f,0.23923445f},
 {480,481,532,0.36363636f,0.15071770f},
 {277,276,225,0.08133971f,0.89234450f},
 {334,333,282,0.20095694f,0.63157895f},
 {78,77,26,0.37799043f,0.34928230f},
 {446,445,394,0.27033493f,0.63875598f},
 {605,606,657,0.14593301f,0.14354067f},
 {865,864,813,0.17942584f,0.09808612f},
 {866,867,918,0.00000000f,0.83732057f},
 {1072,1071,1020,0.39952153f,0.19377990f},
 {1225,1226,1277,0.44497608f,0.22248804f},
 {1327,1328,1379,0.41148325f,0.05263158f},
 {1377,1378,1429,0.21531100f,0.43540670f},
 {1426,1427,1478,0.44976077f,0.37081340f},
 {1424,1425,1476,0.45693780f,0.24880383f},
 {1371,1370,1319,0.61722488f,0.13397129f},
 {1369,1370,1421,0.00000000f,0.02870813f},
 {1417,1418,1469,0.62440191f,0.00478469f},
 {1362,1363,1414,0.33014354f,0.02870813f},
 {1208,1207,1156,0.69377990f,0.22488038f},
 {1050,1049,998,0.11722488f,0.72248804f},
 {788,789,840,0.09330144f,0.90191388f},
};
constexpr int RigHappy=15;
constexpr HeadKnot HeadHappy[]={
 {422,421,364,0.63636364f,0.27272727f},
 {200,201,258,0.00000000f,0.81818182f},
 {91,92,149,0.18181818f,0.72727273f},
 {95,96,153,0.63636364f,0.09090909f},
 {505,504,447,0.54545455f,0.18181818f},
 {911,910,853,0.81818182f,0.09090909f},
 {1027,1028,1085,0.81818182f,0.00000000f},
 {1198,1199,1256,0.36363636f,0.45454545f},
 {1312,1313,1370,0.18181818f,0.45454545f},
 {1367,1368,1425,0.00000000f,0.36363636f},
 {1422,1423,1480,0.18181818f,0.81818182f},
 {1420,1421,1478,0.00000000f,0.72727273f},
 {1474,1475,1532,0.09090909f,0.00000000f},
 {1469,1470,1527,0.45454545f,0.54545455f},
 {1180,1181,1238,0.54545455f,0.09090909f},
 {1004,1003,946,0.09090909f,0.18181818f},
 {771,770,713,0.36363636f,0.45454545f},
};
constexpr int RigBookClosed=16;
constexpr HeadKnot HeadBookClosed[]={
 {404,403,340,0.10526316f,0.67464115f},
 {225,224,161,0.44497608f,0.08612440f},
 {428,427,364,0.59330144f,0.17224880f},
 {1005,1004,941,0.08612440f,0.12918660f},
 {1389,1388,1325,0.28708134f,0.40191388f},
 {1583,1582,1519,0.67942584f,0.28708134f},
 {1769,1768,1705,0.40669856f,0.37320574f},
 {1956,1955,1892,0.33014354f,0.35885167f},
 {1951,1952,2015,0.34928230f,0.54545455f},
 {1883,1884,1947,0.53110048f,0.44019139f},
 {1746,1747,1810,0.28708134f,0.22966507f},
 {1300,1299,1236,0.10526316f,0.40669856f},
};
constexpr int RigHeadUp=17;
constexpr HeadKnot HeadHeadUp[]={
 {275,276,339,0.09090909f,0.01913876f},
 {159,158,95,0.15311005f,0.19138756f},
 {300,299,236,0.29186603f,0.58373206f},
 {749,750,813,0.01435407f,0.65550239f},
 {1325,1326,1389,0.21531100f,0.49760766f},
 {1454,1455,1518,0.82296651f,0.00478469f},
 {1578,1579,1642,0.00000000f,0.61722488f},
 {1702,1703,1766,0.38277512f,0.42583732f},
 {1825,1826,1889,0.25837321f,0.13397129f},
 {1756,1757,1820,0.33492823f,0.53110048f},
 {1690,1689,1626,0.57894737f,0.37799043f},
 {1618,1617,1554,0.31578947f,0.08133971f},
 {1172,1173,1236,0.29665072f,0.18660287f},
};
constexpr int RigChime=21;
constexpr HeadKnot HeadChime[]={
 {703,702,618,0.09090909f,0.43062201f},
 {458,459,543,0.55980861f,0.42583732f},
 {208,207,123,0.15311005f,0.79425837f},
 {135,136,220,0.30622010f,0.27272727f},
 {737,738,822,0.07177033f,0.90909091f},
 {1758,1757,1673,0.25837321f,0.23923445f},
 {1930,1931,2015,0.75598086f,0.10526316f},
 {2181,2182,2266,0.53588517f,0.38755981f},
 {2602,2601,2517,0.35406699f,0.39234450f},
 {2767,2766,2682,0.31100478f,0.04784689f},
 {2761,2762,2846,0.33014354f,0.28708134f},
 {2672,2671,2587,0.55980861f,0.25358852f},
 {2413,2414,2498,0.29186603f,0.00000000f},
 {2070,2069,1985,0.25837321f,0.55502392f},
 {1727,1728,1812,0.59808612f,0.16267943f},
 {1216,1217,1301,0.19138756f,0.80382775f},
};
// Live2D v3.00 field indices for the bundled rig.
constexpr int parts_runtimeSpace0=2;
constexpr int parts_ids=3;
constexpr int parts_keyformBindingSourcesIndices=4;
constexpr int parts_keyformSourcesBeginIndices=5;
constexpr int parts_keyformSourcesCounts=6;
constexpr int parts_isVisible=7;
constexpr int parts_isEnabled=8;
constexpr int parts_parentPartIndices=9;
constexpr int deformers_runtimeSpace0=10;
constexpr int deformers_ids=11;
constexpr int deformers_keyformBindingSourcesIndices=12;
constexpr int deformers_isVisible=13;
constexpr int deformers_isEnabled=14;
constexpr int deformers_parentPartIndices=15;
constexpr int deformers_parentDeformerIndices=16;
constexpr int deformers_types=17;
constexpr int deformers_specificSourcesIndices=18;
constexpr int warpDeformers_keyformBindingSourcesIndices=19;
constexpr int warpDeformers_keyformSourcesBeginIndices=20;
constexpr int warpDeformers_keyformSourcesCounts=21;
constexpr int warpDeformers_vertexCounts=22;
constexpr int warpDeformers_rows=23;
constexpr int warpDeformers_columns=24;
constexpr int rotationDeformers_keyformBindingSourcesIndices=25;
constexpr int rotationDeformers_keyformSourcesBeginIndices=26;
constexpr int rotationDeformers_keyformSourcesCounts=27;
constexpr int rotationDeformers_baseAngles=28;
constexpr int artMeshes_runtimeSpace0=29;
constexpr int artMeshes_runtimeSpace1=30;
constexpr int artMeshes_runtimeSpace2=31;
constexpr int artMeshes_runtimeSpace3=32;
constexpr int artMeshes_ids=33;
constexpr int artMeshes_keyformBindingSourcesIndices=34;
constexpr int artMeshes_keyformSourcesBeginIndices=35;
constexpr int artMeshes_keyformSourcesCounts=36;
constexpr int artMeshes_isVisible=37;
constexpr int artMeshes_isEnabled=38;
constexpr int artMeshes_parentPartIndices=39;
constexpr int artMeshes_parentDeformerIndices=40;
constexpr int artMeshes_textureNos=41;
constexpr int artMeshes_drawableFlags=42;
constexpr int artMeshes_vertexCounts=43;
constexpr int artMeshes_uvSourcesBeginIndices=44;
constexpr int artMeshes_positionIndexSourcesBeginIndices=45;
constexpr int artMeshes_positionIndexSourcesCounts=46;
constexpr int artMeshes_drawableMaskSourcesBeginIndices=47;
constexpr int artMeshes_drawableMaskSourcesCounts=48;
constexpr int parameters_runtimeSpace0=49;
constexpr int parameters_ids=50;
constexpr int parameters_maxValues=51;
constexpr int parameters_minValues=52;
constexpr int parameters_defaultValues=53;
constexpr int parameters_isRepeat=54;
constexpr int parameters_decimalPlaces=55;
constexpr int parameters_parameterBindingSourcesBeginIndices=56;
constexpr int parameters_parameterBindingSourcesCounts=57;
constexpr int partKeyforms_drawOrders=58;
constexpr int warpDeformerKeyforms_opacities=59;
constexpr int warpDeformerKeyforms_keyformPositionSourcesBeginIndices=60;
constexpr int rotationDeformerKeyforms_opacities=61;
constexpr int rotationDeformerKeyforms_angles=62;
constexpr int rotationDeformerKeyforms_originX=63;
constexpr int rotationDeformerKeyforms_originY=64;
constexpr int rotationDeformerKeyforms_scales=65;
constexpr int rotationDeformerKeyforms_isReflectX=66;
constexpr int rotationDeformerKeyforms_isReflectY=67;
constexpr int artMeshKeyforms_opacities=68;
constexpr int artMeshKeyforms_drawOrders=69;
constexpr int artMeshKeyforms_keyformPositionSourcesBeginIndices=70;
constexpr int keyformPositions_xys=71;
constexpr int parameterBindingIndices_bindingSourcesIndices=72;
constexpr int keyformBindings_parameterBindingIndexSourcesBeginIndices=73;
constexpr int keyformBindings_parameterBindingIndexSourcesCounts=74;
constexpr int parameterBindings_keysSourcesBeginIndices=75;
constexpr int parameterBindings_keysSourcesCounts=76;
constexpr int keys_values=77;
constexpr int uvs_uvs=78;
constexpr int positionIndices_indices=79;
constexpr int drawableMasks_artMeshSourcesIndices=80;
constexpr int drawOrderGroups_objectSourcesBeginIndices=81;
constexpr int drawOrderGroups_objectSourcesCounts=82;
constexpr int drawOrderGroups_objectSourcesTotalCounts=83;
constexpr int drawOrderGroups_maximumDrawOrders=84;
constexpr int drawOrderGroups_minimumDrawOrders=85;
constexpr int drawOrderGroupObjects_types=86;
constexpr int drawOrderGroupObjects_indices=87;
constexpr int drawOrderGroupObjects_selfIndices=88;
constexpr int glue_runtimeSpace0=89;
constexpr int glue_ids=90;
constexpr int glue_keyformBindingSourcesIndices=91;
constexpr int glue_keyformSourcesBeginIndices=92;
constexpr int glue_keyformSourcesCounts=93;
constexpr int glue_artMeshIndicesA=94;
constexpr int glue_artMeshIndicesB=95;
constexpr int glue_glueInfoSourcesBeginIndices=96;
constexpr int glue_glueInfoSourcesCounts=97;
constexpr int glueInfo_weights=98;
constexpr int glueInfo_positionIndices=99;
constexpr int glueKeyforms_intensities=100;
