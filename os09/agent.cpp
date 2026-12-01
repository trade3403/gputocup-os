#include <iostream>
#include <fstream>
#include <string>
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#include <unistd.h>
int main(){
 struct utsname u{};struct sysinfo m{};
 if(uname(&u)||sysinfo(&m))return 1;
 std::ifstream cpu("/proc/cpuinfo");std::string line;bool avx2=false;
 while(std::getline(cpu,line))if(line.rfind("flags",0)==0&&(" "+line+" ").find(" avx2 ")!=std::string::npos)avx2=true;
 std::cout<<"OS09_INVENTORY cpu="<<sysconf(_SC_NPROCESSORS_ONLN)<<" ram_bytes="<<static_cast<unsigned long long>(m.totalram)*m.mem_unit<<" arch="<<u.machine<<" kernel="<<u.release<<" avx2="<<avx2<<std::endl;
 return 0;
}
