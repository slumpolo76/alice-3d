import math
open('src/tables.c','w').write('#include "types.h"\nconst s16 SIN[1024]={'+','.join(str(round(math.sin(i*math.pi/512)*16384)) for i in range(1024))+
 '};\nconst u16 RDY[512]={'+','.join(str(min(65535,65536//max(i,1))) for i in range(512))+'};\nconst u32 RCP[1025]={'+','.join(str((1<<31)//i) for i in range(1024,2049))+'};\n'+'const u32 PRJ[2048]={'+','.join(str((180<<20)//max(i,16)) for i in range(2048))+'};\nconst u32 INV[2048]={'+','.join(str((1<<26)//max(i,1)) for i in range(2048))+'};\nconst u32 ZTB[4096]={'+','.join(str((1<<29)//max(i,1)) for i in range(4096))+'};\n')
