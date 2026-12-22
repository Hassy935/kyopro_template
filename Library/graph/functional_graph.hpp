#pragma once

#include <Library/core/common_setting.hpp>

class FunctionalGraph {
  vl next_,depth_,cycle_id_,cycle_entry_;
  vvl cycles_;
  vl removal_order_,component_sizes_;

  bool valid(ll v) const { return 0<=v && v<size(); }

public:
  FunctionalGraph(const vl& A)
      : next_(A),depth_(A.size()),cycle_id_(A.size(),-1),cycle_entry_(A.size()){
    const ll n=size();
    vl indegree(n);
    for(ll to:next_){
      assert(valid(to) && "FunctionalGraph::FunctionalGraph: destination out of range");
      ++indegree[to];
    }

    // 除去順の配列をキューとしても使用する．
    for(ll v=0;v<n;++v){
      if(indegree[v]==0) removal_order_.push_back(v);
    }
    for(ll i=0;i<ssize(removal_order_);++i){
      const ll to=next_[removal_order_[i]];
      if(--indegree[to]==0) removal_order_.push_back(to);
    }

    // 入次数が正のまま残る頂点は閉路上にある．
    for(ll v=0;v<n;++v){
      if(indegree[v]==0 || cycle_id_[v]!=-1) continue;
      const ll id=cycle_count();
      vl& vertices=cycles_.emplace_back();
      ll u=v;
      do{
        cycle_id_[u]=id;
        cycle_entry_[u]=u;
        vertices.push_back(u);
        u=next_[u];
      }while(u!=v);
      component_sizes_.push_back(ssize(vertices));
    }

    // 逆順では遷移先の情報が確定している．
    for(ll i=ssize(removal_order_)-1;i>=0;--i){
      const ll v=removal_order_[i],to=next_[v];
      depth_[v]=depth_[to]+1;
      cycle_entry_[v]=cycle_entry_[to];
      cycle_id_[v]=cycle_id_[to];
      ++component_sizes_[cycle_id_[v]];
    }
  }

  ll size() const { return ssize(next_); }

  ll next(ll v) const {
    assert(valid(v) && "FunctionalGraph::next: vertex out of range");
    return next_[v];
  }

  bool on_cycle(ll v) const {
    assert(valid(v) && "FunctionalGraph::on_cycle: vertex out of range");
    return depth_[v]==0;
  }

  ll cycle_count() const { return ssize(cycles_); }
  ll cycle_vertex_count() const { return size()-ssize(removal_order_); }

  ll cycle_id(ll v) const {
    assert(valid(v) && "FunctionalGraph::cycle_id: vertex out of range");
    return cycle_id_[v];
  }

  ll cycle_size(ll v) const {
    assert(valid(v) && "FunctionalGraph::cycle_size: vertex out of range");
    return ssize(cycles_[cycle_id_[v]]);
  }

  ll cycle_entry(ll v) const {
    assert(valid(v) && "FunctionalGraph::cycle_entry: vertex out of range");
    return cycle_entry_[v];
  }

  const vl& cycle(ll id) const {
    assert(0<=id && id<cycle_count() && "FunctionalGraph::cycle: cycle ID out of range");
    return cycles_[id];
  }

  ll depth(ll v) const {
    assert(valid(v) && "FunctionalGraph::depth: vertex out of range");
    return depth_[v];
  }

  ll reachable_count(ll v) const {
    assert(valid(v) && "FunctionalGraph::reachable_count: vertex out of range");
    return depth_[v]+ssize(cycles_[cycle_id_[v]]);
  }

  const vl& removal_order() const { return removal_order_; }

  ll component_count() const { return cycle_count(); }

  ll component_size(ll v) const {
    assert(valid(v) && "FunctionalGraph::component_size: vertex out of range");
    return component_sizes_[cycle_id_[v]];
  }

  bool same(ll u,ll v) const {
    assert(valid(u) && "FunctionalGraph::same: first vertex out of range");
    assert(valid(v) && "FunctionalGraph::same: second vertex out of range");
    return cycle_id_[u]==cycle_id_[v];
  }
};

using functional_graph=FunctionalGraph;
