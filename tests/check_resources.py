from pathlib import Path
import tempfile,subprocess,os,signal,selectors,time
r=Path(tempfile.mkdtemp(prefix='codexion-review-extra-'));Path('/tmp/codexion-review-extra-location').write_text(str(r))
def run(cmd,env=None):
 p=subprocess.Popen(cmd,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,start_new_session=True,env=env)
 try:o,e=p.communicate(timeout=30)
 except subprocess.TimeoutExpired:os.killpg(p.pid,signal.SIGKILL);p.communicate();raise AssertionError('timeout')
 return p.returncode,o,e
(r/'faults.c').write_text('''#undef malloc
#undef free
#undef pthread_create
#include "codexion.h"
#include <assert.h>
#include <errno.h>
static int outstanding;
static int allocations;
static int threads;
void *test_malloc(size_t size)
{
    void *p;
    char *fail = getenv("FAIL_ALLOC");
    allocations++;
    if (fail && allocations == atoi(fail))
        return (NULL);
    p = malloc(size);
    if (p) outstanding++;
    return (p);
}
void test_free(void *p)
{
    if (p) outstanding--;
    free(p);
}
int test_pthread_create(pthread_t *thread, const pthread_attr_t *attr,
        void *(*routine)(void *), void *arg)
{
    char *fail = getenv("FAIL_THREAD");
    threads++;
    if (fail && threads == atoi(fail)) return (EAGAIN);
    return (pthread_create(thread, attr, routine, arg));
}
__attribute__((destructor)) static void report(void)
{
    fprintf(stderr, "TEST_BALANCE %d\\n", outstanding);
    assert(outstanding == 0);
}
''')
sources=list(map(str,Path('src').rglob('*.c')))
cmd=['cc','-g','-pthread','-Iinclude','-Dmalloc=test_malloc','-Dfree=test_free','-Dpthread_create=test_pthread_create',*sources,str(r/'faults.c'),'-o',str(r/'faults')]
c,o,e=run(cmd);assert c==0,e
for kind,values in [('FAIL_ALLOC',[1,2]),('FAIL_THREAD',[1,3,5])]:
 for value in values:
  env=os.environ.copy();env[kind]=str(value)
  c,o,e=run([str(r/'faults'),'4','1000','20','10','10','3','5','edf'],env)
  assert c==1 and 'Error:' in e and 'TEST_BALANCE 0' in e,(c,o,e)
  (r/f'{kind}-{value}.log').write_text(e)
  print(kind,value,'PASS: diagnostic, cleanup, no hang',flush=True)
# A live pipe must receive the first line before the process exits.
p=subprocess.Popen(['./codexion','1','500','20','10','10','2','5','edf'],stdout=subprocess.PIPE,stderr=subprocess.PIPE,start_new_session=True)
s=selectors.DefaultSelector();s.register(p.stdout,selectors.EVENT_READ)
assert s.select(timeout=30),'no pipe output'
first=os.read(p.stdout.fileno(),4096);alive=p.poll() is None
try:o,e=p.communicate(timeout=30)
except subprocess.TimeoutExpired:os.killpg(p.pid,signal.SIGKILL);p.communicate();raise
assert alive and b'has taken a dongle' in first,(alive,first)
print('PIPE PASS: first action received while program was still running',flush=True)
# Exact release/availability checks use microseconds, not rounded logs.
(r/'cooldown.c').write_text('''#include "codexion.h"
#include <assert.h>
int main(void)
{
    t_data d;
    long before;
    long ready;
    int i;
    memset(&d, 0, sizeof(d));
    d.num_coders = 2;
    d.dongle_cooldown = 2;
    assert(init_data(&d) == 0);
    i = 0;
    while (i++ < 100)
    {
        pthread_mutex_lock(&d.mutex);
        assert(queue_request(&d.coders[0], LONG_MAX) == 0);
        assert(can_take_dongles(&d.coders[0], get_time_us()));
        take_dongles(&d.coders[0], get_time_us());
        assert(!can_take_dongles(&d.coders[1], get_time_us()));
        pthread_mutex_unlock(&d.mutex);
        before = get_time_us();
        release_dongles(&d.coders[0]);
        pthread_mutex_lock(&d.mutex);
        assert(queue_request(&d.coders[0], LONG_MAX) == 0);
        ready = d.dongles[0].available_at_us;
        assert(ready >= before + 2000);
        while (!can_take_dongles(&d.coders[0], get_time_us())) usleep(100);
        assert(get_time_us() >= ready);
        take_dongles(&d.coders[0], get_time_us());
        pthread_mutex_unlock(&d.mutex);
        release_dongles(&d.coders[0]);
        usleep(2500);
    }
    cleanup_data(&d);
    return (0);
}
''')
c,o,e=run(['cc','-Wall','-Wextra','-Werror','-pthread','-Iinclude',*[p for p in sources if not p.endswith('/main.c')],str(r/'cooldown.c'),'-o',str(r/'cooldown')]);assert c==0,e
c,o,e=run([str(r/'cooldown')]);assert c==0,(o,e)
print('COOLDOWN PASS: 100 reserve/release/reacquire checks',flush=True)
print('Reports:',r,flush=True)
