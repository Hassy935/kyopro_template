#pragma once

#include <Library/core/common_setting.hpp>
#include <Library/utility/random.hpp>

template<class T=ll,class Compare=less<T>>
class KthCounter {
  struct Node {
    ll count=0,sum=0;
    ull priority=0;
    uint child[2]{};
    optional<T> key;

    Node()=default;
    template<class U>
    Node(U&& p,ll x,ull pri):count(x),sum(x),priority(pri),key(std::in_place,std::forward<U>(p)){}
  };

  [[no_unique_address]] Compare cmp{};
  vc<Node> nodes;
  uint root=0,free_head=0;
  ll kinds_=0;
  RandomGenerator rng{ull(chrono::steady_clock::now().time_since_epoch().count())};

  // 添字0は番兵．空きノードの左子添字を空きリストのリンクに使う．
  template<class U>
  uint acquire(U&& p,ll x){
    uint i;
    if(free_head){
      i=free_head;
      auto& node=nodes[i];
      node.key.emplace(std::forward<U>(p));
      free_head=node.child[0];
      node.count=node.sum=x;
      node.priority=rng();
      node.child[0]=node.child[1]=0;
    }else{
      if(nodes.empty()) nodes.emplace_back();
      assert(nodes.size()<=numeric_limits<uint>::max() &&
             "KthCounter::acquire: node index overflow");
      i=uint(nodes.size());
      nodes.emplace_back(std::forward<U>(p),x,rng());
    }
    ++kinds_;
    return i;
  }

  void release(uint i){
    nodes[i].key.reset();
    nodes[i].child[0]=free_head;
    free_head=i;
    --kinds_;
  }

  // 有効な更新では部分木の総数も全要素数以下になる．
  void pull(uint i){
    auto& node=nodes[i];
    node.sum=nodes[node.child[0]].sum+node.count+nodes[node.child[1]].sum;
  }

  uint rotate(uint i,int d){
    uint j=nodes[i].child[d];
    nodes[i].child[d]=nodes[j].child[1-d];
    nodes[j].child[1-d]=i;
    pull(i);
    pull(j);
    return j;
  }

  uint merge(uint l,uint r){
    if(!l || !r) return l?l:r;
    if(nodes[l].priority>=nodes[r].priority){
      nodes[l].child[1]=merge(nodes[l].child[1],r);
      pull(l);
      return l;
    }
    nodes[r].child[0]=merge(l,nodes[r].child[0]);
    pull(r);
    return r;
  }

  template<bool Set,class U>
  uint update(uint i,U&& p,ll x){
    if(!i){
      if constexpr(Set){
        if(!x) return 0;
        assert(x<=LLONG_MAX-size() && "KthCounter::set: total count overflow");
      }else{
        assert(x>0 && "KthCounter::add: negative count");
      }
      return acquire(std::forward<U>(p),x);
    }
    const auto& comp=std::as_const(cmp);
    const T& key=p;
    int d;
    if(comp(key,*nodes[i].key)) d=0;
    else if(comp(*nodes[i].key,key)) d=1;
    else{
      ll old=nodes[i].count;
      if constexpr(Set){
        // x と old は非負なので差は ll の範囲内．
        assert(x-old<=LLONG_MAX-size() && "KthCounter::set: total count overflow");
        nodes[i].count=x;
      }else{
        assert(x>=-old && "KthCounter::add: negative count");
        nodes[i].count=old+x;
      }
      if(!nodes[i].count){
        uint j=merge(nodes[i].child[0],nodes[i].child[1]);
        release(i);
        return j;
      }
      pull(i);
      return i;
    }

    // 再帰中の vector の再確保をまたいでノードへの参照を保持しない．
    uint j=update<Set>(nodes[i].child[d],std::forward<U>(p),x);
    nodes[i].child[d]=j;
    if(j && nodes[j].priority>nodes[i].priority) return rotate(i,d);
    pull(i);
    return i;
  }

  template<bool Set,class U>
  void update_count(U&& p,ll x){
    if constexpr(Set){
      assert(x>=0 && "KthCounter::set: negative count");
    }else{
      if(!x) return;
      assert(x<=LLONG_MAX-size() && "KthCounter::add: total count overflow");
    }
    if constexpr(is_move_constructible_v<T>) root=update<Set>(root,std::forward<U>(p),x);
    else root=update<Set>(root,std::as_const(p),x);
  }

  void reset(){
    nodes.clear();
    root=free_head=0;
    kinds_=0;
  }

public:
  KthCounter()=default;
  explicit KthCounter(const Compare& comp):cmp(comp){}

  KthCounter(const KthCounter&)=default;

  // 比較関数をコピーし，移動元を同じ比較順の空集合として再利用できるようにする．
  KthCounter(KthCounter&& other)
    :cmp(other.cmp),nodes(std::move(other.nodes)),root(other.root),
     free_head(other.free_head),kinds_(other.kinds_),rng(other.rng){
    other.reset();
  }

  KthCounter& operator=(const KthCounter& other)
    requires is_copy_assignable_v<Compare> {
    if(this!=&other){
      KthCounter copy(other);
      *this=std::move(copy);
    }
    return *this;
  }

  KthCounter& operator=(KthCounter&& other)
    requires is_copy_assignable_v<Compare> {
    if(this!=&other){
      reset();
      cmp=other.cmp;
      nodes=std::move(other.nodes);
      root=other.root;
      free_head=other.free_head;
      kinds_=other.kinds_;
      rng=other.rng;
      other.reset();
    }
    return *this;
  }

  void add(const T& p,ll x){ update_count<false>(p,x); }
  void add(T&& p,ll x){ update_count<false>(std::move(p),x); }

  void set(const T& p,ll x){ update_count<true>(p,x); }
  void set(T&& p,ll x){ update_count<true>(std::move(p),x); }

  ll count(const T& p) const {
    uint i=root;
    while(i){
      const auto& node=nodes[i];
      if(cmp(p,*node.key)) i=node.child[0];
      else if(cmp(*node.key,p)) i=node.child[1];
      else return node.count;
    }
    return 0;
  }

  T operator[](ll k) const {
    assert(0<=k && k<size() && "KthCounter::operator[]: index out of range");
    uint i=root;
    for(;;){
      const auto& node=nodes[i];
      ll left=nodes[node.child[0]].sum;
      if(k<left) i=node.child[0];
      else if(k-left<node.count) return *node.key;
      else {
        k-=left+node.count;
        i=node.child[1];
      }
    }
  }

  ll size() const { return root?nodes[root].sum:0; }
  ll kinds() const { return kinds_; }
  bool empty() const { return root==0; }
};

template<class T=ll,class Compare=less<T>>
using kth_counter=KthCounter<T,Compare>;

template<class T=ll,class Compare=less<T>>
using kth_ctr=KthCounter<T,Compare>;
