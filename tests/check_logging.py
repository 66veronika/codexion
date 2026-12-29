from pathlib import Path
import tempfile,subprocess,os
r=Path(tempfile.mkdtemp(prefix='codexion-write-check-'))
(r/'test.c').write_text('''#undef write
#include "codexion.h"
long get_time_ms(void) { return (0); }
ssize_t test_write(int fd, const void *buf, size_t count)
{
    if (getenv("FAIL_WRITE")) return (-1);
    if (count > 3) count = 3;
    return (write(fd, buf, count));
}
int main(void)
{
    char *messages[] = {"has taken a dongle", "is compiling",
        "is debugging", "is refactoring", "burned out"};
    int i;
    for (i = 0; i < 5; i++)
    {
        if (write_log(0, 1, messages[i])) return (1);
        if (write_log(LONG_MAX, INT_MAX, messages[i])) return (1);
    }
    return (0);
}
''')
p=subprocess.run(['cc','-Wall','-Wextra','-Werror','-pthread','-Iinclude','-Dwrite=test_write','src/utils/log.c',str(r/'test.c'),'-o',str(r/'test')],capture_output=True,text=True,timeout=30);assert p.returncode==0,p.stderr
p=subprocess.run([str(r/'test')],capture_output=True,text=True,timeout=30);assert p.returncode==0,p.stderr
expected=[]
for m in ['has taken a dongle','is compiling','is debugging','is refactoring','burned out']:expected.extend(['0 1 '+m,'9223372036854775807 2147483647 '+m])
assert p.stdout.splitlines()==expected,p.stdout
print('PASS: all five messages, zero/max timestamps, max IDs, forced 3-byte partial writes')
env=os.environ.copy();env['FAIL_WRITE']='1';p=subprocess.run([str(r/'test')],capture_output=True,text=True,timeout=30,env=env);assert p.returncode==1 and not p.stdout
print('PASS: write error returns failure without looping')
print('Reports:',r)
