"""A real rt_fatal must persist its formatted reason, including exit code 70."""
from pathlib import Path
import os,subprocess,tempfile
root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='gold-fatal-log-') as tmp:
 p=Path(tmp);source=p/'main.c';binary=p/'fatal'
 source.write_text('#include "rt.h"\n#include "rt_host.h"\n#include "host.h"\nstatic void report(void){if(strcmp(rt_fatal_reason(),"restore reason 37: training"))_Exit(99);fprintf(stderr,"fatal UI callback received the complete reason\\n");}\nint main(int n,char **v){if(n!=2||!gold_log_open_file(v[1]))return 2;if(*rt_fatal_reason())return 3;rt_on_fatal=report;rt_fatal("restore reason %u: %s",37,"training");}\n')
 subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-DGOLD_DIAGNOSTIC_LOG=1','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-I'+str(root/'src/recomp_rt'),str(source),str(root/'src/recomp_rt/rt.c'),str(root/'src/recomp_rt/host/posix.c'),'-lm','-o',str(binary)],check=True)
 log=p/'fatal.log';result=subprocess.run([str(binary),str(log)],capture_output=True,text=True)
 assert result.returncode==70,result
 assert 'fatal UI callback received the complete reason' in result.stderr,result.stderr
 assert 'FATAL: restore reason 37: training' in log.read_text(),log.read_text()
 print('PASS actual rt_fatal persists the formatted reason and keeps exit code 70')
