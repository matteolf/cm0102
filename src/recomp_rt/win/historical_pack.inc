/* Immutable supplemental historical actors. Merge is stable and gives explicit
 * local/main catalogue rows priority on equal identities. No catalogue/save is
 * rewritten and an absent supplemental file keeps older installations usable. */
static int recovery_row_valid(const uint8_t *,const uint8_t *);
static void append_historical_pack(void)
{
 if(player_import_historical_installed())return; /* local CSV deletions/corrections are authoritative */
 char path[1800];const char *bundled=player_import_historical_pack_path();
 if(bundled){if(snprintf(path,sizeof path,"%s",bundled)>=(int)sizeof path)return;}
 else if(snprintf(path,sizeof path,"%s/HistoricalDatabases/historical-intake.bin",win_game_dir)>=(int)sizeof path)return;
 FILE *f=host_fopen(path,"rb");if(!f)return;
 uint8_t h[24];if(fread(h,1,24,f)!=24||memcmp(h,"BOSINPK1",8)||get32(h+8)!=1||get32(h+16)!=ROW||get32(h+12)>LIMIT-count)rt_fatal("invalid historical intake header");
 uint32_t n=get32(h+12);size_t bytes=(size_t)n*ROW;uint8_t *p=malloc(bytes?bytes:1);if(!p)rt_fatal("cannot allocate historical intake");
 if(fread(p,1,bytes,f)!=bytes||fgetc(f)!=EOF||crc32(p,bytes)!=get32(h+20))rt_fatal("damaged historical intake payload");fclose(f);
 for(uint32_t i=0;i<n;i++)if(!recovery_row_valid(p+(size_t)i*ROW,i?p+(size_t)(i-1)*ROW:NULL))rt_fatal("invalid historical intake row %u",i);
 uint8_t *merged=malloc((size_t)(count+n)*ROW+1);if(!merged)rt_fatal("cannot merge historical intake");
 uint32_t a=0,b=0,k=0;
 while(a<count||b<n){
  int cmp=a==count?1:b==n?-1:memcmp(pack+(size_t)a*ROW,p+(size_t)b*ROW,32);
  const uint8_t *row=cmp<=0?pack+(size_t)a++*ROW:p+(size_t)b++*ROW;
  if(!cmp)b++;
  memcpy(merged+(size_t)k++*ROW,row,ROW);
 }
 free(pack);free(p);pack=merged;count=k;
 fprintf(stderr,"recomp: historical intake: merged %u supplemental historical identities; %u total\n",n,count);
}
