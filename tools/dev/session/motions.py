# motions.py 5B4600 func...: the motion (a1) and start frame (f12) of each call to an enemy kind's "start a motion"
import re,subprocess,sys
for f in sys.argv[2:]:
    t=[l.strip() for l in subprocess.run(['sh','/tmp/claude-0/ss.sh','game','func_'+f],capture_output=True,text=True).stdout.split('\n') if l.strip()!='nop']
    o=[]
    for i,l in enumerate(t):
        if re.match(r'jal\s+func_0*'+sys.argv[1].lstrip('0'),l):
            a='?';v='?'
            for x in t[max(0,i-14):i+2]:
                m=re.match(r'(?:addiu|daddu) a1, zero, (\S+)',x)
                if m:a=m[1]
                m=re.match(r'lui v0, \((\w+)',x)
                if m: last=m[1]
                if x=='mtc1 zero, f12': v='0'
                if x=='mtc1 v0, f12': v=last
                if x.startswith('jal') and x!=l and 'B4600' in x: v+='<'
            o.append((a,v))
    print(f,o)
