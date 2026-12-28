import subprocess,tempfile,os,signal,json
from pathlib import Path
r=Path(tempfile.mkdtemp(prefix='codexion-boundary-'))
summary=[]
for n,policy in [(4,'fifo'),(4,'edf'),(200,'edf')]:
 deaths=0
 for i in range(10):
  p=subprocess.Popen(['./codexion',str(n),'410','200','100','100','5','0',policy],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,start_new_session=True)
  try:o,e=p.communicate(timeout=30)
  except subprocess.TimeoutExpired:os.killpg(p.pid,signal.SIGKILL);o,e=p.communicate()
  dead='burned out' in o
  deaths+=dead
  (r/f'{n}-{policy}-{i}.log').write_text(o+'\n'+e)
  assert p.returncode==0,(n,policy,p.returncode,e)
  print(n,policy,i+1,'BURNOUT' if dead else 'completed',flush=True)
 summary.append(dict(n=n,policy=policy,burnouts=deaths,runs=10))
print(summary,flush=True);print('Reports:',r,flush=True)
(r/'results.json').write_text(json.dumps(summary,indent=2))
