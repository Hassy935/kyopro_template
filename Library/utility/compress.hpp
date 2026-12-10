#pragma once
#include <Library/core/common_setting.hpp>

template<class T, bool AutoBuild=true>
class compress {
  mutable vector<T> xs;
  mutable bool built=true;

  void ensure_built() const {
    if constexpr(AutoBuild) build();
    else assert(built && "compress::ensure_built: call build() before querying");
  }

  // v が xs 自身でも，追加前の範囲だけを再確保に耐える添字で読む．
  void add_prefix(const vector<T>& v, size_t n) {
    for(size_t i=0; i<n; ++i) add(v[i]);
  }

  // 最初の追加で後続引数が無効になる前に，要素はコピーし，配列は長さを固定する．
  auto defer_add(const T& x) {
    return [this,x]{ add(x); };
  }

  template<class A> requires same_as<A,vector<T>>
  auto defer_add(const A& v) {
    return [this,&v,n=v.size()]{ add_prefix(v,n); };
  }

public:
  compress() = default;

  explicit compress(const vector<T>& v) : xs(v), built(v.empty()) {
    if constexpr(!AutoBuild) build();
  }

  void build() const {
    if(built) return;
    sort(nall(xs));
    xs.erase(unique(nall(xs)),xs.end());
    built=true;
  }

  void add(const T& x) {
    bool ordered=built;
    if(built && !xs.empty()) {
      if(xs.back()==x) return;
      ordered=xs.back()<x;
    }
    xs.push_back(x);
    built=ordered;
  }

  template<class A> requires same_as<A,vector<T>>
  void add(const A& v) { add_prefix(v,v.size()); }

  template<class First=T, class Second, class... Rest>
  void add(const First& first, const Second& second, const Rest&... rest) {
    auto append_all=[](auto&&... append){ (append(),...); };
    append_all(defer_add(first),defer_add(second),defer_add(rest)...);
  }

  void push_back(const T& x) {
    assert(built && "compress::push_back: call build() before appending");
    if(!xs.empty()) {
      assert(!(x<xs.back()) && "compress::push_back: value is below the maximum");
      if(xs.back()==x) return;
    }
    xs.push_back(x);
  }

  bool is_built() const { return built; }
  bool empty() const { return xs.empty(); }

  void reserve(ll n) {
    assert(n>=0 && "compress::reserve: negative capacity");
    xs.reserve(n);
  }

  void clear() {
    xs.clear();
    built=true;
  }

  ll size() const {
    ensure_built();
    return ssize(xs);
  }

  ll lower_bound_index(const T& x) const {
    ensure_built();
    return lower_bound(xs.cbegin(),xs.cend(),x)-xs.cbegin();
  }

  ll upper_bound_index(const T& x) const {
    ensure_built();
    return upper_bound(xs.cbegin(),xs.cend(),x)-xs.cbegin();
  }

  ll get(const T& x) const {
    ll i=lower_bound_index(x);
    assert((i<ssize(xs) && xs[i]==x) && "compress::get: value is not registered");
    return i;
  }

  ll operator()(const T& x) const { return get(x); }

  bool contains(const T& x) const {
    ll i=lower_bound_index(x);
    return i<ssize(xs) && xs[i]==x;
  }

  typename vector<T>::const_reference operator[](ll i) const {
    ensure_built();
    assert((0<=i && i<ssize(xs)) && "compress::operator[]: index out of range");
    return xs[i];
  }

  typename vector<T>::const_reference front() const {
    ensure_built();
    assert(!xs.empty() && "compress::front: empty set");
    return xs.front();
  }

  typename vector<T>::const_reference back() const {
    ensure_built();
    assert(!xs.empty() && "compress::back: empty set");
    return xs.back();
  }

  typename vector<T>::const_iterator begin() const { return values().cbegin(); }
  typename vector<T>::const_iterator end() const { return values().cend(); }

  const vector<T>& values() const {
    ensure_built();
    return xs;
  }
};
