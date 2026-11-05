"""Exercise display.c's startup resolution selection with SDL display doubles."""
from pathlib import Path
import os
import subprocess
import tempfile
ROOT=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='bosman-desktop-') as tmp:
 p=Path(tmp)
 (p/'SDL.h').write_text('''#include <stdint.h>
 typedef struct {int x,y;} SDL_Point;
 typedef struct {uint32_t format;int w,h,refresh_rate;void *driverdata;} SDL_DisplayMode;
 int SDL_GetPointDisplayIndex(const SDL_Point *);
 int SDL_GetDesktopDisplayMode(int,SDL_DisplayMode *);
 uint64_t SDL_GetTicks64(void);
 ''')
 exe=p/'test'
 subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-Wall','-Wextra','-Werror','-Wno-unused-function',
  '-ffunction-sections','-fdata-sections','-fsanitize=address,undefined','-Wl,--gc-sections',
  '-I',str(p),'-I',str(ROOT/'src/recomp_rt'),'-I',str(ROOT/'src/recomp_rt/win'),
  str(ROOT/'tests/display/test_desktop.c'),str(ROOT/'src/recomp_rt/win/display.c'),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
