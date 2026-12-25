#pragma once

#include <Library/core/common_setting.hpp>
#include <Library/math/monoid.hpp>

template<class S,auto op,auto e>
class DoublingMonoid {
  struct Level {
    vl to;
    vector<S> values;
  };
  vector<Level> levels_;

  template<bool FindFirst,class F>
  ll search_right(ll v,ll k,F& f,bool unbounded){
    assert(0<=v && v<size() && k>=0);
    S acc=e();
    if constexpr(FindFirst){
      if(f(acc)) return 0;
    }else{
      assert(f(acc));
    }

    // max_right では真，min_right では偽の区間を伸ばす．
    auto advance=[&](int j){
      const auto& level=levels_[j];
      S next=op(acc,level.values[v]);
      if(bool(f(next))==FindFirst) return false;
      acc=std::move(next);
      v=level.to[v];
      return true;
    };

    ll length=0;
    int bits=std::bit_width(ull(k));
    if(unbounded){
      // 1，3，7，… 回の接頭辞を順に試し，境界を含む段を探す．
      int j=0;
      for(;j<bits;++j){
        const ll step=1LL<<j;
        extend(step);
        if(!advance(j)) break;
        length+=step;
      }
      bits=j;
    }else{
      extend(k);
    }

    for(int j=bits-1;j>=0 && length<k;--j){
      const ll step=1LL<<j;
      if(step<=k-length && advance(j)) length+=step;
    }
    if constexpr(FindFirst) return length==k ? -1 : length+1;
    return length;
  }

public:
  DoublingMonoid(const vl& A,const vector<S>& W,ll K=0){
    assert(K>=0 && A.size()==W.size());
    assert(std::all_of(A.begin(),A.end(),[&A](ll v){ return 0<=v && v<ssize(A); }));
    if(A.empty()) return;
    levels_.push_back({A,W});
    extend(K);
  }

  ll size() const { return levels_.empty() ? 0 : ssize(levels_.front().to); }
  ll limit() const { return ll((1ULL<<levels_.size())-1); }

  void extend(ll k){
    assert(k>=0);
    if(levels_.empty()) return;
    const ll n=size();
    const int bits=std::bit_width(ull(k));
    while(ssize(levels_)<bits){
      const auto& prev=levels_.back();
      Level next{vl(n),{}};
      next.values.reserve(n);
      for(ll v=0;v<n;++v){
        const ll mid=prev.to[v];
        next.to[v]=prev.to[mid];
        // 前半の集約値に後半の集約値を連結する．
        next.values.push_back(op(prev.values[v],prev.values[mid]));
      }
      levels_.push_back(std::move(next));
    }
  }

  ll jump(ll v,ll k){
    assert(0<=v && v<size() && k>=0);
    extend(k);
    for(int j=0;k>0;++j,k>>=1)
      if(k&1) v=levels_[j].to[v];
    return v;
  }

  S prod(ll v,ll k){ return jump_prod(v,k).second; }

  pair<ll,S> jump_prod(ll v,ll k){
    assert(0<=v && v<size() && k>=0);
    extend(k);
    S acc=e();
    for(int j=0;k>0;++j,k>>=1){
      if(!(k&1)) continue;
      const auto& level=levels_[j];
      acc=op(acc,level.values[v]);
      v=level.to[v];
    }
    return {v,std::move(acc)};
  }

  template<class F>
  ll max_right(ll v,ll k,F f){
    return search_right<false>(v,k,f,false);
  }

  template<class F>
  ll min_right(ll v,ll k,F f){
    return search_right<true>(v,k,f,false);
  }

  template<class F>
  ll max_right(ll v,F f){
    return search_right<false>(v,LLONG_MAX,f,true);
  }

  template<class F>
  ll min_right(ll v,F f){
    return search_right<true>(v,LLONG_MAX,f,true);
  }
};

template<class T,auto... Functions>
using doubling_monoid=typename monoid_detail::Bind<sizeof...(Functions)>::template type<DoublingMonoid,T,Functions...>;
