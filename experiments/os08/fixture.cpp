#include <fstream>
#include <vector>
#include <random>
int main(){std::mt19937 rng(42);std::uniform_real_distribution<float>d(-.05,.05);for(auto p:{"weights.bin","input.bin"}){std::vector<float> v(std::string(p)=="weights.bin"?784*128+128+128*10+10:784);for(auto& x:v)x=d(rng);std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<char*>(v.data()),v.size()*4);if(!f)return 1;}}
