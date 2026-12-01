import socket, subprocess, os, sys, time, hmac, secrets
exe=sys.argv[1]
key=secrets.token_hex(32).encode()
def mac(role,a,b): return hmac.digest(key,b"GPUCPU/1 "+role+b" "+a+b,"sha256")
def read(s,n):
    out=b""
    while len(out)<n:
        chunk=s.recv(n-len(out))
        if not chunk: raise RuntimeError("unexpected EOF")
        out+=chunk
    return out
def run(mode):
    env=dict(os.environ,GPUCPU_TEST_KEY=key.decode(),GPUCPU_EXPECT_NODES="1")
    p=subprocess.Popen([exe],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    try:
        for _ in range(100):
            try:
                s=socket.create_connection(("127.0.0.1",28833),timeout=2)
                break
            except ConnectionRefusedError:
                if p.poll() is not None: raise RuntimeError(p.communicate()[0])
                time.sleep(.1)
        else: raise RuntimeError("not ready")
        with s:
            if mode!="disconnect":
                a=secrets.token_bytes(32)
                s.sendall(a)
                b=read(s,32)
                assert hmac.compare_digest(read(s,32),mac(b"server",a,b))
                s.sendall(mac(b"worker",a,b) if mode!="wrong-key" else bytes(32))
                assert read(s,1)==(b"\x00" if mode=="wrong-key" else b"\x01")
                if mode not in ("wrong-key",):
                    payload=b"8 8589934592 4294967296"
                    s.sendall(bytes([len(payload)])+payload+(bytes(32) if mode=="tamper" else mac(b"inventory",a,b+payload)))
                    if mode=="valid": assert hmac.compare_digest(read(s,32),mac(b"receipt",a,b+payload))
        output,_=p.communicate(timeout=10)
        print(mode,p.returncode,output,flush=True)
        assert (p.returncode==0)==(mode=="valid")
    finally:
        if p.poll() is None: p.kill();p.wait()
for mode in ("wrong-key","valid","tamper","valid","disconnect","valid"):
    run(mode)
print("REGISTRATION_RESTART_PASS")
