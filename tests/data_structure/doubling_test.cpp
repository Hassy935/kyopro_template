#include <Library/data_structure/doubling.hpp>

#ifndef NDEBUG
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {
constexpr ull seed=0xD0B11A62026ULL;
constexpr ll largest=numeric_limits<ll>::max();
ll trial=0;

static_assert(is_same_v<doubling,Doubling>);
static_assert(is_constructible_v<Doubling,const vl&>);
static_assert(is_constructible_v<Doubling,const vl&,ll>);
static_assert(is_same_v<decltype(declval<const Doubling&>().size()),ll>);
static_assert(is_same_v<decltype(declval<const Doubling&>().limit()),ll>);
static_assert(is_same_v<decltype(&Doubling::extend),void (Doubling::*)(ll)>);
static_assert(is_same_v<decltype(&Doubling::jump),ll (Doubling::*)(ll,ll)>);

void check(bool ok,const char* label,ll K,ll v=-1,ll k=-1){
  if(ok) return;
  cerr << label << " seed=" << seed << " case=" << trial
       << " K=" << K << " v=" << v << " k=" << k << '\n';
  exit(1);
}

ll orbit_jump(const vl& A,ll v,ll k){
  vl index(A.size(),-1),order;
  while(index[v]==-1){
    index[v]=ssize(order);
    order.push_back(v);
    v=A[v];
  }
  if(k<ssize(order)) return order[k];
  const ll start=index[v];
  return order[start+(k-start)%(ssize(order)-start)];
}

ll covered(ll k){
  ll result=1;
  while(result<k) result=2*result+1;
  return result;
}

void verify_small(const vl& A,ll K){
  doubling d(A,K);
  check(d.size()==ssize(A) && d.limit()==(A.empty() ? 0 : covered(K)),
        "small size or limit",K);
  for(ll v=0;v<ssize(A);++v){
    ll expected=v;
    for(ll k=0;k<=K;++k){
      check(d.jump(v,k)==expected,"naive jump",K,v,k);
      expected=A[expected];
    }
  }
  ++trial;
}

void boundary_cases(){
  for(ll K:{0LL,1LL,largest}) verify_small({},K);
  Doubling empty(vl{});
  empty.extend(largest);
  check(empty.size()==0 && empty.limit()==0,"extend on empty input",largest);
  const vl graph{0,2,3,1,2,4,7,6,6};
  for(const vl& A:{vl{0},graph}){
    for(int bit=0;bit<63;++bit){
      const ll power=1LL<<bit;
      for(ll K:{power-1,power,power+1}){
        Doubling d(A,K);
        check(d.size()==ssize(A) && d.limit()==covered(K),"power boundary size or limit",K);
        for(ll v=0;v<ssize(A);++v){
          for(ll k:{0LL,K/2,K})
            check(d.jump(v,k)==orbit_jump(A,v,k),"power boundary jump",K,v,k);
        }
        ++trial;
      }
    }
    Doubling d(A,largest);
    for(ll v=0;v<ssize(A);++v){
      for(ll k:{largest-2,largest-1,largest})
        check(d.jump(v,k)==orbit_jump(A,v,k),"maximum limit jump",largest,v,k);
    }
    ++trial;
  }
  vl A{1,2,0};
  Doubling copied_input(A,3);
  A.assign(3,0);
  check(copied_input.jump(0,2)==2,"input ownership",3,0,2);
}

void lazy_cases(){
  const vl A{1,2,0};
  Doubling d(A);
  check(d.limit()==1 && d.jump(2,0)==2 && d.jump(2,1)==0 && d.limit()==1,
        "default constructor and zero steps",0);
  d.extend(5);
  check(d.limit()==7 && d.jump(0,7)==1,"explicit extension",5);
  d.extend(0);
  check(d.jump(0,2)==2 && d.limit()==7,"small requests keep the table",5);
  check(d.jump(0,8)==2 && d.limit()==15,"automatic extension",8);
  for(int bit=4;bit<63;++bit){
    const ll power=1LL<<bit;
    for(ll k:{power-1,power,power+1}){
      check(d.jump(0,k)==orbit_jump(A,0,k) && d.limit()==covered(k),
            "lazy power boundary",0,0,k);
    }
  }
  check(d.jump(0,largest)==orbit_jump(A,0,largest) && d.limit()==largest,
        "lazy maximum",0,0,largest);
}

void exhaustive_cases(){
  for(ll n=1;n<=5;++n){
    ll cases=1;
    for(ll i=0;i<n;++i) cases*=n;
    vl A(n);
    for(ll code=0;code<cases;++code){
      ll digits=code;
      for(ll& x:A){
        x=digits%n;
        digits/=n;
      }
      verify_small(A,17);
    }
  }
}

void random_cases(){
  mt19937_64 rng(seed);
  for(int t=0;t<240;++t){
    const ll n=1+ll(rng()%120);
    vl A(n);
    for(ll& x:A) x=ll(rng()%ull(n));
    const ll K=ll(rng()%513);
    Doubling small(A,K),large(A);
    for(int q=0;q<36;++q){
      const ll v=ll(rng()%ull(n)),k=ll(rng()%ull(K+1));
      ll expected=v;
      for(ll i=0;i<k;++i) expected=A[expected];
      check(small.jump(v,k)==expected,"random naive jump",K,v,k);
      const ll huge=ll(rng()>>1);
      check(large.jump(v,huge)==orbit_jump(A,v,huge),"random orbit jump",largest,v,huge);
    }
    ++trial;
  }
}

void assertion_cases(){
#ifndef NDEBUG
  const struct {
    const char* condition;
    void (*run)();
  } cases[]{
    {"K>=0",[]{ (void)Doubling({0},-1); }},
    {"all_of",[]{ (void)Doubling({-1}); }},
    {"all_of",[]{ (void)Doubling({1}); }},
    {"k>=0",[]{ Doubling(vl{}).extend(-1); }},
    {"0<=v",[]{ (void)Doubling({0}).jump(-1,0); }},
    {"v<size()",[]{ (void)Doubling(vl{}).jump(0,0); }},
    {"v<size()",[]{ (void)Doubling({0}).jump(1,0); }},
    {"k>=0",[]{ (void)Doubling({0}).jump(0,-1); }},
  };
  for(const auto& test:cases){
    int fds[2];
    check(pipe(fds)==0,"assertion pipe",0);
    const pid_t child=fork();
    check(child>=0,"assertion fork",0);
    if(child==0){
      const rlimit no_core{0,0};
      if(setrlimit(RLIMIT_CORE,&no_core)!=0 || dup2(fds[1],STDERR_FILENO)<0) _exit(2);
      close(fds[0]);
      close(fds[1]);
      test.run();
      _exit(0);
    }
    close(fds[1]);
    string diagnostics;
    char buffer[512];
    for(ssize_t count;(count=read(fds[0],buffer,sizeof(buffer)))!=0;){
      if(count<0 && errno==EINTR) continue;
      check(count>0,"assertion read",0);
      diagnostics.append(buffer,count);
    }
    close(fds[0]);
    int status=0;
    pid_t waited;
    do {
      waited=waitpid(child,&status,0);
    }while(waited<0 && errno==EINTR);
    if(waited!=child || !WIFSIGNALED(status) || WTERMSIG(status)!=SIGABRT ||
       !diagnostics.contains("Assertion") || !diagnostics.contains(test.condition)){
      cerr << diagnostics;
      check(false,test.condition,0);
    }
  }
#endif
}
} // namespace

int main(){
  boundary_cases();
  lazy_cases();
  exhaustive_cases();
  random_cases();
  assertion_cases();
}
