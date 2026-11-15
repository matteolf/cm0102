#include "win.h"
#include "shirt_numbers.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
#define CLUB 0x10000u
#define DATA 0x20000u
#define BASE 0x30000u
static int owner=1,fail_person=-1,sets;
static int numbers[80];
uint32_t rt_club_roster_data(uint32_t c,uint32_t need){assert(c==CLUB&&!need);return DATA;}
uint32_t rt_club_roster_capacity(uint32_t c){assert(c==CLUB);return 80;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a){
 if(fn==0x600c90){assert(n==3&&a[0]==CLUB);return owner;}
 assert(a[1]==CLUB);unsigned i=(a[0]-BASE)/110;assert(i<80);
 if(fn==0x85a760){assert(n==2);return (uint32_t)numbers[i];}
 assert(fn==0x85a850&&n==3);sets++;if((int)i!=fail_person)numbers[i]=(int8_t)a[2];return 0;
}
int main(void){
 g_mem=calloc(1,0xe00000);assert(g_mem);wr32(g_mem,0xae2364,100);wr32(g_mem,0xae23bc,BASE);wr16(g_mem,0xae2c92,2001);wr16(g_mem,0xae2c90,100);
 for(unsigned i=0;i<80;i++){uint32_t p=BASE+i*110;wr32(g_mem,p,i);wr32(g_mem,p+0x61,0x50000+i*70);wr16(g_mem,p+0x12,1980);wr32(g_mem,DATA+i*4,p);numbers[i]=i<50?(int)i+1:0;}
 /* Player 76 can take a used number after the initial fifty assignments. */
 assert(shirt_number_change(CLUB,BASE+75*110,7));assert(numbers[75]==7&&numbers[6]==0);
 assert(shirt_number_change(CLUB,BASE+75*110,10));assert(numbers[75]==10&&numbers[9]==7);
 assert(shirt_number_change(CLUB,BASE+75*110,0));assert(!numbers[75]);
 assert(shirt_number_change(CLUB,BASE+75*110,50));assert(numbers[75]==50&&!numbers[49]);
 int before=sets;assert(shirt_number_change(CLUB,BASE+75*110,50)&&sets==before);
 assert(!shirt_number_change(CLUB,BASE+75*110,51)&&sets==before);
 owner=0;assert(!shirt_number_change(CLUB,BASE+75*110,8)&&sets==before);owner=1;
 wr32(g_mem,DATA+75*4,0);assert(!shirt_number_change(CLUB,BASE+75*110,8)&&sets==before);wr32(g_mem,DATA+75*4,BASE+75*110);
 /* A failed target write restores the displaced player's contract number. */
 fail_person=75;assert(!shirt_number_change(CLUB,BASE+75*110,8));assert(numbers[75]==50&&numbers[7]==8);fail_person=-1;
 numbers[20]=8;before=sets;assert(!shirt_number_change(CLUB,BASE+75*110,8)&&sets==before);numbers[20]=21;
 numbers[7]=-8;assert(shirt_number_change(CLUB,BASE+75*110,8));assert(numbers[75]==8&&numbers[7]==50);
 /* Hidden future players and invalid IDs cannot be edited. */
 wr16(g_mem,BASE+75*110+0x12,1995);before=sets;assert(!shirt_number_change(CLUB,BASE+75*110,9)&&sets==before);
 free(g_mem);puts("Shirt numbers: 80-player roster, post-assignment swaps/removal, ownership, stale membership, duplicate rejection and rollback passed");
}
