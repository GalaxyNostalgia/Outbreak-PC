# guards.py file ovl: takes the NON_MATCHING guard off what matches, puts one on what doesn't
import re,subprocess,sys,os
f,ov=sys.argv[1],sys.argv[2]; R='/home/claude/outbreak-decomp/'; os.chdir(R)
s=open(f).read(); tmp=f'src/SLPM_654.28/{ov}/_nm_tmp.c'
open(tmp,'w').write(re.sub(r'(?m)^#ifdef NON_MATCHING.*','#if 1',s))
o=subprocess.run(['python3','-I','tools/try.py','f1.'+ov,tmp],capture_output=True,text=True).stdout; os.remove(tmp)
ok=set(re.findall(r'OK (func_\w+)',o)); bad=set(re.findall(r'XX (func_\w+)',o))
g=re.findall(r'(?m)^#ifdef NON_MATCHING[^\n]*\n(?:/\*(?:[^*]|\*(?!/))*\*/\n)?[^\n]*\b(func_\w+)\(',s)
for x in g:
    if x in ok: subprocess.run(['python3','/tmp/claude-0/ung.py',f,x[5:]])
for x in bad-set(g): print(subprocess.run(['python3','tools/dev/nonmatch.py',f,x,'first draft'],capture_output=True,text=True).stdout.strip())
print('ok',len(ok),'not',len(bad),sorted(bad))
