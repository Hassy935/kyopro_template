#include <Library/math/acted_monoid.hpp>
#include <Library/data_structure/lazy_segment_tree.hpp>
#include <Library/math/modint.hpp>

namespace {
constexpr ull seed=0xAC7ED2026ULL;

template<class A,class Default,class Explicit,class S=ll>
constexpr bool preset=same_as<A,Default> && same_as<A,Explicit> && same_as<typename A::S,S>;
using Node=acted_monoid_add_sum::S;
static_assert(preset<acted_monoid_add_sum,ActedMonoidAddSum<>,ActedMonoidAddSum<ll>,Node>);
static_assert(preset<acted_monoid_update_sum,ActedMonoidUpdateSum<>,ActedMonoidUpdateSum<ll>,Node>);
static_assert(preset<acted_monoid_affine_sum,ActedMonoidAffineSum<>,ActedMonoidAffineSum<ll>,Node>);
static_assert(preset<acted_monoid_add_min,ActedMonoidAddMin<>,ActedMonoidAddMin<ll>>);
static_assert(preset<acted_monoid_add_max,ActedMonoidAddMax<>,ActedMonoidAddMax<ll>>);
static_assert(preset<acted_monoid_update_min,ActedMonoidUpdateMin<>,ActedMonoidUpdateMin<ll>>);
static_assert(preset<acted_monoid_update_max,ActedMonoidUpdateMax<>,ActedMonoidUpdateMax<ll>>);
static_assert(preset<acted_monoid_chmin_min,ActedMonoidChminMin<>,ActedMonoidChminMin<ll>>);
static_assert(preset<acted_monoid_chmin_max,ActedMonoidChminMax<>,ActedMonoidChminMax<ll>>);
static_assert(preset<acted_monoid_chmax_min,ActedMonoidChmaxMin<>,ActedMonoidChmaxMin<ll>>);
static_assert(preset<acted_monoid_chmax_max,ActedMonoidChmaxMax<>,ActedMonoidChmaxMax<ll>>);
static_assert(acted_monoid_add_sum::mapping(3,{2,5})==Node{17,5});
static_assert(acted_monoid_update_sum::mapping(0,{3,2})==Node{0,2});
static_assert(acted_monoid_affine_sum::mapping({2,3},{7,4})==Node{26,4});
static_assert(acted_monoid_add_min::mapping(1,LLONG_MAX)==LLONG_MAX);
static_assert(acted_monoid_add_max::mapping(-1,LLONG_MIN)==LLONG_MIN);
static_assert(acted_monoid_update_min::mapping(LLONG_MIN,0)==LLONG_MIN);
static_assert(acted_monoid_update_max::mapping(LLONG_MAX,0)==LLONG_MAX);
static_assert(ActedMonoidChminMin<double>::mapping(2,numeric_limits<double>::infinity())
              ==numeric_limits<double>::infinity());
static_assert(ActedMonoidChmaxMax<double>::mapping(2,-numeric_limits<double>::infinity())
              ==-numeric_limits<double>::infinity());

template<class M,class T,class Fold,class Apply>
void verify(const char* name,vector<typename M::F> actions,T unit,Fold fold,Apply apply){
  using S=typename M::S;
  auto node=[](T value,ll len)->S{
    if constexpr(same_as<S,T>) return value;
    else return {value,len};
  };
  ll n=0,q=-1;
  auto check=[&](bool ok,const char* label){
    if(ok) return;
    cerr<<name<<" "<<label<<" seed="<<seed<<" n="<<n<<" q="<<q<<'\n';
    exit(1);
  };
  const S e=M::e();
  check(e==node(unit,0) && M::init()==node(T(0),1),"e/init");
  actions.push_back(M::id());
  const vector<S> values{e,node(T(-3),1),node(T(0),1),node(T(7),2)};
  for(auto x:values){
    check(M::op(e,x)==x && M::op(x,e)==x && M::mapping(M::id(),x)==x,"identity");
    for(auto y:values) for(auto z:values)
      check(M::op(M::op(x,y),z)==M::op(x,M::op(y,z)),"associativity");
    for(auto f:actions){
      check(M::mapping(f,e)==e,"empty");
      for(auto g:actions)
        check(M::mapping(M::composition(f,g),x)==M::mapping(f,M::mapping(g,x)),"composition");
      for(auto y:values)
        check(M::mapping(f,M::op(x,y))==M::op(M::mapping(f,x),M::mapping(f,y)),"distribution");
    }
  }

  mt19937_64 rng(seed);
  for(int size:{0,1,3,8,17,65}){
    n=size;
    vector<T> a(n);
    for(auto& v:a) v=T(ll(rng()%41)-20);
    lazy_segtree<M> seg(a),zeros(n);
    check(zeros.all_prod()==node(n?T(0):unit,n),"zero leaves and padding");
    auto brute=[&](ll l,ll r){
      T x=unit;
      for(ll p=l;p<r;++p) x=fold(x,a[p]);
      return node(x,r-l);
    };
    check(seg.all_prod()==brute(0,n),"input");
    for(q=0;q<600;++q){
      ll l=rng()%(n+1),r=rng()%(n+1);
      if(l>r) swap(l,r);
      if(q%7==0){ l=0; r=n; }
      if(q%11==0) r=l;
      auto f=actions[rng()%actions.size()];
      if(!n || q%5<3){
        seg.apply(l,r,f);
        for(ll p=l;p<r;++p) a[p]=apply(f,a[p]);
      }else{
        ll p=rng()%n;
        if(q%5==3){
          seg.apply(p,f);
          a[p]=apply(f,a[p]);
        }else{
          a[p]=T(ll(rng()%41)-20);
          if(q%2) seg.set(p,a[p]);
          else seg.set(p,node(a[p],1));
        }
        check(seg[p]==node(a[p],1),"point");
      }
      check(seg.all_prod()==brute(0,n) && seg.prod(l,r)==brute(l,r) && seg.prod(l,l)==e,"range");
      if(q%29==0){
        vector<S> expected;
        for(auto x:a) expected.push_back(node(x,1));
        check(as_const(seg).to_vector()==expected && seg.debug_view()==expected,"snapshot");
      }
    }
  }
}

template<class T>
void sums(){
  auto add=[](T x,T y){ return x+y; };
  verify<ActedMonoidAddSum<T>>("add sum",{-2,0,3},T(0),add,add);
  verify<ActedMonoidUpdateSum<T>>("update sum",{nullopt,-3,0,4},T(0),add,
      [](optional<T> f,T x){ return f.value_or(x); });
  verify<ActedMonoidAffineSum<T>>("affine sum",{{0,2},{1,-3},{-1,4}},T(0),add,
      [](pair<T,T> f,T x){ return f.first*x+f.second; });
}

void extremes(){
  auto lo=[](ll x,ll y){ return min(x,y); };
  auto hi=[](ll x,ll y){ return max(x,y); };
  auto add=[](ll f,ll x){ return x+f; };
  auto assign=[](optional<ll> f,ll x){ return f.value_or(x); };
  verify<acted_monoid_add_min>("add min",{-3,0,4},LLONG_MAX,lo,add);
  verify<acted_monoid_add_max>("add max",{-3,0,4},LLONG_MIN,hi,add);
  verify<acted_monoid_update_min>("update min",{nullopt,-3,0,4},LLONG_MAX,lo,assign);
  verify<acted_monoid_update_max>("update max",{nullopt,-3,0,4},LLONG_MIN,hi,assign);
  verify<acted_monoid_chmin_min>("chmin min",{-5,0,7},LLONG_MAX,lo,lo);
  verify<acted_monoid_chmin_max>("chmin max",{-5,0,7},LLONG_MIN,hi,lo);
  verify<acted_monoid_chmax_min>("chmax min",{-5,0,7},LLONG_MAX,lo,hi);
  verify<acted_monoid_chmax_max>("chmax max",{-5,0,7},LLONG_MIN,hi,hi);
}
} // namespace

int main(){
  sums<ll>();
  sums<modint998244353>();
  extremes();
  lazy_segtree<acted_monoid_affine_sum> t(vl{1,2,3,4});
  t.apply(0,4,{2,3});
  t.apply(0,4,{3,7});
  if(t.get(0)!=Node{22,1} || t.all_prod()!=Node{124,4}) return 1;
}
