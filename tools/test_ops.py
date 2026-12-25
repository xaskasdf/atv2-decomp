#!/usr/bin/env python3
"""The C branch of each named operation (include/curated/{vu0,vu0_ops,mmi_ops,float_ops,ee_ops}.h) against its asm:
the asm's text, as the preprocessor gives it under __MWERKS__, is run by a small interpreter of the EE's FPU, VU0 and
MMI instructions on random values; the C is compiled by the host's g++ and run on the same values.
The interpreter is a model written from the instructions' descriptions, not the console: it rounds to nearest where the
EE cuts off, so `the same bytes' is said of the model. Floats may differ by 3e-3 of the largest value, all else must be equal.
A word which the asm leaves with what a VU0 register held before is not compared (listed as `stale').
Usage: python3 tools/test_ops.py [rounds [name]]     (from the tree; needs g++)"""
import sys,os,re,struct,math,random,subprocess,ctypes,tempfile,atexit,shutil
random.seed(1); N=int(sys.argv[1]) if len(sys.argv)>1 else 300; ONLY=sys.argv[2] if len(sys.argv)>2 else ''
# kinds: V vector, U unit vector, M rigid matrix, A any matrix, Q quaternion, f float variable, i int variable, S vector variable (named, not pointed to),
# h halfwords (small), c water cell, k constant halfwords, b bytes, H heights, P pixels, W int in memory, G float in memory, X mode(TI) variable, J big ints, R particle
T=[]
def t(kinds,body,**o): T.append((kinds,body,o))
def op(n,kinds,**o): t(kinds,'%s(%s);'%(n,', '.join('A%d'%i for i in range(len(kinds)))),**o)
op('VU0_STORE_DEFAULT','V')
op('VU0_MATCOPY','AA'); op('VU0_MATCOPY_S','AA'); op('VU0_IDENTITY','A'); op('VU0_MATZERO','A'); op('VU0_TRANSPOSE','AA')
for n in ('VU0_DOT3_TO','VU0_DOT4_TO','VU0_MAXDIST_TO'): op(n,'fVV')
op('VU0_LENSQ_TO','fV'); op('VU0_NORMALIZE','VV'); op('VU0_TRANSLATE','MV'); op('VU0_MATSCALE','AG')
for n in ('VU0_ROTATE','VU0_TRANSFORM','VU0_TRANSFORM4','VU0_TRANSFORM4N','VU0_TOLOCAL','VU0_TOLOCALDIR'): op(n,'VVM')
for n in ('VU0_CROSS','VU0_CROSS2','VU0_MIN4','VU0_MAX4'): op(n,'VVV')
for n in ('VU0_MATMUL','VU0_MATMUL_S','VU0_MATMUL_RIGID','VU0_MATMUL_RIGID_S'): op(n,'AAA')
op('VU0_INVERT_RIGID','MM'); t('AAV','VU0_LOADMAT(A1); VU0_XFORM_LOADED(A0, A1, A2);',noalias=1); op('VU0_QUAT_TO_ROT','AQ',noalias=1)
op('VU0_BASIS_EXACT','AUU',noalias=1); op('VU0_BASIS_EXACT_P','AUUV',noalias=1)
for n in ('VU0_BASIS','VU0_BASIS_C','VU0_BASIS_O'):
    for mk in ('0, 0','1, 0','1, 1'): t('AVUUV','%s(A0, A1, A2, A3, A4, %s);'%(n,mk),noalias=1)
op('VU0_PROJECT_CLIP','WAV'); op('VU0_PROJECT_CLIP_DIV','WAVV',noalias=1)
op('VEC4_COPY_ASM','VV')
op('VU0_ABS3','VV'); op('VU0_ABS3_SELF','V'); op('VU0_APPLY_TRI','VVVVVVVVM',noalias=1)
t('ffVV','VU0_DOT3_TO(A0, A2, A3); VU0_DOT3_NEXT(A1, A2, A3);'); t('ffV','VU0_LENSQ_TO(A0, A2); VU0_LENSQ_NEXT(A1, A2);')
op('VU0_DOT_LENSQ','ffVV'); op('VU0_LENSQ_NORMALIZE','fV'); op('VU0_ADD_SCALED','GVV'); t('GMV','VU0_LOADMAT(A1); VU0_LOADED_DEPTH(A0, A1, A2);')
op('VU0_FADE_BY_SHAPE','GRG',noalias=1); op('VU0_QUAT_NORMALIZE','QQ'); op('VU0_CLIP_FLAGS_TO','WV'); op('VU0_RING_FAN','VVVVfSSSSSS',noalias=1,ring=1)
op('VU0_EMIT_IN_RANGE','VVVVVVVV',noalias=1); op('VU0_ROTATE_LOCAL','MVVA',noalias=1); op('VU0_GROW_BOX','BVVVVVV',noalias=1); op('VU0_QUAT_SLERP','QQQGGV',noalias=1,slerp=1)
t('iVVV'.replace('iVVV','iAVV'),'VU0_BOX_WALK(w) VU0_BOX_LOAD(w, A1, A2, A3); VU0_BOX_ALL_PLANES(A0); VU0_BOX_FIRST_CORNER(w);'+''.join(' VU0_BOX_CLIP_NEXT(w, A0, VU0_BOX_%s);'%s for s in 'ADD_X ADD_Z SUB_X ADD_Y ADD_X SUB_Z SUB_X'.split())+' VU0_BOX_CLIP_LAST(w, A0);',name='VU0_BOX (outside)',noalias=1)
t('iWAVV','VU0_BOX_WALK(w) VU0_BOX_LOAD_POINTS(w, A2, A3, A4, VU0_BOX_ADD_X); VU0_BOX_CLIP_1ST(w, VU0_BOX_ADD_Z); VU0_BOX_CLIP_2ND(w, A0, VU0_BOX_SUB_X);'+''.join(' VU0_BOX_CLIP_NTH(w, A0, VU0_BOX_%s);'%s for s in 'ADD_Y ADD_X SUB_Z SUB_X'.split())+' VU0_BOX_CLIP_7TH(w, A0); VU0_BOX_CLIP_8TH(w, A0); VU0_BOX_STORE_ANY(w, A1);',name='VU0_BOX (clip)',noalias=1)
op('QWORD_COPY','VV'); op('QWORD_COPY2','AVV'); op('QWORD_ZERO','V'); op('Mat44_CopyT','AA')
op('MMI_BLEND_PIXELS4','bbbb'); op('MMI_WAVE_STEP8','cchhcccK0K1K2K3K4K5K6K7K8K9Ka'.replace('K0K1K2K3K4K5K6K7K8K9Ka','0123456789a'),noalias=1); op('MMI_WAVE_ROW_END','ch'); op('MMI_HEIGHTS_TO_NORMALS','PHY',noalias=1,slow=1)
op('FTOI_STORE','if'); op('FTOI_STORE_VF','if'); op('FTOI_VAR','if'); op('FMIN_TO','fff'); op('FMAX_STORE','Gff'); op('RSQRTF_STORE','Gff',pos=1); op('RSQRTF_STORE_VF','Gff',pos=1)
op('FLOOR_TO_VAR','fff',pos=1); op('ROUND_TO_VAR','fff',pos=1); op('FLOAT_READ_BACK','fg')
# inline functions: the asm is in the function's own body; its names there -> the test's
for b,f,m in (('A0 = FMAX(A1, A2);','FMAX',{'r':'A0','a':'A1','b':'A2'}),('A0 = FMIN(A1, A2);','FMIN',{'r':'A0','a':'A1','b':'A2'})): t('fff',b,inl=(f,m),name=f)
for b,f in (('A0 = FTOI(A1);','FTOI'),('A0 = FTOI_N(A1);','FtoiN_')): t('if',b,inl=(f,{'r':'A0','f':'A1'}),name=b[5:-5])
for n,f in (('FTOI_STORE_S','FtoiStoreS_'),('FTOI_STORE_F','FtoiStoreF_')): t('Wf',n+'(*A0, A1);',inl=(f,{'p':'A0','f':'A1'}),name=n)
KS=[75,-301,-1,-16000,16000,-127,127,-5,5,-80,80]
SIZE=lambda k:0xe000 if k=='P' else 0x8000 if k=='H' else 0x40
CT={'f':'float','i':'s32','S':'Vec4','X':'TI','g':'float'}
PT={'h':'s16 *','P':'u32 *','H':'s16 *','k':'s16 *','W':'u32 *','B':'s32 *','G':'float *','R':'Part *'}
HD='''#include "types.h"
typedef struct Vec4 { float x, y, z, w; } Vec4;
typedef unsigned int TI __attribute__((mode(TI)));
struct Part { float q[11]; float age, pad, invLife, width, height; };
'''
INC=HD+'#include "curated/vu0.h"\n#include "curated/vu0_ops.h"\n#include "curated/mmi_ops.h"\n#include "curated/float_ops.h"\n#include "curated/ee_ops.h"\n'
D=tempfile.mkdtemp(prefix='test_ops'); atexit.register(shutil.rmtree,D,True)
def sh(*a): 
    r=subprocess.run(a,capture_output=True,text=True)
    if r.returncode: sys.exit(r.stderr[-3000:])
    return r.stdout
src=INC+'extern "C" float acosf(float); float FastAcos(float x) { return acosf(x); }\n'
for n,(ks,b,o) in enumerate(T):
    s='extern "C" void t%d(void **a) {\n'%n; e=''
    for i,k in enumerate(ks):
        c=CT.get(k)
        if c: s+=' %s A%d; __builtin_memcpy(&A%d, a[%d], sizeof A%d);\n'%(c,i,i,i,i); e+=' __builtin_memcpy(a[%d], &A%d, sizeof A%d);\n'%(i,i,i)
        else:
            p=PT.get(k,'s16 *' if k in '0123456789a' else 'Vec4 *'); s+=' %sA%d = (%s)a[%d];\n'%(p,i,p,i)
    src+=s+' '+b+'\n'+e+'}\n'
open(D+'/t.cpp','w').write(src)
sh('g++','-std=gnu++11','-fpermissive','-w','-O1','-ffp-contract=off','-fPIC','-shared','-Iinclude','-o',D+'/t.so',D+'/t.cpp')
lib=ctypes.CDLL(D+'/t.so')
open(D+'/e.cpp','w').write(INC+''.join('\n@@%d %s'%(n,b) for n,(ks,b,o) in enumerate(T)))
E=sh('g++','-std=gnu++11','-E','-P','-D__MWERKS__','-Iinclude',D+'/e.cpp')
ASM={int(m[1]):m[2] for m in re.finditer(r'@@(\d+) ((?:(?!@@).)*)',E,re.S)}
for n,(ks,b,o) in enumerate(T):
    if 'inl' not in o: continue
    m=re.search(r'inline \w+ %s\([^)]*\)\s*(\{.*?\n\})'%o['inl'][0],E,re.S)
    ASM[n]=re.sub(r'(?<![\w$.%])([a-z])(?![\w.])',lambda x:o['inl'][1].get(x[1],x[1]),re.sub(r'\bfloat r;|\bs32 r;|return r;','',m[1]))
# ------------------------------------------------ the interpreter
STALE=struct.unpack('<f',struct.pack('<f',12345.678))[0]
R={x:i for i,x in enumerate('zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split())}
M128=(1<<128)-1
def f32(x):
    if x!=x: return x
    try: return struct.unpack('<f',struct.pack('<f',x))[0]
    except OverflowError: return math.copysign(3.4028234663852886e38,x)
fb=lambda f:struct.unpack('<I',struct.pack('<f',f))[0]
bf=lambda b:struct.unpack('<f',struct.pack('<I',b&0xffffffff))[0]
sx=lambda v,b:((v&((1<<b)-1))^(1<<(b-1)))-(1<<(b-1))
def lanes(v,b,s=True): return [sx(v>>(b*i),b) if s else (v>>(b*i))&((1<<b)-1) for i in range(128//b)]
def pack(l,b): return sum((x&((1<<b)-1))<<(b*i) for i,x in enumerate(l))
sat=lambda x,b:max(-(1<<(b-1)),min((1<<(b-1))-1,x))
div=lambda a,b:a/b if b else math.copysign(3.4028234663852886e38,a)
class Cpu:
    def __init__(s): s.g=[0]*32; s.f=[0.0]*32; s.vf=[[STALE]*4 for _ in range(32)]; s.vf[0]=[0.0,0.0,0.0,1.0]; s.acc=[STALE]*4; s.Q=0.0; s.clip=0; s.sa=0; s.hi=s.lo=0; s.cc=False; s.m={}; s.v={}
    def rd(s,a,n): b=s.bank(a); return bytes(b[0][a-b[1]:a-b[1]+n])
    def wr(s,a,d): b=s.bank(a); b[0][a-b[1]:a-b[1]+len(d)]=d
    def bank(s,a): return s.m[a>>20],(a>>20)<<20
    def G(s,x):                                 # a GPR's value (128 bits)
        x=x.strip()
        if x in s.v: return s.v[x]&M128
        x=x.lstrip('$'); return s.g[int(x) if x.isdigit() else R[x]]
    def setG(s,x,v):
        x=x.strip()
        if x in s.v: s.v[x]=v&M128; return
        x=x.lstrip('$'); i=int(x) if x.isdigit() else R[x]
        if i: s.g[i]=v&M128
    def F(s,x): return s.v[x] if x in s.v else s.f[int(x[2:])]
    def setF(s,x,v):
        if x in s.v: s.v[x]=v
        else: s.f[int(x[2:])]=v
    def ea(s,x):
        x=x.strip(); m=re.match(r'^(-?\w*)\(([$\w]+)\)$',x)
        if m: return int(m[1] or '0',0)+(s.G(m[2])&0xffffffff)
        n,_,c=x.partition('.'); return s.addr[n]+'xyzw'.index(c or 'x')*4
    def run(s,lines):
        lab={}; code=[]
        for l in lines:
            l=l.strip()
            while re.match(r'^\w+:',l): n,l=l.split(':',1); lab[n]=len(code); l=l.strip()
            if l and not l.startswith('.set'): code.append(l)
        pc=0; n=0
        while pc<len(code):
            n+=1; assert n<400000
            op,_,a=code[pc].partition(' '); a=[x.strip() for x in a.split(',')] if a.strip() else []
            to=None
            if op=='b': to=lab[a[0]]
            elif op=='jal': to=pc+2
            elif op in('beqz','bnez'): to=lab[a[1]] if (s.G(a[0])&0xffffffff==0)==(op=='beqz') else pc+2
            elif op in('beq','bne'): to=lab[a[2]] if (s.G(a[0])&0xffffffff==s.G(a[1])&0xffffffff)==(op=='beq') else pc+2
            elif op=='bc1f': to=lab[a[0]] if not s.cc else pc+2
            if to is None: s.ex(op,a); pc+=1; continue
            d,_,q=code[pc+1].partition(' '); s.ex(d,[x.strip() for x in q.split(',')] if q.strip() else [])
            if op=='jal': s.f[0]=f32(math.acos(max(-1,min(1,s.f[12]))))
            pc=to
    def ex(s,op,a):
        if op in('nop','vnop','vwaitq'): return
        if op=='.word':
            w=int(a[0],0); assert w>>26==0x1c and w&0x7ff==0x130; op,a='pmfhl.sh',['$%d'%(w>>11&31)]
        i=lambda k:int(a[k],0); G=lambda k:s.G(a[k]); lo=lambda k:sx(s.G(a[k]),32)
        if op=='lq': s.setG(a[0],int.from_bytes(s.rd(s.ea(a[1])&~15,16),'little')); return
        if op=='sq': s.wr(s.ea(a[1])&~15,G(0).to_bytes(16,'little')); return
        if op=='lqc2': s.vf[int(a[0][3:])]=list(struct.unpack('<4f',s.rd(s.ea(a[1]),16))); return
        if op=='sqc2': s.wr(s.ea(a[1]),struct.pack('<4f',*s.vf[int(a[0][3:])])); return
        if op=='lw': s.setG(a[0],int.from_bytes(s.rd(s.ea(a[1]),4),'little',signed=True)); return
        if op=='sw': s.wr(s.ea(a[1]),struct.pack('<I',G(0)&0xffffffff)); return
        if op=='lwc1': s.setF(a[0],struct.unpack('<f',s.rd(s.ea(a[1]),4))[0]); return
        if op=='swc1': s.wr(s.ea(a[1]),struct.pack('<f',s.F(a[0]))); return
        if op in('addi','addiu'): s.setG(a[0],sx(lo(1)+i(2),32)); return
        if op in('and','or','andi','addu'): s.setG(a[0],{'and':lambda:G(1)&G(2),'or':lambda:G(1)|G(2),'andi':lambda:G(1)&i(2),'addu':lambda:lo(1)+lo(2)}[op]()); return
        if op=='lui': s.setG(a[0],sx(i(1)<<16,32)); return
        if op=='movn':
            if G(2)&0xffffffffffffffff: s.setG(a[0],G(1))
            return
        if op=='mtc1': s.setF(a[1],bf(G(0))); return
        if op=='mfc1': v=s.F(a[1]); s.setG(a[0],sx(v if isinstance(v,int) else fb(v),32)); return
        if op=='qmfc2': s.setG(a[0],pack([fb(x) for x in s.vf[int(a[1][3:])]],32)); return
        if op=='qmtc2': s.vf[int(a[1][3:])]=[bf(x) for x in lanes(G(0),32,False)]; return
        if op=='cfc2.ni': assert a[1]=='$vi18'; s.setG(a[0],s.clip); return
        F=lambda k:s.F(a[k])
        if op=='cvt.w.s': s.setF(a[0],('I',math.trunc(F(1)))); s.fixint(a[0]); return
        if op=='cvt.s.w': s.setF(a[0],f32(float(s.ints.pop(a[1])))); return
        if op in('add.s','mul.s','div.s','min.s','max.s','rsqrt.s'):
            x,y=F(1),F(2); s.setF(a[0],f32({'add.s':lambda:x+y,'mul.s':lambda:x*y,'div.s':lambda:div(x,y),'min.s':lambda:min(x,y),'max.s':lambda:max(x,y),'rsqrt.s':lambda:div(x,math.sqrt(abs(y)))}[op]())); return
        if op in('abs.s','sqrt.s'): s.setF(a[0],f32(abs(F(1)) if op=='abs.s' else math.sqrt(abs(F(1))))); return
        if op=='c.lt.s': s.cc=F(0)<F(1); return
        if op[0]=='v': return s.vu(op,a)
        # MMI
        if op=='mtsah': s.sa=((G(0)&7)^(i(1)&7))*2; return
        if op=='mtsab': s.sa=(G(0)&15)^(i(1)&15); return
        if op=='qfsrv': s.setG(a[0],((G(1)<<128)|G(2))>>(s.sa*8)); return
        if op in('pmulth','pmaddh'):
            x,y=lanes(G(1),16),lanes(G(2),16); p=[c*d for c,d in zip(x,y)]
            if op=='pmaddh':
                L,H=lanes(s.lo,32),lanes(s.hi,32); p=[c+d for c,d in zip(p,[L[0],L[1],H[0],H[1],L[2],L[3],H[2],H[3]])]
            s.lo=pack([p[0],p[1],p[4],p[5]],32); s.hi=pack([p[2],p[3],p[6],p[7]],32); s.setG(a[0],pack([p[0],p[2],p[4],p[6]],32)); return
        if op=='pmflo': s.setG(a[0],s.lo); return
        if op=='pmfhi': s.setG(a[0],s.hi); return
        if op=='pmfhl.sh': L,H=lanes(s.lo,32),lanes(s.hi,32); s.setG(a[0],pack([sat(x,16) for x in (L[0],L[1],H[0],H[1],L[2],L[3],H[2],H[3])],16)); return
        if op=='psrah': s.setG(a[0],pack([x>>i(2) for x in lanes(G(1),16)],16)); return
        if op=='pand': s.setG(a[0],G(1)&G(2)); return
        if op.startswith('pext'):
            b=32 if op.endswith('w') else 16; x,y=lanes(G(1),b),lanes(G(2),b); h=len(x)//2*(op[4]=='u'); r=[]
            for q in range(len(x)//2): r+=[y[h+q],x[h+q]]
            s.setG(a[0],pack(r,b)); return
        if op=='pcpyld': s.setG(a[0],(G(1)&(1<<64)-1)<<64|G(2)&(1<<64)-1); return
        if op=='pcpyud': s.setG(a[0],(G(2)>>64)<<64|G(1)>>64); return
        b=16 if op.endswith('h') else 8; U=op in('paddub','psubub'); x,y=lanes(G(1),b,not U),lanes(G(2),b,not U)
        fn={'paddsh':lambda c,d:sat(c+d,16),'psubh':lambda c,d:c-d,'pmaxh':max,'pminh':min,'pcgth':lambda c,d:-(c>d),'paddb':lambda c,d:c+d,'psubsb':lambda c,d:sat(c-d,8),'paddub':lambda c,d:min(255,c+d),'psubub':lambda c,d:max(0,c-d)}[op]
        s.setG(a[0],pack([fn(c,d) for c,d in zip(x,y)],b))
    ints={}
    def fixint(s,r): v=s.F(r)[1]; s.ints[r]=v; s.setF(r,v)
    def vu(s,op,a):
        base,_,ds=op.partition('.'); ds=ds or 'xyzw'
        def src(x):
            if x=='$Q': return [s.Q]*4
            m=re.match(r'^\$vf(\d+)([xyzw]?)$',x); v=s.vf[int(m[1])]; return [v['xyzw'.index(m[2])]]*4 if m[2] else list(v)
        if base in('vdiv','vrsqrt'):
            x,y=src(a[1])[0],src(a[2])[0]; s.Q=f32(div(x,y) if base=='vdiv' else div(x,math.sqrt(abs(y)))); return
        if base=='vclipw':
            p,w=src(a[0]),abs(src(a[1])[0]); f=sum((p[i]>w)<<2*i|(p[i]<-w)<<2*i+1 for i in range(3)); s.clip=(s.clip<<6|f)&0xffffff; return
        if base in('vopmula','vopmsub'):
            x,y=src(a[1]),src(a[2]); p=[x[1]*y[2],x[2]*y[0],x[0]*y[1]]
            if base=='vopmula': s.acc[:3]=[f32(q) for q in p]
            else: s.vf[int(a[0][3:])][:3]=[f32(c-f32(d)) for c,d in zip(s.acc,p)]
            return
        x=src(a[1])
        if base=='vmove': r=x
        elif base=='vmr32': r=x[1:]+x[:1]
        elif base=='vabs': r=[abs(q) for q in x]
        else:
            y=src(a[2]); m=re.match(r'^v(add|sub|mul|madd|msub|max|mini)(a?)([xyzwq]?)$',base); k=m[1]
            fn={'add':lambda c,d,e:c+d,'sub':lambda c,d,e:c-d,'mul':lambda c,d,e:c*d,'madd':lambda c,d,e:e+f32(c*d),'msub':lambda c,d,e:e-f32(c*d),'max':lambda c,d,e:max(c,d),'mini':lambda c,d,e:min(c,d)}[k]
            r=[f32(fn(c,d,e)) for c,d,e in zip(x,y,s.acc)]
            if m[2]: assert a[0]=='$ACC'
        t=s.acc if a[0]=='$ACC' else s.vf[int(a[0][3:])]
        if t is not s.vf[0]:
            for q,c in enumerate('xyzw'):
                if c in ds: t[q]=r[q]
def split(x):                                   # at the commas outside brackets
    o=[]; d=0; c=''
    for ch in x:
        d+=(ch in '([')-(ch in ')]')
        if ch==',' and d==0: o.append(c); c=''
        else: c+=ch
    return [q.strip() for q in o+[c] if q.strip()]
def stmts(text):
    """(kind, lines, operands) of each asm statement"""
    out=[]; p=0
    for m in re.finditer(r'(__asm__\s*(?:__volatile__)?\s*\()|(\basm\s*(?:volatile)?\s*\{)',text):
        i=m.end(); 
        if m[2]: j=text.index('}',i); out.append((0,[l for l in re.split(r'[;\n]',text[i:j])],[])); continue
        d=1; j=i; q=False
        while d:
            c=text[j]
            if c=='"': q=not q
            elif not q: d+=(c=='(')-(c==')')
            j+=1
        b=text[i:j-1]; m2=re.match(r'\s*((?:"[^"]*"\s*)+)(.*)',b,re.S); s=''.join(re.findall(r'"([^"]*)"',m2[1])).replace('\\n','\n').replace('\\t',' ')
        parts=re.split(r':(?=(?:[^"]*"[^"]*")*[^"]*$)',m2[2]); ops=[]
        for side in parts[1:3]:
            for o in split(side): c=re.match(r'"([^"]*)"\s*\((.*)\)$',o,re.S); ops.append((c[1],c[2].strip()))
        out.append((1,s.split('\n'),ops))
    return out
def rnd(k,o):
    r=random.uniform
    if o.get('pos') and k=='f': return struct.pack('<16f',*[r(0.1,50) for _ in range(16)])
    if k in 'VSfGgA': return struct.pack('<16f',*[r(-9,9) for _ in range(16)])
    if k in 'UQ':
        v=[r(-1,1) for _ in range(4)]; n=math.sqrt(sum(x*x for x in (v[:3] if k=='U' else v))); return struct.pack('<4f',*[x/n for x in v])*4
    if k=='M':
        q=[random.gauss(0,1) for _ in range(4)]; n=math.sqrt(sum(x*x for x in q)); a,b,c,d=[x/n for x in q]
        return struct.pack('<16f',1-2*(c*c+d*d),2*(b*c+a*d),2*(b*d-a*c),0,2*(b*c-a*d),1-2*(b*b+d*d),2*(c*d+a*b),0,2*(b*d+a*c),2*(c*d-a*b),1-2*(b*b+c*c),0,r(-9,9),r(-9,9),r(-9,9),1)
    if k=='R': return struct.pack('<16f',*[r(0.2,3) for _ in range(16)])
    if k=='h': return struct.pack('<32h',*[random.randint(-127,127) for _ in range(32)])
    if k=='c':
        z=random.choice([3,127,20000]); y=random.choice([60,16000,32767]); return struct.pack('<32h',*[random.randint(-z,z) for _ in range(24)]+[random.randint(-y,y) for _ in range(8)])
    if k in '0123456789a': return struct.pack('<h',KS[int(k,16)])*32
    if k=='b': return bytes(random.randrange(256) for _ in range(64))
    if k=='B': return struct.pack('<I',random.randrange(2))*16
    if k=='Y': return struct.pack('<I',0x800080)*16
    if k=='H': return struct.pack('<%dh'%(SIZE(k)//2),*[random.randint(0,254) for _ in range(SIZE(k)//2)])
    if k=='P': return bytes(SIZE(k))
    return bytes(random.randrange(256) for _ in range(SIZE(k)))
FLT='VUSfGgAQMR'
bad=0; tot=0
for n,(ks,b,o) in enumerate(T):
    name=o.get('name') or b.split('(')[0]+(' '+b[b.index('A4, ')+4:-2] if 'BASIS' in b and 'A4, ' in b else '')
    if ONLY not in name: continue
    if len(re.findall(r'\w+\(',b))>2 and not o.get('name'): name=' + '.join(re.findall(r'(\w+)\(',b))
    st=stmts(ASM[n]); worst=0; stale=set(); err=None; plain=not st
    for rn in range(3 if o.get('slow') else N):
        B=[bytearray(rnd(k,o)) for k in ks]; al=list(range(len(ks)))
        for q,k in enumerate(ks): B[q]+=bytes((-len(B[q]))%0x40)
        if o.get('ring'): B[7][0:4]=struct.pack('<f',0); B[9][0:4]=struct.pack('<f',random.uniform(3,20)); B[4][0:4]=struct.pack('<f',float(random.randrange(20))); B[6][0:4]=struct.pack('<f',random.uniform(1,5))
        if o.get('slerp'):
            B[3][:4]=struct.pack('<f',random.random()); B[4][:4]=struct.pack('<f',1.0); B[5][:16]=struct.pack('<4f',0.0001984127,0.008333333,0.1666667,1.0)
            if rn%9==0: B[2][:]=B[1]
        if not o.get('noalias') and rn%3==0:            # an output on top of an input, as the game does
            c=[q for q in range(1,len(ks)) if ks[q]==ks[0] and ks[0] not in 'fiSX']
            if c: al[0]=random.choice(c)
        # the asm
        cpu=Cpu(); cpu.ints={}; cpu.addr={}; mem=[]
        for q,k in enumerate(ks):
            x=B[al[q]]; m=bytearray(x) if al[q]==q else None; mem.append(m); cpu.m[q+1]=m if m is not None else None
        ad=[(al[q]+1<<20)+(0 if ks[q]!='H' else 0x800) for q in range(len(ks))]
        for q,k in enumerate(ks):
            v='A%d'%q; cpu.addr[v]=ad[q]
            cpu.v[v]=struct.unpack('<f',B[q][:4])[0] if k=='f' else struct.unpack('<i',B[q][:4])[0] if k=='i' else int.from_bytes(B[q][:16],'little') if k=='X' else ad[q]
        try:
            for gnu,lines,ops in st:
                if gnu:
                    sv=dict(cpu.v)
                    for z,(c,e) in enumerate(ops):
                        mm=re.match(r'^&?\(?\(?(A\d+)\)?\)?$',e); w='%%%d'%z
                        if e.startswith('&') : cpu.v['OP%d'%z]=cpu.addr[mm[1]]
                        elif mm: cpu.v['OP%d'%z]=cpu.v[mm[1]]
                        else: cpu.v['OP%d'%z]=int(e,0) if re.match(r'^-?\d+$',e) else 1/0
                    if any(c=='0' for c,e in ops): z=[c for c,e in ops].index('0'); cpu.v['OP0']=cpu.v['OP%d'%z]
                    if any('&(' in e for c,e in ops):                     # a variable named in memory
                        for q,k in enumerate(ks):
                            if k in 'fi': mem[q][:4]=struct.pack('<f' if k=='f' else '<i',cpu.v['A%d'%q])
                    cpu.run([re.sub(r'%(\d+)',r'OP\1',l) for l in lines])
                    for z,(c,e) in enumerate(ops):
                        mm=re.match(r'^&?\(?\(?(A\d+)\)?\)?$',e)
                        if c[0]=='=': cpu.v[mm[1]]=cpu.v['OP%d'%z]
                        elif e.startswith('&') and ks[int(mm[1][1:])] in 'fi': q=int(mm[1][1:]); cpu.v[mm[1]]=struct.unpack('<f' if ks[q]=='f' else '<i',mem[q][:4])[0]
                else:
                    cpu.run(lines)
        except (ZeroDivisionError,KeyError,IndexError,AttributeError,ValueError,TypeError) as x: err='interpreter: %r'%x; break
        for q,k in enumerate(ks):
            v=cpu.v['A%d'%q]
            if k=='f': mem[q][:4]=struct.pack('<f',v)
            elif k=='i': mem[q][:4]=struct.pack('<I',v&0xffffffff)
            elif k=='X': mem[q][:16]=(v&M128).to_bytes(16,'little')
        # the C
        bufs=[]; 
        for q in range(len(ks)):
            z=len(B[q]); r_=ctypes.create_string_buffer(z+16); a0=(ctypes.addressof(r_)+15)&~15; bufs.append((r_,a0,z))
            ctypes.memmove(a0,bytes(B[q]),z)
        lib['t%d'%n]((ctypes.c_void_p*len(ks))(*[bufs[al[q]][1]+(0 if ks[q]!='H' else 0x800) for q in range(len(ks))]))
        for q,k in enumerate(ks):
            if al[q]!=q: continue
            c=ctypes.string_at(bufs[q][1],bufs[q][2]); m=bytes(mem[q]); tot+=1
            if m==c: continue
            if k in FLT:
                x,y=struct.unpack('<%df'%(len(m)//4),m),struct.unpack('<%df'%(len(m)//4),c)
                big=max([1.0]+[abs(z) for z in x if z==z and z!=STALE])
                for w,(u,v) in enumerate(zip(x,y)):
                    if abs(u-STALE)<1: stale.add('A%d%s'%(q,'[%d]'%w)); continue
                    d=abs(u-v)/max(big if big<1e6 else abs(u),1e-3); worst=max(worst,d if d==d else 9)
                    if not d<3e-3 and err is None: err='round %d, A%d word %d: asm %r, C %r'%(rn,q,w,u,v)
            elif m!=c and err is None:
                w=[z for z in range(len(m)) if m[z]!=c[z]][0]; err='round %d, A%d byte %d: asm %s, C %s'%(rn,q,w,m[w&~3:][:4].hex(),c[w&~3:][:4].hex())
        if err: break
    if err: bad+=1
    print('%-6s %-44s %s'%('BAD' if err else 'ok',name,err or ('plain C in both' if plain else ('largest relative difference %.1e'%worst if worst else 'the same bytes')+('; stale: '+' '.join(sorted(stale)) if stale else ''))))
print('%d tests, %d bad'%(len([1 for k,b,o in T if ONLY in (o.get('name') or b)]),bad)); sys.exit(bad!=0)
