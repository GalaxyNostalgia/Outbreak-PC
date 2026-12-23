import sys,re,os,glob,collections,subprocess
sys.argv=['x']+sys.argv[1:]
ROOT='/home/claude/outbreak-decomp';os.chdir(ROOT);G='SLPM_654.28'
nm=lambda n:'func_'+n[5:].zfill(8) if n.startswith('func_') else n
for ovl in sys.argv[1:] or ['main','submain','game','single']:
    o=collections.Counter();cur=None
    for l in open(f'asm/{G}/{ovl}/text.s'):
        if l.startswith('glabel '): cur=nm(l.split()[1])
        elif re.search(r'\.word\s+0x46[0-9A-F]{4}[26AE]4\b',l): o[cur]+=1
        elif 'cvt.w.s' in l and '.word' not in l: o[cur]+=1
    for path in sorted(glob.glob(f'src/{G}/{ovl}/*.c')):
        src=open(path).read()
        if 'NON_MATCHING' not in src: continue
        tmp=os.path.join(os.path.dirname(path),'_cvt_tmp.c'); open(tmp,'w').write('#define NON_MATCHING\n'+src)
        try: subprocess.run(['python3','-I','tools/try.py',f'f1.{ovl}',tmp],capture_output=True)
        finally: os.remove(tmp)
        d=subprocess.run(['mips-linux-gnu-objdump','-d','build/try.o'],capture_output=True,text=True).stdout
        m=collections.Counter();cur=None;have=set()
        for l in d.split('\n'):
            q=re.match(r'[0-9a-f]+ <(\w+)>:',l)
            if q: cur=nm(q[1]);have.add(cur);continue
            if re.search(r'\bcvt\.w\.s\b|\btrunc\.w\.s\b',l) or re.search(r'\t46[0-9a-f]{4}[26ae]4 ',l): m[cur]+=1
        for f in have:
            if m[f]!=o[f]: print(ovl,os.path.basename(path),f,'mine',m[f],'orig',o[f])
