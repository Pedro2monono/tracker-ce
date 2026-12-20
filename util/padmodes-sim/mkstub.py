import subprocess,glob,sys
objs=[o for o in glob.glob('*.o') if o!='stub.o']
def nm(a): return subprocess.run(['nm']+a+objs,capture_output=True,text=True).stdout.splitlines()
defd={l.split()[-1] for l in nm(['--defined-only']) if len(l.split())==3}
und=sorted({l.split()[-1] for l in nm(['-u']) if ' U ' in l}-defd)
lib=set()
for so in ['/lib/x86_64-linux-gnu/libc.so.6','/lib/x86_64-linux-gnu/libm.so.6','/lib/x86_64-linux-gnu/libstdc++.so.6','/lib/x86_64-linux-gnu/libgcc_s.so.1']:
    lib|={l.split()[-1].split('@')[0] for l in subprocess.run(['nm','-D','--defined-only',so],capture_output=True,text=True).stdout.splitlines()}
und=[u for u in und if u not in lib and u not in('__dso_handle','_GLOBAL_OFFSET_TABLE_')]
dem=subprocess.run(['c++filt'],input='\n'.join(und),capture_output=True,text=True).stdout.splitlines()
out=['.text']; data=[]
for s,d in zip(und,dem):
    if '(' in d and not d.startswith(('vtable','typeinfo','guard')) or (s[:2]!='_Z' and s in('x',)): out.append(f'.globl {s}\n{s}: xorl %eax,%eax\n xorl %edx,%edx\n xorps %xmm0,%xmm0\n ret')
    else: data.append((s,d))
out.append('.bss')
for s,d in data: out.append(f'.globl {s}\n.balign 64\n{s}: .zero 2097152')
open('stub.s','w').write('\n'.join(out)+'\n'); print(len(und),'stubs; data:',[d for s,d in data])
