#include <Library/data_structure/dual_segment_tree.hpp>
#include <cstdlib>
#include <iostream>
#include <random>
#include <optional>

// NDEBUG が有効でも検証を省略しない．
void check(bool ok){
  if(!ok){
    cerr << "DualSegmentTree test failed" << endl;
    std::abort();
  }
}

template<class Tree,class S>
void check_vectors(const Tree& seg,const vector<S>& expected){
  static_assert(same_as<decltype(seg.to_vector()),vector<S>>);
  static_assert(same_as<decltype(seg.debug_view()),vector<S>>);
  auto values=seg.to_vector();
  check(values==expected);
  check(seg.debug_view()==values);
  if(!values.empty()) values.pop_back();
  check(seg.to_vector()==expected);
}

namespace affine_test {
constexpr ll MOD = 998244353;
struct F { ll a,b; };
ll mapping(F f,ll x){ return (f.a*x+f.b)%MOD; }
F composition(F f,F g){ return {f.a*g.a%MOD,(f.a*g.b+f.b)%MOD}; }
F id(){ return {1,0}; }
using Seg = DualSegmentTree<ll,F,mapping,composition,id>;
struct Custom {
  using S=ll;
  using F=affine_test::F;
  static constexpr auto mapping=affine_test::mapping;
  static constexpr auto composition=affine_test::composition;
  static constexpr auto id=affine_test::id;
};
static_assert(same_as<dual_segtree<Custom>,Seg>);
static_assert(same_as<dual_segtree<ll,F,mapping,composition,id>,Seg>);

template<class S,class Tag,auto map,auto compose,auto identity>
S read_first(const dual_segtree<S,Tag,map,compose,identity>& t){ return t.get(0); }
constexpr ull random_seed=20261128;

void verify(const Seg& seg,const vector<ll>& a,ll operation=-1){
  check(seg.size()==ssize(a));
  check_vectors(seg,a);
  for(ll p=0;p<ssize(a);p++){
    const ll actual=seg.get(p);
    if(actual!=a[p]){
      cerr << "n=" << a.size() << ", operation=" << operation << ", p=" << p
           << ", expected=" << a[p] << ", actual=" << actual << '\n';
      if(operation>=0) cerr << "seed=" << random_seed << '\n';
      check(false);
    }
  }
}

void pending_order(){
  dual_segtree<Custom> seg(8,1);
  seg.apply(0,4,{2,3});
  seg.apply(0,8,{3,7});
  auto snapshot=seg.to_vector();
  snapshot[0]=0;
  // 子の古い作用の後に，親の新しい作用を適用する．
  verify(seg,{22,22,22,22,10,10,10,10});
  check(read_first(seg)==22);
  seg.apply(3,3,{0,99});

  seg.apply(2,6,{0,4});
  seg.apply(0,8,{2,1});
  seg.set(2,5);
  seg.apply(3,{3,2});
  verify(seg,{45,45,5,29,9,9,21,21});
}

void boundary(){
  Seg empty;
  check(empty.size()==0);
  empty.apply(0,0,{2,1});
  verify(empty,{});
  Seg empty2(0,3), empty3(vector<ll>{});
  verify(empty2,{}); verify(empty3,{});
  Seg single(1);
  verify(single,{0});
  single.apply(0,1,{0,7});
  single.apply(0,{2,1});
  verify(single,{15});
  single.set(0,4);
  verify(single,{4});
  for(ll n : {2,3,4,5,7,8,9,15,16,17}){
    Seg seg(n,3);
    vector<ll> a(n,3);
    auto update = [&](ll l,ll r,F f){
      seg.apply(l,r,f);
      for(ll p=l;p<r;p++) a[p]=mapping(f,a[p]);
      verify(seg,a);
    };
    update(0,1,{2,3});
    update(0,n,{3,7});
    update(1,n,{0,11});
    update(0,n,{2,5});
    update(0,n-1,{3,1});
    update(n,n,{0,99});
    update(0,0,{0,99});
    seg.set(n-1,8); a[n-1]=8; verify(seg,a);
    seg.apply(0,{0,12}); a[0]=12; verify(seg,a);
    update(0,n,id());
  }
}

void exhaustive(){
  // 3 要素の全区間（空区間を含む）と 3 種類の作用を組み合わせる．
  const vector<F> fs={{0,4},{2,1},{1,3}};
  struct Op { ll l,r; F f; };
  vector<Op> ops;
  for(ll l=0;l<=3;l++) for(ll r=l;r<=3;r++)
    for(F f:fs) ops.push_back({l,r,f});
  ll count=0;
  for(auto x:ops) for(auto y:ops) for(auto z:ops){
    vector<ll> a={1,2,3};
    Seg seg(a);
    for(auto op:{x,y,z}){
      seg.apply(op.l,op.r,op.f);
      for(ll p=op.l;p<op.r;p++) a[p]=mapping(op.f,a[p]);
      verify(seg,a);
    }
    count++;
  }
  cout << "Exhaustive: " << count << " sequences passed\n";
}

void random(){
  ll count=0;
  for(ll n:{1,2,3,4,5,7,8,9,15,16,17,31,32,33,63,64,65,127,128,129}){
    mt19937_64 rng(random_seed);
    vector<ll> a(n);
    for(auto& x:a) x=rng()%MOD;
    Seg seg(a);
    for(ll q=0;q<10000;q++){
      ll p=rng()%n, l=rng()%(n+1), r=rng()%(n+1);
      if(l>r) swap(l,r);
      F f={ll(rng()%MOD),ll(rng()%MOD)};
      if(q%5==0) f.a=0;
      if(q%7==0) f=id();
      switch(rng()%5){
        case 0:
          seg.apply(l,r,f);
          for(ll i=l;i<r;i++) a[i]=mapping(f,a[i]);
          break;
        case 1: seg.apply(p,f); a[p]=mapping(f,a[p]); break;
        case 2: a[p]=rng()%MOD; seg.set(p,a[p]); break;
        case 3: break;
        case 4:
          seg.apply(0,n,f);
          for(auto& x:a) x=mapping(f,x);
          break;
      }
      verify(seg,a,q);
      count++;
    }
  }
  cout << "Affine random: " << count << " operations passed (seed " << random_seed << ")\n";
}
}

namespace assignment_test {
using F=optional<ll>;
ll mapping(F f,ll x){ return f.value_or(x); }
F composition(F f,F g){ return f.has_value()?f:g; }
F id(){ return nullopt; }
void run(){
  dual_segtree<ll,F,mapping,composition,id> seg(5,0);
  seg.apply(0,5,7);
  seg.apply(1,4,LLONG_MAX);
  seg.apply(2,5,LLONG_MIN);
  seg.apply(0,5,nullopt);
  seg.set(3,42);
  vector<ll> a={7,LLONG_MAX,LLONG_MIN,42,LLONG_MIN};
  check_vectors(seg,a);
  for(ll p=0;p<5;p++) check(seg.get(p)==a[p]);
}
}

namespace bool_test {
bool mapping(bool f,bool x){ return f!=x; }
bool composition(bool f,bool g){ return f!=g; }
bool id(){ return false; }
void run(){
  DualSegmentTree<bool,bool,mapping,composition,id> seg(5,false);
  seg.apply(0,5,true);
  seg.apply(1,4,true);
  seg.set(2,true);
  seg.apply(4,true);
  vector<bool> a={true,false,true,false,false};
  check_vectors(seg,a);
  for(ll p=0;p<5;p++) check(seg.get(p)==a[p]);
}
}

namespace move_test {
struct Value {
  ll v;
  static inline int copies=0,moves=0;
  explicit Value(ll x=0):v(x){}
  Value(const Value&)=default;
  Value(Value&&)=default;
  Value& operator=(const Value& x){ ++copies; v=x.v; return *this; }
  Value& operator=(Value&& x) noexcept { ++moves; v=x.v; return *this; }
};

void run(){
  auto mapping=[](int,Value x){ return x; };
  auto composition=[](int,int){ return 0; };
  auto id=[](){ return 0; };
  DualSegmentTree<Value,int,mapping,composition,id> seg(1);
  Value x{7};
  Value::copies=Value::moves=0;
  seg.set(0,x);
  check(Value::copies==0 && Value::moves==1 && seg.get(0).v==7);
  seg.set(0,Value{9});
  check(Value::copies==0 && Value::moves==2 && seg.get(0).v==9);
}
}

int main(){
  move_test::run();
  affine_test::boundary();
  affine_test::pending_order();
  assignment_test::run();
  bool_test::run();
  cout << "Boundary, alias, assignment and bool tests passed\n";
  affine_test::exhaustive();
  affine_test::random();
  cout << "All tests passed.\n";
}
