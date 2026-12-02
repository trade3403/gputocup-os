import hashlib
import json
import os
import pathlib
import ssl
import subprocess
import tempfile
import threading
import unittest
from control import Store, make_server, server_context, client_context, submit

class TestStore(unittest.TestCase):
    def test_persist_and_deduplicate(self):
        with tempfile.TemporaryDirectory() as d:
            path = str(pathlib.Path(d)/"tasks.db")
            s = Store(path)
            task = {"id":"one","kind":"inventory"}
            a = s.run("a",task,lambda: {"value":1})
            s.db.close()
            s = Store(path)
            self.assertEqual(a,s.run("a",task,lambda: self.fail("duplicate")))
            self.assertEqual(s.run("b",task,lambda: {"value":2})["report"]["value"],2)
            s.db.execute("INSERT INTO tasks VALUES ('a','two','running',NULL)")
            s.db.commit()
            s.db.close()
            s = Store(path)
            self.assertEqual(s.run("a",{"id":"two","kind":"inventory"},lambda: self.fail("replayed"))["state"],"interrupted")
            with self.assertRaises(ValueError):
                s.run("a",{"id":"bad","kind":"shell"})
            s.db.close()

class TestTLS(unittest.TestCase):
    def test_mutual_authentication(self):
        with tempfile.TemporaryDirectory() as d:
            def openssl(*args):
                subprocess.run(["openssl",*args],cwd=d,check=True,capture_output=True,timeout=15)
            def path(name):
                return str(pathlib.Path(d)/name)
            openssl("req","-x509","-newkey","rsa:2048","-nodes","-days","1","-subj","/CN=Test CA","-keyout","ca.key","-out","ca.pem")
            for name in ["server","client","other"]:
                openssl("req","-newkey","rsa:2048","-nodes","-subj","/CN="+name,"-keyout",name+".key","-out",name+".csr")
                pathlib.Path(path("ext")).write_text("subjectAltName=DNS:localhost\nextendedKeyUsage=serverAuth\n" if name=="server" else "extendedKeyUsage=clientAuth\n")
                openssl("x509","-req","-in",name+".csr","-CA","ca.pem","-CAkey","ca.key","-CAcreateserial","-days","1","-extfile","ext","-out",name+".pem")
            fingerprint = hashlib.sha256(ssl.PEM_cert_to_DER_cert(pathlib.Path(path("client.pem")).read_text())).hexdigest()
            # HTTPServer runs in another thread; create SQLite connection there.
            ready = threading.Event()
            state = {}
            def serve():
                store = Store(path("db"))
                with make_server(("127.0.0.1",0),server_context(path("ca.pem"),path("server.pem"),path("server.key")),store,{fingerprint}) as server:
                    state["server"] = server
                    ready.set()
                    server.serve_forever()
                store.db.close()
            t = threading.Thread(target=serve,daemon=True)
            t.start()
            self.assertTrue(ready.wait(10))
            server = state["server"]
            port = server.server_port
            try:
                ctx = client_context(path("ca.pem"),path("client.pem"),path("client.key"))
                result = submit("localhost",port,ctx,"test")
                self.assertEqual(result["state"],"completed")
                self.assertEqual(result,submit("localhost",port,ctx,"test"))
                binary = os.environ.get("OS10_AGENT")
                if binary:
                    args = [binary,"https://localhost:"+str(port),path("ca.pem"),path("client.pem"),path("client.key"),"native"]
                    first = json.loads(subprocess.check_output(args,text=True,timeout=35))
                    self.assertEqual(first["state"],"completed")
                    self.assertEqual(first["report"]["evidence"],"agent_self_report")
                    self.assertGreater(first["report"]["memory_kib"],0)
                    self.assertEqual(first["report"]["physical_acceptance"],"BLOCKED")
                    self.assertEqual(first,json.loads(subprocess.check_output(args,text=True,timeout=35)))
                    args[3:5]=[path("other.pem"),path("other.key")]
                    self.assertNotEqual(subprocess.run(args,capture_output=True,timeout=35).returncode,0)
                other = client_context(path("ca.pem"),path("other.pem"),path("other.key"))
                with self.assertRaisesRegex(RuntimeError,"403"):
                    submit("localhost",port,other,"test")
                no_cert = ssl.create_default_context(cafile=path("ca.pem"))
                with self.assertRaises((OSError,ssl.SSLError)):
                    submit("localhost",port,no_cert,"test")
                with self.assertRaises(ssl.SSLError):
                    submit("127.0.0.1",port,ctx,"test")
            finally:
                server.shutdown()
                t.join(10)

if __name__ == "__main__":
    unittest.main()
