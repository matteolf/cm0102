/* Additional coach assignments. Keep the original six-record save/UI format
 * intact and evaluate additional coaches through 0x8b2880 in batches. Every
 * temporary cache/record change is restored, including on an unwind return.
 * The original five category formulas and workload penalties remain in use. */
#include "../rt.h"
#include "../rt_host.h"
#include <stdlib.h>
#include "training_assignments.h"

typedef struct { uint32_t staff; uint8_t mask, score[5], base; } Coach;
typedef struct ClubTraining {
    struct ClubTraining *next;
    uint32_t club, self, manager, revision, count, extended;
    Coach *rows;
} ClubTraining;
static ClubTraining *clubs;

uint32_t rt_club_coach_revision(void);
void o_008b2880(void);
void o_008b23b0(void);
void o_008b41d0(void);

static ClubTraining *find(uint32_t club)
{
    for (ClubTraining *p = clubs; p; p = p->next) if (p->club == club) return p;
    return NULL;
}
static void set_mask(uint32_t club,uint32_t staff,uint8_t mask)
{
    if(!coach_assignment_set(club,staff,mask))rt_fatal("cannot store coach assignment");
}
void rt_training_coaches_forget(void)
{
    while (clubs) {ClubTraining *p=clubs;clubs=p->next;free(p->rows);free(p);}
    rt_training_players_reset();
}
void rt_training_coaches_reset(void)
{
    rt_training_coaches_forget();
    coach_assignment_reset();
}
static uint32_t block(uint32_t self, uint32_t manager)
{
    if (!self || !manager) return 0;
    uint32_t n=rd32(g_mem,0xae2364u), id=rd32(g_mem,manager);
    if (id>=n || n-id-1>=16) return 0;
    return self+0x652du+(n-id-1)*54;
}
static uint8_t mask_of(uint32_t at)
{
    uint8_t mask=0;
    for(unsigned k=0;k<5;k++) if(rd8(g_mem,at+4+k)) mask|=(uint8_t)(1u<<k);
    return mask;
}
static int call_update(uint32_t self,uint32_t club,uint32_t manager)
{
    Cpu saved=cpu;
    cpu.ecx=self;
    cpu.esp-=4;wr32(g_mem,cpu.esp,manager);
    cpu.esp-=4;wr32(g_mem,cpu.esp,club);
    cpu.esp-=4;wr32(g_mem,cpu.esp,RT_RETURN_ADDR);
    o_008b2880();
    if(rt_unwinding)return 0;
    cpu=saved;return 1;
}
static void append(Coach *rows,uint32_t *n,uint32_t staff,uint32_t club_id)
{
    if(!staff || rd32(g_mem,staff)>=rd32(g_mem,0xae2364u))return;
    for(uint32_t i=0;i<*n;i++)if(rd32(g_mem,rows[i].staff)==rd32(g_mem,staff))return;
    Coach *r=&rows[(*n)++];r->staff=staff;
    uint8_t mask; r->mask=coach_assignment_get(club_id,rd32(g_mem,staff),&mask)?mask:31;
}
static int refresh(uint32_t self,uint32_t club,uint32_t manager)
{
    uint32_t records=block(self,manager);
    if(!records || !club)return 0;
    Cpu saved=cpu;
    uint32_t args[]={club,0,1};
    uint32_t related=rt_callback(0x540a50u,3,args);
    if(rt_unwinding)return 0;
    cpu=saved;
    uint32_t assistant=rt_callback(0x53cb80u,1,args);
    if(rt_unwinding)return 0;
    cpu=saved;
    uint32_t data[2]={rt_club_coach_data(club,0),0};
    uint32_t cap[2]={rt_club_coach_capacity(club),0};
    if(related && related!=club){data[1]=rt_club_coach_data(related,0);cap[1]=rt_club_coach_capacity(related);}
    uint64_t room=1u+(uint64_t)cap[0]+cap[1];
    if(room>SIZE_MAX/sizeof(Coach))rt_fatal("coach assignments exceed host address space");
    Coach *rows=calloc((size_t)room,sizeof *rows);
    if(!rows)rt_fatal("cannot allocate coach training rows");
    uint32_t n=0,id=rd32(g_mem,club);
    append(rows,&n,assistant,id);
    for(unsigned side=0;side<2;side++)for(uint32_t i=0;i<cap[side];i++)append(rows,&n,rd32(g_mem,data[side]+4*i),id);
    /* Apply saved/explicit masks to any coach now present in the legacy six.
     * The legacy setter updates these masks before it calls the updater. */
    int changed=0;
    for(unsigned i=0;i<6;i++) {
        uint32_t at=records+i*9,staff=rd32(g_mem,at);
        if(staff==UINT32_MAX)continue;
        uint8_t mask;
        if(coach_assignment_get(id,staff,&mask) && mask!=mask_of(at)) {
            for(unsigned k=0;k<5;k++)wr8(g_mem,at+4+k,(mask>>k)&1u);
            changed=1;
        }
    }
    if(changed && !call_update(self,club,manager)){free(rows);return 0;}
    uint8_t legacy[54],cache[20];
    memcpy(legacy,g_mem+records,sizeof legacy);memcpy(cache,g_mem+club+0x19f,sizeof cache);
    for(uint32_t i=0;i<n;i++)for(unsigned j=0;j<6;j++)if(rd32(g_mem,rows[i].staff)==rd32(g_mem,records+j*9)) {
        rows[i].base=1;rows[i].mask=mask_of(records+j*9);
        memcpy(rows[i].score,g_mem+records+j*9+4,5);break;
    }
    uint32_t cursor=0;
    while(cursor<n) {
        uint32_t batch[5],used=0;
        while(cursor<n && used<5){if(!rows[cursor].base)batch[used++]=cursor;cursor++;}
        if(!used)continue;
        memset(g_mem+club+0x19f,0,20);
        for(unsigned i=0;i<6;i++){wr32(g_mem,records+i*9,UINT32_MAX);memset(g_mem+records+i*9+4,0,5);}
        for(uint32_t i=0;i<used;i++) {
            Coach *r=&rows[batch[i]];
            wr32(g_mem,club+0x19f+i*4,r->staff);wr32(g_mem,records+i*9,rd32(g_mem,r->staff));
            for(unsigned k=0;k<5;k++)wr8(g_mem,records+i*9+4+k,(r->mask>>k)&1u);
        }
        int ok=call_update(self,club,manager);
        if(ok)for(uint32_t i=0;i<used;i++)for(unsigned j=0;j<6;j++)
            if(rd32(g_mem,records+j*9)==rd32(g_mem,rows[batch[i]].staff))
                memcpy(rows[batch[i]].score,g_mem+records+j*9+4,5);
        memcpy(g_mem+club+0x19f,cache,20);memcpy(g_mem+records,legacy,54);
        if(!ok){free(rows);return 0;}
    }
    ClubTraining *p=find(club);
    if(!p){p=calloc(1,sizeof *p);if(!p)rt_fatal("cannot allocate club training");p->club=club;p->next=clubs;clubs=p;}
    free(p->rows);p->rows=rows;p->count=n;p->extended=0;
    for(uint32_t i=0;i<n;i++)if(!rows[i].base)p->extended=1;
    if(p->extended)for(uint32_t i=0;i<n;i++)if(rows[i].base)
        set_mask(id,rd32(g_mem,rows[i].staff),rows[i].mask);
    p->self=self;p->manager=manager;p->revision=rt_club_coach_revision();
    return 1;
}
RT_WRAP(008b2880, extended_coach_training_update)
{
    uint32_t self=cpu.ecx,club=rt_arg(0),manager=rt_arg(1);
    if(!manager && club)manager=rd32(g_mem,club+0xcf);
    o_008b2880();
    if(!rt_unwinding)refresh(self,club,manager);
}
RT_WRAP(008b23b0, extended_coach_training_set)
{
    uint32_t manager=rt_arg(0),input=rt_arg(1),club=manager?rd32(g_mem,manager+0x39):0;
    if(club && input && block(cpu.ecx,manager))for(unsigned i=0;i<6;i++){
        uint32_t staff=rd32(g_mem,input+i*9);
        uint8_t old;ClubTraining *p=find(club);
        if(staff!=UINT32_MAX && ((p && p->extended) || coach_assignment_get(rd32(g_mem,club),staff,&old)))
            set_mask(rd32(g_mem,club),staff,mask_of(input+i*9));
    }
    o_008b23b0();
}
static ClubTraining *ensure(uint32_t club,uint32_t self)
{
    if(!club)return NULL;
    uint32_t manager=rd32(g_mem,club+0xcf);
    if(!block(self,manager))return NULL;
    ClubTraining *p=find(club);
    if(!p || p->self!=self || p->manager!=manager || p->revision!=rt_club_coach_revision()) {
        if(!call_update(self,club,manager) || !refresh(self,club,manager))return NULL;
        p=find(club);
    }
    return p;
}
RT_WRAP(008b41d0, extended_coach_training_rating)
{
    uint32_t self=cpu.ecx,club=rt_arg(0),category=rt_arg(1);
    o_008b41d0();
    if(rt_unwinding || category>=5)return;
    ClubTraining *p=ensure(club,self);
    if(!p || rt_unwinding || !p->extended)return;
    uint64_t total=0;uint32_t count=0;
    for(uint32_t i=0;i<p->count;i++)if(p->rows[i].score[category]){total+=p->rows[i].score[category];count++;}
    /* Original denominators for 1..6 coaches. Beyond six, continue the last
     * 0.15 workload increment; all coaches contribute with diminishing returns. */
    static const float denominators[]={1.0,1.45,1.7,1.9,2.05,2.2};
    double denominator=count<=6?denominators[count?count-1:0]:2.2+0.15*(count-6);
    double rating=fround(fround((double)total/denominator)*(40.0/7.0));
    if(rating<50)rating=50;
    if(rating>32767)rating=32767;
    cpu.eax=(cpu.eax&0xffff0000u)|(uint16_t)rating;
}
static int editable(uint32_t club)
{
    Cpu saved=cpu;uint32_t args[]={club,0,1};
    uint32_t own=rt_callback(0x600c90u,3,args);
    if(rt_unwinding)return 0;
    cpu=saved;return own!=0;
}
uint32_t rt_training_coach_count(uint32_t club)
{
    if(!club || !editable(club))return 0;
    ClubTraining *p=ensure(club,rd32(g_mem,0xde1f44u));return p?p->count:0;
}
uint32_t rt_training_coach_staff(uint32_t club,uint32_t index)
{
    ClubTraining *p=find(club);return p && index<p->count?p->rows[index].staff:0;
}
uint32_t rt_training_coach_mask(uint32_t club,uint32_t index)
{
    ClubTraining *p=find(club);return p && index<p->count?p->rows[index].mask:0;
}
int rt_training_coach_toggle(uint32_t club,uint32_t index,uint32_t category)
{
    if(!club || !editable(club))return 0;
    ClubTraining *p=ensure(club,rd32(g_mem,0xde1f44u));
    if(!p || index>=p->count || category>=5)return 0;
    set_mask(rd32(g_mem,club),rd32(g_mem,p->rows[index].staff),(uint8_t)(p->rows[index].mask^(1u<<category)));
    return call_update(p->self,club,p->manager) && refresh(p->self,club,p->manager);
}

uint32_t rt_training_coach_score(uint32_t club,uint32_t index,uint32_t category)
{
    ClubTraining *p=find(club);
    return p && index<p->count && category<5?p->rows[index].score[category]:0;
}
