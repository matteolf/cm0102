/* Reuse the real file-layer fixture and its original-service doubles. */
#define main memory_files_fixture_main
#include "../intake/test_memory_files.c"
#undef main
void imp_WriteFile(void);void imp_MoveFileA(void);
static uint32_t open_history(const char *name,uint32_t disposition)
{
    char host[1400],windows[1600];snprintf(host,sizeof host,"%s/Data/%s",win_game_dir,name);
    win_windows_path(host,windows,sizeof windows);strcpy((char*)g_mem+0x2000,windows);
    uint32_t values[]={0x2000,0xc0000000u,0,0,disposition,0,0};args(values,7);imp_CreateFileA();
    assert(cpu.eax!=UINT32_MAX);return cpu.eax;
}
static void append(const char *name)
{
    win_history_io_enter();uint32_t h=open_history(name,4);
    assert(seek_to(h,0,2)!=UINT32_MAX);memcpy(g_mem+0x8000,"12345678",8);
    uint32_t values[]={h,0x8000,8,0x8100,0};args(values,5);imp_WriteFile();
    assert(cpu.eax && rd32(g_mem,0x8100)==8);assert(win_close_file(h));win_history_io_leave();
}
int main(void)
{
    char temp[]="/tmp/june-io-XXXXXX";assert(mkdtemp(temp));
    snprintf(win_game_dir,sizeof win_game_dir,"%s",temp);snprintf(win_user_dir,sizeof win_user_dir,"%s/user",temp);
    g_mem=calloc(1,0x40000);assert(g_mem);assert(!unsetenv("RECOMP_SEASON_IO"));
    for(int i=0;i<128;i++)append("original.tmp");
    win_season_io_begin();for(int i=0;i<128;i++)append("pooled.tmp");
    /* A logical reopen starts at zero, just like a fresh OS open. */
    win_history_io_enter();uint32_t h=open_history("pooled.tmp",4);
    assert(read_next(h,8)==8 && !memcmp(g_mem+0x5000,"12345678",8));
    assert(win_close_file(h));win_history_io_leave();
    uint64_t hits,opens;win_season_io_end(&hits,&opens);assert(hits==128 && opens==1);
    char original[1600],pooled[1600],renamed[1600],windows[1700];
    snprintf(original,sizeof original,"%s/user/Data/original.tmp",temp);
    snprintf(pooled,sizeof pooled,"%s/user/Data/pooled.tmp",temp);
    snprintf(renamed,sizeof renamed,"%s/user/Data/renamed.tmp",temp);
    FILE *a=fopen(original,"rb"),*b=fopen(pooled,"rb");assert(a && b);
    for(int i=0;i<1024;i++)assert(fgetc(a)==fgetc(b));assert(fgetc(a)==EOF && fgetc(b)==EOF);fclose(a);fclose(b);
    /* Rename must close retained descriptors before replacing an identity. */
    win_season_io_begin();append("pooled.tmp");
    snprintf(windows,sizeof windows,"%s/Data/pooled.tmp",temp);win_windows_path(windows,(char*)g_mem+0x2000,1600);
    snprintf(windows,sizeof windows,"%s/Data/renamed.tmp",temp);win_windows_path(windows,(char*)g_mem+0x2800,1600);
    uint32_t move[]={0x2000,0x2800};args(move,2);imp_MoveFileA();assert(cpu.eax);
    append("pooled.tmp");win_season_io_end(&hits,&opens);assert(!hits && opens==2);
    HostStat st;assert(!host_stat(pooled,&st) && st.size==8);assert(!host_stat(renamed,&st) && st.size==1032);
    /* Ending a pass must not close a still-live guest handle. */
    win_season_io_begin();win_history_io_enter();h=open_history("pooled.tmp",4);win_history_io_leave();
    win_season_io_end(NULL,NULL);assert(win_is_file_handle(h));assert(read_next(h,8)==8);assert(win_close_file(h));assert(!win_close_file(h));
    /* Original stats alternate appends and reads of the same backing file. */
    win_season_io_begin();
    for(int i=0;i<128;i++){
        append("alternating.tmp");win_history_io_enter();
        char host[1400];snprintf(host,sizeof host,"%s/Data/alternating.tmp",win_game_dir);
        win_windows_path(host,(char*)g_mem+0x2000,1600);
        uint32_t values[]={0x2000,0x80000000u,0,0,3,0,0};args(values,7);imp_CreateFileA();h=cpu.eax;
        assert(h!=UINT32_MAX && seek_to(h,0,1)==0);
        assert(read_next(h,8)==8);assert(win_close_file(h));win_history_io_leave();
    }
    win_season_io_end(&hits,&opens);assert(hits==254 && opens==2);
    snprintf(windows,sizeof windows,"%s/user/Data/alternating.tmp",temp);assert(!unlink(windows));
    /* An initial reader may refer to the game folder, before copy-on-write. */
    char base_dir[1600];snprintf(base_dir,sizeof base_dir,"%s/Data",temp);assert(!host_mkdir(base_dir));
    snprintf(windows,sizeof windows,"%s/Data/overlay.tmp",temp);FILE *base=fopen(windows,"wb");assert(base);fputs("abcdefgh",base);fclose(base);
    win_season_io_begin();
    for(int pass=0;pass<3;pass++) {
        if(pass)append("overlay.tmp");
        win_history_io_enter();win_windows_path(windows,(char*)g_mem+0x2000,1600);
        uint32_t values[]={0x2000,0x80000000u,0,0,3,0,0};args(values,7);imp_CreateFileA();h=cpu.eax;
        assert(h!=UINT32_MAX);assert(read_next(h,32)==(unsigned)(8+8*pass));
        assert(!memcmp(g_mem+0x5000,"abcdefgh",8));assert(win_close_file(h));win_history_io_leave();
    }
    win_season_io_end(&hits,&opens);assert(hits==2 && opens==3);
    assert(!unlink(windows));assert(!rmdir(base_dir));
    snprintf(windows,sizeof windows,"%s/user/Data/overlay.tmp",temp);assert(!unlink(windows));
    /* The bounded cache evicts idle descriptors and follows the current hot file. */
    win_season_io_begin();
    for(int i=0;i<9;i++){char name[40];snprintf(name,sizeof name,"evict-%d.tmp",i);append(name);}
    append("evict-8.tmp");win_season_io_end(&hits,&opens);assert(hits==1 && opens==9);
    for(int i=0;i<9;i++){snprintf(windows,sizeof windows,"%s/user/Data/evict-%d.tmp",temp,i);assert(!unlink(windows));}
    /* An I/O error returns the rest of the pass to ordinary open/close. */
    win_season_io_begin();win_history_io_enter();
    snprintf(windows,sizeof windows,"%s/Data/pooled.tmp",temp);win_windows_path(windows,(char*)g_mem+0x2000,1600);
    uint32_t read_only[]={0x2000,0x80000000u,0,0,3,0,0};args(read_only,7);imp_CreateFileA();h=cpu.eax;
    uint32_t bad_write[]={h,0x8000,8,0x8100,0};args(bad_write,5);imp_WriteFile();assert(!cpu.eax);
    assert(win_close_file(h));win_history_io_leave();append("pooled.tmp");append("pooled.tmp");
    win_season_io_end(&hits,&opens);assert(!hits && opens==3);
    assert(!unlink(original));assert(!unlink(pooled));assert(!unlink(renamed));
    snprintf(pooled,sizeof pooled,"%s/user/Data",temp);assert(!rmdir(pooled));
    snprintf(pooled,sizeof pooled,"%s/user",temp);assert(!rmdir(pooled));assert(!rmdir(temp));
    free(g_mem);puts("season history I/O: identical 128-record output, 1 physical open, reset positions, rename invalidation and scope cleanup passed");
}
