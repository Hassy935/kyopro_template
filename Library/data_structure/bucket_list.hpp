#pragma once
#include <Library/core/common_setting.hpp>

// 固定サイズのバケットで管理する可変長列．
// Inspired by tatyam's BucketList: https://github.com/tatyam-prime/SortedSet/tree/main/cpp
template<class T>
class BucketList {
  static constexpr ll B=256;
  static constexpr ll SHORT_LIMIT=B;

  // bool も通常の参照で扱うため，要素を包む．
  struct Elem { T value; };
  struct Bucket {
    vc<Elem> v;
    bool reversed=false;

    ll size() const { return std::ssize(v); }
    T& at(ll j){ return v[reversed?size()-1-j:j].value; }
    const T& at(ll j) const { return v[reversed?size()-1-j:j].value; }
    void normalize(){
      if(reversed){
        std::reverse(v.begin(),v.end());
        reversed=false;
      }
    }
  };

  vc<Bucket> a;
  ll n=0;
  friend struct BucketListTestAccess;

  // 大きく余った容量だけを解放する．
  static void trim(auto& v){
    if(v.size()<v.capacity()/4){
      using V=remove_reference_t<decltype(v)>;
      V(make_move_iterator(v.begin()),make_move_iterator(v.end())).swap(v);
    }
  }

  pair<ll,ll> locate(ll k) const {
    if(k<n/2){
      rep(i,std::ssize(a)){
        if(k<a[i].size()) return {i,k};
        k-=a[i].size();
      }
    }else{
      k=n-1-k;
      drep(i,std::ssize(a)){
        ll m=a[i].size();
        if(k<m) return {i,m-1-k};
        k-=m;
      }
    }
    std::abort();
  }

  // 構築時は B 要素ずつ格納する．
  template<class F>
  void build(ll m,F append){
    a.reserve(m/B+(m%B!=0));
    for(ll left=m;left>0;){
      ll count=min(B,left);
      Bucket b;
      b.v.reserve(count);
      rep(j,count) append(b.v,m-left+j);
      a.pb(std::move(b));
      left-=count;
    }
    n=m;
  }

  // バケット i の論理的な j 以降を切り離す．
  Bucket cut(ll i,ll j){
    auto& b=a[i];
    b.normalize();
    Bucket tail;
    tail.v.assign(make_move_iterator(b.v.begin()+j),make_move_iterator(b.v.end()));
    b.v.erase(b.v.begin()+j,b.v.end());
    trim(b.v);
    return tail;
  }

  static void transfer(Bucket& left,Bucket& right){
    left.normalize();
    right.normalize();
    left.v.insert(left.v.end(),make_move_iterator(right.v.begin()),make_move_iterator(right.v.end()));
  }

  // 隣接バケットの合計が B 未満の場合だけ結合する．
  bool glue(ll i){
    if(i<0 || i+1>=std::ssize(a) || a[i].size()+a[i+1].size()>=B) return false;
    transfer(a[i],a[i+1]);
    a.erase(a.begin()+i+1);
    return true;
  }

  void erase_at(ll i,ll j){
    auto& b=a[i];
    b.v.erase(b.v.begin()+(b.reversed?b.size()-1-j:j));
    --n;
    if(b.size()==0){
      a.erase(a.begin()+i);
      glue(i-1);
    }else if(!glue(i-1) && !glue(i)){
      trim(b.v);
    }
    if(n==0) clear();
    else trim(a);
  }

  vc<Elem> take_values(){
    vc<Elem> v;
    v.reserve(n);
    for(auto& b:a){
      b.normalize();
      v.insert(v.end(),make_move_iterator(b.v.begin()),make_move_iterator(b.v.end()));
    }
    return v;
  }

  template<bool Stable,class Compare>
  void sort_impl(Compare cmp){
    auto v=take_values();
    auto comp=[&](const Elem& x,const Elem& y){ return cmp(x.value,y.value); };
    if constexpr(Stable) std::stable_sort(v.begin(),v.end(),comp);
    else std::sort(v.begin(),v.end(),comp);
    BucketList next;
    next.build(n,[&](auto& dst,ll j){ dst.pb(std::move(v[j])); });
    swap(next);
  }

public:
  BucketList()=default;

  explicit BucketList(ll m){
    assert(m>=0 && "BucketList::BucketList: negative size");
    build(m,[](auto& v,ll){ v.eb(); });
  }

  BucketList(ll m,const T& x){
    assert(m>=0 && "BucketList::BucketList: negative size");
    build(m,[&](auto& v,ll){ v.pb(Elem{x}); });
  }

  explicit BucketList(const vc<T>& v){
    build(std::ssize(v),[&](auto& dst,ll j){ dst.pb(Elem{v[j]}); });
  }

  explicit BucketList(vc<T>&& v){
    build(std::ssize(v),[&](auto& dst,ll j){ dst.pb(Elem{std::move(v[j])}); });
    v.clear();
  }

  BucketList(initializer_list<T> v){
    build(std::ssize(v),[&](auto& dst,ll j){ dst.pb(Elem{v.begin()[j]}); });
  }

  BucketList(const BucketList&)=default;
  BucketList(BucketList&& src) noexcept { swap(src); }

  BucketList& operator=(const BucketList& src){
    if(this!=&src){
      BucketList copy(src);
      swap(copy);
    }
    return *this;
  }

  BucketList& operator=(BucketList&& src) noexcept {
    if(this!=&src){
      clear();
      swap(src);
    }
    return *this;
  }

  ll size() const { return n; }
  bool empty() const { return n==0; }

  void clear(){
    vc<Bucket>().swap(a);
    n=0;
  }

  void resize(ll m){
    assert(m>=0 && "BucketList::resize: negative size");
    if(m<n) erase(m,n);
    else if(m>n) join(BucketList(m-n));
  }

  void resize(ll m,const T& x){
    assert(m>=0 && "BucketList::resize: negative size");
    if(m<n) erase(m,n);
    else if(m>n) join(BucketList(m-n,x));
  }

  T& operator[](ll k){
    assert(0<=k && k<n && "BucketList::operator[]: index out of range");
    auto [i,j]=locate(k);
    return a[i].at(j);
  }

  const T& operator[](ll k) const {
    assert(0<=k && k<n && "BucketList::operator[]: index out of range");
    auto [i,j]=locate(k);
    return a[i].at(j);
  }

  T& front(){
    assert(!empty() && "BucketList::front: empty list");
    return a.front().at(0);
  }

  const T& front() const {
    assert(!empty() && "BucketList::front: empty list");
    return a.front().at(0);
  }

  T& back(){
    assert(!empty() && "BucketList::back: empty list");
    return a.back().at(a.back().size()-1);
  }

  const T& back() const {
    assert(!empty() && "BucketList::back: empty list");
    return a.back().at(a.back().size()-1);
  }

  void swap(BucketList& src) noexcept {
    a.swap(src.a);
    std::swap(n,src.n);
  }

  vc<T> to_vector() const {
    vc<T> v;
    v.reserve(n);
    for(const T& x:*this) v.pb(x);
    return v;
  }

  void insert(ll k,T x){
    assert(0<=k && k<=n && "BucketList::insert: index out of range");
    if(empty()) a.eb();
    auto [i,j]=k==n?pair<ll,ll>{std::ssize(a)-1,a.back().size()}:locate(k);
    auto& b=a[i];
    b.v.insert(b.v.begin()+(b.reversed?b.size()-j:j),Elem{std::move(x)});
    ++n;
    if(b.size()>2*B){
      Bucket tail=cut(i,B);
      a.insert(a.begin()+i+1,std::move(tail));
    }
  }

  void insert(ll k,const vc<T>& v){
    assert(0<=k && k<=n && "BucketList::insert: index out of range");
    insert(k,BucketList(v));
  }

  void insert(ll k,vc<T>&& v){
    assert(0<=k && k<=n && "BucketList::insert: index out of range");
    insert(k,BucketList(std::move(v)));
  }

  void insert(ll k,BucketList& src){
    assert(0<=k && k<=n && "BucketList::insert: index out of range");
    if(this==&src || src.empty()) return;
    BucketList tail=split(k);
    join(src);
    join(tail);
  }

  void insert(ll k,BucketList&& src){ insert(k,src); }

  void push_front(T x){ insert(0,std::move(x)); }
  void push_back(T x){ insert(n,std::move(x)); }

  void erase(ll k){
    assert(0<=k && k<n && "BucketList::erase: index out of range");
    auto [i,j]=locate(k);
    erase_at(i,j);
  }

  void erase(ll l,ll r){
    assert(0<=l && l<=r && r<=n && "BucketList::erase: invalid range");
    if(l!=r) extract(l,r);
  }

  T pop(ll k){
    assert(0<=k && k<n && "BucketList::pop: index out of range");
    auto [i,j]=locate(k);
    T x=std::move(a[i].at(j));
    erase_at(i,j);
    return x;
  }

  void pop_front(){
    assert(!empty() && "BucketList::pop_front: empty list");
    erase(0);
  }

  void pop_back(){
    assert(!empty() && "BucketList::pop_back: empty list");
    erase(n-1);
  }

  ll erase_if(auto pred){
    auto out=begin(),last=end();
    ll kept=0;
    // 最初に削除する要素までは移動しない．
    while(out!=last && !pred(std::as_const(*out))){
      ++out;
      ++kept;
    }
    if(out==last) return 0;
    // 削除位置より後ろの要素だけを前方へ詰める．
    for(auto it=std::next(out);it!=last;++it){
      if(!pred(std::as_const(*it))){
        *out=std::move(*it);
        ++out;
        ++kept;
      }
    }
    ll removed=n-kept;
    erase(kept,n);
    return removed;
  }

  BucketList split(ll k){
    assert(0<=k && k<=n && "BucketList::split: index out of range");
    if(k==n) return {};
    if(k==0) return std::move(*this);
    auto [i,j]=locate(k);
    BucketList tail;
    tail.a.reserve(std::ssize(a)-i);
    if(j){
      tail.a.pb(cut(i,j));
      ++i;
    }
    tail.a.insert(tail.a.end(),make_move_iterator(a.begin()+i),make_move_iterator(a.end()));
    a.resize(i);
    tail.n=n-k;
    n=k;
    if(j){
      glue(std::ssize(a)-2);
      tail.glue(0);
    }
    trim(a);
    trim(tail.a);
    return tail;
  }

  void join(BucketList& src){
    if(this==&src || src.empty()) return;
    if(empty()){
      swap(src);
      return;
    }
    ll first=0;
    if(a.back().size()+src.a.front().size()<B){
      transfer(a.back(),src.a.front());
      first=1;
    }
    a.insert(a.end(),make_move_iterator(src.a.begin()+first),make_move_iterator(src.a.end()));
    n+=src.n;
    src.clear();
  }

  void join(BucketList&& src){ join(src); }

  BucketList extract(ll l,ll r){
    assert(0<=l && l<=r && r<=n && "BucketList::extract: invalid range");
    if(l==r) return {};
    BucketList tail=split(r);
    BucketList mid=split(l);
    join(tail);
    return mid;
  }

  void reverse(){
    std::reverse(a.begin(),a.end());
    for(auto& b:a) b.reversed=!b.reversed;
  }

  void reverse(ll l,ll r){
    assert(0<=l && l<=r && r<=n && "BucketList::reverse: invalid range");
    if(r-l<=1) return;
    if(r-l<=SHORT_LIMIT){
      // 同一バケット内なら連続配列を直接操作する．
      auto first=iterator_at(l);
      auto& b=a[first.i];
      if(r-l<=b.size()-first.j){
        ll j=b.reversed?b.size()-first.j-(r-l):first.j;
        std::reverse(b.v.begin()+j,b.v.begin()+j+(r-l));
      }else{
        std::reverse(first,iterator_at(r));
      }
      return;
    }
    if(l==0 && r==n){
      reverse();
      return;
    }
    BucketList mid=extract(l,r);
    mid.reverse();
    insert(l,mid);
  }

  void rotate(ll l,ll m,ll r){
    assert(0<=l && l<=m && m<=r && r<=n && "BucketList::rotate: invalid range");
    if(l==m || m==r) return;
    if(r-l<=SHORT_LIMIT){
      // 同一バケット内なら連続配列を直接操作する．
      auto first=iterator_at(l);
      auto& b=a[first.i];
      if(r-l<=b.size()-first.j){
        ll j=b.reversed?b.size()-first.j-(r-l):first.j;
        // 反転済みバケットでは回転する左右の区間も入れ替わる．
        ll mid=b.reversed?r-m:m-l;
        std::rotate(b.v.begin()+j,b.v.begin()+j+mid,b.v.begin()+j+(r-l));
      }else{
        std::rotate(first,iterator_at(m),iterator_at(r));
      }
      return;
    }
    BucketList left=extract(l,m);
    insert(r-(m-l),left);
  }

  void sort(){ sort(less<T>{}); }
  void sort(auto cmp){ sort_impl<false>(std::move(cmp)); }
  void stable_sort(){ stable_sort(less<T>{}); }
  void stable_sort(auto cmp){ sort_impl<true>(std::move(cmp)); }

  bool contains(const T& x) const { return find(x)!=-1; }

  ll count(const T& x) const { return std::count(begin(),end(),x); }

  ll find(const T& x) const {
    ll k=0;
    for(const T& y:*this){
      if(y==x) return k;
      ++k;
    }
    return -1;
  }

  bool operator==(const BucketList& src) const {
    return n==src.n && std::equal(begin(),end(),src.begin());
  }

private:
  template<bool Const>
  class Iter {
    using List=conditional_t<Const,const BucketList,BucketList>;
    List* list=nullptr;
    ll i=0,j=0;

    friend class BucketList;
    template<bool> friend class Iter;
    Iter(List* owner,ll bucket,ll pos):list(owner),i(bucket),j(pos){}

  public:
    using iterator_category=bidirectional_iterator_tag;
    using iterator_concept=bidirectional_iterator_tag;
    using value_type=T;
    using difference_type=ptrdiff_t;
    using reference=conditional_t<Const,const T&,T&>;
    using pointer=conditional_t<Const,const T*,T*>;

    Iter()=default;
    operator Iter<true>() const requires (!Const) { return {list,i,j}; }

    reference operator*() const { return list->a[i].at(j); }
    pointer operator->() const { return std::addressof(operator*()); }

    Iter& operator++(){
      if(++j==list->a[i].size()){
        ++i;
        j=0;
      }
      return *this;
    }

    Iter operator++(int){ auto it=*this; ++*this; return it; }

    Iter& operator--(){
      if(j==0) j=list->a[--i].size();
      --j;
      return *this;
    }

    Iter operator--(int){ auto it=*this; --*this; return it; }

    template<bool C>
    bool operator==(const Iter<C>& it) const {
      return list==it.list && i==it.i && j==it.j;
    }
  };

public:
  using iterator=Iter<false>;
  using const_iterator=Iter<true>;
  using reverse_iterator=std::reverse_iterator<iterator>;
  using const_reverse_iterator=std::reverse_iterator<const_iterator>;

  iterator begin(){ return {this,0,0}; }
  iterator end(){ return {this,std::ssize(a),0}; }
  const_iterator begin() const { return {this,0,0}; }
  const_iterator end() const { return {this,std::ssize(a),0}; }
  const_iterator cbegin() const { return begin(); }
  const_iterator cend() const { return end(); }
  reverse_iterator rbegin(){ return reverse_iterator(end()); }
  reverse_iterator rend(){ return reverse_iterator(begin()); }
  const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
  const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }
  const_reverse_iterator crbegin() const { return rbegin(); }
  const_reverse_iterator crend() const { return rend(); }

private:
  // 添字 k の論理位置をイテレータで返す（末尾の次も許容）．
  iterator iterator_at(ll k){
    if(k==n) return end();
    auto [i,j]=locate(k);
    return {this,i,j};
  }
};

template<class T>
using bucket_list=BucketList<T>;

template<class T>
using bk_list=bucket_list<T>;
