#pragma once

#include <Library/core/common_setting.hpp>

namespace monoid_detail {

template<class T>
concept Integer = std::integral<T> && !std::same_as<std::remove_cv_t<T>,bool>;

// 関数の個数だけで分岐し，従来の記法では S，op，e を推論可能に保つ．
template<size_t>
struct Bind;

template<>
struct Bind<2> {
  template<template<class,auto,auto> class Structure,class S,auto op,auto e>
  using type=Structure<S,op,e>;
};

template<>
struct Bind<0> {
  template<template<class,auto,auto> class Structure,class M>
  using type=Structure<typename M::S,M::op,M::e>;
};

} // namespace monoid_detail

template<class T=ll>
struct MonoidSum {
  using S=T;
  static constexpr S op(const S& a,const S& b){ return a+b; }
  static constexpr S e(){ return S{0}; }
};

template<class T=ll>
struct MonoidProd {
  using S=T;
  static constexpr S op(const S& a,const S& b){ return a*b; }
  static constexpr S e(){ return S{1}; }
};

template<class T=ll>
struct MonoidMin {
  using S=T;
  static_assert(std::numeric_limits<S>::is_specialized);
  static constexpr S op(const S& a,const S& b){ return std::min(a,b); }
  static constexpr S e(){
    if constexpr(std::numeric_limits<S>::has_infinity) return std::numeric_limits<S>::infinity();
    else return std::numeric_limits<S>::max();
  }
};

template<class T=ll>
struct MonoidMax {
  using S=T;
  static_assert(std::numeric_limits<S>::is_specialized);
  static constexpr S op(const S& a,const S& b){ return std::max(a,b); }
  static constexpr S e(){
    if constexpr(std::numeric_limits<S>::has_infinity) return -std::numeric_limits<S>::infinity();
    else return std::numeric_limits<S>::lowest();
  }
};

// Gcd，Lcm の入力は非負整数．各段階の結果も T で表現できること．
template<monoid_detail::Integer T=ll>
struct MonoidGcd {
  using S=T;
  static constexpr S op(S a,S b){
    assert(a>=0 && b>=0 && "MonoidGcd::op: operands must be nonnegative");
    return std::gcd(a,b);
  }
  static constexpr S e(){ return 0; }
};

template<monoid_detail::Integer T=ll>
struct MonoidLcm {
  using S=T;
  static constexpr S op(S a,S b){
    assert(a>=0 && b>=0 && "MonoidLcm::op: operands must be nonnegative");
    if(a==0 || b==0) return 0;
    S q=a/std::gcd(a,b);
    assert(q<=std::numeric_limits<S>::max()/b && "MonoidLcm::op: result must fit in T");
    return q*b;
  }
  static constexpr S e(){ return 1; }
};

template<monoid_detail::Integer T=ll>
struct MonoidAnd {
  using S=T;
  static constexpr S op(S a,S b){ return a&b; }
  static constexpr S e(){ return static_cast<S>(~S{0}); }
};

template<monoid_detail::Integer T=ll>
struct MonoidOr {
  using S=T;
  static constexpr S op(S a,S b){ return a|b; }
  static constexpr S e(){ return 0; }
};

template<monoid_detail::Integer T=ll>
struct MonoidXor {
  using S=T;
  static constexpr S op(S a,S b){ return a^b; }
  static constexpr S e(){ return 0; }
};

namespace monoid_detail {

template<class T,bool Min>
struct ArgExtreme {
  using S=std::pair<T,ll>;
  static constexpr S e(){ return {T{},-1}; }

  // 添字 -1 は単位元専用．有効な添字は非負で，同値なら小さい方を選ぶ．
  static constexpr S op(const S& a,const S& b){
    assert(a.second>=-1 && b.second>=-1 && "ArgExtreme::op: index must be nonnegative or -1");
    if(a.second==-1) return b;
    if(b.second==-1) return a;
    if(a.first<b.first) return Min ? a : b;
    if(b.first<a.first) return Min ? b : a;
    return a.second<=b.second ? a : b;
  }
};

} // namespace monoid_detail

template<class T=ll> using MonoidArgmin=monoid_detail::ArgExtreme<T,true>;
template<class T=ll> using MonoidArgmax=monoid_detail::ArgExtreme<T,false>;

using monoid_sum=MonoidSum<>;
using monoid_prod=MonoidProd<>;
using monoid_min=MonoidMin<>;
using monoid_max=MonoidMax<>;
using monoid_gcd=MonoidGcd<>;
using monoid_lcm=MonoidLcm<>;
using monoid_and=MonoidAnd<>;
using monoid_or=MonoidOr<>;
using monoid_xor=MonoidXor<>;
using monoid_argmin=MonoidArgmin<>;
using monoid_argmax=MonoidArgmax<>;
