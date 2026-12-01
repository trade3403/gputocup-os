import os, socket, subprocess, sys, time, threading
exe=sys.argv[1]
def start_worker():
    env=dict(os.environ,GPUCPU_NODE_1="127.0.0.2")
    p=subprocess.Popen([exe,"1","1","24"],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    if p.stdout.readline().strip()!="ready":
        p.kill(); raise RuntimeError("worker startup")
    return p
def exact(s,n):
    b=b""
    while len(b)<n:
        x=s.recv(n-len(b))
        if not x: raise RuntimeError("EOF")
        b+=x
    return b
def interrupt(listener):
    import struct
    with listener, listener.accept()[0] as client, socket.create_connection(("127.0.0.2",28801),timeout=30) as worker:
        client.settimeout(30)
        header=exact(client,8)
        step,t=struct.unpack("!II",header)
        assert step==0 and 0<t<=64
        worker.sendall(header+exact(client,t*896*4))
        client.sendall(exact(worker,4+896*4))
        # Drop the link only after a complete first response.
        exact(client,8)
        print("INJECTED_AFTER_FIRST_RESPONSE",flush=True)
p=start_worker()
try:
    with socket.socket() as listener:
        listener.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
        listener.bind(("127.0.0.1",28801));listener.listen()
        th=threading.Thread(target=interrupt,args=(listener,),daemon=True);th.start()
        failed=subprocess.run([exe,"0","1","24"],capture_output=True,text=True,timeout=90)
        th.join(35)
        assert not th.is_alive() and failed.returncode!=0 and "step=0" in failed.stdout
        print("EXPECTED_FAILURE",failed.returncode,failed.stdout,failed.stderr)
finally:
    if p.poll() is None: p.terminate()
    p.communicate(timeout=10)
p=start_worker()
try:
    result=subprocess.run([exe,"0","1","24"],env=dict(os.environ,GPUCPU_NODE_1="127.0.0.2"),capture_output=True,text=True,timeout=90)
    print(result.stdout,result.stderr)
    assert result.returncode==0 and "matched_tokens=5" in result.stdout
    assert p.wait(timeout=10)==0
finally:
    if p.poll() is None: p.kill();p.wait()
print("FULL_REQUEST_REPLAY_PASS")
