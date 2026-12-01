#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <string>
#include <iostream>
#include <stdexcept>
#include <cstdlib>
using Mac=std::array<unsigned char,32>;
void io(SOCKET s,void* data,int n,bool tx){auto p=(char*)data;while(n){int k=tx?send(s,p,n,0):recv(s,p,n,0);if(k<=0)throw std::runtime_error("io");p+=k;n-=k;}}
Mac proof(const std::string& key,const std::string& role,const std::string& a,const std::string& b){
 BCRYPT_ALG_HANDLE alg{};BCRYPT_HASH_HANDLE hash{};Mac m{};auto msg="GPUCPU/1 "+role+" "+a+b;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG)<0)throw std::runtime_error("alg");
 if(BCryptCreateHash(alg,&hash,nullptr,0,(PUCHAR)key.data(),(ULONG)key.size(),0)<0)throw std::runtime_error("hash");
 if(BCryptHashData(hash,(PUCHAR)msg.data(),(ULONG)msg.size(),0)<0||BCryptFinishHash(hash,m.data(),32,0)<0)throw std::runtime_error("mac");
 BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(alg,0);return m;}
bool eq(Mac a,Mac b){unsigned diff=0;for(int i=0;i<32;i++)diff|=a[i]^b[i];return diff==0;}
int main(int argc,char** argv){try{
 if(argc!=2)return 2;const char* k=std::getenv("GPUCPU_TEST_KEY");if(!k||std::string(k).size()!=64)return 2;std::string key(k);
 WSADATA ws{};if(WSAStartup(MAKEWORD(2,2),&ws))return 2;SOCKET s=socket(AF_INET,SOCK_STREAM,0);sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(28833);if(inet_pton(AF_INET,argv[1],&addr.sin_addr)!=1||connect(s,(sockaddr*)&addr,sizeof(addr)))return 2;
 DWORD timeout=5000;setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,(char*)&timeout,sizeof(timeout));setsockopt(s,SOL_SOCKET,SO_SNDTIMEO,(char*)&timeout,sizeof(timeout));
 std::string a(32,0),b(32,0);if(BCryptGenRandom(nullptr,(PUCHAR)a.data(),32,BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)return 2;
 io(s,a.data(),32,true);io(s,b.data(),32,false);Mac m{};io(s,m.data(),32,false);if(!eq(m,proof(key,"server",a,b)))return 3;
 m=proof(key,"worker",a,b);io(s,m.data(),32,true);unsigned char ack=0;io(s,&ack,1,false);if(ack!=1)return 3;
 MEMORYSTATUSEX mem{};mem.dwLength=sizeof(mem);if(!GlobalMemoryStatusEx(&mem))return 2;SYSTEM_INFO si{};GetSystemInfo(&si);
 std::string payload=std::to_string(si.dwNumberOfProcessors)+" "+std::to_string(mem.ullTotalPhys)+" "+std::to_string(mem.ullAvailPhys);unsigned char n=(unsigned char)payload.size();io(s,&n,1,true);io(s,payload.data(),n,true);m=proof(key,"inventory",a,b+payload);io(s,m.data(),32,true);io(s,m.data(),32,false);if(!eq(m,proof(key,"receipt",a,b+payload)))return 3;
 closesocket(s);WSACleanup();std::cout<<"WINDOWS_NATIVE_REGISTER_PASS"<<std::endl;return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}}
