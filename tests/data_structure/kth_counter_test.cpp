#include <Library/data_structure/kth_counter.hpp>

#ifndef NDEBUG
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {
constexpr ull seed=0x4b5448432026ULL;
const char* phase="initial";
ll step=0;

void check(bool ok,const char* message){
  if(ok) return;
  cerr << "[FAIL] " << phase << " step=" << step << " seed=" << seed << " " << message << '\n';
  exit(1);
}
#define CHECK(...) check((__VA_ARGS__),#__VA_ARGS__)

static_assert(is_same_v<kth_counter<>,KthCounter<>>);
static_assert(is_same_v<kth_ctr<string>,KthCounter<string>>);
using LvalueUpdate=void (KthCounter<>::*)(const ll&,ll);
using RvalueUpdate=void (KthCounter<>::*)(ll&&,ll);
static_assert(requires {
  static_cast<LvalueUpdate>(&KthCounter<>::add);
  static_cast<RvalueUpdate>(&KthCounter<>::add);
  static_cast<LvalueUpdate>(&KthCounter<>::set);
  static_cast<RvalueUpdate>(&KthCounter<>::set);
});
static_assert(is_same_v<decltype(&KthCounter<>::count),ll (KthCounter<>::*)(const ll&) const>);
static_assert(is_same_v<decltype(&KthCounter<>::operator[]),ll (KthCounter<>::*)(ll) const>);
static_assert(is_same_v<decltype(&KthCounter<>::size),ll (KthCounter<>::*)() const>);
static_assert(is_same_v<decltype(&KthCounter<>::kinds),ll (KthCounter<>::*)() const>);
static_assert(is_same_v<decltype(&KthCounter<>::empty),bool (KthCounter<>::*)() const>);

void basic(){
  phase="basic";
  KthCounter ct;
  kth_counter ct2;
  kth_ctr ct3;
  kth_ctr<string> ct4;
  kth_ctr<pair<ll,ll>> ct5;
  kth_ctr<ll,greater<ll>> ct6;
  static_assert(is_same_v<decltype(ct),KthCounter<ll>>);
  static_assert(is_same_v<decltype(ct2),decltype(ct)>);
  static_assert(is_same_v<decltype(ct3),decltype(ct)>);
  CHECK(ct.empty() && ct.size()==0 && ct.kinds()==0 && ct.count(1)==0);
  CHECK(ct2.empty() && ct3.empty() && ct4.empty() && ct5.empty() && ct6.empty());
  ct.add(3,0);
  ct.set(4,0);
  CHECK(ct.empty() && ct.kinds()==0);
  ct.add(-3,2);
  ct.add(4,3);
  ct.add(-3,1);
  CHECK(ct.size()==6 && ct.kinds()==2 && ct.count(-3)==3);
  CHECK(ct[0]==-3 && ct[2]==-3 && ct[3]==4 && ct[5]==4);
  ct.add(-3,0);
  ct.set(-3,3);
  CHECK(ct.count(-3)==3 && ct.size()==6);
  ct.add(-3,-2);
  ct.set(4,5);
  CHECK(ct.size()==6 && ct.kinds()==2 && ct.count(-3)==1 && ct.count(4)==5);
  ct.add(-3,-1);
  CHECK(ct.count(-3)==0 && ct.kinds()==1 && ct[0]==4);
  ct.set(4,0);
  CHECK(ct.empty() && ct.size()==0 && ct.kinds()==0);
  ct.set(-3,2);
  CHECK(ct.size()==2 && ct.kinds()==1 && ct[1]==-3);

  // 個数と値の両方の境界を確認する．
  KthCounter huge;
  huge.set(LLONG_MIN,LLONG_MAX-3);
  huge.add(LLONG_MAX,3);
  CHECK(huge.size()==LLONG_MAX && huge.kinds()==2);
  CHECK(huge[0]==LLONG_MIN && huge[LLONG_MAX-4]==LLONG_MIN);
  CHECK(huge[LLONG_MAX-3]==LLONG_MAX && huge[LLONG_MAX-1]==LLONG_MAX);
  huge.set(LLONG_MIN,0);
  huge.add(LLONG_MAX,-3);
  CHECK(huge.empty() && huge.kinds()==0);
  huge.add(LLONG_MAX,LLONG_MAX);
  huge.add(LLONG_MAX,-LLONG_MAX);
  huge.set(0,LLONG_MAX);
  huge.set(0,LLONG_MAX);
  CHECK(huge[LLONG_MAX/2]==0 && huge.size()==LLONG_MAX);
  huge.set(0,1);
  huge.set(LLONG_MIN,LLONG_MAX-1);
  CHECK(huge.size()==LLONG_MAX && huge[LLONG_MAX-1]==0);
  huge.add(LLONG_MIN,-(LLONG_MAX-1));
  CHECK(huge[0]==0 && huge.size()==1 && huge.kinds()==1);
}

template<class Compare>
void verify(const KthCounter<ll,Compare>& ct,const multiset<ll,Compare>& ref,bool full){
  CHECK(ct.size()==ssize(ref));
  CHECK(ct.empty()==ref.empty());
  ll distinct=0;
  for(auto it=ref.begin();it!=ref.end();){
    auto end=ref.upper_bound(*it);
    CHECK(ct.count(*it)==distance(it,end));
    ++distinct;
    it=end;
  }
  CHECK(ct.kinds()==distinct);
  if(!ref.empty()){
    CHECK(ct[0]==*ref.begin() && ct[ct.size()-1]==*ref.rbegin());
    CHECK(ct[ct.size()/2]==*next(ref.begin(),ct.size()/2));
  }
  if(full){
    ll k=0;
    for(ll p:ref) CHECK(ct[k++]==p);
  }
}

void exhaustive(){
  phase="exhaustive";
  // 3値の個数が0～2である全状態に対して，全ての1回の遷移を試す．
  for(int mask=0;mask<27;++mask){
    KthCounter base;
    multiset<ll> initial;
    int code=mask;
    array<ll,3> counts{};
    for(int i=0;i<3;++i){
      counts[i]=code%3;
      code/=3;
      base.add(i-1,counts[i]);
      for(ll j=0;j<counts[i];++j) initial.insert(i-1);
    }
    for(int i=0;i<3;++i){
      ll p=i-1;
      for(ll target=0;target<=2;++target){
        for(bool set:{false,true}){
          ++step;
          auto ct=base;
          auto ref=initial;
          if(set) ct.set(p,target);
          else ct.add(p,target-counts[i]);
          ref.erase(p);
          for(ll j=0;j<target;++j) ref.insert(p);
          CHECK(ct.count(p)==target);
          verify(ct,ref,true);
          ct.set(p,0);
          ct.add(p,target);
          verify(ct,ref,true);
        }
      }
    }
  }
}

template<class Compare>
void random_test(Compare comp){
  phase="random";
  mt19937_64 rng(seed);
  KthCounter<ll,Compare> ct(comp);
  multiset<ll,Compare> ref(comp);
  for(step=0;step<12000;++step){
    ll p=ll(rng()%61)-30;
    ll old=ref.count(p);
    ll target=ll(rng()%16);
    if(rng()%2){
      ct.set(p,target);
    }else{
      ct.add(p,target-old);
    }
    ref.erase(p);
    for(ll j=0;j<target;++j) ref.insert(p);
    CHECK(ct.count(p)==target && ct.count(100)==0);
    verify(ct,ref,step%47==0);
  }
  verify(ct,ref,true);
}

struct Direction {
  bool desc;
  Direction()=delete;
  explicit Direction(bool d):desc(d){}
  bool operator()(ll a,ll b) const { return desc?a>b:a<b; }
};

struct GroupCompare {
  bool operator()(const pair<ll,ll>& a,const pair<ll,ll>& b) const {
    return a.first<b.first;
  }
};

struct Key {
  static inline int alive=0;
  const ll value;
  Key()=delete;
  explicit Key(ll v):value(v){ ++alive; }
  Key(const Key& other):value(other.value){ ++alive; }
  Key(Key&&)=delete;
  ~Key(){ --alive; }
  Key& operator=(const Key&)=delete;
};
struct KeyCompare {
  bool operator()(const Key& a,const Key& b) const { return a.value<b.value; }
};

// 転送元ごとに計測し，既存要素の再配置を引数の転送に数えない．
struct Probe {
  int value;
  mutable int copies=0;
  int moves=0;
  explicit Probe(int x):value(x){}
  Probe(const Probe& x):value(x.value){ ++x.copies; }
  Probe(Probe&& x) noexcept:value(x.value){ ++x.moves; }
  bool operator<(const Probe& x) const { return value/10<x.value/10; }
};

void update_arguments(){
  phase="update arguments";
  KthCounter<Probe> ct;
  Probe a(20),b(10),same(29),absent(30);
  ct.add(std::move(a),2);
  ct.set(std::move(b),3);
  CHECK(a.copies==0 && a.moves==1 && b.copies==0 && b.moves==1);
  ct.add(std::move(absent),0);
  ct.set(std::move(absent),0);
  CHECK(absent.copies==0 && absent.moves==0);
  ct.add(std::move(same),1);
  ct.set(std::move(same),3);
  CHECK(ct.size()==6 && ct[3].value==20);
  ct.set(std::move(same),4);
  ct.add(std::move(same),-4);
  CHECK(same.copies==0 && same.moves==0 && ct.kinds()==1);
  ct.set(std::move(absent),5);
  CHECK(absent.copies==0 && absent.moves==1 && ct[7].value==30);
  Probe remove(11),reuse(40);
  ct.set(std::move(remove),0);
  ct.add(std::move(reuse),1);
  CHECK(remove.copies==0 && remove.moves==0 && reuse.copies==0 && reuse.moves==1);
  Probe l(50),r(60);
  ct.add(l,1);
  ct.set(r,1);
  CHECK(l.copies==1 && l.moves==0 && r.copies==1 && r.moves==0);
  CHECK(ct.size()==8 && ct.kinds()==4 && ct[5].value==40 && ct[7].value==60);
}

void generic_types(){
  phase="generic types";
  kth_ctr<string> strings;
  strings.add("z",3);
  strings.set("a",2);
  strings.add("z",-1);
  CHECK(strings[0]=="a" && strings[3]=="z" && strings.count("z")==2);

  kth_ctr<pair<ll,ll>> pairs;
  pairs.add({1,0},1);
  pairs.add({-1,3},2);
  pairs.set({-1,2},5);
  CHECK(pairs[0]==pair<ll,ll>{-1,2} && pairs[5]==pair<ll,ll>{-1,3});
  kth_ctr<tuple<int,string,ll>> tuples;
  tuples.add({0,"b",10},1);
  tuples.add({0,"a",20},2);
  CHECK(tuples[0]==tuple<int,string,ll>{0,"a",20});
  CHECK(tuples[2]==tuple<int,string,ll>{0,"b",10});

  KthCounter<pair<ll,ll>,GroupCompare> groups;
  groups.add({1,100},3);
  groups.add({1,200},2);
  groups.set({1,300},4);
  CHECK(groups.kinds()==1 && groups.count({1,-1})==4);
  CHECK(groups[3]==pair<ll,ll>{1,100});
  groups.add({1,400},-4);
  groups.set({1,500},2);
  CHECK(groups[0]==pair<ll,ll>{1,500} && groups.kinds()==1);

  CHECK(Key::alive==0);
  {
    KthCounter<Key,KeyCompare> keys;
    for(int i=0;i<100;++i) keys.add(Key(i),2);
    CHECK(Key::alive==100 && keys[5].value==2);
    for(int i=0;i<50;++i) keys.set(Key(i),0);
    CHECK(Key::alive==50);
    for(int i=100;i<150;++i) keys.add(Key(i),1);
    CHECK(Key::alive==100 && keys[0].value==50);
    auto copy=keys;
    CHECK(Key::alive==200 && copy.count(Key(101))==1);
    keys=copy;
    CHECK(Key::alive==200 && keys.size()==150);
    auto moved=std::move(copy);
    CHECK(copy.empty() && moved.kinds()==100 && Key::alive==200);
    copy.add(Key(-1),1);
    keys=std::move(moved);
    CHECK(moved.empty() && keys.count(Key(50))==2);
    CHECK(Key::alive==101);
  }
  CHECK(Key::alive==0);
}

void copy_move(){
  phase="copy move";
  KthCounter<ll,Direction> src(Direction(true));
  for(ll p=0;p<100;++p) src.add(p,2);
  for(ll p=0;p<50;++p) src.set(p,0);
  auto copy=src;
  CHECK(copy.size()==100 && copy.kinds()==50 && copy[0]==99);
  copy.add(-1,3);
  CHECK(copy[102]==-1 && src.count(-1)==0);
  KthCounter<ll,Direction> dest(Direction(false));
  dest.add(1000,5);
  dest=src;
  CHECK(dest[0]==99 && dest[99]==50 && dest.count(1000)==0);
  auto moved=std::move(src);
  CHECK(src.empty() && src.kinds()==0 && src.count(99)==0);
  src.add(1,2);
  src.add(2,1);
  CHECK(src[0]==2 && src[1]==1 && moved[0]==99);
  dest=std::move(moved);
  CHECK(moved.empty() && dest[99]==50 && dest.kinds()==50);
  moved.set(7,1);
  moved.set(8,1);
  CHECK(moved[0]==8);
  auto* self=&dest;
  dest=*self;
  dest=std::move(*self);
  CHECK(dest.size()==100 && dest[0]==99 && dest[99]==50);
  KthCounter<ll,Direction> empty(Direction(false));
  dest=empty;
  CHECK(dest.empty() && dest.kinds()==0);
  dest.add(2,1);
  dest.add(1,1);
  CHECK(dest[0]==1);
  auto empty_copy=empty;
  auto empty_move=std::move(empty);
  CHECK(empty_copy.empty() && empty_move.empty() && empty.empty());
}

void large_test(){
  phase="large reuse";
  constexpr ll n=200000;
  KthCounter ct;
  for(step=0;step<2;++step){
    ll offset=(step?LLONG_MIN:0);
    for(ll i=0;i<n;++i) ct.add(offset+i,2);
    CHECK(ct.size()==2*n && ct.kinds()==n);
    for(ll i=0;i<n;++i){
      CHECK(ct[i*2]==offset+i && ct[i*2+1]==offset+i);
      CHECK(ct.count(offset+i)==2);
    }
    for(ll i=0;i<n;++i){
      if(i%2) ct.set(offset+i,0);
      else ct.add(offset+i,-2);
    }
    CHECK(ct.empty() && ct.size()==0 && ct.kinds()==0);
  }
}

void assertion_cases(){
#ifndef NDEBUG
  phase="assertions";
  const struct {
    const char* message;
    void (*run)();
  } cases[]{
    {"KthCounter::add: negative count",[]{ KthCounter ct; ct.add(0,-1); }},
    {"KthCounter::add: negative count",[]{ KthCounter ct; ct.add(0,LLONG_MIN); }},
    {"KthCounter::add: negative count",[]{ KthCounter ct; ct.add(0,LLONG_MAX); ct.add(0,LLONG_MIN); }},
    {"KthCounter::add: negative count",[]{ KthCounter ct; ct.add(0,1); ct.add(0,-2); }},
    {"KthCounter::set: negative count",[]{ KthCounter ct; ct.set(0,-1); }},
    {"KthCounter::set: negative count",[]{ KthCounter ct; ct.set(0,LLONG_MIN); }},
    {"KthCounter::add: total count overflow",[]{ KthCounter ct; ct.add(0,LLONG_MAX); ct.add(0,1); }},
    {"KthCounter::add: total count overflow",[]{ KthCounter ct; ct.add(0,LLONG_MAX); ct.add(1,1); }},
    {"KthCounter::set: total count overflow",[]{ KthCounter ct; ct.add(0,LLONG_MAX); ct.set(1,1); }},
    {"KthCounter::set: total count overflow",[]{ KthCounter ct; ct.add(0,LLONG_MAX-1); ct.add(1,1); ct.set(1,LLONG_MAX); }},
    {"KthCounter::operator[]: index out of range",[]{ KthCounter ct; (void)ct[0]; }},
    {"KthCounter::operator[]: index out of range",[]{ KthCounter ct; ct.add(0,1); (void)ct[-1]; }},
    {"KthCounter::operator[]: index out of range",[]{ KthCounter ct; ct.add(0,LLONG_MAX); (void)ct[LLONG_MAX]; }},
  };
  for(const auto& test:cases){
    int fds[2];
    CHECK(pipe(fds)==0);
    const pid_t child=fork();
    CHECK(child>=0);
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
    for(ssize_t length;(length=read(fds[0],buffer,sizeof(buffer)))!=0;){
      if(length<0 && errno==EINTR) continue;
      CHECK(length>0);
      diagnostics.append(buffer,length);
    }
    close(fds[0]);
    int status=0;
    pid_t waited;
    do {
      waited=waitpid(child,&status,0);
    }while(waited<0 && errno==EINTR);
    if(waited!=child || !WIFSIGNALED(status) || WTERMSIG(status)!=SIGABRT ||
       !diagnostics.contains("Assertion") || !diagnostics.contains(test.message)){
      cerr << diagnostics;
      check(false,test.message);
    }
  }
  cout << "13 assertion cases passed\n";
#endif
}

} // namespace

int main(){
  basic();
  exhaustive();
  random_test(less<ll>{});
  random_test(greater<ll>{});
  random_test(Direction(true));
  update_arguments();
  generic_types();
  copy_move();
  large_test();
  assertion_cases();
  cout << "[PASS] KthCounter\n";
}
