import re
TOK=re.compile(r'\s*(?:&?"((?:[^"\\]|\\.)*)"|(-?\d+\.?\d*(?:e[-+]?\d+)?|-?inf|nan)|([A-Za-z_]\w*)|([\[\]{}():,]))',re.S)
class P:
    def __init__(s,t): s.t=t;s.i=0;s.nx()
    def nx(s):
        m=TOK.match(s.t,s.i)
        if not m: s.k=None;return
        s.i=m.end(); s.k=('s',m[1].replace('\\"','"').replace('\\n','\n').replace('\\\\','\\')) if m[1] is not None else ('n',float(m[2]) if re.search(r'[.einfa]',m[2]) else int(m[2])) if m[2] else ('w',m[3]) if m[3] else ('p',m[4])
    def ex(s,c): assert s.k==('p',c),(s.k,c,s.t[max(0,s.i-60):s.i+20]); s.nx()
    def lst(s,e):
        o=[]
        while s.k!=('p',e):
            o.append(s.v())
            if s.k==('p',','): s.nx()
        s.nx(); return o
    def v(s):
        k,x=s.k; s.nx()
        if k in 'sn': return x
        if k=='w':
            if x in('true','false'): return x=='true'
            if x=='null': return None
            if s.k==('p','['):
                s.nx()
                while s.k!=('p',']'): s.nx()
                s.nx()
            if s.k==('p','('): s.nx(); a=s.lst(')'); return a[0] if len(a)==1 and isinstance(a[0],(list,dict)) else a if x!='Vector3' or 1 else a
            return x
        if x=='[': return s.lst(']')
        if x=='{':
            o={}
            while s.k!=('p','}'):
                q=s.v(); s.ex(':'); o[q]=s.v()
                if s.k==('p',','): s.nx()
            s.nx(); return o
        raise Exception((k,x))
def load(p):
    t=open(p,encoding='utf-8').read(); out={}; sec=None; i=0
    H=re.compile(r'\s*(?:\[(\w+)\]\s*?\n|([\w./"]+)=)')
    while True:
        m=H.match(t,i)
        if not m: break
        if m[1]: sec=out.setdefault(m[1],{}); i=m.end(); continue
        q=P.__new__(P); q.t=t; q.i=m.end(); q.nx(); 
        # value end: track start of lookahead
        st=m.end(); depth=0; j=st; ins=False
        while j<len(t):
            c=t[j]
            if ins:
                if c=='\\': j+=1
                elif c=='"': ins=False
            elif c=='"': ins=True
            elif c in '[{(': depth+=1
            elif c in ']})': depth-=1
            elif c=='\n' and depth==0: break
            j+=1
        sec[m[2]]=P(t[st:j]).v(); i=j
    return out
