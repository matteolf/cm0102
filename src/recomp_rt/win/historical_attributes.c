#include "historical_attributes.h"
#include <string.h>
int historical_ability_at_age(int ca,int pa,int age)
{
    if(ca<1||ca>200)ca=50;
    pa=historical_potential_rank(pa);if(pa<ca)pa=ca;
    if(age<12)age=12;
    int scale=age>=20?100:25+(age-12)*75/8;
    int floor=age>=24?95:age>=20?80+(age-20)*15/4:
              age>=16?55+(age-16)*25/4:25+(age-12)*30/4;
    int target=ca*scale/100,minimum=pa*floor/100;
    if(target<minimum)target=minimum;
    return target<1?1:target>200?200:target;
}
int historical_missing_skill(int ca,int pa,int age)
{
    int potential=historical_potential_rank(pa);
    if(potential<ca)potential=ca;
    /* Use a baseline below the top of the scale so unknown skills do not
     * make a high-potential player uniformly elite. */
    int skill=(3*historical_ability_at_age(potential,potential,age)+20)/40;
    return skill<1?1:skill;
}
void historical_database_mature(uint8_t database[70],int age)
{
    int ca=(int16_t)historical_best_u16(database+5);
    int pa=(int16_t)historical_best_u16(database+7);
    int target=historical_ability_at_age(ca,pa,age);
    int missing=historical_missing_skill(ca,pa,age);
    if(ca<1||ca>200){
        ca=target;
        historical_best_put16(database+5,(unsigned)ca);
    }
    for(unsigned off=0x1b;off<=0x44;off++){
        int absolute=(int8_t)database[off];
        if(absolute<1||absolute>20)database[off]=(uint8_t)missing;
        else if(target>ca&&historical_attribute_relative(off)){
            int relative=(absolute*10-ca)/2;
            int value=(target+2*relative)/10;
            database[off]=(uint8_t)(value<1?1:value>20?20:value);
        }
    }
    if(target>ca)historical_best_put16(database+5,(unsigned)target);
    if(!historical_potential_rank(pa))
        historical_best_put16(database+7,historical_best_u16(database+5));
}
int historical_attribute_relative(unsigned off)
{
    /* Original 0x53a610 vector entries 14..31 (0x5389f3..0x538a4b). */
    return off>=0x1e && off<=0x43 && ((UINT64_C(0x291eb83361)>>(off-0x1e))&1u);
}
void historical_attributes_prepare(uint8_t out[70],const uint8_t database[70],const uint8_t resolved[70],int ca,int effective_ca,int missing)
{
    memcpy(out,database,70);
    /* Right/left/centre are independent of the positional lines. A catalogue
     * can omit all three; keep the native regen's resolved sides in that case.
     * Explicit sides (and their zero alternatives) remain authoritative. */
    int sides=0;
    for(unsigned off=0x17;off<=0x19;off++)
        if(database[off]>=1 && database[off]<=20)sides=1;
    if(!sides)for(unsigned off=0x17;off<=0x19;off++)
        out[off]=resolved[off]<=20?resolved[off]:0;
    /* Position zeros mean 'does not play there', not an unknown skill. */
    for(unsigned off=0x1b;off<=0x44;off++){
        int value=(int8_t)database[off];
        int inferred=value<1||value>20;
        int anchor=ca;
        if(inferred){
            value=missing;
            anchor=effective_ca;
        }
        if(historical_attribute_relative(off)){
            int relative=value*10-anchor;
            if(relative>200)relative=200;
            if(relative< -200)relative= -200;
            /* The displayed rating divides by ten after adding CA. Round
             * inferred positive offsets up to preserve the inferred rating. */
            value=(relative+(inferred&&relative>0))/2;
        }
        out[off]=(uint8_t)value;
    }
}
