#include <Library/data_structure/indexed_map.hpp>
#include <concepts>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace indexed_map_test {

constexpr unsigned seed=0x3AC68019;
const char* phase="initial";
ll step=-1;

void check(bool ok,const char* condition){
  if(ok) return;
  std::cerr << "FAIL: " << phase << " step=" << step
            << " seed=" << seed << ": " << condition << '\n';
  std::exit(1);
}
#define MAP_CHECK(...) check((__VA_ARGS__),#__VA_ARGS__)

template<class M,class R,class I,class J>
void verify_position(M& mp,const R& ref,I it,J expected){
  MAP_CHECK((it==mp.end())==(expected==ref.end()));
  if(expected==ref.end()) return;
  MAP_CHECK(it->first==expected->first && it->second==expected->second);
}

template<class M,class R>
void verify_query(M& mp,const R& ref,ll x){
  const auto& ro=std::as_const(mp);
  auto lo=ref.lower_bound(x),hi=ref.upper_bound(x),match=ref.find(x);
  auto prev=[&](auto it){ return it==ref.begin() ? ref.end() : std::prev(it); };
  ll l=std::distance(ref.begin(),lo),r=std::distance(ref.begin(),hi);
  MAP_CHECK(mp.size()==std::ssize(ref) && mp.empty()==ref.empty());
  MAP_CHECK(ro.contains(x)==(match!=ref.end()) && ro.count(x)==r-l);
  MAP_CHECK(ro.lower_bound(x)==l && ro.upper_bound(x)==r);
  MAP_CHECK(ro.equal_range(x)==std::pair<ll,ll>{l,r});
  verify_position(mp,ref,mp.find(x),match);
  verify_position(ro,ref,ro.find(x),match);
  verify_position(mp,ref,mp.lt(x),prev(lo));
  verify_position(ro,ref,ro.lt(x),prev(lo));
  verify_position(mp,ref,mp.le(x),prev(hi));
  verify_position(ro,ref,ro.le(x),prev(hi));
  verify_position(mp,ref,mp.gt(x),hi);
  verify_position(ro,ref,ro.gt(x),hi);
  verify_position(mp,ref,mp.ge(x),lo);
  verify_position(ro,ref,ro.ge(x),lo);
  if(match!=ref.end()){
    MAP_CHECK(ro(x)==l);
    MAP_CHECK(ro.at(x)==match->second && mp.at(x)==match->second);
    MAP_CHECK(&mp.at(x)==&mp.find(x)->second);
  }
}

template<class M,class R>
void verify_order(M& mp,const R& ref){
  const auto& ro=std::as_const(mp);
  auto it=mp.begin();
  auto ci=ro.cbegin();
  auto ri=mp.rbegin();
  auto cr=ro.crbegin();
  auto expected=ref.begin();
  auto reversed=ref.rbegin();
  ll k=0;
  while(expected!=ref.end()){
    verify_position(mp,ref,it,expected);
    verify_position(ro,ref,ci,expected);
    MAP_CHECK(mp.at_index(k).first==expected->first);
    MAP_CHECK(&mp.at_index(k).second==&it->second);
    MAP_CHECK(ro.at_index(k).first==expected->first && ro.at_index(k).second==expected->second);

    MAP_CHECK(ri!=mp.rend() && cr!=ro.crend());
    MAP_CHECK(ri->first==reversed->first && ri->second==reversed->second);
    MAP_CHECK(cr->first==reversed->first && cr->second==reversed->second);
    ++it;
    ++ci;
    ++ri;
    ++cr;
    ++expected;
    ++reversed;
    ++k;
  }
  MAP_CHECK(it==mp.end() && ci==ro.cend() && ri==mp.rend() && cr==ro.crend());
  MAP_CHECK(k==mp.size());
  if(!ref.empty()){
    MAP_CHECK(mp.min().first==ref.begin()->first && mp.min().second==ref.begin()->second);
    MAP_CHECK(ro.min().first==ref.begin()->first && ro.min().second==ref.begin()->second);
    MAP_CHECK(mp.max().first==ref.rbegin()->first && mp.max().second==ref.rbegin()->second);
    MAP_CHECK(ro.max().first==ref.rbegin()->first && ro.max().second==ref.rbegin()->second);
  }
}

template<class M>
void verify_missing_at(M& mp,ll x){
  bool caught=false;
  try { (void)mp.at(x); }
  catch(const std::out_of_range&){ caught=true; }
  MAP_CHECK(caught);
}

void empty_and_single(){
  IndexedMap<ll,ll> mp;
  std::map<ll,ll> ref;
  verify_query(mp,ref,0);
  verify_order(mp,ref);
  verify_missing_at(mp,44);
  verify_missing_at(std::as_const(mp),44);
  MAP_CHECK(!mp.erase(44));
  MAP_CHECK(mp.count(1,2)==0);
  mp.clear();

  MAP_CHECK(mp[44]==0);
  ref[44]=0;
  MAP_CHECK(!mp.contains(0) && mp.at_index(0).first==44);
  verify_order(mp,ref);
  for(ll x:{0,44,100}) verify_query(mp,ref,x);
  MAP_CHECK(mp.pop_min()==std::pair<ll,ll>{44,0});
  MAP_CHECK(mp.empty() && mp.begin()==mp.end());
  MAP_CHECK(mp.insert(44,3).second);
  MAP_CHECK(mp.erase(44) && mp.empty());
  MAP_CHECK(mp.insert(-3,9).second);
  mp.clear();
  MAP_CHECK(mp.empty() && mp.set(6,12).first->second==12);
  MAP_CHECK(mp.pop_max()==std::pair<ll,ll>{6,12});
  MAP_CHECK(mp.empty());
}

template<class Compare>
void random_test(Compare cmp){
  std::mt19937 rng(seed);
  auto next_key=[&]{ return ll(rng()%513)-256; };
  IndexedMap<ll,ll,Compare> mp(cmp);
  std::map<ll,ll,Compare> ref(cmp);
  for(step=0;step<25'000;++step){
    ll x=next_key(),v=rng();
    if(step%4000==3999){
      mp.clear();
      ref.clear();
    }else switch(rng()%16){
      case 0: case 1: case 2: {
        auto expected=ref.insert({x,v});
        auto [it,added]=mp.insert(x,v);
        MAP_CHECK(added==expected.second);
        verify_position(mp,ref,it,expected.first);
        break;
      }
      case 3: case 4: case 5: {
        auto expected=ref.insert_or_assign(x,v);
        auto [it,added]=mp.set(x,v);
        MAP_CHECK(added==expected.second);
        verify_position(mp,ref,it,expected.first);
        break;
      }
      case 6: case 7:
        MAP_CHECK(mp[x]==ref[x]);
        mp[x]=ref[x]=v;
        break;
      case 8: case 9:
        MAP_CHECK(mp.erase(x)==(ref.erase(x)!=0));
        break;
      case 10: case 11: case 12:
        if(!ref.empty()){
          ll k=rng()%ref.size();
          auto expected=std::next(ref.begin(),k);
          if(step%2) MAP_CHECK(mp.pop(k)==std::pair<ll,ll>{expected->first,expected->second});
          else mp.erase_at(k);
          ref.erase(expected);
        }
        break;
      case 13:
        if(!ref.empty()){
          auto expected=ref.begin();
          MAP_CHECK(mp.pop_min()==std::pair<ll,ll>{expected->first,expected->second});
          ref.erase(expected);
        }
        break;
      case 14:
        if(!ref.empty()){
          auto expected=std::prev(ref.end());
          MAP_CHECK(mp.pop_max()==std::pair<ll,ll>{expected->first,expected->second});
          ref.erase(expected);
        }
        break;
      case 15:
        if(ref.contains(x)) mp.at(x)=ref.at(x)=v;
        break;
    }
    ll y=next_key(),z=x;
    if(cmp(y,z)) std::swap(y,z);
    MAP_CHECK(mp.count(z,y)==std::distance(ref.lower_bound(z),ref.lower_bound(y)));
    verify_query(mp,ref,x);
    verify_query(mp,ref,next_key());
    if(step%127==0) verify_order(mp,ref);
  }
  verify_order(mp,ref);
}

void rebuild_paths(){
  IndexedMap<ll,ll> mp;
  std::map<ll,ll> ref;
  for(ll sign:{1,-1}){
    for(step=0;step<1024;++step){
      ll x=sign*step;
      ll value=1000+step;
      ref[x]=value;
      switch(step%3){
        case 0: {
          auto [it,added]=mp.insert(x,value);
          MAP_CHECK(added);
          verify_position(mp,ref,it,ref.find(x));
          break;
        }
        case 1: {
          auto [it,added]=mp.set(x,value);
          MAP_CHECK(added);
          verify_position(mp,ref,it,ref.find(x));
          break;
        }
        case 2: {
          auto& stored=mp[x];
          MAP_CHECK(stored==0);
          stored=value;
          MAP_CHECK(&stored==&mp.at(x));
          break;
        }
      }
      MAP_CHECK(mp.at(x)==value);
      if(step%17==0) verify_order(mp,ref);
    }
    while(!ref.empty()){
      step=std::ssize(ref);
      auto expected=sign>0 ? ref.begin() : std::prev(ref.end());
      auto actual=sign>0 ? mp.pop_min() : mp.pop_max();
      MAP_CHECK(actual==std::pair<ll,ll>{expected->first,expected->second});
      ref.erase(expected);
      if(step%17==0) verify_order(mp,ref);
    }
    verify_order(mp,ref);
  }

  // B=16 の2番目のバケットを32件まで増やし，1番目を7件にして結合と再分割を起こす．
  vc<std::pair<ll,ll>> spaced;
  for(ll i=0;i<64;++i) spaced.emplace_back(100*i,i);
  mp=IndexedMap<ll,ll>(spaced);
  ref=std::map<ll,ll>(spaced.begin(),spaced.end());
  for(step=1;step<=16;++step){
    MAP_CHECK(mp.insert(1600+step,-step).second);
    ref[1600+step]=-step;
  }
  for(step=0;step<9;++step){
    MAP_CHECK(mp.erase(100*step));
    ref.erase(100*step);
  }
  verify_order(mp,ref);
  verify_query(mp,ref,1600);
}

struct GroupOrder {
  std::optional<bool> descending;
  GroupOrder()=delete;
  explicit GroupOrder(bool desc):descending(desc) {}
  GroupOrder(const GroupOrder&)=default;
  GroupOrder& operator=(const GroupOrder&)=default;
  GroupOrder(GroupOrder&& other) noexcept:descending(std::exchange(other.descending,std::nullopt)) {}

  bool operator()(ll x,ll y) const {
    MAP_CHECK(descending.has_value());
    return *descending ? x/10>y/10 : x/10<y/10;
  }
};

void equivalent_keys_and_move(){
  using M=IndexedMap<ll,ll,GroupOrder>;
  static_assert(!std::default_initializable<M>);
  vc<std::pair<ll,ll>> input{{22,102},{31,201},{27,107},{13,3},{39,209},{18,8}};
  GroupOrder cmp(true);
  M mp(input,cmp);
  std::map<ll,ll,GroupOrder> ref(cmp);
  for(const auto& e:input) ref.insert(e);
  verify_order(mp,ref);
  for(ll x:{0,10,17,22,24,33,40}) verify_query(mp,ref,x);

  auto original=mp.find(24);
  ll* value=&original->second;
  const ll* key=&original->first;
  auto& same_value=mp[26];
  MAP_CHECK(&same_value==value);
  const std::pair<ll,ll> duplicate{29,500};
  auto [dup,added]=mp.insert(duplicate.first,duplicate.second);
  MAP_CHECK(!added && dup==original && dup->first==22 && dup->second==102);
  auto [assigned,inserted]=mp.set(23,600);
  ref.insert_or_assign(23,600);
  MAP_CHECK(!inserted && assigned==original && &assigned->second==value);
  MAP_CHECK(&assigned->first==key && *key==22 && *value==600);
  MAP_CHECK(!mp.erase(45) && original==mp.find(25));
  MAP_CHECK(&original->first==key && &original->second==value);
  verify_order(mp,ref);

  auto copy=mp;
  M assigned_copy(GroupOrder(false));
  assigned_copy=mp;
  verify_order(copy,ref);
  verify_order(assigned_copy,ref);
  MAP_CHECK(copy.erase(24) && mp.contains(24));

  M moved(std::move(mp));
  verify_order(moved,ref);
  MAP_CHECK(mp.empty() && mp.begin()==mp.end());
  mp.insert(11,1);
  mp.insert(39,3);
  MAP_CHECK(mp.min().first==39 && mp.max().first==11);

  M moved_again(GroupOrder(false));
  moved_again.insert(9,9);
  moved_again=std::move(moved);
  verify_order(moved_again,ref);
  MAP_CHECK(moved.empty());
  moved.insert(42,4);
  moved.insert(19,1);
  MAP_CHECK(moved.min().first==42 && moved.max().first==19);
  auto& alias=moved_again;
  moved_again=std::move(alias);
  moved_again=alias;
  verify_order(moved_again,ref);
  MAP_CHECK(moved_again.erase(moved_again.find(24)->first));
  ref.erase(24);
  verify_order(moved_again,ref);
}

template<class M>
void check_iterator_types(){
  using I=typename M::iterator;
  using C=typename M::const_iterator;
  using R=typename M::reverse_iterator;
  using CR=typename M::const_reverse_iterator;
  static_assert(std::bidirectional_iterator<I> && std::bidirectional_iterator<C>);
  static_assert(std::bidirectional_iterator<R> && std::bidirectional_iterator<CR>);
  static_assert(std::sentinel_for<C,I> && std::equality_comparable_with<I,C>);
  static_assert(std::convertible_to<I,C> && !std::convertible_to<C,I>);
  static_assert(std::convertible_to<R,CR> && !std::convertible_to<CR,R>);
  static_assert(std::same_as<std::iter_reference_t<I>,typename M::reference>);
  static_assert(std::same_as<std::iter_reference_t<C>,typename M::const_reference>);
  static_assert(std::same_as<std::iter_rvalue_reference_t<I>,typename M::reference>);
  static_assert(std::same_as<std::iter_rvalue_reference_t<C>,typename M::const_reference>);
  static_assert(std::same_as<std::iter_reference_t<R>,typename M::reference>);
  static_assert(std::same_as<std::iter_reference_t<CR>,typename M::const_reference>);
  static_assert(!std::indirectly_writable<I,std::iter_value_t<I>>);
  static_assert(!std::indirectly_swappable<I,I>);
}

void iteration(){
  using M=IndexedMap<ll,ll>;
  check_iterator_types<M>();
  static_assert(std::same_as<idx_map<ll,ll>,M>);
  static_assert(std::same_as<indexed_map<ll,ll>,M>);
  static_assert(std::same_as<idx_map<ll,ll,std::greater<ll>>,IndexedMap<ll,ll,std::greater<ll>>>);
  static_assert(std::same_as<indexed_map<ll,ll,std::greater<ll>>,IndexedMap<ll,ll,std::greater<ll>>>);
  static_assert(std::same_as<M::reference,std::pair<const ll&,ll&>>);
  static_assert(std::same_as<M::const_reference,std::pair<const ll&,const ll&>>);
  static_assert(std::same_as<std::iter_value_t<M::iterator>,std::pair<const ll,ll>>);
  static_assert(std::same_as<std::iterator_traits<M::iterator>::iterator_category,std::input_iterator_tag>);
  static_assert(!std::is_assignable_v<decltype((std::declval<M::iterator>()->first)),ll>);
  static_assert(std::is_assignable_v<decltype((std::declval<M::iterator>()->second)),ll>);
  static_assert(!std::is_assignable_v<decltype((std::declval<M::const_iterator>()->first)),ll>);
  static_assert(!std::is_assignable_v<decltype((std::declval<M::const_iterator>()->second)),ll>);
  static_assert(std::same_as<decltype(std::declval<M&>().at_index(0)),M::reference>);
  static_assert(std::same_as<decltype(std::declval<const M&>().at_index(0)),M::const_reference>);
  static_assert(std::same_as<decltype(std::declval<M&>().at(0)),ll&>);
  static_assert(std::same_as<decltype(std::declval<const M&>().at(0)),const ll&>);

  M mp;
  for(ll i=0;i<128;++i) mp[i]=i;
  M::iterator def;
  M::const_iterator cdef;
  MAP_CHECK(def==cdef && cdef==def && def!=mp.begin());
  for(auto&& [k,v]:mp){
    static_assert(std::same_as<decltype(k),const ll&> && std::same_as<decltype(v),ll&>);
    v+=k;
  }
  for(auto [k,v]:mp) v+=k;
  for(const auto& [k,v]:mp) v+=k;
  for(auto&& [k,v]:std::as_const(mp)){
    static_assert(std::same_as<decltype(k),const ll&> && std::same_as<decltype(v),const ll&>);
    MAP_CHECK(v==4*k);
  }
  mp.begin()->second++;
  mp.rbegin()->second++;
  mp.at_index(0).second++;
  mp.min().second++;
  mp.max().second++;
  MAP_CHECK(mp.at(0)==3 && mp.at(127)==510);
  M::const_reverse_iterator cr=mp.rbegin();
  MAP_CHECK(cr==mp.rbegin() && cr->second==510);
  MAP_CHECK(std::as_const(mp).rbegin()==cr && std::as_const(mp).rend()==mp.crend());

  auto it=mp.begin();
  for(ll i=0;i<128;++i){
    auto old=it++;
    M::const_iterator ci=old;
    MAP_CHECK(ci==old && old==ci && ci!=it && old->first==i);
    MAP_CHECK(&++old==&old && old==it);
  }
  MAP_CHECK(it==mp.end());
  for(ll i=127;i>=0;--i){
    auto old=it--;
    MAP_CHECK(it->first==i);
    MAP_CHECK(&--old==&old && old==it);
  }
  MAP_CHECK(it==mp.begin());
  MAP_CHECK(std::ranges::next(mp.cend(),-1)->first==127);
}

struct Payload {
  int value;
  explicit Payload(int x):value(x) {}
  Payload& operator=(int x){ value=x; return *this; }
};

template<class M>
concept HasSubscript=requires(M& mp){ mp[1]; };

template<class M>
concept HasPairInsert=requires(M& mp){ mp.insert({1,2}); };

template<class M>
concept HasInsertOrAssign=requires(M& mp){ mp.insert_or_assign(1,2); };

template<class M,class K,class U>
concept CanInsert=requires(M& mp,K&& key,U&& value){
  mp.insert(std::forward<K>(key),std::forward<U>(value));
};

template<class M,class K,class U>
concept CanSet=requires(M& mp,K&& key,U&& value){
  mp.set(std::forward<K>(key),std::forward<U>(value));
};

struct Argument {
  int value;
};

struct ExplicitPayload {
  int value;
  explicit ExplicitPayload(Argument arg):value(arg.value) {}
};

void insertion_arguments(){
  using M=IndexedMap<ll,ll>;
  static_assert(!HasPairInsert<M> && !HasInsertOrAssign<M>);
  static_assert(std::same_as<decltype(std::declval<M&>().insert(1,2)),std::pair<M::iterator,bool>>);
  static_assert(std::same_as<decltype(std::declval<M&>().set(1,2)),std::pair<M::iterator,bool>>);

  IndexedMap<ll,vc<int>> lists;
  const ll key=1;
  auto [first,added]=lists.insert(key,{2,3});
  MAP_CHECK(added && first->first==1 && first->second==vc<int>{2,3});
  auto [overwritten,inserted]=lists.set(key,{4,5});
  MAP_CHECK(!inserted && overwritten==first && first->second==vc<int>{4,5});
  auto [second,added_second]=lists.insert(2,{6,7});
  MAP_CHECK(added_second && second->first==2 && second->second==vc<int>{6,7});
  auto [third,added_third]=lists.set(3,{8,9});
  MAP_CHECK(added_third && third->first==3 && third->second==vc<int>{8,9});

  using P=IndexedMap<ll,ExplicitPayload>;
  static_assert(!HasSubscript<P>);
  static_assert(std::is_constructible_v<ExplicitPayload,Argument>);
  static_assert(!std::is_assignable_v<ExplicitPayload&,Argument>);
  static_assert(CanInsert<P,const ll&,Argument> && CanInsert<P,ll,Argument>);
  static_assert(!CanSet<P,const ll&,Argument> && !CanSet<P,ll,Argument>);
  P payloads;
  auto [it,fresh]=payloads.insert(key,Argument{20});
  MAP_CHECK(fresh && it->second.value==20);
  auto [duplicate,inserted_duplicate]=payloads.insert(1,Argument{30});
  MAP_CHECK(!inserted_duplicate && duplicate==it && duplicate->second.value==20);
  MAP_CHECK(payloads.insert(2,Argument{40}).first->second.value==40);
}

struct Tracked {
  static inline int copies=0,moves=0;
  int value;

  explicit Tracked(int x):value(x) {}
  Tracked(const Tracked& other):value(other.value){ ++copies; }
  Tracked(Tracked&& other) noexcept:value(std::exchange(other.value,-1)){ ++moves; }
  Tracked& operator=(const Tracked& other){
    ++copies;
    value=other.value;
    return *this;
  }
  Tracked& operator=(Tracked&& other) noexcept {
    ++moves;
    value=std::exchange(other.value,-1);
    return *this;
  }
};

struct TrackedOrder {
  bool operator()(const Tracked& a,const Tracked& b) const { return a.value/10<b.value/10; }
};

void subscript_arguments(){
  IndexedMap<Tracked,std::vector<int>,TrackedOrder> mp;
  Tracked key(21),equivalent(29);
  Tracked::copies=Tracked::moves=0;
  mp[std::move(key)].push_back(7);
  MAP_CHECK(Tracked::copies==0 && Tracked::moves==1);
  Tracked::copies=Tracked::moves=0;
  MAP_CHECK(mp[std::move(equivalent)].front()==7);
  MAP_CHECK(Tracked::copies==0 && Tracked::moves==0 && mp.min().first.value==21);

  mp.clear();
  mp[equivalent].push_back(2);
  MAP_CHECK(Tracked::copies==1 && Tracked::moves==0);
  for(int i=3;i<256;++i){
    auto& v=mp[Tracked(10*i)];
    MAP_CHECK(v.empty());
    v.push_back(i);
  }
  for(int i=2;i<256;++i) MAP_CHECK(mp.at(Tracked(10*i)).front()==i);
}

void duplicate_and_self_assignment(){
  IndexedMap<Tracked,Tracked,TrackedOrder> mp;
  Tracked stored_key(21),stored_value(100);
  Tracked::copies=Tracked::moves=0;
  auto [it,added]=mp.insert(stored_key,stored_value);
  MAP_CHECK(added && it->first.value==21 && it->second.value==100);
  MAP_CHECK(Tracked::copies==2 && Tracked::moves==0);
  const auto* key=&it->first;
  auto* value=&it->second;

  Tracked equivalent(27),replacement(200);
  Tracked::copies=Tracked::moves=0;
  auto [lvalue,added_lvalue]=mp.insert(equivalent,replacement);
  auto [rvalue,added_rvalue]=mp.insert(std::move(equivalent),std::move(replacement));
  MAP_CHECK(!added_lvalue && !added_rvalue && lvalue==it && rvalue==it);
  MAP_CHECK(Tracked::copies==0 && Tracked::moves==0);
  MAP_CHECK(equivalent.value==27 && replacement.value==200 && value->value==100);

  auto [self_copy,added_copy]=mp.set(*key,*value);
  auto [self_move,added_move]=mp.set(std::move(equivalent),std::move(*value));
  MAP_CHECK(!added_copy && !added_move && self_copy==it && self_move==it);
  MAP_CHECK(Tracked::copies==0 && Tracked::moves==0 && equivalent.value==27);
  MAP_CHECK(value->value==100);

  auto [updated,inserted]=mp.set(std::move(equivalent),std::move(replacement));
  MAP_CHECK(!inserted && updated==it && mp.size()==1);
  MAP_CHECK(Tracked::copies==0 && Tracked::moves==1);
  MAP_CHECK(equivalent.value==27 && replacement.value==-1);
  MAP_CHECK(&updated->first==key && key->value==21);
  MAP_CHECK(&updated->second==value && value->value==200);
}

struct PointerOrder {
  bool operator()(const std::unique_ptr<ll>& a,const std::unique_ptr<ll>& b) const {
    return *a/10<*b/10;
  }
};

void move_only_key_and_value(){
  using P=std::unique_ptr<ll>;
  using M=IndexedMap<P,P,PointerOrder>;
  static_assert(CanInsert<M,P,P> && CanSet<M,P,P>);
  static_assert(!CanInsert<M,const P&,P> && !CanSet<M,const P&,P>);
  static_assert(!CanInsert<M,P,const P&> && !CanSet<M,P,const P&>);

  M mp;
  auto key=std::make_unique<ll>(21),value=std::make_unique<ll>(100);
  const auto* original=key.get();
  auto [it,added]=mp.insert(std::move(key),std::move(value));
  MAP_CHECK(added && !key && !value && it->first.get()==original && *it->second==100);

  auto equivalent=std::make_unique<ll>(27),replacement=std::make_unique<ll>(200);
  auto [dup,inserted_duplicate]=mp.insert(std::move(equivalent),std::move(replacement));
  MAP_CHECK(!inserted_duplicate && dup==it && *equivalent==27 && *replacement==200);
  auto [updated,inserted]=mp.set(std::move(equivalent),std::move(replacement));
  MAP_CHECK(!inserted && updated==it && *equivalent==27 && !replacement);
  MAP_CHECK(it->first.get()==original && *it->first==21 && *it->second==200);

  auto new_key=std::make_unique<ll>(10),new_value=std::make_unique<ll>(300);
  auto [fresh,added_fresh]=mp.set(std::move(new_key),std::move(new_value));
  MAP_CHECK(added_fresh && !new_key && !new_value && *fresh->first==10 && *fresh->second==300);
  MAP_CHECK(mp(equivalent)==1);
}

void value_types(){
  using P=IndexedMap<ll,Payload>;
  static_assert(!HasSubscript<P>);
  P mp;
  auto [it,added]=mp.set(1,4);
  MAP_CHECK(added && it->second.value==4);
  MAP_CHECK(!mp.set(1,5).second && mp.at(1).value==5);
  MAP_CHECK(mp.insert(2,Payload(8)).second);
  MAP_CHECK(mp.pop_min().second.value==5);
  MAP_CHECK(mp.erase(2) && mp.empty());

  IndexedMap<bool,ll> keys;
  MAP_CHECK(keys.insert(true,7).second && keys.insert(false,8).second);
  MAP_CHECK(keys.at_index(0).first==false && keys.at_index(1).first==true);
  keys.find(false)->second=4;
  MAP_CHECK(keys.at(false)==4);
  IndexedMap<ll,bool> values;
  MAP_CHECK(!values[7]);
  values.at_index(0).second=true;
  MAP_CHECK(values.find(7)->second);
  values.rbegin()->second=false;
  MAP_CHECK(!values.at(7));
}

void move_only_and_aliasing(){
  using U=std::unique_ptr<ll>;
  using M=IndexedMap<ll,U>;
  check_iterator_types<M>();
  static_assert(!std::is_copy_constructible_v<M> && !std::is_copy_assignable_v<M>);
  static_assert(std::same_as<std::iterator_traits<M::iterator>::iterator_category,void>);
  vc<std::pair<ll,U>> input;
  for(ll k=255;k>=0;--k) input.emplace_back(k,std::make_unique<ll>(2*k));
  input.emplace_back(100,std::make_unique<ll>(-1));
  M mp(std::move(input));
  MAP_CHECK(mp.size()==256 && *mp.at(100)==200);
  MAP_CHECK(!mp.insert(100,std::make_unique<ll>(0)).second && *mp.at(100)==200);

  auto p=mp.find(100);
  auto [same,inserted]=mp.set(p->first,std::move(p->second));
  MAP_CHECK(!inserted && same==p && *p->second==200);
  auto [fresh,added]=mp.set(-1,std::move(mp.at(100)));
  MAP_CHECK(added && fresh->first==-1 && *fresh->second==200 && !mp.at(100));
  mp.at(100)=std::move(mp.at(-1));
  MAP_CHECK(mp.pop_min().first==-1);

  for(step=256;step<600;++step){
    if(step%2){
      auto [added_at,ok]=mp.set(step,std::make_unique<ll>(2*step));
      MAP_CHECK(ok && *added_at->second==2*step);
    }else{
      auto& value=mp[step];
      MAP_CHECK(!value);
      value=std::make_unique<ll>(2*step);
      MAP_CHECK(&value==&mp.at(step));
    }
  }
  for(const auto& [k,v]:std::as_const(mp)) MAP_CHECK(v && *v==2*k);
  auto second=mp.pop(1);
  MAP_CHECK(second.first==1 && *second.second==2);
  for(step=599;step>=2;--step){
    auto last=mp.pop_max();
    MAP_CHECK(last.first==step && *last.second==2*step);
  }
  auto zero=mp.pop_min();
  MAP_CHECK(zero.first==0 && *zero.second==0 && mp.empty());

  for(bool assign:{false,true}){
    IndexedMap<ll,std::string> strings;
    auto put=[&](ll key,const std::string& value){
      return assign ? strings.set(key,value) : strings.insert(key,value);
    };
    for(ll k=1;k<=16;++k) strings.insert(k,std::to_string(k));
    // 分割と再構築をまたいで，同じバケット中の値を新規要素にコピーする．
    auto [split_at,split_ok]=put(0,strings.at(10));
    MAP_CHECK(split_ok && split_at->first==0 && split_at->second=="10" && strings.at(10)=="10");
    for(ll k=17;k<=31;++k) strings.insert(k,std::to_string(k));
    auto [rebuilt_at,rebuild_ok]=put(32,strings.at(31));
    MAP_CHECK(rebuild_ok && rebuilt_at->first==32 && rebuilt_at->second=="31" && strings.size()==33);
    MAP_CHECK(strings.at(31)=="31");

    auto source=strings.find(31),dest=strings.find(10);
    const auto* source_value=&source->second;
    const auto* dest_value=&dest->second;
    auto [overwritten,added_existing]=strings.set(dest->first,source->second);
    MAP_CHECK(!added_existing && overwritten==dest);
    MAP_CHECK(&source->second==source_value && &dest->second==dest_value);
    MAP_CHECK(*source_value=="31" && *dest_value=="31" && strings.size()==33);
  }
}

struct ConstructionFailure {};

struct DefaultValue {
  static inline bool fail=false;
  int value=0;
  DefaultValue(){ if(fail) throw ConstructionFailure{}; }
  explicit DefaultValue(int x):value(x) {}
};

void default_construction_failure(){
  IndexedMap<ll,DefaultValue> mp;
  for(ll i=1;i<=32;++i){
    mp.insert(i,DefaultValue(int(i)));
    // 16件では分割，32件では全体再構築の準備を通る．
    if(i!=16 && i!=32) continue;
    DefaultValue::fail=true;
    MAP_CHECK(mp[1].value==1);
    bool caught=false;
    try { (void)mp[0]; }
    catch(const ConstructionFailure&){ caught=true; }
    DefaultValue::fail=false;
    MAP_CHECK(caught && mp.size()==i && !mp.contains(0));
    ll k=1;
    for(auto&& [key,value]:mp){
      MAP_CHECK(key==k && value.value==k);
      ++k;
    }
    MAP_CHECK(k==i+1);
  }
  MAP_CHECK(mp[0].value==0 && mp.size()==33);
}

#undef MAP_CHECK
} // namespace indexed_map_test

int main(){
  using namespace indexed_map_test;
  phase="empty and single"; empty_and_single();
  phase="iterator types and traversal"; iteration();
  phase="random ascending"; random_test(std::less<ll>{});
  phase="random descending"; random_test(std::greater<ll>{});
  phase="split, merge and rebuild"; rebuild_paths();
  phase="equivalent keys, copy and move"; equivalent_keys_and_move();
  phase="subscript arguments"; subscript_arguments();
  phase="insertion arguments"; insertion_arguments();
  phase="duplicate insertion and self assignment"; duplicate_and_self_assignment();
  phase="move-only keys and values"; move_only_key_and_value();
  phase="value types and bool"; value_types();
  phase="move-only mapped type and aliasing"; move_only_and_aliasing();
  phase="default construction failure"; default_construction_failure();
  std::cout << "IndexedMap: all tests passed (seed=" << seed << ")\n";
}
