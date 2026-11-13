#ifndef GOLD_NATIVE_LIST_H
#define GOLD_NATIVE_LIST_H
#include "win.h"
/* Native Display grid: visible rows define the row height; widgets beyond them use
 * the original scrollbar. Keep headers outside the scrolling body. */
static inline uint32_t native_list_call(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{if(rt_unwinding)return 0;Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(fn,n,args);if(!rt_unwinding)cpu=saved;return v;}
static inline uint32_t native_list_area(uint32_t display,uint32_t weights,int top,int bottom,unsigned columns,unsigned rows)
{
 uint32_t a[]={110,(uint32_t)top,780,(uint32_t)bottom,columns,weights,rows,0,1,0,UINT32_MAX};
 return native_list_call(0x55fba0u,display,11,a);
}
static inline void native_list_header(uint32_t display,uint32_t text,unsigned column,const char *label,
                                      int top,unsigned columns,const uint8_t *weights)
{
 if(rt_unwinding)return;
 unsigned total=0,start=0;for(unsigned i=0;i<columns;i++){total+=weights[i];if(i<column)start+=weights[i];}
 snprintf(win_str(text),128,"%s",label);
 uint32_t a[]={1,110+670*start/total,(uint32_t)top,110+670*(start+weights[column])/total,(uint32_t)top+20,
  0,0,0x30,rd16(g_mem,0xae317eu),0,1,2,rd16(g_mem,0xae3184u),text,0,0,0,UINT32_MAX};
 native_list_call(0x55f990u,display,18,a);
}
static inline uint32_t native_list_cell(uint32_t text,uint32_t area,unsigned column,unsigned row,
                                       const char *label,uint32_t id,uint32_t data,unsigned font)
{
 if(rt_unwinding)return 0;
 snprintf(win_str(text),128,"%s",label);
 uint32_t a[]={area,column,row,1,0,1,font,rd16(g_mem,0xae3184u),text,id,data};
 return native_list_call(id?0x8040a0u:0x804100u,0xb74450u,id?11:9,a);
}
/* The same cell styles used by native fixture dates, rank and points columns.
 * A zero background remains a transparent native label; links keep their ID. */
static inline uint32_t native_list_styled_cell(uint32_t text,uint32_t area,unsigned column,unsigned row,
 const char *label,uint32_t id,uint32_t data,unsigned font,uint32_t background,uint32_t ink)
{
 if(rt_unwinding)return 0;
 snprintf(win_str(text),128,"%s",label);
 uint32_t a[]={area,column,row,background?0x30u:1u,background,background?0xcu:1u,font,ink,text,id,data};
 return native_list_call(id?0x8040a0u:0x804100u,0xb74450u,id?11:9,a);
}

#endif
