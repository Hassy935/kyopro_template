#pragma once

#include <Library/math/monoid.hpp>

// composition(f,g) は先に g，後に f を適用する．
namespace action_detail {

template<class M>
struct Combine {
  using S=typename M::S;
  using F=S;
  static constexpr S mapping(const F& f,const S& x){ return M::op(x,f); }
  static constexpr F composition(const F& f,const F& g){ return M::op(g,f); }
  static constexpr F id(){ return M::e(); }
};

} // namespace action_detail

template<class T=ll> using ActionAdd=action_detail::Combine<MonoidSum<T>>;
template<class T=ll> using ActionChmin=action_detail::Combine<MonoidMin<T>>;
template<class T=ll> using ActionChmax=action_detail::Combine<MonoidMax<T>>;

template<class T=ll>
struct ActionUpdate {
  using S=T;
  using F=std::optional<T>;
  static constexpr S mapping(const F& f,const S& x){ return f ? *f : x; }
  static constexpr F composition(const F& f,const F& g){ return f ? f : g; }
  static constexpr F id(){ return std::nullopt; }
};

template<class T=ll>
struct ActionAffine {
  using S=T;
  using F=std::pair<T,T>;
  static constexpr S mapping(const F& f,const S& x){ return f.first*x+f.second; }
  static constexpr F composition(const F& f,const F& g){
    return {f.first*g.first,mapping(f,g.second)};
  }
  static constexpr F id(){ return {T{1},T{0}}; }
};

using action_add=ActionAdd<>;
using action_update=ActionUpdate<>;
using action_affine=ActionAffine<>;
using action_chmin=ActionChmin<>;
using action_chmax=ActionChmax<>;
