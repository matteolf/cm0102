/* Runs the POSIX picker against small programs on a private PATH. No desktop
 * or interactive dialog is needed. */
#include "../../src/recomp_rt/host.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void make_picker(const char *path)
{
    FILE *f = fopen(path, "wb"); assert(f);
    fputs("#!/bin/sh\n"
          "printf '%s\\n' \"$@\" > \"$PICKER_ARGUMENTS\"\n"
          "printf '%s' \"$PICKER_OUTPUT\"\n"
          "exit \"${PICKER_EXIT-0}\"\n", f);
    assert(!fclose(f)); assert(!chmod(path, 0700));
}

static void check_empty(int expected)
{
    char **paths = (char **)1; size_t count = 123;
    assert(host_pick_zip_files("Importa giocatori", &paths, &count) == expected);
    assert(paths == NULL && count == 0);
}

int main(void)
{
    char root[] = "/tmp/cm0102-picker-XXXXXX";
    assert(mkdtemp(root));
    char program[1024], arguments[1024];
#ifdef __APPLE__
    snprintf(program, sizeof program, "%s/osascript", root);
#else
    snprintf(program, sizeof program, "%s/zenity", root);
#endif
    snprintf(arguments, sizeof arguments, "%s/args", root);
    make_picker(program);
    assert(!setenv("PATH", root, 1));
    assert(!setenv("PICKER_ARGUMENTS", arguments, 1));
    assert(!setenv("PICKER_OUTPUT", "/tmp/Season 'one' $HOME.zip\n/tmp/K\xc3\xb6ln \"two\".ZIP\n", 1));
    char **paths = NULL; size_t count = 0;
    const char *title = "Importa 'ZIP' $(touch injected) \"ora\"";
    assert(host_pick_zip_files(title, &paths, &count) == 1);
    assert(count == 2);
    assert(!strcmp(paths[0], "/tmp/Season 'one' $HOME.zip"));
    assert(!strcmp(paths[1], "/tmp/K\xc3\xb6ln \"two\".ZIP"));
    host_free_paths(paths, count);
    FILE *f = fopen(arguments, "rb"); assert(f);
    char args[4096] = {0}; assert(fread(args, 1, sizeof args - 1, f)); fclose(f);
    assert(strstr(args, title));

    assert(!setenv("PICKER_OUTPUT","/tmp/Corrections é.csv\n",1));
    assert(host_pick_csv_file("Re-importa CSV",&paths,&count)==1);
    assert(count==1&&!strcmp(paths[0],"/tmp/Corrections é.csv"));host_free_paths(paths,count);
    f=fopen(arguments,"rb");assert(f);memset(args,0,sizeof args);assert(fread(args,1,sizeof args-1,f));fclose(f);
#ifndef __APPLE__
    assert(strstr(args,"*.csv")&&!strstr(args,"--multiple"));
#endif
    /* Cancellation discards any partial output and clears both out parameters. */
    assert(!setenv("PICKER_EXIT", "1", 1)); check_empty(0);
    assert(!setenv("PICKER_EXIT", "2", 1)); check_empty(-1);
    assert(!setenv("PICKER_EXIT", "0", 1));
    assert(!setenv("PICKER_OUTPUT", "", 1)); check_empty(0);
    assert(!setenv("PICKER_OUTPUT", "/tmp/one.zip", 1));
    assert(host_pick_zip_files("Importa giocatori", &paths, &count) == 1);
    assert(count == 1 && !strcmp(paths[0], "/tmp/one.zip"));
    host_free_paths(paths, count);

    char long_line[8192]; memset(long_line, 'x', sizeof long_line - 1); long_line[sizeof long_line - 1] = 0;
    assert(!setenv("PICKER_OUTPUT", long_line, 1)); check_empty(-1);
    assert(!setenv("PICKER_OUTPUT", "/tmp/one.zip\n", 1));
#ifndef __APPLE__
    /* An unavailable zenity falls back to kdialog. */
    assert(!unlink(program));
    snprintf(program, sizeof program, "%s/kdialog", root); make_picker(program);
    assert(host_pick_zip_files("Importa giocatori", &paths, &count) == 1);
    assert(count == 1 && !strcmp(paths[0], "/tmp/one.zip"));
    host_free_paths(paths, count);
#endif
    assert(!unlink(program)); check_empty(-1);
    unlink(arguments); assert(!rmdir(root));
    puts("ZIP picker: multiple UTF-8 paths, literal arguments, cancel, errors and fallback passed");
    return 0;
}
