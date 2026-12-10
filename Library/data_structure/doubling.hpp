#pragma once

#include <Library/core/common_setting.hpp>

class Doubling {
  // to_[j][v] は v から 2^j 回遷移した先．
  vvl to_;

public:
  Doubling(const vl& A,ll K=0){
    assert(K>=0);
    assert(std::all_of(A.begin(),A.end(),[&A](ll v){ return 0<=v && v<ssize(A); }));
    if(A.empty()) return;
    to_.push_back(A);
    extend(K);
  }

  ll size() const { return to_.empty() ? 0 : ssize(to_.front()); }
  ll limit() const { return ll((1ULL<<to_.size())-1); }

  void extend(ll k){
    assert(k>=0);
    if(to_.empty()) return;
    const ll n=size();
    const int levels=std::bit_width(ull(k));
    while(ssize(to_)<levels){
      const auto& prev=to_.back();
      vl next(n);
      for(ll v=0;v<n;++v) next[v]=prev[prev[v]];
      to_.push_back(std::move(next));
    }
  }

  ll jump(ll v,ll k){
    assert(0<=v && v<size() && k>=0);
    extend(k);
    for(int j=0;k>0;++j,k>>=1)
      if(k&1) v=to_[j][v];
    return v;
  }
};

using doubling=Doubling;
