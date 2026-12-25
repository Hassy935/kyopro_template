#include <Library/data_structure/indexed_set.hpp>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <optional>
#include <random>
#include <set>
#include <tuple>
#include <type_traits>
#include <vector>

namespace indexed_set_test {
using I = long long;
constexpr unsigned seed = 0x17A7BEEF;
std::mt19937 rng(seed);
const char* phase = "initial";
I step = -1;
void check(bool ok, const char* msg) {
  if (!ok) {
    std::cerr << "FAIL: " << phase << " step=" << step
              << " seed=" << seed << ": " << msg << '\n';
    std::exit(1);
  }
}
#define IDX_CHECK(...) check((__VA_ARGS__), #__VA_ARGS__)

// std::set / std::multiset の反復順序を正解とする。
template<class C, class R>
void verify(const C& st, const R& ref, const typename R::value_type& x, bool full) {
  using T = typename R::value_type;
  IDX_CHECK(st.size() == std::ssize(ref));
  IDX_CHECK(st.empty() == ref.empty());
  auto lo = ref.lower_bound(x), hi = ref.upper_bound(x);
  I l = std::distance(ref.begin(), lo), r = std::distance(ref.begin(), hi);
  IDX_CHECK(st.contains(x) == (l != r));
  IDX_CHECK(st.count(x) == r-l);
  IDX_CHECK(st.lower_bound(x) == l);
  IDX_CHECK(st.upper_bound(x) == r);
  IDX_CHECK(st.equal_range(x) == std::pair<I,I>{l,r});
  auto next = [&](auto it) -> std::optional<T> {
    if (it == ref.end()) return std::nullopt;
    return *it;
  };
  auto prev = [&](auto it) -> std::optional<T> {
    if (it == ref.begin()) return std::nullopt;
    return *std::prev(it);
  };
  IDX_CHECK(st.lt(x) == prev(lo));
  IDX_CHECK(st.le(x) == prev(hi));
  IDX_CHECK(st.gt(x) == next(hi));
  IDX_CHECK(st.ge(x) == next(lo));
  if (l != r) IDX_CHECK(st(x) == l);
  if (!ref.empty()) {
    IDX_CHECK(st.min() == *ref.begin());
    IDX_CHECK(st.max() == *ref.rbegin());
    I k = rng() % ref.size();
    IDX_CHECK(st[k] == *std::next(ref.begin(), k));
    auto it = st.end();
    IDX_CHECK(*(--it) == *ref.rbegin());
  }
  if (full) {
    IDX_CHECK(std::equal(st.begin(),st.end(),ref.begin(),ref.end()));
    IDX_CHECK(std::equal(st.rbegin(),st.rend(),ref.rbegin(),ref.rend()));
    I k = 0;
    for (auto it = st.begin(); it != st.end();) {
      auto old = it++;
      IDX_CHECK(*old == st[k]);
      ++k;
    }
    IDX_CHECK(k == st.size());
    auto it = st.end();
    for (auto rt = ref.rbegin(); rt != ref.rend(); ++rt) {
      auto old = it--;
      IDX_CHECK(*it == *rt);
      auto forward = it;
      IDX_CHECK(++forward == old);
    }
    IDX_CHECK(it == st.begin());
  }
}

template<bool Multi, class Compare>
void random_test(Compare cmp) {
  using C = IndexedSetBase<I,Compare,Multi>;
  using R = std::conditional_t<Multi,std::multiset<I,Compare>,std::set<I,Compare>>;
  std::vector<I> v;
  for (I k=0;k<257;++k) v.push_back(I(rng()%101)-50);
  C st(v,cmp);
  R ref(v.begin(),v.end(),cmp);
  verify(st,ref,0,true);
  for (step=0;step<30000;++step) {
    I x=I(rng()%301)-150;
    if (step%2000 == 1999) {
      st.clear(); ref.clear();
    } else switch (rng()%12) {
      case 0: case 1: case 2:
        if constexpr(Multi) { IDX_CHECK(st.insert(x)); ref.insert(x); }
        else { IDX_CHECK(st.insert(x)==ref.insert(x).second); }
        break;
      case 3: {
        auto it=ref.find(x);
        bool found=it!=ref.end();
        if constexpr(Multi) { IDX_CHECK(st.erase_one(x)==found); }
        else { IDX_CHECK(st.erase(x)==found); }
        if(found) ref.erase(it);
        break;
      }
      case 4:
        if constexpr(Multi) {
          I k=rng()%40;
          IDX_CHECK(st.insert(x,k)==k);
          for(I j=0;j<k;++j) ref.insert(x);
        } else { IDX_CHECK(st.insert(x)==ref.insert(x).second); }
        break;
      case 5:
        if constexpr(Multi) {
          I k=rng()%50, cnt=0;
          auto it=ref.lower_bound(x);
          while(cnt<k && it!=ref.end() && !cmp(x,*it)) {
            it=ref.erase(it); ++cnt;
          }
          IDX_CHECK(st.erase_many(x,k)==cnt);
        } else { IDX_CHECK(st.erase(x)==(ref.erase(x)!=0)); }
        break;
      case 6:
        if constexpr(Multi) { IDX_CHECK(st.erase_all(x)==I(ref.erase(x))); }
        else { IDX_CHECK(st.erase(x)==(ref.erase(x)!=0)); }
        break;
      case 7: case 8:
        if(!ref.empty()) {
          I k=rng()%ref.size();
          auto it=std::next(ref.begin(),k);
          if(step%2) { IDX_CHECK(st.pop(k)==*it); }
          else st.erase_at(k);
          ref.erase(it);
        }
        break;
      case 9:
        if(!ref.empty()) { IDX_CHECK(st.pop_min()==*ref.begin()); ref.erase(ref.begin()); }
        break;
      case 10:
        if(!ref.empty()) { IDX_CHECK(st.pop_max()==*ref.rbegin()); ref.erase(std::prev(ref.end())); }
        break;
      case 11: break;
    }
    I y=I(rng()%401)-200, z=x;
    if(cmp(y,z)) std::swap(y,z);
    IDX_CHECK(st.count(z,y)==std::distance(ref.lower_bound(z),ref.lower_bound(y)));
    verify(st,ref,x,step%97==0);
  }
  verify(st,ref,0,true);
}

void bulk_and_rebuild() {
  IndexedMultiset<I> st;
  std::multiset<I> ref;
  verify(st,ref,0,true);
  IDX_CHECK(st.insert(0,0)==0);
  IDX_CHECK(st.erase_many(0,0)==0);
  IDX_CHECK(st.erase_all(0)==0);
  // 同値要素を多数のバケットに分散させる。
  for (I x : {-1,0,1}) {
    IDX_CHECK(st.insert(x,2048)==2048);
    for(I j=0;j<2048;++j) ref.insert(x);
  }
  for (I x : {-2,-1,0,1,2}) verify(st,ref,x,true);
  for (I k : {1,63,64,65,511,1024,10000}) {
    I cnt=std::min<I>(k,ref.count(0));
    auto it=ref.lower_bound(0);
    ref.erase(it,std::next(it,cnt));
    IDX_CHECK(st.erase_many(0,k)==cnt);
    verify(st,ref,0,true);
  }
  IDX_CHECK(st.erase_all(-1)==I(ref.erase(-1)));
  IDX_CHECK(st.erase_all(1)==I(ref.erase(1)));
  verify(st,ref,0,true);
  // 単一要素の連続挿入、縮小、再利用。昇順/降順で端の分割を誘発。
  IndexedSet<I> unique;
  std::set<I> oracle;
  for(I round=0;round<2;++round) {
    for(I k=0;k<4096;++k) {
      I x=round ? -k : k;
      IDX_CHECK(unique.insert(x)); oracle.insert(x);
      if(k%127==0) verify(unique,oracle,x,false);
    }
    verify(unique,oracle,0,true);
    while(!oracle.empty()) {
      I x=round ? *oracle.rbegin() : *oracle.begin();
      IDX_CHECK((round ? unique.pop_max() : unique.pop_min())==x);
      oracle.erase(x);
      if(oracle.size()%127==0) verify(unique,oracle,x,false);
    }
    verify(unique,oracle,0,true);
  }
}

// 比較上は同値でも実際の値が異なる場合の安定順序。
struct KeyCompare {
  bool descending;
  KeyCompare()=delete;
  explicit KeyCompare(bool d):descending(d) {}
  bool operator()(const std::pair<I,I>& a,const std::pair<I,I>& b) const {
    return descending ? a.first>b.first : a.first<b.first;
  }
};
void equivalent_keys() {
  using P=std::pair<I,I>;
  KeyCompare cmp(true);
  std::vector<P> v;
  for(I j=0;j<512;++j) v.emplace_back(j%3,j);
  IndexedMultiset<P,KeyCompare> st(v,cmp);
  std::multiset<P,KeyCompare> ref(v.begin(),v.end(),cmp);
  verify(st,ref,P{1,-1},true);
  auto sorted_v=v;
  std::stable_sort(sorted_v.begin(),sorted_v.end(),cmp);
  IndexedMultiset<P,KeyCompare> sorted(sorted_v,cmp);
  verify(sorted,ref,P{1,-1},true);
  for(I j=512;j<1024;++j) { P x{1,j}; IDX_CHECK(st.insert(x)); ref.insert(x); }
  IDX_CHECK(st.insert(P{1,2048},128)==128);
  for(I j=0;j<128;++j) ref.insert(P{1,2048});
  verify(st,ref,P{1,-1},true);
  IDX_CHECK(st.erase_one(P{1,-1})); ref.erase(ref.lower_bound(P{1,-1}));
  IDX_CHECK(st.erase_many(P{1,-1},300)==300);
  auto it=ref.lower_bound(P{1,-1}); ref.erase(it,std::next(it,300));
  verify(st,ref,P{1,-1},true);
  auto sit=st.begin(); IDX_CHECK(sit->first==ref.begin()->first);
  for(auto [x,y]:st) { (void)x; (void)y; }
  IDX_CHECK(st.erase_all(P{1,-1})==I(ref.erase(P{1,-1})));
  verify(st,ref,P{1,-1},true);
  IndexedSet<P,KeyCompare> unique(cmp);
  IDX_CHECK(unique.insert(P{1,10}));
  IDX_CHECK(!unique.insert(P{1,20}));
  IDX_CHECK(unique.contains(P{1,99}));
  IDX_CHECK(unique[0]==P(1,10));
  IDX_CHECK(unique.erase(P{1,99}));
  IDX_CHECK(unique.empty());
  // set の一括構築でどの同値要素が残るかは規定しない。
  IndexedSet<P,KeyCompare> built(v,cmp);
  IDX_CHECK(built.size()==3);
  IDX_CHECK(built[0].first==2 && built[1].first==1 && built[2].first==0);
}

void types_and_iterators() {
  static_assert(std::bidirectional_iterator<IndexedSet<I>::iterator>);
  static_assert(std::bidirectional_iterator<IndexedMultiset<bool>::iterator>);
  static_assert(std::is_same_v<idx_set<I>,IndexedSet<I>>);
  static_assert(std::is_same_v<idx_multiset<I>,IndexedMultiset<I>>);
  static_assert(std::is_same_v<indexed_set<I>,IndexedSet<I>>);
  static_assert(std::is_same_v<indexed_multiset<I>,IndexedMultiset<I>>);
  static_assert(std::is_same_v<indexed_set<I,std::greater<I>>,IndexedSet<I,std::greater<I>>>);
  static_assert(std::is_same_v<indexed_multiset<I,std::greater<I>>,IndexedMultiset<I,std::greater<I>>>);
  indexed_set<I> values;
  IDX_CHECK(values.insert(2) && values.insert(1) && !values.insert(2));
  IDX_CHECK(values[0]==1 && values.erase(2) && !values.contains(2));
  indexed_multiset<I,std::greater<I>> duplicates(std::greater<I>{});
  IDX_CHECK(duplicates.insert(1,2)==2 && duplicates.insert(3));
  IDX_CHECK(duplicates[0]==3 && duplicates.count(1)==2);
  IDX_CHECK(duplicates.erase_one(1) && duplicates.count(1)==1);
  IndexedMultiset<bool> st(std::vector<bool>{true,false,true});
  std::multiset<bool> ref{true,false,true};
  verify(st,ref,false,true);
  IDX_CHECK(st.insert(false,64)==64);
  for(I j=0;j<64;++j) ref.insert(false);
  verify(st,ref,true,true);
  IDX_CHECK(st.erase_all(false)==I(ref.erase(false)));
  verify(st,ref,true,true);
  IndexedSet<std::tuple<I,I,I>> tuples;
  IDX_CHECK(tuples.insert({1,2,3}));
  IDX_CHECK(tuples.insert({0,9,8}));
  auto [x,y,z]=*tuples.begin();
  IDX_CHECK(x==0 && y==9 && z==8);
  auto copy=tuples;
  IDX_CHECK(copy.pop_min()==std::tuple<I,I,I>{0,9,8});
  IDX_CHECK(tuples.size()==2 && copy.size()==1);
}
// 比較関数の内部状態で順序と同値性の両方を変える．
struct StatefulCompare {
  int mode;
  bool operator()(const std::pair<I,I>& a,const std::pair<I,I>& b) const {
    if(mode==0) return a.first<b.first;
    if(mode==1) return a.first>b.first;
    if(mode==2) return a<b;
    return a.second<b.second;
  }
};

template<bool Multi,class T,class Compare>
void merge_case(const std::vector<T>& a,const std::vector<T>& b,Compare acmp,Compare bcmp) {
  using C=IndexedSetBase<T,Compare,Multi>;
  using R=std::conditional_t<Multi,std::multiset<T,Compare>,std::set<T,Compare>>;
  C dst(a,acmp),src(b,bcmp);
  // 構築時の set の代表値は実装に依存するため，構築済みの値から参照を作る．
  R expected(dst.begin(),dst.end(),acmp),remaining(src.begin(),src.end(),bcmp);
  for(auto it=remaining.begin();it!=remaining.end();){
    if constexpr(Multi){
      expected.insert(*it);
      it=remaining.erase(it);
    }else if(expected.insert(*it).second) it=remaining.erase(it);
    else ++it;
  }
  dst.merge(src);
  T probe=a.empty() ? (b.empty() ? T{} : b.front()) : a.front();
  verify(dst,expected,probe,true);
  verify(src,remaining,probe,true);
  dst.merge(dst);
  src.merge(src);
  verify(dst,expected,probe,true);
  verify(src,remaining,probe,true);
  // 再利用してキャッシュやバケットを確認する．
  dst.insert(probe); expected.insert(probe);
  src.insert(probe); remaining.insert(probe);
  verify(dst,expected,probe,true);
  verify(src,remaining,probe,true);
}

template<bool Multi,class T,class Compare,class Generate>
void filter_and_merge_random(Compare cmp,Generate generate) {
  using C=IndexedSetBase<T,Compare,Multi>;
  using R=std::conditional_t<Multi,std::multiset<T,Compare>,std::set<T,Compare>>;
  C st(cmp);
  R ref(cmp);
  for(step=0;step<240;++step){
    std::vector<T> v;
    for(I j=0,m=I(rng()%250)+50;j<m;++j) v.push_back(generate());
    if(step%2==0) std::stable_sort(v.begin(),v.end(),cmp);
    C src(v,cmp);
    R remaining(src.begin(),src.end(),cmp);
    for(auto it=remaining.begin();it!=remaining.end();){
      if constexpr(Multi){ ref.insert(*it); it=remaining.erase(it); }
      else if(ref.insert(*it).second) it=remaining.erase(it);
      else ++it;
    }
    st.merge(src);
    T probe=generate();
    verify(src,remaining,probe,true);
    verify(st,ref,probe,true);
    const I old=st.size();
    I calls=0;
    // 比較順の位置だけを基準として削除し，各要素が1回ずつ渡ることも確認する．
    I divisor=step%5==0 ? 1 : 7;
    auto ri=ref.begin();
    auto pred=[&](const T& x){
      IDX_CHECK(x==*ri);
      ++ri;
      return ++calls%divisor==0;
    };
    if(step%5==1){
      IDX_CHECK(st.erase_if([&](const T&){ ++calls; return false; })==0);
    }else{
      IDX_CHECK(st.erase_if(pred)==old/divisor);
      I index=0;
      for(auto it=ref.begin();it!=ref.end();){
        if(++index%divisor==0) it=ref.erase(it);
        else ++it;
      }
    }
    IDX_CHECK(calls==old);
    verify(st,ref,probe,true);
    if(!ref.empty()){
      I k=step%2 ? I(ref.size())-1 : 0;
      auto it=std::next(ref.begin(),k);
      IDX_CHECK(st.pop(k)==*it);
      ref.erase(it);
    }
  }
}

struct ModCompare {
  I modulus;
  bool descending;
  bool operator()(I a,I b) const {
    return descending ? a%modulus>b%modulus : a%modulus<b%modulus;
  }
};

template<bool Multi>
void new_operations(){
  using P=std::pair<I,I>;
  std::vector<P> a,b;
  for(I i=0;i<512;++i){
    a.emplace_back(i%13,i);
    b.emplace_back(i%17,1000+i);
  }
  for(int mode=0;mode<4;++mode){
    merge_case<Multi>(a,b,StatefulCompare{0},StatefulCompare{mode});
    merge_case<Multi>(a,std::vector<P>{b.front()},StatefulCompare{0},StatefulCompare{mode});
    merge_case<Multi>(std::vector<P>{},b,StatefulCompare{0},StatefulCompare{mode});
    merge_case<Multi>(a,std::vector<P>{},StatefulCompare{0},StatefulCompare{mode});
  }
  merge_case<Multi>(std::vector<P>{},std::vector<P>{},StatefulCompare{0},StatefulCompare{1});
  merge_case<Multi>(std::vector<bool>{true,false,true},std::vector<bool>(300,false),
                    std::less<bool>{},std::less<bool>{});
  std::vector<I> values(1024);
  std::iota(values.begin(),values.end(),0);
  auto reversed=values;
  std::reverse(reversed.begin(),reversed.end());
  merge_case<Multi>(values,reversed,ModCompare{31,false},ModCompare{19,true});
  merge_case<Multi>(values,reversed,ModCompare{31,false},ModCompare{31,false});
  filter_and_merge_random<Multi,I>(std::greater<I>{},[]{return I(rng()%500);});
  filter_and_merge_random<Multi,I>(ModCompare{31,true},[]{return I(rng()%500);});
  filter_and_merge_random<Multi,P>(StatefulCompare{0},[]{return P{I(rng()%30),I(rng())};});
  using Triple=std::tuple<I,I,I>;
  filter_and_merge_random<Multi,Triple>(std::less<Triple>{},[]{
    return Triple{I(rng()%20),I(rng()%5),I(rng()%5)};
  });
  filter_and_merge_random<Multi,bool>(std::less<bool>{},[]{return bool(rng()%2);});
}

// 転送元ごとに計測し，既存要素の再配置を引数の転送に数えない．
struct Probe {
  int value;
  mutable int copies=0;
  int moves=0;
  explicit Probe(int x):value(x){}
  Probe(const Probe& x):value(x.value){ ++x.copies; }
  Probe(Probe&& x) noexcept:value(x.value){ ++x.moves; }
  Probe& operator=(const Probe& x){ value=x.value; ++x.copies; return *this; }
  Probe& operator=(Probe&& x) noexcept { value=x.value; ++x.moves; return *this; }
  bool operator<(const Probe& x) const { return value/10<x.value/10; }
};

template<bool Multi>
void insert_arguments(){
  IndexedSetBase<Probe,std::less<Probe>,Multi> st;
  for(int i=0;i<256;++i){
    Probe x(10*i);
    IDX_CHECK(st.insert(std::move(x)));
    IDX_CHECK(x.copies==0 && x.moves==1);
  }
  for(int i=0;i<256;++i) IDX_CHECK(st[i].value==10*i);
  Probe equivalent(1275);
  IDX_CHECK(st.insert(std::move(equivalent))==Multi);
  IDX_CHECK(equivalent.copies==0 && equivalent.moves==int(Multi));
  IDX_CHECK(st[127].value==1270);
  if constexpr(Multi) IDX_CHECK(st[128].value==1275);
  st.clear();
  Probe x(30);
  IDX_CHECK(st.insert(x) && x.copies==1 && x.moves==0);
  IDX_CHECK(st.insert(Probe(10)) && st[0].value==10);
}

template<bool Move>
void movable_values(){
  using P=std::pair<I,std::string>;
  auto cmp=[](const P& a,const P& b){ return a.first<b.first; };
  IndexedMultiset<P,decltype(cmp)> st(cmp);
  std::multiset<P,decltype(cmp)> ref(cmp);
  // 文字列のムーブにより移動元の値が変化する型で各更新経路を検査する．
  for(I i=0;i<2048;++i){
    P x{i%11,std::to_string(i)+std::string(64,'x')};
    ref.insert(x);
    if constexpr(Move) st.insert(std::move(x));
    else st.insert(x);
  }
  P x{3,std::string(64,'z')};
  st.insert(x,350);
  for(I i=0;i<350;++i) ref.insert(x);
  verify(st,ref,x,true);
  IDX_CHECK(st.erase_many(x,299)==299);
  auto it=ref.lower_bound(x);
  ref.erase(it,std::next(it,299));
  verify(st,ref,x,true);
  std::vector<P> source(ref.begin(),ref.end());
  merge_case<true>(source,source,cmp,cmp);
  merge_case<false>(source,source,cmp,cmp);
  while(!ref.empty()){
    I k=I(rng()%ref.size());
    auto ri=std::next(ref.begin(),k);
    IDX_CHECK(st.pop(k)==*ri);
    ref.erase(ri);
    if(ref.size()%113==0) verify(st,ref,x,true);
  }
}

#undef IDX_CHECK
} // namespace indexed_set_test

int main() {
  using namespace indexed_set_test;
  phase="bulk and rebuild"; bulk_and_rebuild();
  phase="set ascending"; random_test<false>(std::less<I>{});
  phase="set descending"; random_test<false>(std::greater<I>{});
  phase="multiset ascending"; random_test<true>(std::less<I>{});
  phase="multiset descending"; random_test<true>(std::greater<I>{});
  step=-1;
  phase="equivalent keys"; equivalent_keys();
  phase="types and iterators"; types_and_iterators();
  phase="set filter and merge"; new_operations<false>();
  phase="multiset filter and merge"; new_operations<true>();
  phase="insert arguments"; insert_arguments<false>(); insert_arguments<true>();
  phase="movable values"; movable_values<false>(); movable_values<true>();
  std::cout << "IndexedSet / IndexedMultiset: all tests passed (seed=" << seed << ")\n";
}
