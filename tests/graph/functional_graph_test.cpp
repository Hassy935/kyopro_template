#include <Library/graph/functional_graph.hpp>

namespace {
constexpr ull seed=0xF00C2026ULL;
ll trial=0;

static_assert(is_same_v<functional_graph,FunctionalGraph>);
static_assert(is_constructible_v<FunctionalGraph,const vl&>);
static_assert(is_same_v<decltype(&FunctionalGraph::size),ll (FunctionalGraph::*)() const>);
static_assert(is_same_v<decltype(&FunctionalGraph::next),ll (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::is_cycle),bool (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::cycle_count),ll (FunctionalGraph::*)() const>);
static_assert(is_same_v<decltype(&FunctionalGraph::cycle_vertex_count),ll (FunctionalGraph::*)() const>);
static_assert(is_same_v<decltype(&FunctionalGraph::cycle_id),ll (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::cycle_size),ll (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::cycle_entry),ll (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::cycle),const vl& (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::depth),ll (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::reachable_count),ll (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::removal_order),const vl& (FunctionalGraph::*)() const>);
static_assert(is_same_v<decltype(&FunctionalGraph::component_count),ll (FunctionalGraph::*)() const>);
static_assert(is_same_v<decltype(&FunctionalGraph::component_size),ll (FunctionalGraph::*)(ll) const>);
static_assert(is_same_v<decltype(&FunctionalGraph::same),bool (FunctionalGraph::*)(ll,ll) const>);

void check(bool ok,const char* label,ll u=-1,ll v=-1){
  if(ok) return;
  cerr << label << " seed=" << seed << " case=" << trial
       << " u=" << u << " v=" << v << '\n';
  exit(1);
}

struct Reference{
  ll depth,entry,length,representative;
};

// 各頂点から実際に遷移し，初めて頂点が重複するまでを調べる．
Reference simulate(const vl& A,ll start){
  vl first(ssize(A),-1),path;
  ll v=start;
  while(first[v]==-1){
    first[v]=ssize(path);
    path.push_back(v);
    v=A[v];
  }
  const ll d=first[v];
  const ll representative=*min_element(path.begin()+d,path.end());
  return {d,v,ssize(path)-d,representative};
}

void verify_vertex(const FunctionalGraph& G,const vl& A,ll v,
                   ll depth,ll entry,ll length,ll component_size){
  check(G.next(v)==A[v],"next",v);
  check(G.depth(v)==depth,"depth",v);
  check(G.is_cycle(v)==(depth==0),"is_cycle",v);
  check(G.cycle_entry(v)==entry,"cycle_entry",v);
  check(G.cycle_size(v)==length,"cycle_size",v);
  check(G.reachable_count(v)==depth+length,"reachable_count",v);
  check(G.component_size(v)==component_size,"component_size",v);
  check(G.same(v,entry),"same as entry",v,entry);
  check(G.cycle_id(v)==G.cycle_id(entry),"cycle_id of entry",v,entry);
}

void verify_structure(const FunctionalGraph& G,const vl& A){
  const ll n=ssize(A),c=G.cycle_count();
  check(G.size()==n,"size");
  check(0<=c && c<=n,"cycle_count range");
  check(G.component_count()==c,"component_count");

  vl listed_id(n,-1);
  ll cycle_vertices=0;
  for(ll id=0;id<c;++id){
    const vl& vertices=G.cycle(id);
    const ll m=ssize(vertices);
    check(m>0,"empty cycle",id);
    for(ll i=0;i<m;++i){
      const ll v=vertices[i];
      check(0<=v && v<n,"cycle vertex range",id,v);
      check(listed_id[v]==-1,"duplicate cycle vertex",id,v);
      listed_id[v]=id;
      check(A[v]==vertices[(i+1)%m],"cycle order",id,v);
      check(G.is_cycle(v) && G.cycle_id(v)==id,"cycle membership",id,v);
      ++cycle_vertices;
    }
  }
  check(G.cycle_vertex_count()==cycle_vertices,"cycle_vertex_count");

  vl indegree(n),component_sizes(c);
  vb removed(n);
  for(ll to:A) ++indegree[to];
  const vl& order=G.removal_order();
  check(ssize(order)==n-cycle_vertices,"removal_order size");
  for(ll v:order){
    check(0<=v && v<n,"removed vertex range",v);
    check(!removed[v] && listed_id[v]==-1,"removed vertex membership",v);
    check(indegree[v]==0,"removal before indegree becomes zero",v);
    removed[v]=true;
    --indegree[A[v]];
  }

  for(ll v=0;v<n;++v){
    check(G.is_cycle(v)==(listed_id[v]!=-1),"listed cycle membership",v);
    check(bool(removed[v])==(listed_id[v]==-1),"removal coverage",v);
    const ll id=G.cycle_id(v),entry=G.cycle_entry(v);
    check(0<=id && id<c,"cycle_id range",v,id);
    check(0<=entry && entry<n,"cycle_entry range",v,entry);
    check(listed_id[entry]==id,"entry membership",v,entry);
    check(G.cycle_size(v)==ssize(G.cycle(id)),"cycle_size consistency",v);
    check(G.same(v,A[v]) && G.cycle_id(A[v])==id,"component across edge",v,A[v]);
    ++component_sizes[id];
  }
  for(ll v=0;v<n;++v){
    check(G.component_size(v)==component_sizes[G.cycle_id(v)],"component membership count",v);
  }
}

void verify(const vl& A){
  ++trial;
  const functional_graph G(A);
  const ll n=ssize(A);
  verify_structure(G,A);

  vector<Reference> ref;
  vl component_sizes(n);
  ll cycle_vertices=0;
  for(ll v=0;v<n;++v){
    ref.push_back(simulate(A,v));
    ++component_sizes[ref.back().representative];
    if(ref.back().depth==0) ++cycle_vertices;
  }
  const ll components=count_if(nall(component_sizes),[](ll count){return count>0;});
  check(G.cycle_count()==components,"reference cycle_count");
  check(G.component_count()==components,"reference component_count");
  check(G.cycle_vertex_count()==cycle_vertices,"reference cycle_vertex_count");

  for(ll v=0;v<n;++v){
    const auto& r=ref[v];
    verify_vertex(G,A,v,r.depth,r.entry,r.length,component_sizes[r.representative]);
    for(ll u=0;u<n;++u){
      const bool same=ref[u].representative==r.representative;
      check(G.same(u,v)==same,"reference same",u,v);
      check((G.cycle_id(u)==G.cycle_id(v))==same,"reference cycle_id",u,v);
    }
  }
}

void small_cases(){
  verify({});
  verify({0});
  verify({0,1,2,3,4});
  verify({2,0,3,1});
  verify({1,2,3,4,5,6,5});
  verify({2,2,3,4,3,4,5});
  verify({1,0,1,3,3,4,7,8,6,7});

  // N=1,...,6 のすべての遷移先配列．
  for(ll n=1;n<=6;++n){
    vl A(n);
    while(true){
      verify(A);
      ll v=0;
      while(v<n && ++A[v]==n) A[v++]=0;
      if(v==n) break;
    }
  }
}

void random_cases(){
  mt19937_64 rng(seed);
  for(ll t=0;t<300;++t){
    const ll n=1+ll(rng()%100);
    vl A(n);
    for(ll& to:A) to=ll(rng()%n);
    verify(A);
  }
}

void source_lifetime(){
  ++trial;
  vl A={1,2,1,3};
  const FunctionalGraph G(A);
  A.assign(1,0);
  const vl original={1,2,1,3};
  verify_structure(G,original);
  verify_vertex(G,original,0,1,1,2,3);
  verify_vertex(G,original,3,0,3,1,1);
  check(!G.same(0,3),"modified input");
  const FunctionalGraph H(vl{0,0});
  check(H.reachable_count(1)==2 && H.cycle_entry(1)==0,"destroyed input");
}

void large_cases(){
  constexpr ll n=200'000;
  {
    ++trial;
    vl A(n);
    iota(nall(A),1LL);
    A.back()=n-3;
    const FunctionalGraph G(A);
    verify_structure(G,A);
    check(G.cycle_count()==1 && G.cycle_vertex_count()==3,"long path counts");
    for(ll v=0;v<n;++v){
      const ll entry=max(v,n-3);
      verify_vertex(G,A,v,entry-v,entry,3,n);
      check(G.same(0,v),"long path same",v);
    }
  }
  {
    ++trial;
    vl A(n);
    iota(nall(A),1LL);
    A.back()=0;
    const FunctionalGraph G(A);
    verify_structure(G,A);
    check(G.cycle_count()==1 && G.cycle_vertex_count()==n,"large cycle counts");
    for(ll v=0;v<n;++v) verify_vertex(G,A,v,0,v,n,n);
  }
  {
    ++trial;
    vl A(n);
    iota(nall(A),0LL);
    const FunctionalGraph G(A);
    verify_structure(G,A);
    check(G.cycle_count()==n && G.cycle_vertex_count()==n,"self-loop counts");
    for(ll v=0;v<n;++v){
      verify_vertex(G,A,v,0,v,1,1);
      check(!G.same(v,(v+1)%n),"distinct self-loops",v);
    }
  }
  {
    ++trial;
    vl A(n);
    for(ll v=0;v<n;++v) A[v]=v%2;
    A[1]=3;
    A[3]=1;
    const FunctionalGraph G(A);
    verify_structure(G,A);
    check(G.cycle_count()==2 && G.cycle_vertex_count()==3,"branched components counts");
    for(ll v=0;v<n;++v){
      const ll entry=v==3 ? 3 : v%2;
      verify_vertex(G,A,v,v==entry ? 0 : 1,entry,1+v%2,n/2);
      check(G.same(v,v%2) && !G.same(v,1-v%2),"branched components same",v);
    }
  }
}
}

int main(){
  small_cases();
  random_cases();
  source_lifetime();
  large_cases();
  cout << "functional_graph tests passed. cases=" << trial << '\n';
}
