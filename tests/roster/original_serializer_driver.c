Cpu cpu;
Fpu fpu;
uint8_t *g_mem;
int rt_unwinding;
static uint8_t stored[1000 * 110];
static size_t stored_size;
static int short_io;
static unsigned writes, reads;
static void write_rows(void)
{
    uint32_t data=rt_arg(0),size=rt_arg(1),count=rt_arg(2);
    assert(size==110 && (uint64_t)size*count<=sizeof stored);
    stored_size=(size_t)size*count;
    memcpy(stored,g_mem+data,stored_size);
    writes++;
    rt_ret_cdecl(short_io?count-1:count);
}
static void read_rows(void)
{
    uint32_t data=rt_arg(0),size=rt_arg(1),count=rt_arg(2);
    assert(size==110 && (uint64_t)size*count==stored_size);
    memcpy(g_mem+data,stored,stored_size);
    reads++;
    rt_ret_cdecl(short_io?count-1:count);
}
void f_00932e10(void){write_rows();}
void f_00945ce6(void){write_rows();}
void f_00932c30(void){read_rows();}
void f_00945bfe(void){read_rows();}
void rt_fell_off(uint32_t at){fprintf(stderr,"fell off %x\n",at);abort();}
void rt_unimpl(uint32_t at,const char *why){fprintf(stderr,"unimpl %x %s\n",at,why);abort();}
static uint32_t invoke(void(*fn)(void),uint32_t a,uint32_t b,uint32_t c,uint32_t d)
{
    cpu=(Cpu){0};cpu.esp=0x900000;
    wr32(g_mem,cpu.esp,0xdeadbeef);
    wr32(g_mem,cpu.esp+4,a);wr32(g_mem,cpu.esp+8,b);wr32(g_mem,cpu.esp+12,c);wr32(g_mem,cpu.esp+16,d);
    fn();assert(cpu.esp==0x900004);return cpu.eax;
}
int main(void)
{
    enum {FROM=0x10000,TO=0x40000,ENTRY=0x80000};
    static const uint32_t counts[]={1,50,51,127,128,256,1000};
    g_mem=calloc(1,0xa00000);assert(g_mem);
    for(size_t k=0;k<sizeof counts/sizeof *counts;k++) for(uint32_t zipped=0;zipped<2;zipped++){
        uint32_t n=counts[k];
        for(uint32_t i=0;i<n;i++){
            for(unsigned j=0;j<110;j++)g_mem[FROM+i*110+j]=(uint8_t)(i*37+j*11);
            wr32(g_mem,FROM+i*110,i);wr32(g_mem,FROM+i*110+0x39,7);
            g_mem[FROM+i*110+0x3d]=(uint8_t)(i%3==0?8:i%3==1?15:11);
        }
        unsigned before=writes;
        assert(invoke(f_0054e720,0x1234,zipped,FROM,n)==1);
        assert(writes==before+1 && stored_size==(size_t)n*110);
        assert(!memcmp(stored,g_mem+FROM,stored_size));
        memset(g_mem+TO,0xcc,stored_size);
        wr32(g_mem,ENTRY+0x37,n);wr32(g_mem,ENTRY+0x3f,2);
        before=reads;
        assert(invoke(f_0054e630,0x1234,zipped,TO,ENTRY)==1);
        assert(reads==before+1 && !memcmp(g_mem+FROM,g_mem+TO,stored_size));
        for(uint32_t i=0;i<n;i++)assert(rd32(g_mem,TO+i*110+0x39)==7 && g_mem[TO+i*110+0x3d]==(uint8_t)(i%3==0?8:i%3==1?15:11));
        short_io=1;
        assert(invoke(f_0054e720,0x1234,zipped,FROM,n)==0);
        assert(invoke(f_0054e630,0x1234,zipped,TO,ENTRY)==0);
        short_io=0;
    }
    free(g_mem);
    puts("original staff serializer: player/coach/mixed jobs, raw and archive-call paths passed for 1/50/51/127/128/256/1000 rows; short I/O rejected");
    return 0;
}
