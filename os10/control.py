"""Host-side protocol prototype. Only read-only inventory tasks; no deployment."""
import argparse
import hashlib
import http.client
import json
import re
import sqlite3
import ssl
import time
from http.server import BaseHTTPRequestHandler, HTTPServer
from probe import inventory

MAX_BODY = 4096

class Store:
    def __init__(self, path):
        self.db = sqlite3.connect(path)
        self.db.execute("CREATE TABLE IF NOT EXISTS tasks (owner TEXT, id TEXT, state TEXT, report TEXT, PRIMARY KEY(owner,id))")
        # Single controller process only. Interrupted tasks must not rerun silently.
        self.db.execute("UPDATE tasks SET state='interrupted' WHERE state='running'")
        self.db.commit()

    def accept_report(self, owner, task):
        if not isinstance(task, dict) or set(task) != {"id","kind","report"} or task["kind"] != "inventory":
            raise ValueError("invalid report")
        report = task["report"]
        strings = {"architecture","kernel","cpu_model","cpu_flags"}
        numbers = {"memory_kib","logical_cpus"}
        if not isinstance(report, dict) or set(report) != strings | numbers:
            raise ValueError("invalid inventory fields")
        if any(not isinstance(report[k],str) or len(report[k])>4096 for k in strings):
            raise ValueError("invalid text")
        if any(type(report[k]) is not int or report[k]<=0 for k in numbers):
            raise ValueError("invalid numbers")
        report = dict(report, evidence="agent_self_report")
        return self.run("agent:"+owner,{"id":task["id"],"kind":"inventory"},lambda:report)

    def run(self, owner, task, work=inventory):
        if not isinstance(task, dict) or set(task) != {"id", "kind"} or task["kind"] != "inventory":
            raise ValueError("unsupported task")
        ident = task["id"]
        if not isinstance(ident, str) or not re.fullmatch(r"[a-zA-Z0-9_-]{1,64}", ident):
            raise ValueError("invalid task id")
        row = self.db.execute("SELECT state,report FROM tasks WHERE owner=? AND id=?", (owner,ident)).fetchone()
        if row:
            return {"id": ident, "state": row[0], "report": json.loads(row[1]) if row[1] else None}
        self.db.execute("INSERT INTO tasks VALUES (?,?,?,NULL)", (owner,ident,"running"))
        self.db.commit()
        start = time.monotonic()
        try:
            report = work()
            state = "completed"
        except Exception:
            report = {"error": "inventory failed"}
            state = "failed"
        report["elapsed_s"] = time.monotonic() - start
        report["physical_acceptance"] = "BLOCKED"
        self.db.execute("UPDATE tasks SET state=?,report=? WHERE owner=? AND id=?", (state,json.dumps(report),owner,ident))
        self.db.commit()
        return {"id":ident,"state":state,"report":report}

def server_context(ca, cert, key):
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    ctx.load_cert_chain(cert,key)
    ctx.load_verify_locations(ca)
    ctx.verify_mode = ssl.CERT_REQUIRED
    return ctx

def client_context(ca, cert, key):
    ctx = ssl.create_default_context(cafile=ca)
    ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    ctx.load_cert_chain(cert,key)
    return ctx

def make_server(address, context, store, allowed):
    class Handler(BaseHTTPRequestHandler):
        def setup(self):
            self.request.settimeout(10)
            super().setup()
        def log_message(self, *args):
            pass
        def do_POST(self):
            owner = hashlib.sha256(self.connection.getpeercert(binary_form=True)).hexdigest()
            if owner not in allowed:
                self.send_error(403)
                return
            if self.path not in ("/v1/tasks", "/v1/reports"):
                self.send_error(404)
                return
            try:
                size = int(self.headers.get("Content-Length","0"))
                if not 0 < size <= MAX_BODY:
                    raise ValueError("invalid size")
                task = json.loads(self.rfile.read(size))
                response = store.accept_report(owner,task) if self.path == "/v1/reports" else store.run(owner,task)
            except (ValueError, OSError):
                self.send_error(400)
                return
            body = json.dumps(response).encode()
            self.send_response(200)
            self.send_header("Content-Type","application/json")
            self.send_header("Content-Length",str(len(body)))
            self.end_headers()
            self.wfile.write(body)
    class Server(HTTPServer):
        def get_request(self):
            sock, addr = self.socket.accept()
            sock.settimeout(10)
            try:
                return context.wrap_socket(sock,server_side=True), addr
            except (OSError, ssl.SSLError):
                sock.close()
                raise
    return Server(address, Handler)

def submit(host, port, context, ident):
    conn = http.client.HTTPSConnection(host,port,context=context,timeout=90)
    try:
        conn.request("POST","/v1/tasks",json.dumps({"id":ident,"kind":"inventory"}),{"Content-Type":"application/json"})
        result = conn.getresponse()
        if result.status != 200:
            raise RuntimeError("HTTP " + str(result.status))
        return json.loads(result.read(1024*1024))
    finally:
        conn.close()

def main():
    p = argparse.ArgumentParser()
    p.add_argument("mode",choices=["serve","submit"])
    p.add_argument("--ca",required=True)
    p.add_argument("--cert",required=True)
    p.add_argument("--key",required=True)
    p.add_argument("--host",default="localhost")
    p.add_argument("--port",type=int,default=8443)
    p.add_argument("--db",default="tasks.sqlite")
    p.add_argument("--allow",action="append",default=[])
    p.add_argument("--id")
    args = p.parse_args()
    if args.mode == "serve":
        if not args.allow or any(not re.fullmatch(r"[0-9a-f]{64}", x) for x in args.allow):
            p.error("explicit client certificate SHA256 allowlist required")
        with make_server((args.host,args.port),server_context(args.ca,args.cert,args.key),Store(args.db),set(args.allow)) as s:
            s.serve_forever()
    else:
        if not args.id:
            p.error("task id required")
        print(json.dumps(submit(args.host,args.port,client_context(args.ca,args.cert,args.key),args.id)))

if __name__ == "__main__":
    main()
