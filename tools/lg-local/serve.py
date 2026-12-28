#!/usr/bin/env python3
"""Serve only the Nuvio Legacy update package and its Homebrew metadata for ten minutes."""
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
import hashlib, ipaddress, json, shutil, subprocess, sys, threading, urllib.request

project = Path(__file__).resolve().parents[2]
root = project / "build/lg-local"
appid = 'space.nuvio.native.legacy'
version = (project / 'tools/lg-local/VERSION').read_text().strip()
ipk = root / f'{appid}_{version}_arm.ipk'
test = sys.argv[1:] == ['--test']
if sys.argv[1:] and not test:
    sys.exit("Usage: python3 tools/lg-local/serve.py [--test]")
if not ipk.is_file():
    sys.exit("Build the package first with bash tools/lg-local/build.sh")
def address():
    if test: return '127.0.0.1'
    for iface in ('en0', 'en1', 'en2', 'en3', 'en4', 'en5', 'en6', 'en7', 'en8', 'en9'):
        p = subprocess.run(['/usr/sbin/ipconfig','getifaddr',iface],capture_output=True,text=True)
        if p.returncode: continue
        addr = ipaddress.ip_address(p.stdout.strip())
        if addr.is_private and not addr.is_loopback and not addr.is_link_local:
            return str(addr)
    sys.exit('Connect to the same private Wi-Fi as the TV and try again.')
class Handler(BaseHTTPRequestHandler):
    def handle_one_request(self):
        self.connection.settimeout(12)
        try:
            start = self.rfile.peek(1)
        except (TimeoutError, ConnectionError):
            self.close_connection = True
            return
        if start.startswith(b'\x16'):
            print(f'HTTPS attempt from {self.client_address[0]}. In Homebrew Channel use {base}/ with http:// (no s).', flush=True)
            self.close_connection = True
            return
        super().handle_one_request()
    def do_HEAD(self): self.send(False)
    def do_GET(self): self.send(True)
    def send(self,body):
        path = self.path.split('?')[0]
        if path == '/': path = '/repo.json'
        if path not in files or not ipaddress.ip_address(self.client_address[0]).is_private:
            self.send_error(404)
            return
        item,kind = files[path]
        self.send_response(200)
        self.send_header('Content-Type',kind)
        self.send_header('Content-Length',str(len(item) if isinstance(item,bytes) else item.stat().st_size))
        self.send_header('Cache-Control','no-store')
        self.send_header('Access-Control-Allow-Origin','*')
        self.end_headers()
        if body:
            if isinstance(item,bytes): self.wfile.write(item)
            else:
                with item.open('rb') as stream: shutil.copyfileobj(stream,self.wfile)
host = address()
try:
    server = ThreadingHTTPServer((host, 8788), Handler)
except OSError as error:
    sys.exit(f"Cannot start on port 8788. Close any previous installer and try again. {error}")
base = f'http://{host}:{server.server_port}'
digest = hashlib.sha256(ipk.read_bytes()).hexdigest()
if (root / "SHA256SUMS").read_text().split() != [digest, ipk.name]:
    sys.exit("Package checksum mismatch. Rebuild the IPK.")
manifest = dict(id=appid,version=version,type='native',title='Nuvio Legacy',appDescription=f'Local {version} - classic player and settings, profile sync fix',iconUri=base+'/icon.png',sourceUrl='https://github.com/DjordjeMancic97/nuvio-native-legacy/tree/lg-2.1-classic',rootRequired=False,ipkUrl=base+'/'+ipk.name,ipkHash=dict(sha256=digest),ipkSize=ipk.stat().st_size)
repo = dict(paging=dict(page=1,count=1,maxPage=1,itemsTotal=1,prevUrl=None,nextUrl=None),packages=[dict(id=appid,title=manifest['title'],iconUri=manifest['iconUri'],manifestUrl=base+'/webosbrew.manifest.json',manifest=manifest,pool='main',shortDescription=manifest['appDescription'])])
files = {'/repo.json':(json.dumps(repo).encode(),'application/json'),'/webosbrew.manifest.json':(json.dumps(manifest).encode(),'application/json'),'/icon.png':(project/'deploy/app/icon-large-20.png','image/png'),'/'+ipk.name:(ipk,'application/octet-stream')}
if test:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    import socket, ssl
    hello = ssl.create_default_context()
    try:
        with socket.create_connection(server.server_address, timeout=3) as conn:
            hello.wrap_socket(conn,server_hostname=host)
    except (ssl.SSLError, ConnectionResetError):
        pass
    else:
        raise AssertionError('Unexpected TLS connection')
    assert json.load(urllib.request.urlopen(base+'/')) == json.load(urllib.request.urlopen(base+'/repo.json'))
    r=json.load(urllib.request.urlopen(base+'/repo.json'))['packages'][0]
    m=json.load(urllib.request.urlopen(r['manifestUrl']))
    assert m==r['manifest'] and urllib.request.urlopen(m['iconUri']).read().startswith(b'\x89PNG')
    assert hashlib.sha256(urllib.request.urlopen(m['ipkUrl']).read()).hexdigest()==m['ipkHash']['sha256']
    server.shutdown()
    print('Repository, manifest, icon and IPK digest verified.')
else:
    print('\nOpen Homebrew Channel and refresh the saved repository.\nOnly if missing, add this address once in Settings (use http://).\n\n   '+base+'/\n\nChoose Nuvio Legacy ' + version + ' (classic player and settings) and select Update. If it says Install, check the installed app ID.\nKeep this repository saved for the next update.\nKeep this window open during installation. Press Control-C to stop.\nThe server will stop automatically after ten minutes.\n',flush=True)
    timer=threading.Timer(600,server.shutdown)
    timer.daemon=True
    timer.start()
    try: server.serve_forever()
    except KeyboardInterrupt: pass
server.server_close()
