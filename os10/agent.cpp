// Native Linux inventory reporting client; no remote command execution.
#include <curl/curl.h>
#include <sys/utsname.h>
#include <fstream>
#include <iostream>
#include <regex>
#include <string>
#include <stdexcept>
static size_t receive(char* p,size_t s,size_t n,void* ptr) {
    auto& out=*static_cast<std::string*>(ptr);
    if(s && n > (1024*1024-out.size())/s) return 0;
    out.append(p,s*n); return s*n;
}
static std::string quote(const std::string& v) {
    std::string r="\"";
    for(unsigned char c:v) {
        if(c=='"' || c=='\\') {r+='\\';r+=c;}
        else if(c<32 || c>=127) {const char* h="0123456789abcdef";r+="\\u00";r+=h[c>>4];r+=h[c&15];}
        else r+=c;
    }
    return r+"\"";
}
int main(int argc,char** argv) {
    if(argc!=6) {std::cerr<<"usage: os10-agent HTTPS_BASE CA CERT KEY TASK_ID\n";return 2;}
    std::string base=argv[1], id=argv[5];
    if(!std::regex_match(base,std::regex("https://[A-Za-z0-9.-]+(:[0-9]{1,5})?")) ||
       !std::regex_match(id,std::regex("[A-Za-z0-9_-]{1,64}"))) return 2;
    struct utsname u{};
    if(uname(&u)) return 1;
    std::ifstream mem("/proc/meminfo");
    std::string key; unsigned long long kib=0;
    if(!(mem>>key>>kib)||key!="MemTotal:"||!kib) return 1;
    std::ifstream cpu("/proc/cpuinfo");
    std::string line,model,flags;
    unsigned cores=0;
    while(std::getline(cpu,line)) {
        if(line.rfind("processor",0)==0) ++cores;
        if(model.empty() && line.rfind("model name",0)==0) model=line.substr(line.find(':')+1);
        if(flags.empty() && line.rfind("flags",0)==0) flags=line.substr(line.find(':')+1);
    }
    if(!cores) return 1;
    std::string payload="{\"id\":"+quote(id)+",\"kind\":\"inventory\",\"report\":{\"architecture\":"+quote(u.machine)+
        ",\"kernel\":"+quote(u.release)+",\"memory_kib\":"+std::to_string(kib)+",\"logical_cpus\":"+std::to_string(cores)+
        ",\"cpu_model\":"+quote(model)+",\"cpu_flags\":"+quote(flags)+"}}";
    if(payload.size()>4096) return 1;
    if(curl_global_init(CURL_GLOBAL_DEFAULT)) return 1;
    CURL* c=curl_easy_init(); if(!c) {curl_global_cleanup();return 1;}
    auto* headers=curl_slist_append(nullptr,"Content-Type: application/json");
    std::string response,url=base+"/v1/reports";
    curl_easy_setopt(c,CURLOPT_URL,url.c_str());
    curl_easy_setopt(c,CURLOPT_PROTOCOLS_STR,"https");
    curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,0L);
    curl_easy_setopt(c,CURLOPT_PROXY,"");
    curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);
    curl_easy_setopt(c,CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
    curl_easy_setopt(c,CURLOPT_CAINFO,argv[2]);
    curl_easy_setopt(c,CURLOPT_SSLCERT,argv[3]);
    curl_easy_setopt(c,CURLOPT_SSLKEY,argv[4]);
    curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,10L);
    curl_easy_setopt(c,CURLOPT_TIMEOUT,30L);
    curl_easy_setopt(c,CURLOPT_HTTPHEADER,headers);
    curl_easy_setopt(c,CURLOPT_POSTFIELDS,payload.c_str());
    curl_easy_setopt(c,CURLOPT_POSTFIELDSIZE,static_cast<long>(payload.size()));
    curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,receive);
    curl_easy_setopt(c,CURLOPT_WRITEDATA,&response);
    auto rc=curl_easy_perform(c);long status=0;
    curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&status);
    curl_slist_free_all(headers);curl_easy_cleanup(c);curl_global_cleanup();
    if(rc!=CURLE_OK||status!=200) {std::cerr<<"report rejected: "<<rc<<" HTTP "<<status<<"\n";return 1;}
    std::cout<<response<<"\n";return 0;
}
