"""Talk to the running editor's connector.  ue.py list | ue.py describe <toolset>.. | ue.py call <toolset> <tool> '<json>'"""
import json, sys, os, time, urllib.request
URL = 'http://127.0.0.1:%s/mcp' % os.environ.get('PORT', '8017')
class Unreal:
    def __init__(s):
        s.sid = None; s.n = 0
        s.rpc('initialize', {'protocolVersion': '2025-06-18', 'capabilities': {}, 'clientInfo': {'name': 'build-script', 'version': '1'}})
        s.rpc('notifications/initialized', None, note=True)
    def rpc(s, method, params=None, note=False):
        s.n += 1; m = {'jsonrpc': '2.0', 'method': method}
        if params is not None: m['params'] = params
        if not note: m['id'] = s.n
        h = {'Content-Type': 'application/json', 'Accept': 'application/json, text/event-stream'}
        if s.sid: h['Mcp-Session-Id'] = s.sid; h['MCP-Protocol-Version'] = '2025-06-18'
        with urllib.request.urlopen(urllib.request.Request(URL, json.dumps(m).encode(), h), timeout=1500) as r:
            s.sid = r.headers.get('Mcp-Session-Id') or s.sid
            t = r.read().decode('utf8')
        if note or not t.strip(): return None
        if t.lstrip().startswith(('event:', 'data:', 'id:', ':')):
            t = [l[5:] for l in t.splitlines() if l.startswith('data:') and '"id"' in l or l.startswith('data:') and 'result' in l][-1]
        d = json.loads(t)
        if 'error' in d: raise RuntimeError(d['error'])
        return d['result']
    def tool(s, name, args): return s.rpc('tools/call', {'name': name, 'arguments': args})
def text(r): return '\n'.join(c.get('text', '<%s>' % c['type']) for c in r.get('content', []))
if __name__ == '__main__':
    u = Unreal(); a = sys.argv[1:]
    if a[0] == 'tools': print(json.dumps(u.rpc('tools/list', {}), indent=1))
    elif a[0] == 'run': # run a script file inside the editor; it leaves its answer in R
        f = os.path.abspath(a[1]).replace('\\', '/'); src = "import unreal, json, traceback\nG = {'__name__': 'x', 'ARGS': %r}\ntry:\n    exec(compile(open(%r, encoding='utf8').read(), %r, 'exec'), G)\n    out = json.dumps(G.get('R'), default=str)\nexcept Exception:\n    out = traceback.format_exc()\nout" % (a[2:], f, os.path.basename(f))
        for _ in range(100): # the editor refuses calls while it is loading or compiling
          ans = text(u.tool('call_tool', {'toolset_name': 'editor_toolset.toolsets.python_scripting.PythonScriptingTools', 'tool_name': 'execute_python', 'arguments': {'script': {'content': src, 'language': 'Python'}}}))
          if not ans.startswith(('Not run:', 'Toolset ')): break
          time.sleep(2)
        try: print(json.loads(ans).get('returnValue'))
        except ValueError: print('RAW', ans)
    elif a[0] == 'list': print(text(u.tool('list_toolsets', {})))
    else: print(text(u.tool(a[0], json.loads(a[1]))))
