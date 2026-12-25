#pragma once

#include <Library/math/action.hpp>
#include <Library/math/monoid.hpp>

namespace acted_monoid_detail {

template<class T>
struct SumValue {
  T sum;
  ll len;
  constexpr bool operator==(const SumValue&) const=default;
};

// 配列要素に対応する葉の長さは1，空区間の長さは0．長さの変換・積・和は途中も表現可能なこと．
template<class T,class A>
struct Sum : A {
  using S=SumValue<T>;
  using F=typename A::F;
  static constexpr S op(const S& a,const S& b){
    return {MonoidSum<T>::op(a.sum,b.sum),a.len+b.len};
  }
  static constexpr S e(){ return {T{0},0}; }
  static constexpr S init(){ return {T{0},1}; }
  static constexpr S lift(const T& x){ return {x,1}; }

  static constexpr S mapping(const F& f,S x){
    if(x.len==0) return x;
    const T len=T(x.len);
    if constexpr(std::same_as<A,ActionAdd<T>>){
      x.sum=x.sum+f*len;
    }else if constexpr(std::same_as<A,ActionUpdate<T>>){
      if(f) x.sum=*f*len;
    }else{
      x.sum=f.first*x.sum+f.second*len;
    }
    return x;
  }
};

// M::e() は空区間専用．実要素と更新結果はこの値を取らないこと．
template<class M,class A>
struct Extreme : M,A {
  using S=typename M::S;
  using F=typename A::F;
  static constexpr S init(){
    const S x{0};
    assert(!(x==M::e()) && "Extreme::init: initial value equals identity");
    return x;
  }
  static constexpr S mapping(const F& f,const S& x){
    return x==M::e() ? x : A::mapping(f,x);
  }
};

} // namespace acted_monoid_detail

template<class T=ll> using ActedMonoidAddSum=acted_monoid_detail::Sum<T,ActionAdd<T>>;
template<class T=ll> using ActedMonoidUpdateSum=acted_monoid_detail::Sum<T,ActionUpdate<T>>;
template<class T=ll> using ActedMonoidAffineSum=acted_monoid_detail::Sum<T,ActionAffine<T>>;

template<class T=ll> using ActedMonoidAddMin=acted_monoid_detail::Extreme<MonoidMin<T>,ActionAdd<T>>;
template<class T=ll> using ActedMonoidAddMax=acted_monoid_detail::Extreme<MonoidMax<T>,ActionAdd<T>>;
template<class T=ll> using ActedMonoidUpdateMin=acted_monoid_detail::Extreme<MonoidMin<T>,ActionUpdate<T>>;
template<class T=ll> using ActedMonoidUpdateMax=acted_monoid_detail::Extreme<MonoidMax<T>,ActionUpdate<T>>;
template<class T=ll> using ActedMonoidChminMin=acted_monoid_detail::Extreme<MonoidMin<T>,ActionChmin<T>>;
template<class T=ll> using ActedMonoidChminMax=acted_monoid_detail::Extreme<MonoidMax<T>,ActionChmin<T>>;
template<class T=ll> using ActedMonoidChmaxMin=acted_monoid_detail::Extreme<MonoidMin<T>,ActionChmax<T>>;
template<class T=ll> using ActedMonoidChmaxMax=acted_monoid_detail::Extreme<MonoidMax<T>,ActionChmax<T>>;

using acted_monoid_add_sum=ActedMonoidAddSum<>;
using acted_monoid_add_min=ActedMonoidAddMin<>;
using acted_monoid_add_max=ActedMonoidAddMax<>;
using acted_monoid_update_sum=ActedMonoidUpdateSum<>;
using acted_monoid_update_min=ActedMonoidUpdateMin<>;
using acted_monoid_update_max=ActedMonoidUpdateMax<>;
using acted_monoid_affine_sum=ActedMonoidAffineSum<>;
using acted_monoid_chmin_min=ActedMonoidChminMin<>;
using acted_monoid_chmin_max=ActedMonoidChminMax<>;
using acted_monoid_chmax_min=ActedMonoidChmaxMin<>;
using acted_monoid_chmax_max=ActedMonoidChmaxMax<>;
