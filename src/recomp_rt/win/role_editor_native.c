#include "win.h"
#include "role_editor.h"
#include "ui_strings.h"
void o_005b7d20(void);
RT_WRAP(005b7d20,role_editor_mask)
{
 uint32_t d=rt_arg(0),s=role_editor_staff_for_data(d);if(!s){o_005b7d20();return;}
 uint16_t mask=0;for(unsigned threshold=15;threshold>=10;threshold-=5){
  for(unsigned r=0;r<8;r++)for(unsigned l=0;l<5;l++)if(role_editor_raw_rating(d,r,l)>=(int)threshold&&role_editor_allowed(s,r,l)){
   mask|=(uint16_t)(r==7?0xc:1u<<r);if(r)mask|=(uint16_t)(l==0?0x80:l==4?0x800:0x200);
  }if(mask)break;
 }
 rt_ret_cdecl(mask);
}
void o_006e2f20(void);
RT_WRAP(006e2f20,role_editor_native_score)
{
 uint32_t s=rt_arg(0),d=rt_arg(1);uint16_t mask=(uint16_t)rt_arg(3);
 if((mask&0x7f)&&role_editor_changed(s)){int allowed=0;for(unsigned r=0;r<7;r++)if((mask&(1u<<r))&&role_editor_accepts(s,r,mask))allowed=1;
  if(!allowed){rt_ret_cdecl((uint32_t)-10000);return;}
 }
 o_006e2f20();
}
void o_0053ee50(void);
RT_WRAP(0053ee50,role_editor_position_text)
{
 /* Native signature (data, buffer, size, ...): retain its localized text and
  * return when untouched. Edited records show exact remaining combinations. */
 uint32_t d=rt_arg(0),out=rt_arg(1),room=rt_arg(2),mode=rt_arg(3),s=role_editor_staff_for_data(d);
 o_0053ee50();if(rt_unwinding||!s||!out||!room)return;
 /* Use the original formatter on an isolated projection, so its language,
  * long/short form and position vocabulary are retained. Native descriptions
  * start at 15, falling towards 10 only when nothing qualifies. */
 unsigned lanes[7]={0};static const unsigned off[]={0xf,0x10,0x11,0x12,0x13,0x14,0x15,0x16};
 for(int threshold=15;threshold>=10;threshold--){
  int any=0;for(unsigned r=0;r<7;r++){
   lanes[r]=0;for(unsigned l=0;l<5;l++)if(role_editor_raw_rating(d,r,l)>=threshold&&role_editor_allowed(s,r,l))lanes[r]|=1u<<l;
  }
  /* The native description shows one midfield family: DM first, otherwise
   * AM when M and AM qualify, otherwise M (0x53f2cd..0x53f5a1). Grouping by
   * excluded side must not expose the M hidden by that native family. */
  if(lanes[3])lanes[4]=lanes[5]=0;
  else if(lanes[5]&&rd8(g_mem,d+0x13)>=threshold)lanes[4]=0;
  else lanes[5]=0;
  for(unsigned r=0;r<7;r++)any|=lanes[r]!=0;
  if(any)break;
 }
 static uint32_t scratch;if(!scratch)scratch=win_static_alloc(0x50+2048);
 if(!scratch)return;
 char text[2048]="";size_t used=0;unsigned done=0;
 for(unsigned r=0;r<7;r++)if(lanes[r]&&!(done&(1u<<r))){
  memcpy(g_mem+scratch,g_mem+d,0x46);memset(g_mem+scratch+0xf,0,11);
  for(unsigned q=r;q<7;q++)if(lanes[q]==lanes[r]&&!(done&(1u<<q))){wr8(g_mem,scratch+off[q],20);done|=1u<<q;}
  if(rd8(g_mem,scratch+0x14))wr8(g_mem,scratch+0x13,20); /* native AM name depends on M */
  if(lanes[r]&1)wr8(g_mem,scratch+0x18,20);
  if(lanes[r]&14)wr8(g_mem,scratch+0x19,20);
  if(lanes[r]&16)wr8(g_mem,scratch+0x17,20);
  Cpu result=cpu;uint32_t a[]={scratch,scratch+0x50,2048,mode};
  rt_callback(0x53ee50u,4,a);if(rt_unwinding)return;cpu=result;
  const char *part=win_str(scratch+0x50);
  int n=snprintf(text+used,sizeof text-used,"%s%s",used?" / ":"",part);
  if(n<0||(size_t)n>=sizeof text-used)break;used+=(size_t)n;
  unsigned centre=lanes[r]&14;
  if(centre&&centre!=14){
   n=snprintf(text+used,sizeof text-used," [%s%s%s%s]",ui_text("central lanes: ","corsie centrali: "),centre&2?ui_text("left", "sinistra"):"",centre&4?(centre&2?ui_text(", centre",", centro"):ui_text("centre","centro")):"",centre&8?(centre&6?ui_text(", right",", destra"):ui_text("right","destra")):"");
   if(n<0||(size_t)n>=sizeof text-used)break;used+=(size_t)n;
  }
 }
 if(used)snprintf(win_str(out),room,"%s",text);
}
