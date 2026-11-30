#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <unistd.h>
#include <sys/uio.h>
#include <vector>
#include <thread>
#include <chrono>
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <cerrno>
void check(bool b){if(!b)std::abort();}
void transfer(int fd,char* p,size_t n,bool send_mode){while(n){ssize_t k=send_mode?send(fd,p,n,MSG_NOSIGNAL):recv(fd,p,n,0);if(k<0&&errno==EINTR)continue;check(k>0);p+=k;n-=k;}}
int main(){
 for(size_t bytes:{4096u,65536u,1048576u}){
 std::vector<float> src(bytes/4),dst(bytes/4);for(size_t i=0;i<src.size();i++)src[i]=float(i%127)*0.125f;
 for(int batch=0;batch<3;batch++){
 std::vector<double> samples;
 for(int trial=0;trial<5;trial++){
 int l=socket(AF_INET,SOCK_STREAM,0);check(l>=0);sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);check(bind(l,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0);check(listen(l,1)==0);socklen_t len=sizeof(a);check(getsockname(l,reinterpret_cast<sockaddr*>(&a),&len)==0);
 int c=socket(AF_INET,SOCK_STREAM,0);check(c>=0);check(connect(c,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0);int s=accept(l,nullptr,nullptr);check(s>=0);int one=1;check(setsockopt(c,IPPROTO_TCP,TCP_NODELAY,&one,sizeof(one))==0);check(setsockopt(s,IPPROTO_TCP,TCP_NODELAY,&one,sizeof(one))==0);
 constexpr int rounds=128;
 std::thread reader([&]{for(int r=0;r<rounds;r++){transfer(s,reinterpret_cast<char*>(dst.data()),bytes,false);check(src==dst);char ack=1;transfer(s,&ack,1,true);}});
 auto start=std::chrono::steady_clock::now();
 for(int r=0;r<rounds;r++){auto p=reinterpret_cast<char*>(src.data());if(batch==2){transfer(c,p,bytes,true);}else if(!batch){for(size_t off=0;off<bytes;off+=1024)transfer(c,p+off,std::min<size_t>(1024,bytes-off),true);}else{size_t off=0;while(off<bytes){iovec v[16];int n=0;size_t pos=off;while(n<16&&pos<bytes){size_t k=std::min<size_t>(1024,bytes-pos);v[n++]={p+pos,k};pos+=k;}ssize_t k=writev(c,v,n);if(k<0&&errno==EINTR)continue;check(k>0);off+=k;}}char ack=0;transfer(c,&ack,1,false);check(ack==1);}
 samples.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());reader.join();close(s);close(c);close(l);
 }
 std::sort(samples.begin(),samples.end());double ms=samples[2];std::cout<<"bytes="<<bytes<<" batch="<<batch<<" median_ms="<<ms<<" MiB_s="<<(bytes*128.0/1048576)/(ms/1000)<<" roundtrip_us="<<ms*1000/128<<" OK\n";
 }}
}
