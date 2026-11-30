#include <algorithm>
#include <cassert>
#include <set>
#include <vector>
#include <utility>
struct Cpu { int id, package, core; bool known; };
std::vector<int> select_cpus(std::vector<Cpu> allowed, unsigned workers) {
 std::sort(allowed.begin(),allowed.end(),[](auto a,auto b){return a.id<b.id;});
 std::set<std::pair<int,int>> seen;
 std::set<int> ids;
 std::vector<int> primary, secondary;
 for(auto c:allowed) {
  if(c.id<0 || !ids.insert(c.id).second) continue;
  if(c.known && seen.insert({c.package,c.core}).second) primary.push_back(c.id);
  else secondary.push_back(c.id);
 }
 primary.insert(primary.end(),secondary.begin(),secondary.end());
 if(primary.size()>workers) primary.resize(workers);
 return primary;
}
#ifdef TEST_POLICY
int main(){
 assert((select_cpus({{2,0,0,true},{4,0,0,true},{8,0,1,true},{10,1,0,true}},3)==std::vector<int>{2,8,10}));
 assert((select_cpus({{7,0,0,false},{3,0,0,false}},4)==std::vector<int>{3,7}));
 assert(select_cpus({},4).empty());
 assert(select_cpus({{1,0,0,true}},0).empty());
 assert((select_cpus({{1,0,0,true},{1,0,0,true},{5,0,0,true}},8)==std::vector<int>{1,5}));
}
#endif
