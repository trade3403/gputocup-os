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
#ifdef USE_HWLOC
#include <hwloc.h>
#include <stdexcept>
std::vector<Cpu> discover_cpus() {
 hwloc_topology_t t;
 if(hwloc_topology_init(&t)<0) throw std::runtime_error("topology init");
 struct Guard { hwloc_topology_t t; ~Guard(){hwloc_topology_destroy(t);} } guard{t};
 if(hwloc_topology_load(t)<0) throw std::runtime_error("topology load");
 hwloc_bitmap_t mask=hwloc_bitmap_alloc();
 if(!mask) throw std::bad_alloc();
 struct BitmapGuard { hwloc_bitmap_t b; ~BitmapGuard(){hwloc_bitmap_free(b);} } bg{mask};
 if(hwloc_get_cpubind(t,mask,HWLOC_CPUBIND_THREAD)<0) throw std::runtime_error("affinity read");
 hwloc_bitmap_and(mask,mask,hwloc_topology_get_allowed_cpuset(t));
 std::vector<Cpu> result;
 for(auto pu=hwloc_get_next_obj_by_type(t,HWLOC_OBJ_PU,nullptr);pu;pu=hwloc_get_next_obj_by_type(t,HWLOC_OBJ_PU,pu)){
  if(!hwloc_bitmap_isset(mask,pu->os_index)) continue;
  auto core=hwloc_get_ancestor_obj_by_type(t,HWLOC_OBJ_CORE,pu);
  result.push_back({static_cast<int>(pu->os_index),0,core?static_cast<int>(core->logical_index):0,core!=nullptr});
 }
 return result;
}
#endif
#ifdef TEST_POLICY
int main(){
#ifdef USE_HWLOC
 auto actual=discover_cpus(); assert(!actual.empty()); assert(!select_cpus(actual,1).empty());
#endif
 assert((select_cpus({{2,0,0,true},{4,0,0,true},{8,0,1,true},{10,1,0,true}},3)==std::vector<int>{2,8,10}));
 assert((select_cpus({{7,0,0,false},{3,0,0,false}},4)==std::vector<int>{3,7}));
 assert(select_cpus({},4).empty());
 assert(select_cpus({{1,0,0,true}},0).empty());
 assert((select_cpus({{1,0,0,true},{1,0,0,true},{5,0,0,true}},8)==std::vector<int>{1,5}));
}
#endif
