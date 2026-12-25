#pragma once
#include <Library/core/common_setting.hpp>

// 平方分割による順序統計付き連想配列．構造更新後は参照とイテレータを取り直す．
template<class Key,class T,class Compare=less<Key>>
class IndexedMap {
  using Entry=pair<Key,T>;

  static constexpr ll BUCKET_RATIO=4;
  static constexpr ll MIN_BASE=16;
  static constexpr ll initial_B(){
    ll b=1;
    while(b*b<MIN_BASE*BUCKET_RATIO) ++b;
    return b;
  }

  struct Position {
    ll i=0,j=0;
    bool operator==(const Position&) const=default;
  };

  [[no_unique_address]] Compare cmp{};
  vvc<Entry> a;
  ll n=0,base=MIN_BASE,B=initial_B();

  Position end_pos() const { return {std::ssize(a),0}; }

  Entry& entry(Position p){ return a[p.i][p.j]; }
  const Entry& entry(Position p) const { return a[p.i][p.j]; }

  template<bool Upper=false>
  Position bound_pos(const Key& x) const {
    auto order=std::cref(cmp);
    auto last_key=[](const vc<Entry>& b) -> const Key& { return b.back().first; };
    auto b=Upper ? std::ranges::upper_bound(a,x,order,last_key)
                 : std::ranges::lower_bound(a,x,order,last_key);
    if(b==a.end()) return end_pos();
    auto it=Upper ? std::ranges::upper_bound(*b,x,order,&Entry::first)
                  : std::ranges::lower_bound(*b,x,order,&Entry::first);
    return {b-a.begin(),it-b->begin()};
  }

  // p は x の下側境界．
  bool matches(Position p,const Key& x) const {
    return p!=end_pos() && !cmp(x,entry(p).first);
  }

  Position find_pos(const Key& x) const {
    auto p=bound_pos(x);
    return matches(p,x) ? p : end_pos();
  }

  Position previous_pos(Position p) const {
    if(p.j==0) p.j=std::ssize(a[--p.i]);
    --p.j;
    return p;
  }

  Position predecessor(Position p) const {
    return p==Position{} ? end_pos() : previous_pos(p);
  }

  Position last_pos() const {
    assert(n>0 && "IndexedMap: empty map");
    return previous_pos(end_pos());
  }

  Position index_pos(ll k) const {
    assert(0<=k && k<n && "IndexedMap: index out of range");
    rep(i,std::ssize(a)){
      ll len=std::ssize(a[i]);
      if(k<len) return {i,k};
      k-=len;
    }
    std::abort();
  }

  ll rank_of(Position p) const {
    ll k=p.j;
    rep(i,p.i) k+=std::ssize(a[i]);
    return k;
  }

  bool needs_rebuild(ll size) const {
    return size-base>base || (base>MIN_BASE && size<base/2);
  }

  static ll bucket_goal(ll size){
    return std::ceil(std::sqrt(ld(std::max(MIN_BASE,size))*BUCKET_RATIO));
  }

  static ll bucket_end(ll size,ll k,ll i){
    return ll(i128(size)*i/k);
  }

  // 要素を動かす前に再構築先の全領域を確保する．size>0 が事前条件．
  static vvc<Entry> prepare_buckets(ll size){
    ll k=1+(size-1)/bucket_goal(size);
    vvc<Entry> next(k);
    rep(i,k) next[i].reserve(bucket_end(size,k,i+1)-bucket_end(size,k,i));
    return next;
  }

  void rebuild(vvc<Entry>& next){
    ll k=std::ssize(next),i=0,j=0,limit=bucket_end(n,k,1);
    for(auto& b:a){
      for(auto& e:b){
        next[i].emplace_back(std::move(e));
        if(++j==limit && ++i<k) limit=bucket_end(n,k,i+1);
      }
    }
    a.swap(next);
    base=std::max(MIN_BASE,n);
    B=bucket_goal(n);
  }

  // 右半分を受け取る領域と外側の追加枠は確保済み．
  void split(ll i,vc<Entry>& right){
    auto& b=a[i];
    ll m=std::ssize(b)/2;
    for(ll j=m;j<std::ssize(b);++j) right.emplace_back(std::move(b[j]));
    b.erase(b.begin()+m,b.end());
    a.insert(a.begin()+i+1,std::move(right));
  }

  // p は未登録キーの下側境界．args は格納中の値を参照している場合もある．
  template<class... Args>
  Position insert_new(Position p,Args&&... args){
    if(n==0){
      a.reserve(1);
      vc<Entry> b;
      b.emplace_back(std::forward<Args>(args)...);
      a.emplace_back(std::move(b));
      n=1;
      return {};
    }
    if(p==end_pos()){
      --p.i;
      p.j=std::ssize(a[p.i]);
    }

    if(needs_rebuild(n+1)){
      auto next=prepare_buckets(n+1);
      ll k=rank_of(p);
      auto& b=a[p.i];
      b.emplace(b.begin()+p.j,std::forward<Args>(args)...);
      ++n;
      rebuild(next);
      return index_pos(k);
    }

    ll len=std::ssize(a[p.i])+1;
    vc<Entry> right;
    if(len>2*B){
      right.reserve(len-len/2);
      if(a.size()==a.capacity()) a.reserve(2*a.size());
    }
    auto& b=a[p.i];
    b.emplace(b.begin()+p.j,std::forward<Args>(args)...);
    ++n;
    if(len>2*B){
      split(p.i,right);
      if(p.j>=len/2) p={p.i+1,p.j-len/2};
    }
    return p;
  }

  template<bool Pop=false>
  auto erase_pos(Position p){
    const ll size=n-1;
    const bool rebuild_all=size>0 && needs_rebuild(size);
    auto next=rebuild_all ? prepare_buckets(size) : vvc<Entry>{};

    auto& b=a[p.i];
    const ll remaining=std::ssize(b)-1;
    const bool merge=!rebuild_all && std::ssize(a)>1 && 0<remaining && remaining<B/2;
    ll left=p.i;
    vc<Entry> right;
    if(merge){
      if(left+1==std::ssize(a)) --left;
      ll len=std::ssize(a[left])+std::ssize(a[left+1])-1;
      if(len>2*B) right.reserve(len-len/2);
      a[left].reserve(len);
    }

    auto result=[&]{
      if constexpr(Pop) return std::move(entry(p));
      else return std::monostate{};
    }();
    b.erase(b.begin()+p.j);
    n=size;

    if(n==0) clear();
    else if(rebuild_all) rebuild(next);
    else if(remaining==0) a.erase(a.begin()+p.i);
    else if(merge){
      auto& l=a[left];
      for(auto& e:a[left+1]) l.emplace_back(std::move(e));
      a.erase(a.begin()+left+1);
      if(std::ssize(l)>2*B) split(left,right);
    }
    if constexpr(Pop) return result;
  }

  // 比較器はコピーし，移動元でも元の比較順で再利用できるようにする．
  void take_buckets(IndexedMap& other) noexcept {
    a=std::move(other.a);
    n=other.n;
    base=other.base;
    B=other.B;
    other.clear();
  }

public:
  using reference=pair<const Key&,T&>;
  using const_reference=pair<const Key&,const T&>;

private:
  template<bool Const>
  class BasicIterator {
    friend class IndexedMap;
    template<bool> friend class BasicIterator;

    using Owner=conditional_t<Const,const IndexedMap,IndexedMap>;
    Owner* owner=nullptr;
    Position pos{};

    BasicIterator(Owner* map,Position p):owner(map),pos(p) {}

  public:
    using iterator_concept=std::bidirectional_iterator_tag;
    using value_type=pair<const Key,T>;
    using difference_type=std::ptrdiff_t;
    using reference=conditional_t<Const,typename IndexedMap::const_reference,typename IndexedMap::reference>;
    // 旧来の InputIterator が求める値への変換は，コピー可能な場合に限る．
    using iterator_category=conditional_t<std::is_convertible_v<reference,value_type>,
                                          std::input_iterator_tag,void>;

    class Arrow {
      reference ref;

    public:
      explicit Arrow(reference value):ref(value) {}
      const reference* operator->() const { return std::addressof(ref); }
    };

    using pointer=Arrow;

    BasicIterator()=default;

    template<bool Other> requires (Const && !Other)
    BasicIterator(const BasicIterator<Other>& other):owner(other.owner),pos(other.pos) {}

    reference operator*() const {
      auto& e=owner->entry(pos);
      return {e.first,e.second};
    }

    pointer operator->() const { return pointer(operator*()); }

    BasicIterator& operator++(){
      if(++pos.j==std::ssize(owner->a[pos.i])){
        ++pos.i;
        pos.j=0;
      }
      return *this;
    }

    BasicIterator operator++(int){
      auto old=*this;
      ++*this;
      return old;
    }

    BasicIterator& operator--(){
      pos=owner->previous_pos(pos);
      return *this;
    }

    BasicIterator operator--(int){
      auto old=*this;
      --*this;
      return old;
    }

    template<bool Other>
    bool operator==(const BasicIterator<Other>& other) const {
      return owner==other.owner && pos==other.pos;
    }
  };

public:
  using iterator=BasicIterator<false>;
  using const_iterator=BasicIterator<true>;
  using reverse_iterator=std::reverse_iterator<iterator>;
  using const_reverse_iterator=std::reverse_iterator<const_iterator>;

  IndexedMap()=default;
  explicit IndexedMap(Compare comp):cmp(std::move(comp)) {}

  explicit IndexedMap(vc<Entry> v,Compare comp=Compare{}):cmp(std::move(comp)){
    if(v.empty()) return;
    auto before=[&](const Entry& x,const Entry& y){ return cmp(x.first,y.first); };
    std::stable_sort(nall(v),before);
    v.erase(std::unique(nall(v),[&](const Entry& x,const Entry& y){
      return !before(x,y) && !before(y,x);
    }),v.end());
    n=std::ssize(v);
    auto next=prepare_buckets(n);
    a.emplace_back(std::move(v));
    rebuild(next);
  }

  IndexedMap(const IndexedMap&)
    requires (std::is_copy_constructible_v<Entry> && std::is_copy_constructible_v<Compare>) = default;

  IndexedMap(IndexedMap&& other) noexcept(std::is_nothrow_copy_constructible_v<Compare>)
    requires std::is_copy_constructible_v<Compare>
    :cmp(other.cmp){
    take_buckets(other);
  }

  IndexedMap& operator=(const IndexedMap& other)
    requires (std::is_copy_constructible_v<Entry> && std::is_copy_assignable_v<Compare>){
    if(this==std::addressof(other)) return *this;
    auto next=other.a;
    clear();
    cmp=other.cmp;
    a=std::move(next);
    n=other.n;
    base=other.base;
    B=other.B;
    return *this;
  }

  IndexedMap& operator=(IndexedMap&& other) noexcept(std::is_nothrow_copy_assignable_v<Compare>)
    requires std::is_copy_assignable_v<Compare>{
    if(this==std::addressof(other)) return *this;
    clear();
    cmp=other.cmp;
    take_buckets(other);
    return *this;
  }

  ll size() const { return n; }
  bool empty() const { return n==0; }

  void clear() noexcept {
    vvc<Entry>().swap(a);
    n=0;
    base=MIN_BASE;
    B=initial_B();
  }

  T& operator[](const Key& x) requires std::default_initializable<T> {
    return subscript(x);
  }

  T& operator[](Key&& x) requires std::default_initializable<T> {
    return subscript(std::move(x));
  }

  T& at(const Key& x){
    auto p=find_pos(x);
    if(p==end_pos()) throw std::out_of_range("IndexedMap::at(): key not found");
    return entry(p).second;
  }

  const T& at(const Key& x) const {
    auto p=find_pos(x);
    if(p==end_pos()) throw std::out_of_range("IndexedMap::at(): key not found");
    return entry(p).second;
  }

  iterator find(const Key& x){ return {this,find_pos(x)}; }
  const_iterator find(const Key& x) const { return {this,find_pos(x)}; }
  bool contains(const Key& x) const { return find_pos(x)!=end_pos(); }
  ll count(const Key& x) const { return contains(x); }

  template<class U=T>
    requires std::is_constructible_v<Entry,const Key&,U&&>
  pair<iterator,bool> insert(const Key& x,U&& value){
    return insert_value<false>(x,std::forward<U>(value));
  }

  template<class U=T>
    requires std::is_constructible_v<Entry,Key&&,U&&>
  pair<iterator,bool> insert(Key&& x,U&& value){
    return insert_value<false>(std::move(x),std::forward<U>(value));
  }

  template<class U=T>
    requires (std::is_constructible_v<Entry,const Key&,U&&> && std::is_assignable_v<T&,U&&>)
  pair<iterator,bool> set(const Key& x,U&& value){
    return insert_value<true>(x,std::forward<U>(value));
  }

  template<class U=T>
    requires (std::is_constructible_v<Entry,Key&&,U&&> && std::is_assignable_v<T&,U&&>)
  pair<iterator,bool> set(Key&& x,U&& value){
    return insert_value<true>(std::move(x),std::forward<U>(value));
  }

private:
  template<class K>
  T& subscript(K&& x){
    auto p=bound_pos(x);
    if(!matches(p,x)){
      p=insert_new(p,std::piecewise_construct,
                   std::forward_as_tuple(std::forward<K>(x)),std::tuple<>{});
    }
    return entry(p).second;
  }

  template<bool Assign,class K,class U>
  pair<iterator,bool> insert_value(K&& x,U&& value){
    auto p=bound_pos(x);
    if(!matches(p,x)){
      return {{this,insert_new(p,std::forward<K>(x),std::forward<U>(value))},true};
    }
    if constexpr(Assign){
      auto& dest=entry(p).second;
      if constexpr(std::is_same_v<std::remove_cvref_t<U>,T>){
        if(std::addressof(dest)==std::addressof(value)) return {{this,p},false};
      }
      dest=std::forward<U>(value);
    }
    return {{this,p},false};
  }

public:
  bool erase(const Key& x){
    auto p=find_pos(x);
    if(p==end_pos()) return false;
    erase_pos(p);
    return true;
  }

  void erase_at(ll k){ erase_pos(index_pos(k)); }
  Entry pop(ll k){ return erase_pos<true>(index_pos(k)); }

  Entry pop_min(){
    assert(n>0 && "IndexedMap: empty map");
    return erase_pos<true>({});
  }

  Entry pop_max(){ return erase_pos<true>(last_pos()); }

  reference at_index(ll k){ return *iterator(this,index_pos(k)); }
  const_reference at_index(ll k) const { return *const_iterator(this,index_pos(k)); }

  ll operator()(const Key& x) const {
    auto p=bound_pos(x);
    assert(matches(p,x) && "IndexedMap: key not found");
    return rank_of(p);
  }

  ll lower_bound(const Key& x) const { return rank_of(bound_pos(x)); }
  ll upper_bound(const Key& x) const { return rank_of(bound_pos<true>(x)); }

  pair<ll,ll> equal_range(const Key& x) const {
    auto p=bound_pos(x);
    ll k=rank_of(p);
    return {k,k+matches(p,x)};
  }

  ll count(const Key& l,const Key& r) const {
    assert(!cmp(r,l) && "IndexedMap: invalid range");
    return lower_bound(r)-lower_bound(l);
  }

  reference min(){
    assert(n>0 && "IndexedMap: empty map");
    return *begin();
  }

  const_reference min() const {
    assert(n>0 && "IndexedMap: empty map");
    return *begin();
  }

  reference max(){ return *iterator(this,last_pos()); }
  const_reference max() const { return *const_iterator(this,last_pos()); }

  iterator lt(const Key& x){ return {this,predecessor(bound_pos(x))}; }
  const_iterator lt(const Key& x) const { return {this,predecessor(bound_pos(x))}; }
  iterator le(const Key& x){ return {this,predecessor(bound_pos<true>(x))}; }
  const_iterator le(const Key& x) const { return {this,predecessor(bound_pos<true>(x))}; }
  iterator gt(const Key& x){ return {this,bound_pos<true>(x)}; }
  const_iterator gt(const Key& x) const { return {this,bound_pos<true>(x)}; }
  iterator ge(const Key& x){ return {this,bound_pos(x)}; }
  const_iterator ge(const Key& x) const { return {this,bound_pos(x)}; }

  iterator begin(){ return {this,{}}; }
  const_iterator begin() const { return {this,{}}; }
  const_iterator cbegin() const { return begin(); }
  iterator end(){ return {this,end_pos()}; }
  const_iterator end() const { return {this,end_pos()}; }
  const_iterator cend() const { return end(); }

  reverse_iterator rbegin(){ return reverse_iterator(end()); }
  const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
  const_reverse_iterator crbegin() const { return rbegin(); }
  reverse_iterator rend(){ return reverse_iterator(begin()); }
  const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }
  const_reverse_iterator crend() const { return rend(); }
};

template<class Key,class T,class Compare=less<Key>>
using idx_map=IndexedMap<Key,T,Compare>;

template<class Key,class T,class Compare=less<Key>>
using indexed_map=IndexedMap<Key,T,Compare>;
