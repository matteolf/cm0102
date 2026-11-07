"""Exercise the actual UI progress logger without SDL drawing dependencies."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / 'src/recomp_rt/win/display.c').read_text()
start = source.index('static int progress_log = -1;')
end = source.index('static void progress_box_draw', start)
harness = r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint64_t ticks;
static uint8_t memory[1024], *g_mem = memory;
static uint64_t SDL_GetTicks64(void) { return ticks; }
'''+source[start:end]+r'''
int main(void) {
    progress_log=1;
    strcpy((char *)g_mem+16,"players"); strcpy((char *)g_mem+64,"fixtures");
    progress_log_line(16,0,100);
    ticks=100; progress_log_line(16,0,100); /* repaint is not a new section */
    ticks=500; progress_log_line(16,1,100);
    ticks=1500; progress_log_line(16,2,100); /* heartbeat */
    ticks=2000; progress_log_line(64,0,10);
    ticks=2500; progress_log_end(); progress_log_end(); /* only one END */
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp)/'progress.c'; exe = Path(tmp)/'progress'
    c.write_text(harness)
    subprocess.run([os.environ.get('CC','cc'),'-std=gnu11',str(c),'-o',str(exe)],check=True)
    result = subprocess.run([str(exe)],capture_output=True,text=True,check=True).stderr
assert result.count('loading BEGIN') == 2, result
assert result.count('loading END') == 2, result
assert result.count('loading PROGRESS') == 1, result
assert 'END "players": 2.000 seconds' in result, result
assert 'END "fixtures": 0.500 seconds' in result, result
print('loading progress: section transitions, heartbeat, repeated-zero repaint and final END passed')
