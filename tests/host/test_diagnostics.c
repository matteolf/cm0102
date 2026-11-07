#include "host.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int main(void) {
    FILE *normal = tmpfile(), *capture = tmpfile(); assert(normal && capture);
    assert(fprintf(normal, "plain %d", 7) == 7); rewind(normal);
    char plain[16]={0}; assert(fread(plain,1,7,normal)==7 && !strcmp(plain,"plain 7"));
    int saved=dup(fileno(stderr)); assert(saved>=0); assert(dup2(fileno(capture),fileno(stderr))>=0);
    fprintf(stderr,"first "); fprintf(stderr,"continued\nsecond\n");
    char large[5001]; memset(large,'x',5000); large[5000]=0;
    uint64_t before=gold_log_time_us(); fprintf(stderr,"%s\n",large);
    assert(gold_log_time_us()>=before); fflush(stderr);
    assert(dup2(saved,fileno(stderr))>=0); close(saved); rewind(capture);
    char result[7000]={0}; size_t n=fread(result,1,sizeof(result)-1,capture); assert(n>5000);
    assert(result[0]=='[' && result[5]=='-' && result[8]=='-' && result[11]==' ' && result[14]==':');
    assert(strstr(result,"first continued\n[") && strstr(result,"second\n["));
    unsigned prefixes=0; for(char *p=result;(p=strstr(p," | total +"));p++)prefixes++;
    assert(prefixes==3); assert(strstr(result,large));
    fclose(normal); fclose(capture); puts("diagnostics: timestamps, totals, fragments, multiline, long lines and ordinary files passed");
}
