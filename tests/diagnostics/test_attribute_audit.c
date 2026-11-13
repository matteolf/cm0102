#define _POSIX_C_SOURCE 200809L
#include "win.h"
#include "historical_attributes.h"
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
int main(void)
{
 enum{SIZE=0x1000000,STAFF=0x10000,PLAYERS=0x20000,NAME=0x30000};
 g_mem=calloc(1,SIZE);uint8_t *before=malloc(SIZE);assert(g_mem&&before);
 wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,2);wr32(g_mem,0xae23c4,PLAYERS);wr32(g_mem,0xae236c,2);
 wr16(g_mem,0xae2c92,2001);wr32(g_mem,PLAYERS+70,1);
 strcpy((char*)g_mem+NAME,"Shevchenko");wr32(g_mem,STAFF+8,NAME);wr32(g_mem,STAFF+0x61,PLAYERS);
 wr16(g_mem,PLAYERS+5,190);wr16(g_mem,PLAYERS+7,200);memset(g_mem+PLAYERS+15,17,54);
 cpu=(Cpu){.eax=123,.esp=0x80000,.ecx=456};memset(&fpu,0x5a,sizeof fpu);Cpu saved=cpu;Fpu fp=fpu;
 FILE *log=tmpfile();assert(log);int old=dup(STDERR_FILENO);assert(old>=0);fflush(stderr);assert(dup2(fileno(log),STDERR_FILENO)>=0);
 memcpy(before,g_mem,SIZE);rt_attribute_audit("after-load");assert(!memcmp(before,g_mem,SIZE));
 wr16(g_mem,PLAYERS+5,80);g_mem[PLAYERS+0x23]=5;wr32(g_mem,PLAYERS+70,999);wr32(g_mem,STAFF+110+0x61,PLAYERS+1);
 memcpy(before,g_mem,SIZE);rt_attribute_audit("after original staff update");assert(!memcmp(before,g_mem,SIZE));
 assert(!memcmp(&cpu,&saved,sizeof cpu)&&!memcmp(&fpu,&fp,sizeof fpu)&&!rt_unwinding);
 fflush(stderr);assert(dup2(old,STDERR_FILENO)>=0);close(old);rewind(log);
 char text[8192];size_t n=fread(text,1,sizeof text-1,log);text[n]=0;
 assert(strstr(text,"surname=Shevchenko"));assert(strstr(text,"tracked-before id=0 CA=190 PA=200"));assert(strstr(text,"tracked-now id=0 CA=80 PA=200"));
 assert(strstr(text,"INVALID row=1 stored_id=999"));assert(strstr(text,"INVALID staff=1 player_link="));
 assert(strstr(text,"changed=2 CA_PA=1 skills=1 invalid_ids=1 invalid_links=1"));
 fclose(log);free(before);free(g_mem);puts("PASS: phase audit records CA/skill changes and invalid IDs/links without changing memory, CPU or FPU");
}
