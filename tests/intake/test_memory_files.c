#define _POSIX_C_SOURCE 200809L
/* Links the real files.c registry, CreateFileA and ReadFile. Only original services/options and
 * the season-record input fixture are doubled; memory registration/lookup/open/read are not. */
#include "win.h"
#include "options.h"
#include "historical_names.h"
#include "host.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>

Cpu cpu;
uint8_t *g_mem;
char win_game_dir[1024],win_exe_path[1024];
int win_trace;
uint32_t win_last_error;
#ifdef TEST_COUNT_READS
static unsigned host_reads;
long __real_host_read(int fd,void *buf,uint32_t n);
long __wrap_host_read(int fd,void *buf,uint32_t n)
{host_reads++;return __real_host_read(fd,buf,n);}
#endif
static uint8_t source_index[8+22*67],source_first[17*60],source_last[17*60],source_common[17*60];
static const char *const data_names[]={"index.dat","first_names.dat","second_names.dat","common_names.dat"};
static const uint8_t *const source_blocks[]={source_index,source_first,source_last,source_common};
static const size_t source_sizes[]={sizeof source_index,sizeof source_first,sizeof source_last,sizeof source_common};

static int ai_tactics;
int options_enum(OptionId id) { return id==OPT_NICK_AI_TACTICS?ai_tactics:DATABASE_3968; }
const char *options_string(OptionId id) { return id==OPT_NICK_AI_TACTICS?(ai_tactics?"lite":"off"):""; }
int options_bool(OptionId id) { (void)id;return 0; }
int32_t win_bias_minutes(void) { abort(); }
void win_put_systemtime(uint32_t p,const struct tm *t,uint32_t ms)
{ (void)p;(void)t;(void)ms;abort(); }
int dbfolders_path(const char *root,const char *name,char *out,size_t room)
{ (void)root;(void)name;(void)out;(void)room;return 0; }
void rt_fatal(const char *fmt,...)
{ va_list ap;va_start(ap,fmt);vfprintf(stderr,fmt,ap);va_end(ap);abort(); }
int season_records_merged(int i,const char **name,const uint8_t **data,size_t *size)
{
    if(i<0||i>=4)return 0;*name=data_names[i];*data=source_blocks[i];*size=source_sizes[i];return 1;
}
void imp_CreateFileA(void);
void imp_ReadFile(void);
void imp_SetFilePointer(void);

static void args(const uint32_t *values,size_t n)
{ cpu.esp=0x1000;for(size_t i=0;i<n;i++)wr32(g_mem,cpu.esp+4+(uint32_t)i*4,values[i]); }
static uint32_t open_name(const char *relative)
{
    char host[1400],windows[1600];snprintf(host,sizeof host,"%s/Data/%s",win_game_dir,relative);
    win_windows_path(host,windows,sizeof windows);strcpy((char *)g_mem+0x2000,windows);
    uint32_t a[]={0x2000,0x80000000u,0,0,3,0,0};args(a,7);imp_CreateFileA();
    assert(cpu.eax!=UINT32_MAX);assert(win_is_file_handle(cpu.eax));return cpu.eax;
}
static uint32_t read_at(uint32_t handle,uint32_t offset,uint32_t bytes)
{
    uint32_t seek[]={handle,offset,0,0};args(seek,4);imp_SetFilePointer();assert(cpu.eax==offset);
    memset(g_mem+0x3000,0xee,4096);uint32_t a[]={handle,0x3000,bytes,0x4000,0};args(a,5);imp_ReadFile();
    assert(cpu.eax==1);return rd32(g_mem,0x4000);
}
static void disk_unchanged(const char *dir)
{
    char path[1400];uint8_t actual[8+22*67];
    for(int i=0;i<4;i++){
        snprintf(path,sizeof path,"%s/%s",dir,data_names[i]);FILE *f=fopen(path,"rb");assert(f);
        assert(fread(actual,1,sizeof actual,f)==source_sizes[i]);assert(!memcmp(actual,source_blocks[i],source_sizes[i]));fclose(f);
    }
}

static uint32_t read_next(uint32_t h,uint32_t bytes)
{
    uint32_t a[]={h,0x5000,bytes,0x4000,0};args(a,5);imp_ReadFile();
    assert(cpu.eax==1);return rd32(g_mem,0x4000);
}
static uint32_t seek_to(uint32_t h,int32_t off,unsigned method)
{uint32_t a[]={h,(uint32_t)off,0,method};args(a,4);imp_SetFilePointer();return cpu.eax;}
static void read_ahead_test(const char *dir)
{
    enum{SIZE=3*65536+3};uint8_t *data=malloc(SIZE);assert(data);
    for(unsigned i=0;i<SIZE;i++)data[i]=(uint8_t)(i*17u+(i>>8));
    const char *names[]={"read-test.dat","read-test.txt"};char path[1500];
    for(unsigned ext=0;ext<2;ext++){
        snprintf(path,sizeof path,"%s/%s",dir,names[ext]);FILE *f=fopen(path,"wb");assert(f);
        assert(fwrite(data,1,SIZE,f)==SIZE);assert(!fclose(f));
        uint32_t h=open_name(names[ext]);
#ifdef TEST_COUNT_READS
        host_reads=0;
#endif
        for(unsigned at=0;at<SIZE;){unsigned n=SIZE-at<4096?SIZE-at:4096;
            assert(read_next(h,4096)==n);assert(!memcmp(g_mem+0x5000,data+at,n));at+=n;}
        assert(read_next(h,4096)==0);
#ifdef TEST_COUNT_READS
        if(!ext)assert(host_reads==6);else assert(host_reads==51);
        printf("%s: %u host reads for 50 sequential requests\n",names[ext],host_reads);
#endif
        assert(seek_to(h,7,0)==7);assert(read_next(h,3)==3);assert(!memcmp(g_mem+0x5000,data+7,3));
        assert(seek_to(h,0,1)==10);assert(read_next(h,3)==3);assert(!memcmp(g_mem+0x5000,data+10,3));
        assert(seek_to(h,-2,1)==11);assert(read_next(h,5)==5);assert(!memcmp(g_mem+0x5000,data+11,5));
        assert(seek_to(h,-1000,1)==UINT32_MAX);assert(read_next(h,4)==4);assert(!memcmp(g_mem+0x5000,data+16,4));
        assert(seek_to(h,-5,2)==SIZE-5);assert(read_next(h,20)==5);assert(!memcmp(g_mem+0x5000,data+SIZE-5,5));
        assert(seek_to(h,SIZE+10,0)==SIZE+10);assert(read_next(h,20)==0);
        uint32_t other=open_name(names[ext]);assert(seek_to(h,2,0)==2);
        assert(read_next(other,9)==9);assert(!memcmp(g_mem+0x5000,data,9));
        assert(read_next(h,7)==7);assert(!memcmp(g_mem+0x5000,data+2,7));
        assert(seek_to(h,0,0)==0);assert(read_next(h,70000)==70000);assert(!memcmp(g_mem+0x5000,data,70000));
        assert(seek_to(h,0,0)==0);assert(read_next(h,13)==13);
        assert(read_next(h,70000)==70000);assert(!memcmp(g_mem+0x5000,data+13,70000));
        assert(win_close_file(h));assert(win_close_file(other));
        f=fopen(path,"wb");assert(f);assert(fwrite("fresh",1,5,f)==5);assert(!fclose(f));
        h=open_name(names[ext]);assert(read_next(h,20)==5);assert(!memcmp(g_mem+0x5000,"fresh",5));assert(win_close_file(h));
        assert(!unlink(path));
    }
    free(data);
}

int main(void)
{
    assert(!setenv("RECOMP_PREPARED_DIR","off",1));
    char temp[]="/tmp/bosman-memory-files-XXXXXX";assert(mkdtemp(temp));
    snprintf(win_game_dir,sizeof win_game_dir,"%s",temp);snprintf(win_user_dir,sizeof win_user_dir,"%s/user",temp);
    char dir[1400],path[1500];snprintf(dir,sizeof dir,"%s/Data",temp);assert(!host_mkdir(dir));
    g_mem=calloc(1,0x40000);assert(g_mem);
    wr32(source_index,4,16);
    for(int i=0;i<22;i++){uint8_t *e=source_index+8+i*67;wr32(e,51,i);wr32(e,63,1);if(i>=13&&i<=15)wr32(e,55,17);}
    for(unsigned i=0;i<17;i++){wr32(source_first,i*60+51,i);wr32(source_last,i*60+51,i);wr32(source_common,i*60+51,i);}
    strcpy((char *)source_first,"Existing");strcpy((char *)source_last,"Player");
    for(int i=0;i<4;i++){
        snprintf(path,sizeof path,"%s/%s",dir,data_names[i]);FILE *f=fopen(path,"wb");assert(f);
        assert(fwrite(source_blocks[i],1,source_sizes[i],f)==source_sizes[i]);assert(!fclose(f));
        win_memory_file(path,source_blocks[i],source_sizes[i]);
    }
    static const uint8_t club[]={9,8,7};snprintf(path,sizeof path,"%s/club.dat",dir);win_memory_file(path,club,sizeof club);
    /* Keep a real open handle across replacement: its slot and position must remain valid. */
    uint32_t old_first=open_name("first_names.dat");assert(read_at(old_first,0,60)==60);
    HistoricalNameRequest request={"Francesco","Camarda",""};char error[128];
    assert(historical_names_prepare(dir,&request,1,error,sizeof error)==2);
    uint32_t index=open_name("INDEX.DAT");assert(read_at(index,8+13*67+55,4)==4);assert(rd32(g_mem,0x3000)==34);
    uint32_t first=open_name("first_names.dat");assert(read_at(first,17*60,60)==60);assert(!strcmp((char *)g_mem+0x3000,"Francesco"));
    assert(read_at(old_first,17*60,60)==60);assert(!strcmp((char *)g_mem+0x3000,"Francesco"));
    uint32_t last=open_name("second_names.dat");assert(read_at(last,17*60,60)==60);assert(!strcmp((char *)g_mem+0x3000,"Camarda"));
    uint32_t other=open_name("club.dat");assert(read_at(other,0,10)==3);assert(!memcmp(g_mem+0x3000,club,3));
    /* Fill the real 32-entry registry. Replacements must succeed even at capacity and must replace
     * both data and size; mixed case must identify the original slot on every host. */
    for(int i=0;i<27;i++){snprintf(path,sizeof path,"%s/unrelated-%d.dat",dir,i);win_memory_file(path,club,sizeof club);}
    static const uint8_t replacement[]={42,43};
    snprintf(path,sizeof path,"%s/FIRST_NAMES.DAT",dir);
    for(int i=0;i<100;i++)win_memory_file(path,replacement,sizeof replacement);
    uint32_t updated=open_name("first_names.dat");assert(read_at(updated,0,60)==2);assert(!memcmp(g_mem+0x3000,replacement,2));
    /* The old handle is still positioned beyond the now shorter replacement. */
    uint32_t eof[]={old_first,0x3000,60,0x4000,0};args(eof,5);imp_ReadFile();assert(cpu.eax==1&&rd32(g_mem,0x4000)==0);
    assert(read_at(old_first,2,60)==0);assert(read_at(other,0,10)==3);assert(!memcmp(g_mem+0x3000,club,3));
    disk_unchanged(dir);
    win_memory_files_clear();assert(!win_is_file_handle(old_first));assert(!win_is_file_handle(index));
    historical_names_release();uint32_t disk=open_name("first_names.dat");assert(read_at(disk,0,60)==60);assert(!strcmp((char *)g_mem+0x3000,"Existing"));assert(win_close_file(disk));
    read_ahead_test(dir);
    /* A pack can override only AI .pct reads; Off uses the original file. */
    char pack[1600],original[1600];
    snprintf(pack,sizeof pack,"%s/NicksPatcher",temp);assert(!host_mkdir(pack));
    snprintf(pack,sizeof pack,"%s/NicksPatcher/AI",temp);assert(!host_mkdir(pack));
    snprintf(pack,sizeof pack,"%s/NicksPatcher/AI/lite",temp);assert(!host_mkdir(pack));
    snprintf(pack,sizeof pack,"%s/NicksPatcher/AI/lite/343_default.pct",temp);
    FILE *tactic=fopen(pack,"wb");assert(tactic);fputs("nick",tactic);fclose(tactic);
    snprintf(original,sizeof original,"%s/343_default.pct",dir);
    tactic=fopen(original,"wb");assert(tactic);fputs("base",tactic);fclose(tactic);
    uint32_t tactic_handle=open_name("343_default.pct");assert(read_at(tactic_handle,0,4)==4);
    assert(!memcmp(g_mem+0x3000,"base",4));assert(win_close_file(tactic_handle));
    ai_tactics=1;tactic_handle=open_name("343_default.pct");assert(read_at(tactic_handle,0,4)==4);
    assert(!memcmp(g_mem+0x3000,"nick",4));assert(win_close_file(tactic_handle));
    ai_tactics=0;tactic_handle=open_name("343_default.pct");assert(read_at(tactic_handle,0,4)==4);
    assert(!memcmp(g_mem+0x3000,"base",4));assert(win_close_file(tactic_handle));
    assert(!unlink(original));assert(!unlink(pack));
    snprintf(pack,sizeof pack,"%s/NicksPatcher/AI/lite",temp);assert(!rmdir(pack));
    snprintf(pack,sizeof pack,"%s/NicksPatcher/AI",temp);assert(!rmdir(pack));
    snprintf(pack,sizeof pack,"%s/NicksPatcher",temp);assert(!rmdir(pack));
    for(int i=0;i<4;i++){snprintf(path,sizeof path,"%s/%s",dir,data_names[i]);assert(!unlink(path));}
    assert(!rmdir(dir));assert(!rmdir(temp));free(g_mem);
    puts("PASS actual memory-file replacement, historical overlays, capacity, open handles and unchanged disk");return 0;
}
