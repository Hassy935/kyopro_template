#include <Library/math/monoid.hpp>
#include <Library/math/modint.hpp>

namespace {
using Entry=pair<ll,ll>;

template<class Alias,class Default,class Explicit,class S=ll>
constexpr bool preset=is_same_v<Alias,Default> && is_same_v<Alias,Explicit> &&
    is_same_v<typename Alias::S,S> && is_same_v<decltype(Alias::e()),S> &&
    is_same_v<decltype(Alias::op(declval<S>(),declval<S>())),S>;

static_assert(preset<monoid_sum,MonoidSum<>,MonoidSum<ll>>);
static_assert(preset<monoid_prod,MonoidProd<>,MonoidProd<ll>>);
static_assert(preset<monoid_min,MonoidMin<>,MonoidMin<ll>>);
static_assert(preset<monoid_max,MonoidMax<>,MonoidMax<ll>>);
static_assert(preset<monoid_gcd,MonoidGcd<>,MonoidGcd<ll>>);
static_assert(preset<monoid_lcm,MonoidLcm<>,MonoidLcm<ll>>);
static_assert(preset<monoid_and,MonoidAnd<>,MonoidAnd<ll>>);
static_assert(preset<monoid_or,MonoidOr<>,MonoidOr<ll>>);
static_assert(preset<monoid_xor,MonoidXor<>,MonoidXor<ll>>);
static_assert(preset<monoid_argmin,MonoidArgmin<>,MonoidArgmin<ll>,Entry>);
static_assert(preset<monoid_argmax,MonoidArgmax<>,MonoidArgmax<ll>,Entry>);

template<template<class> class M,class T>
concept Accepts=requires { typename M<T>; };

static_assert(!Accepts<MonoidAnd,bool> && !Accepts<MonoidOr,bool> && !Accepts<MonoidXor,bool>);
static_assert(!Accepts<MonoidAnd,double> && !Accepts<MonoidOr,double> && !Accepts<MonoidXor,double>);
static_assert(!Accepts<MonoidGcd,bool> && !Accepts<MonoidLcm,double>);

static_assert(monoid_sum::op(-9,4)==-5 && monoid_prod::op(-9,4)==-36);
static_assert(monoid_min::op(-9,4)==-9 && monoid_max::op(-9,4)==4);
static_assert(monoid_gcd::op(12,18)==6 && monoid_lcm::op(12,18)==36);
static_assert(monoid_gcd::op(0,0)==0 && monoid_lcm::op(0,0)==0);
static_assert(monoid_lcm::op(LLONG_MAX,LLONG_MAX)==LLONG_MAX);
static_assert(MonoidLcm<unsigned>::op(UINT_MAX,3)==UINT_MAX);
static_assert(monoid_and::op(12,10)==8 && monoid_or::op(12,10)==14 && monoid_xor::op(12,10)==6);
static_assert(MonoidAnd<uint8_t>::e()==255 && MonoidAnd<unsigned>::e()==UINT_MAX);
static_assert(MonoidMax<unsigned>::e()==0 && MonoidMin<unsigned>::e()==UINT_MAX);
static_assert(monoid_argmin::op({3,7},{2,8})==Entry{2,8});
static_assert(monoid_argmax::op({3,7},{2,8})==Entry{3,7});

struct Key {
  int value;
  constexpr bool operator<(const Key& other) const { return value<other.value; }
};
static_assert(MonoidArgmin<Key>::op({{2},7},{{2},1}).second==1);
static_assert(MonoidArgmax<Key>::op({{2},1},{{2},7}).second==1);
static_assert(MonoidArgmin<Key>::op({{2},1},{{1},7}).second==7);
static_assert(MonoidArgmax<Key>::op({{1},1},{{2},7}).second==7);

using Mint=modint998244353;
static_assert(MonoidSum<Mint>::op(-1,3).val()==2);
static_assert(MonoidProd<Mint>::op(-1,3).val()==998244350);

void check(bool ok,const char* name,const char* law){
  if(ok) return;
  cerr<<name<<" failed "<<law<<'\n';
  exit(1);
}

template<class M>
void laws(const char* name,typename M::S identity,initializer_list<typename M::S> values){
  const auto e=M::e();
  check(e==identity && M::op(e,e)==e,name,"identity");
  for(const auto& x:values){
    check(M::op(x,e)==x && M::op(e,x)==x,name,"two-sided identity");
    for(const auto& y:values) for(const auto& z:values)
      check(M::op(M::op(x,y),z)==M::op(x,M::op(y,z)),name,"associativity");
  }
}

void integer_cases(){
  const initializer_list<ll> small{-5,-1,0,1,2,7};
  const initializer_list<ll> wide{LLONG_MIN,-5,-1,0,1,7,LLONG_MAX};
  laws<monoid_sum>("sum",0,small);
  laws<monoid_prod>("prod",1,small);
  laws<monoid_min>("min",LLONG_MAX,wide);
  laws<monoid_max>("max",LLONG_MIN,wide);
  laws<monoid_gcd>("gcd",0,{0,1,2,6,15,LLONG_MAX});
  laws<monoid_lcm>("lcm",1,{0,1,2,6,15,25});
  laws<monoid_and>("and",-1,wide);
  laws<monoid_or>("or",0,wide);
  laws<monoid_xor>("xor",0,wide);
  laws<MonoidAnd<uint8_t>>("byte and",255,{0,1,42,128,255});
  laws<MonoidGcd<unsigned>>("unsigned gcd",0,{0,1,6,UINT_MAX});
  laws<MonoidLcm<unsigned>>("unsigned lcm",1,{0,1,3,UINT_MAX});
  for(ll a=0;a<=32;++a) for(ll b=0;b<=32;++b){
    check(monoid_gcd::op(a,b)==std::gcd(a,b),"gcd","value");
    check(monoid_lcm::op(a,b)==std::lcm(a,b),"lcm","value");
  }
}

void arg_cases(){
  const initializer_list<Entry> entries{{0,-1},{LLONG_MIN,0},{LLONG_MAX,2},{-3,9},
                                        {-3,4},{LLONG_MIN,7},{LLONG_MAX,LLONG_MAX}};
  laws<monoid_argmin>("argmin",{0,-1},entries);
  laws<monoid_argmax>("argmax",{0,-1},entries);
  for(ll value:{LLONG_MIN,0LL,LLONG_MAX}){
    for(auto [i,j]:{Entry{5,0},Entry{0,5}}){
      check(monoid_argmin::op({value,i},{value,j})==Entry{value,0},"argmin","tie");
      check(monoid_argmax::op({value,i},{value,j})==Entry{value,0},"argmax","tie");
    }
  }
}
} // namespace

int main(){
  integer_cases();
  arg_cases();
  constexpr double inf=numeric_limits<double>::infinity();
  static_assert(MonoidMin<double>::e()==inf && MonoidMax<double>::e()==-inf);
  laws<MonoidMin<double>>("double min",inf,{-inf,-4.5,0,2.5,inf});
  laws<MonoidMax<double>>("double max",-inf,{-inf,-4.5,0,2.5,inf});
  laws<MonoidSum<Mint>>("modular sum",0,{-1,0,1,2,998244351});
  laws<MonoidProd<Mint>>("modular prod",1,{-1,0,1,2,998244351});
  modint::set_mod(13);
  laws<MonoidSum<modint>>("dynamic sum",0,{0,1,5,12});
  laws<MonoidProd<modint>>("dynamic prod",1,{0,1,5,12});
}
