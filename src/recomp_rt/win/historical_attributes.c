#include "historical_attributes.h"
#include <string.h>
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
        if(value<1 || value>20){value=resolved[off];if(value<1 || value>20)value=1;}
        if(historical_attribute_relative(off)){
            int relative=value*10-ca;
            if(relative>200)relative=200;
            if(relative< -200)relative= -200;
            value=relative/2; /* original signed division truncates toward zero */
        }
        out[off]=(uint8_t)value;
    }
}
