/* Original tactics API, with independent 0x91-byte records for youth teams.
 * No youth category is used as the original get_club_tactics_index flag.
 * Field layout inspected in 0x8968f0..0x8985b2. */
#include "win.h"
#include "club_teams.h"
#include "youth_tactics.h"
#include "youth_runtime.h"
#include "player_visibility.h"
#include "youth_settings.h"
#include <stdlib.h>
typedef struct {uint32_t club,team,guest;int valid;} TacticCache;
static TacticCache cache[2];
static uint32_t invoke(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{if(rt_unwinding)return 0;Cpu saved=cpu;cpu.ecx=self;uint32_t value=rt_callback(fn,n,args);if(!rt_unwinding)cpu=saved;return value;}
static void flush(void)
{
 for(unsigned i=0;i<2;i++)if(cache[i].valid){YouthTactics *s=youth_tactics_get(cache[i].club,cache[i].team,0);if(s && !youth_tactics_block_set(s,g_mem+cache[i].guest))rt_fatal("cannot save youth tactic");cache[i].valid=0;}
}
void youth_runtime_reset(void){club_team_context_reset();for(unsigned i=0;i<2;i++)cache[i].valid=0;}
int youth_context_begin(uint32_t home,uint32_t away,unsigned team)
{if(!home || !youth_category_enabled_for(home,team))return 0;flush();return club_team_context_push(rd32(g_mem,home),away?rd32(g_mem,away):UINT32_MAX,team);}
void youth_context_end(void){flush();club_team_context_pop();}
unsigned youth_context_team(uint32_t club)
{return club?club_team_context(rd32(g_mem,club)):0;}
static unsigned effective(uint32_t club,unsigned supplied)
{unsigned t=youth_context_team(club);return t?t:supplied;}
static YouthTactics *state(uint32_t club,unsigned team)
{YouthTactics *s=youth_tactics_get(rd32(g_mem,club),team,1);if(!s)rt_fatal("cannot allocate youth selection");return s;}
static int eligible(uint32_t club,uint32_t player,unsigned team)
{
 uint32_t n=rd32(g_mem,0xae2364u),base=rd32(g_mem,0xae23bcu);
 if(!base || player>=n)return 0;
 uint32_t person=base+player*110u;
 if(!academy_player_eligible(club,team,person))return 0;
 if(rd32(g_mem,person)!=player || !rd32(g_mem,person+0x61) || !player_is_visible(person))return 0;
 if(player_squad_matches(club,person,team)!=1)return 0;
 uint32_t a=rt_club_roster_data(club,0),cap=rt_club_roster_capacity(club);
 for(uint32_t i=0;i<cap;i++)if(rd32(g_mem,a+4*i)==person)return 1;
 return 0;
}
static uint32_t selected(uint32_t club,YouthTactics *s,unsigned slot)
{
 if(slot>=20)return 0;
 uint32_t id=youth_record_id(s->record,2+slot*4);
 if(id==UINT32_MAX)return 0;
 if(!eligible(club,id,s->team)){youth_record_put(s->record,2+slot*4,UINT32_MAX);return 0;}
 return rd32(g_mem,0xae23bcu)+id*110u;
}
static int valid_team(unsigned t){return t>=CLUB_U20 && t<CLUB_TEAMS;}
static uint32_t tactic_block(uint32_t club,unsigned team)
{
 YouthTactics *s=state(club,team);unsigned side=club_team_context_side(rd32(g_mem,club));
 TacticCache *c=cache+side;uint32_t id=rd32(g_mem,club);
 if(c->valid && c->club==id && c->team==team)return c->guest;
 if(c->valid){YouthTactics *old=youth_tactics_get(c->club,c->team,0);if(old && !youth_tactics_block_set(old,g_mem+c->guest))rt_fatal("cannot retain youth tactic");c->valid=0;}
 if(!c->guest)c->guest=rt_alloc_zero(YOUTH_TACTIC_SIZE);
 if(s->tactic)memcpy(g_mem+c->guest,s->tactic,YOUTH_TACTIC_SIZE);
 else {
  uint32_t store=rd32(g_mem,0xde1d08u);uint16_t index=(uint16_t)(s->record[0]|s->record[1]<<8);
  if(index==UINT16_MAX){index=(uint16_t)rd32(g_mem,store+0x5f5);s->record[0]=(uint8_t)index;s->record[1]=(uint8_t)(index>>8);}
  uint32_t args[]={index,0};uint32_t original=invoke(0x896570u,store,2,args);
  if(rt_unwinding || !original)return 0;
  memcpy(g_mem+c->guest,g_mem+original,YOUTH_TACTIC_SIZE);
 }
 c->club=id;c->team=team;c->valid=1;return c->guest;
}
int youth_selection_set_hook(void)
{
 uint32_t club=rt_arg(0),slot=rt_arg(1),person=rt_arg(2);unsigned t=effective(club,rt_arg(3));
 if(!valid_team(t))return 0;
 if(!club || slot>=20 || !person || !eligible(club,rd32(g_mem,person),t)){rt_ret_stdcall(0,4);return 1;}
 YouthTactics *s=state(club,t);uint32_t id=rd32(g_mem,person);
 for(unsigned i=0;i<20;i++)if(youth_record_id(s->record,2+i*4)==id)youth_record_put(s->record,2+i*4,UINT32_MAX);
 youth_record_put(s->record,2+slot*4,id);s->undo_valid=0;rt_ret_stdcall(1,4);return 1;
}

void o_008968f0(void);
RT_WRAP(008968f0, youth_get_player)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_008968f0();if(!rt_unwinding && cpu.eax && !player_senior_eligible(cpu.eax))cpu.eax=0;return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 if(rt_arg(1)<20)value=selected(club,s,rt_arg(1));
 rt_ret_stdcall(value,3);
}

void o_00896c60(void);
RT_WRAP(00896c60, youth_remove_player)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_00896c60();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 uint32_t person=rt_arg(1);if(person){uint32_t id=rd32(g_mem,person);unsigned end=rt_arg(3)?0x82:0x4e;for(unsigned o=2;o<=end;o+=4){if(youth_record_id(s->record,o)==id)youth_record_put(s->record,o,UINT32_MAX);if(youth_record_id(s->undo,o)==id)youth_record_put(s->undo,o,UINT32_MAX);}value=1;}
 rt_ret_stdcall(value,4);
}

void o_00896e90(void);
RT_WRAP(00896e90, youth_clear_slot)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_00896e90();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 if(rt_arg(1)<20){youth_record_put(s->record,2+rt_arg(1)*4,UINT32_MAX);s->undo_valid=0;value=1;}
 rt_ret_stdcall(value,3);
}

void o_00896fe0(void);
RT_WRAP(00896fe0, youth_clear_restore)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(1));
 if(!club || !valid_team(team)){o_00896fe0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 if(rt_arg(3)){if(rt_arg(2) && s->undo_valid)memcpy(s->record+2,s->undo+2,80);s->undo_valid=0;}else{if(rt_arg(2)){memcpy(s->undo+2,s->record+2,80);s->undo_valid=1;}memset(s->record+2,255,80);}value=1;
 rt_ret_stdcall(value,4);
}

void o_00897250(void);
RT_WRAP(00897250, youth_has_undo)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(1));
 if(!club || !valid_team(team)){o_00897250();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 value=(uint32_t)s->undo_valid;
 rt_ret_stdcall(value,2);
}

void o_008972c0(void);
RT_WRAP(008972c0, youth_find_slot)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_008972c0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 value=255;uint32_t person=rt_arg(1);if(person)for(unsigned i=0;i<20;i++)if(selected(club,s,i)==person){value=i;break;}
 rt_ret_stdcall(value,3);
}

void o_008973e0(void);
RT_WRAP(008973e0, youth_swap_slots)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(3));
 if(!club || !valid_team(team)){o_008973e0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 unsigned a=rt_arg(1),b=rt_arg(2);if(a<20 && b<20){uint32_t id=youth_record_id(s->record,2+a*4);youth_record_put(s->record,2+a*4,youth_record_id(s->record,2+b*4));youth_record_put(s->record,2+b*4,id);s->undo_valid=0;value=1;}
 rt_ret_stdcall(value,4);
}

void o_00897590(void);
RT_WRAP(00897590, youth_captain_slot)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(1));
 if(!club || !valid_team(team)){o_00897590();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 value=rt_arg(2)?255:0;uint32_t id=youth_record_id(s->record,0x52);for(unsigned i=0;id!=UINT32_MAX && i<20;i++)if(selected(club,s,i) && youth_record_id(s->record,2+i*4)==id){value=i;break;}
 rt_ret_stdcall(value,3);
}

void o_008976a0(void);
RT_WRAP(008976a0, youth_get_captain)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(1));
 if(!club || !valid_team(team)){o_008976a0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 value=youth_record_id(s->record,0x52);if(value!=UINT32_MAX && !eligible(club,value,team)){youth_record_put(s->record,0x52,UINT32_MAX);value=UINT32_MAX;}
 rt_ret_stdcall(value,2);
}

void o_00897760(void);
RT_WRAP(00897760, youth_captain_from_slot)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_00897760();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 uint32_t person=selected(club,s,rt_arg(1));if(person){youth_record_put(s->record,0x52,rd32(g_mem,person));value=1;}
 rt_ret_stdcall(value,3);
}

void o_00897880(void);
RT_WRAP(00897880, youth_set_captain)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_00897880();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 uint32_t person=rt_arg(1);if(person && eligible(club,rd32(g_mem,person),team)){youth_record_put(s->record,0x52,rd32(g_mem,person));value=1;}
 rt_ret_stdcall(value,3);
}

void o_00897990(void);
RT_WRAP(00897990, youth_get_set_piece)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(3));
 if(!club || !valid_team(team)){o_00897990();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 unsigned role=rt_arg(1),choice=rt_arg(2);if(role<5 && choice<2){unsigned o=0x5eu +(role*2+choice)*4;uint32_t id=youth_record_id(s->record,o);if(id!=UINT32_MAX && eligible(club,id,team))value=rd32(g_mem,0xae23bcu)+id*110u;else youth_record_put(s->record,o,UINT32_MAX);}
 rt_ret_stdcall(value,4);
}

void o_00897bb0(void);
RT_WRAP(00897bb0, youth_set_set_piece)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(4));
 if(!club || !valid_team(team)){o_00897bb0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 unsigned role=rt_arg(1),choice=rt_arg(2);uint32_t person=rt_arg(3);if(role<5 && choice<2 && (!person || eligible(club,rd32(g_mem,person),team))){unsigned o=0x5eu +(role*2+choice)*4;youth_record_put(s->record,o,person?rd32(g_mem,person):UINT32_MAX);if(!person && !choice){youth_record_put(s->record,o,youth_record_id(s->record,o+4));youth_record_put(s->record,o+4,UINT32_MAX);}value=1;}
 rt_ret_stdcall(value,5);
}

void o_00897dc0(void);
RT_WRAP(00897dc0, youth_get_playmaker)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_00897dc0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 unsigned choice=rt_arg(1);if(choice<2){unsigned o=0x56+choice*4;uint32_t id=youth_record_id(s->record,o);if(id!=UINT32_MAX && eligible(club,id,team))value=rd32(g_mem,0xae23bcu)+id*110u;else youth_record_put(s->record,o,UINT32_MAX);}
 rt_ret_stdcall(value,3);
}

void o_00897ee0(void);
RT_WRAP(00897ee0, youth_set_playmaker)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(3));
 if(!club || !valid_team(team)){o_00897ee0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 unsigned choice=rt_arg(1);uint32_t person=rt_arg(2);if(choice<2 && (!person || eligible(club,rd32(g_mem,person),team))){unsigned o=0x56+choice*4;youth_record_put(s->record,o,person?rd32(g_mem,person):UINT32_MAX);if(!person && !choice){youth_record_put(s->record,o,youth_record_id(s->record,o+4));youth_record_put(s->record,o+4,UINT32_MAX);}value=1;}
 rt_ret_stdcall(value,4);
}

void o_00898040(void);
RT_WRAP(00898040, youth_get_shootout)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_00898040();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 value=255;if(rt_arg(1)<11)value=s->record[0x86+rt_arg(1)];
 rt_ret_stdcall(value,3);
}

void o_00898150(void);
RT_WRAP(00898150, youth_set_shootout)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(3));
 if(!club || !valid_team(team)){o_00898150();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 unsigned order=rt_arg(1);int slot=(int8_t)rt_arg(2);if(order<11 && slot>=-1 && slot<20){s->record[0x86+order]=(uint8_t)slot;value=1;}
 rt_ret_stdcall(value,4);
}

void o_008983f0(void);
RT_WRAP(008983f0, youth_copy_record)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_008983f0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 if(rt_arg(1)){for(unsigned i=0;i<20;i++)selected(club,s,i);memcpy(g_mem+rt_arg(1),s->record,YOUTH_SELECTION_SIZE);value=1;}
 rt_ret_stdcall(value,3);
}

void o_008984d0(void);
RT_WRAP(008984d0, youth_store_record)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_008984d0();return;}
 YouthTactics *s=state(club,team);uint32_t value=0;
 if(rt_arg(1)){uint8_t next[YOUTH_SELECTION_SIZE];memcpy(next,g_mem+rt_arg(1),sizeof next);int good=1;for(unsigned i=0;i<20;i++){uint32_t id=youth_record_id(next,2+i*4);if(id!=UINT32_MAX && !eligible(club,id,team))youth_record_put(next,2+i*4,UINT32_MAX);else if(id!=UINT32_MAX)for(unsigned j=0;j<i;j++)if(youth_record_id(next,2+j*4)==id)good=0;}for(unsigned i=0;i<11;i++)if((int8_t)next[0x86+i]<-1 || (int8_t)next[0x86+i]>19)good=0;if(good){memcpy(s->record,next,sizeof next);s->undo_valid=0;value=1;}}
 rt_ret_stdcall(value,3);
}

void o_00896660(void);
RT_WRAP(00896660, youth_get_tactic)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(1));
 if(!club || !valid_team(team)){o_00896660();return;}
 uint32_t block=tactic_block(club,team);if(!rt_unwinding)rt_ret_stdcall(block,2);
}
void o_008967d0(void);
RT_WRAP(008967d0, youth_set_tactic)
{
 uint32_t club=rt_arg(0);unsigned team=effective(club,rt_arg(2));
 if(!club || !valid_team(team)){o_008967d0();return;}
 uint32_t store=rd32(g_mem,0xde1d08u);int index=(int16_t)rt_arg(1);
 uint32_t n=rd32(g_mem,store+0x5f5)+rd32(g_mem,store+0x5fd);
 if(index<0 || (uint32_t)index>=n){rt_ret_stdcall(0,3);return;}
 flush();YouthTactics *s=state(club,team);free(s->tactic);s->tactic=NULL;
 s->record[0]=(uint8_t)index;s->record[1]=(uint8_t)((unsigned)index>>8);rt_ret_stdcall(1,3);
}
void o_005fbd00(void);
RT_WRAP(005fbd00, youth_manager_tactic)
{
 uint32_t manager=rt_arg(0);
 if(!manager)manager=rd32(g_mem,0xb74c26u+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);
 uint32_t club=manager?rd32(g_mem,manager+0x24):0;unsigned team=youth_context_team(club);
 if(!team){o_005fbd00();return;}
 uint32_t block=tactic_block(club,team);if(!rt_unwinding)rt_ret_stdcall(block,1);
}

static void clear_player(uint32_t club,uint32_t person)
{
 uint32_t store=rd32(g_mem,0xde1d08u);if(!store)return;
 club_team_context_suspend(1);
 for(unsigned bank=0;bank<2 && !rt_unwinding;bank++){
  uint32_t drop[]={club,bank,0,1};invoke(0x896fe0u,store,4,drop);
  if(rt_unwinding)break;
  uint32_t remove[]={club,person,bank,1};invoke(0x896c60u,store,4,remove);
 }
 club_team_context_suspend(0);
 if(!rt_unwinding)youth_tactics_remove(rd32(g_mem,club),rd32(g_mem,person));
}
void o_004cbd20(void);
RT_WRAP(004cbd20, youth_original_squad_move)
{
 uint32_t person=rt_arg(0),club=rt_arg(1);unsigned old;
 int extended=person && club && club_team_assigned(rd32(g_mem,club),rd32(g_mem,person),&old);
 if(extended&&player_academy_locked(person)){rt_ret_stdcall(0,3);return;}
 o_004cbd20();
 if(rt_unwinding || !cpu.eax || !extended)return;
 uint32_t q[]={person,club};uint32_t status=(invoke(0x4cc130u,rd32(g_mem,0xae1050u),2,q)&0xffu);
 if(rt_unwinding)return;
 clear_player(club,person);if(rt_unwinding)return;
 if(!club_team_move(rd32(g_mem,club),rd32(g_mem,person),status==2?CLUB_RESERVES:CLUB_FIRST,(int16_t)rd16(g_mem,person+0x18)))rt_fatal("cannot retain original squad move");
}
int club_team_move_guest(uint32_t club,uint32_t person,unsigned team)
{
 if(!club || !person || team>=CLUB_TEAMS || !youth_category_enabled_for(club,team) || rd32(g_mem,person)>=rd32(g_mem,0xae2364u))return 0;
 if(team<CLUB_U20&&player_academy_locked(person))return 0;
 int age=(int16_t)rd16(g_mem,person+0x18);if(!academy_player_eligible(club,team,person) || !player_is_visible(person) || !club_team_eligible(team,age))return 0;
 uint32_t owner[]={club,0,1};if(!invoke(0x600c90u,0,3,owner) || rt_unwinding)return 0;
 uint32_t data=rt_club_roster_data(club,0),cap=rt_club_roster_capacity(club);int found=0;
 for(uint32_t i=0;i<cap;i++)if(rd32(g_mem,data+i*4)==person){found=1;break;}
 if(!found)return 0;
 if(team<CLUB_U20){
  uint32_t q[]={person,club};uint32_t current=(invoke(0x4cc130u,rd32(g_mem,0xae1050u),2,q)&0xffu);
  if(rt_unwinding)return 0;
  if(current!=(team==CLUB_FIRST?1u:2u)){
   uint32_t move[]={person,club,0};uint32_t ok=invoke(0x4cbd20u,rd32(g_mem,0xae1050u),3,move);
   if(rt_unwinding || !ok)return 0;
   current=(invoke(0x4cc130u,rd32(g_mem,0xae1050u),2,q)&0xffu);
   if(rt_unwinding || current!=(team==CLUB_FIRST?1u:2u))return 0;
  }
 }
 clear_player(club,person);if(rt_unwinding)return 0;
 return club_team_move(rd32(g_mem,club),rd32(g_mem,person),team,age);
}
