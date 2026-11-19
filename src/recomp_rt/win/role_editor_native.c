#include "win.h"
#include "role_editor.h"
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
 uint32_t d=rt_arg(0),out=rt_arg(1),room=rt_arg(2),s=role_editor_staff_for_data(d);
 o_0053ee50();if(rt_unwinding||!s||!out||!room)return;
 static const char *roles[]={"P","LIB","D","MD","M","MO","A","FL"};
 static const char *sides[]={"S","C-S","C","C-D","D"};
 char text[240]="";size_t used=0;
 for(unsigned r=0;r<8;r++){
  unsigned lanes=0;for(unsigned l=0;l<5;l++)if(role_editor_raw_rating(d,r,l)>=10&&role_editor_allowed(s,r,l))lanes|=1u<<l;
  /* The normal central role spans LC/C/RC. Keep its familiar single C label
   * unless an individual central lane was explicitly removed. */
  if((lanes&14)==14)lanes=(lanes&~14u)|4;
  for(unsigned l=0;l<5;l++)if(lanes&(1u<<l)){
   int n=snprintf(text+used,sizeof text-used,"%s%s%s",used?"/":"",roles[r],r?sides[l]:"");if(n<0||(size_t)n>=sizeof text-used)goto done;used+=(size_t)n;
  }
 }
 done:snprintf(win_str(out),room,"%s",text);
}
