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
void historical_database_mature(uint8_t database[70],int age)
{
    int ca=(int16_t)historical_best_u16(database+5);
    int pa=(int16_t)historical_best_u16(database+7);
    if(ca<1||ca>200)return;
    /* Existing database actors retain their observed ability. The floor only
     * fills an immature profile; it never reduces a stronger source. */
    int target=historical_ability_at_age(ca,pa,age);
    if(target<=ca)return;
    for(unsigned off=0x1e;off<=0x43;off++)if(historical_attribute_relative(off)){
        int absolute=(int8_t)database[off];if(absolute<1||absolute>20)continue;
        int relative=(absolute*10-ca)/2;
        int value=(target+2*relative)/10;
        database[off]=(uint8_t)(value<1?1:value>20?20:value);
    }
    historical_best_put16(database+5,(unsigned)target);
}
int historical_attribute_relative(unsigned off)
{
    /* Original 0x53a610 vector entries 14..31 (0x5389f3..0x538a4b). */
    return off>=0x1e && off<=0x43 && ((UINT64_C(0x291eb83361)>>(off-0x1e))&1u);
}
void historical_attributes_prepare(uint8_t out[70],const uint8_t database[70],const uint8_t resolved[70],int ca)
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
        if(value<1 || value>20){
            value=resolved[off];
            if(value<1 || value>20){
                /* A missing absolute skill is not a literal zero. Relative
                 * neutral (raw 0) displays at CA/10 in the native getter. */
                value=historical_attribute_relative(off)?ca/10:1;
                if(value<1)value=1;if(value>20)value=20;
            }
        }
        if(historical_attribute_relative(off)){
            int relative=value*10-ca;
            if(relative>200)relative=200;
            if(relative< -200)relative= -200;
            value=relative/2; /* original signed division truncates toward zero */
        }
        out[off]=(uint8_t)value;
    }
}
