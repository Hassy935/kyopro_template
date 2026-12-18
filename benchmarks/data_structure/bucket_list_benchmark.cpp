#include <Library/data_structure/bucket_list.hpp>

// ローカルに取得済みの場合のみ参考実装を測定する．
#if __has_include("../../../codex_work/runs/tatyam-sortedset/cpp/BucketList.hpp")
#define BucketList TatyamBucketList
#include "../../../codex_work/runs/tatyam-sortedset/cpp/BucketList.hpp"
#undef BucketList
#define BUCKET_LIST_HAS_TATYAM 1
#endif

namespace bucket_list_benchmark {
using Clock=chrono::steady_clock;
constexpr ull seed=0xB0C1E7;
constexpr ll repeats=3;
enum class Work {
  build,access,edit,ends,walk,reverse_all,reverse_range,rotate_range,
  extract_range,move_range,split_join,sort,stable_sort,erase_if,known_edit
};
const char* name(Work w){
  switch(w){
    case Work::build: return "build";
    case Work::access: return "access";
    case Work::edit: return "edit";
    case Work::ends: return "ends";
    case Work::walk: return "walk";
    case Work::reverse_all: return "reverse_all";
    case Work::reverse_range: return "reverse_range";
    case Work::rotate_range: return "rotate";
    case Work::extract_range: return "extract";
    case Work::move_range: return "move";
    case Work::split_join: return "split_join";
    case Work::sort: return "sort";
    case Work::stable_sort: return "stable_sort";
    case Work::erase_if: return "erase_if";
    case Work::known_edit: return "insert_erase_same_position";
  }
  std::abort();
}

struct Op { ll l,m,r,k,x; };
template<class T> T value(ll x,ll id){
  if constexpr(is_same_v<T,ll>) return x;
  else if constexpr(is_same_v<T,pair<ll,ll>>) return {x,id};
  else return {x,id,x+id};
}
template<class T> ll key(const T& x){
  if constexpr(is_same_v<T,ll>) return x;
  else return get<0>(x);
}
template<class C> using Value=remove_cvref_t<decltype(*declval<C&>().begin())>;
template<class C> constexpr bool linked=is_same_v<C,list<Value<C>>>;
template<class C> constexpr bool custom=is_same_v<C,BucketList<Value<C>>>;
template<class C> constexpr bool tatyam=
#ifdef BUCKET_LIST_HAS_TATYAM
  is_same_v<C,TatyamBucketList<Value<C>>>;
#else
  false;
#endif

template<class C> C construct(const vc<Value<C>>& v){
  if constexpr(custom<C> || tatyam<C>) return C(v);
  else return C(v.begin(),v.end());
}

template<class C> auto pos(C& a,ll k){
  if constexpr(tatyam<C>) return a.nth(int(k));
  else if constexpr(linked<C>){
    ll n=a.size();
    return k<n/2?std::next(a.begin(),k):std::prev(a.end(),n-k);
  }else return a.begin()+k;
}

template<class C> auto& at(C& a,ll k){
  if constexpr(linked<C>) return *pos(a,k);
  else return a[k];
}

template<class C> void insert_one(C& a,ll k,Value<C> x){
  if constexpr(custom<C> || tatyam<C>) a.insert(k,std::move(x));
  else a.insert(pos(a,k),std::move(x));
}

template<class C> void erase_one(C& a,ll k){
  if constexpr(custom<C> || tatyam<C>) a.erase(k);
  else a.erase(pos(a,k));
}

template<class C> void push_front(C& a,Value<C> x){
  if constexpr(requires { a.push_front(x); }) a.push_front(std::move(x));
  else a.insert(a.begin(),std::move(x));
}

template<class C> void pop_front(C& a){
  if constexpr(requires { a.pop_front(); }) a.pop_front();
  else a.erase(a.begin());
}

template<class C> C extract(C& a,ll l,ll r){
  if constexpr(custom<C>) return a.extract(l,r);
  else if constexpr(tatyam<C>){
    auto tail=a.split(r);
    auto mid=a.split(l);
    a.join(tail);
    return mid;
  }else if constexpr(linked<C>){
    C mid;
    mid.splice(mid.end(),a,pos(a,l),pos(a,r));
    return mid;
  }else{
    auto first=pos(a,l),last=pos(a,r);
    C mid(make_move_iterator(first),make_move_iterator(last));
    a.erase(first,last);
    return mid;
  }
}

template<class C> void insert_list(C& a,ll k,C& b){
  if constexpr(custom<C>) a.insert(k,b);
  else if constexpr(tatyam<C>){
    auto tail=a.split(k);
    a.join(b);
    a.join(tail);
  }else if constexpr(linked<C>) a.splice(pos(a,k),b);
  else {
    a.insert(pos(a,k),make_move_iterator(b.begin()),make_move_iterator(b.end()));
    b.clear();
  }
}

template<class C> void split_join(C& a,ll k){
  if constexpr(custom<C> || tatyam<C>){
    auto tail=a.split(k);
    a.join(tail);
  }else{
    auto tail=extract(a,k,a.size());
    insert_list(a,a.size(),tail);
  }
}

template<class C> void reverse_range(C& a,ll l,ll r){
  if constexpr(custom<C>) a.reverse(l,r);
  else std::reverse(pos(a,l),pos(a,r));
}

template<class C> void rotate_range(C& a,ll l,ll m,ll r){
  if constexpr(custom<C>) a.rotate(l,m,r);
  else if constexpr(tatyam<C> || linked<C>){
    auto left=extract(a,l,m);
    insert_list(a,r-(m-l),left);
  }else std::rotate(pos(a,l),pos(a,m),pos(a,r));
}

template<class C> void reverse_all(C& a){
  if constexpr(requires { a.reverse(); }) a.reverse();
  else std::reverse(a.begin(),a.end());
}
template<class C> void sort_all(C& a,bool stable){
  auto cmp=[](const Value<C>& x,const Value<C>& y){ return key(x)<key(y); };
  if constexpr(custom<C>){
    if(stable) a.stable_sort(cmp);
    else a.sort();
  }else if constexpr(linked<C>){
    if(stable) a.sort(cmp);
    else a.sort();
  }else if constexpr(tatyam<C>){
    // 連続領域に移動してから再構築する．
    vc<Value<C>> v(make_move_iterator(a.begin()),make_move_iterator(a.end()));
    if(stable) std::stable_sort(v.begin(),v.end(),cmp);
    else std::sort(v.begin(),v.end());
    a=construct<C>(v);
  }else{
    if(stable) std::stable_sort(a.begin(),a.end(),cmp);
    else std::sort(a.begin(),a.end());
  }
}
template<class C> ll erase_some(C& a){
  auto pred=[](const Value<C>& x){ return key(x)%3==0; };
  if constexpr(custom<C>) return a.erase_if(pred);
  else if constexpr(tatyam<C>) return erase_if(a,pred);
  else return std::erase_if(a,pred);
}

vc<Op> make_ops(ll n,ll q,bool long_range,mt19937_64& rng){
  vc<Op> ops;
  rep(i,q){
    ll len=long_range?max(1LL,n/4+ll(rng()%(n/4+1))):min(n,ll(1+rng()%64));
    ll l=rng()%(n-len+1),r=l+len;
    ops.pb({l,l+ll(rng()%(len+1)),r,ll(rng()%n),ll(rng()%10000)});
  }
  return ops;
}

template<class C> pair<double,ll> run(const vc<Value<C>>& v,Work work,const vc<Op>& ops,vc<Value<C>>& result,bool held=false){
  using T=Value<C>;
  if(work==Work::build){
    auto start=Clock::now();
    C a=construct<C>(v);
    double t=chrono::duration<double,milli>(Clock::now()-start).count();
    result.assign(a.begin(),a.end());
    return {t,0};
  }
  C a=construct<C>(v);
  ll checksum=0;
  if(work==Work::extract_range){
    double elapsed=0;
    for(const auto& op:ops){
      auto start=Clock::now();
      auto mid=extract(a,op.l,op.r);
      elapsed+=chrono::duration<double,milli>(Clock::now()-start).count();
      checksum+=key(mid.front())+key(mid.back())+mid.size();
      insert_list(a,op.l,mid);
    }
    result.assign(a.begin(),a.end());
    return {elapsed,checksum};
  }
  // list の既知イテレータ版は位置検索を測定区間外に置く．
  vc<typename C::iterator> positions;
  if constexpr(linked<C>){
    if(held) for(const auto& op:ops) positions.pb(pos(a,op.k));
  }
  auto start=Clock::now();
  for(const auto& op:ops){
    auto [l,m,r,k,x]=op;
    switch(work){
      case Work::build: break;
      case Work::access: checksum+=key(at(a,k)); break;
      case Work::edit: insert_one(a,l,value<T>(x,k)); erase_one(a,k); break;
      case Work::ends:
        push_front(a,value<T>(x,k)); a.pop_back();
        a.push_back(value<T>(x,l)); pop_front(a); break;
      case Work::walk: for(const auto& z:a) checksum+=key(z); break;
      case Work::reverse_all: reverse_all(a); break;
      case Work::reverse_range: reverse_range(a,l,r); break;
      case Work::rotate_range: rotate_range(a,l,m,r); break;
      case Work::extract_range: std::abort();
      case Work::move_range: {
        auto mid=extract(a,l,r);
        insert_list(a,k%(a.size()+1),mid);
        break;
      }
      case Work::split_join: split_join(a,k); break;
      case Work::sort: sort_all(a,false); break;
      case Work::stable_sort: sort_all(a,true); break;
      case Work::erase_if: checksum+=erase_some(a); break;
      case Work::known_edit:
        if constexpr(linked<C>){
          if(held){
            a.erase(a.insert(positions[&op-ops.data()],value<T>(x,k)));
            break;
          }
        }
        insert_one(a,k,value<T>(x,k)); erase_one(a,k);
        break;
    }
  }
  double t=chrono::duration<double,milli>(Clock::now()-start).count();
  result.assign(a.begin(),a.end());
  return {t,checksum};
}

template<class C>
void measure(const char* label,const char* type,const vc<Value<C>>& input,Work w,
             const char* range,const vc<Op>& ops,const vc<Value<C>>& expected,ll expected_sum,bool held=false){
  vc<double> times;
  rep(i,repeats){
    vc<Value<C>> out;
    auto [t,sum]=run<C>(input,w,ops,out,held);
    if(out!=expected || sum!=expected_sum){
      cerr<<"FAIL "<<label<<' '<<name(w)<<" N="<<input.size()<<" seed="<<seed<<'\n';
      exit(1);
    }
    times.pb(t);
  }
  std::sort(nall(times));
  cout<<type<<','<<input.size()<<','<<ops.size()<<','<<name(w)<<','<<range<<','<<label<<','
      <<times[1]<<','<<times.front()<<','<<times.back()<<','<<expected_sum<<'\n';
}

template<class T>
void suite(const char* type){
  mt19937_64 rng(seed);
  for(ll n:{4096,65536}){
    vc<T> input(n);
    rep(i,n) input[i]=value<T>(rng()%1000,i);
    for(Work w:{Work::build,Work::access,Work::edit,Work::ends,Work::walk,Work::reverse_all,
                Work::reverse_range,Work::rotate_range,Work::extract_range,Work::move_range,
                Work::split_join,Work::sort,Work::stable_sort,Work::erase_if,Work::known_edit}){
      bool interval=w==Work::reverse_range || w==Work::rotate_range || w==Work::extract_range || w==Work::move_range;
      ll q=800;
      if(w==Work::build || w==Work::sort || w==Work::stable_sort || w==Work::erase_if) q=1;
      if(w==Work::walk || w==Work::reverse_all) q=50;
      if(w==Work::access || w==Work::ends || w==Work::known_edit) q=3000;
      for(int mode=0;mode<(interval?2:1);++mode){
        auto ops=make_ops(n,q,mode,rng);
        const char* range=interval?(mode?"long":"short"):"-";
        vc<T> expected;
        auto [unused,expected_sum]=run<vc<T>>(input,w,ops,expected);
        measure<vc<T>>("vector",type,input,w,range,ops,expected,expected_sum);
        measure<deque<T>>("deque",type,input,w,range,ops,expected,expected_sum);
        measure<list<T>>("list_indexed",type,input,w,range,ops,expected,expected_sum);
        if(w==Work::known_edit) measure<list<T>>("list_iterator",type,input,w,range,ops,expected,expected_sum,true);
        measure<BucketList<T>>("bucket_list",type,input,w,range,ops,expected,expected_sum);
#ifdef BUCKET_LIST_HAS_TATYAM
        measure<TatyamBucketList<T>>("tatyam",type,input,w,range,ops,expected,expected_sum);
#endif
      }
    }
  }
}
}

int main(){
  using namespace bucket_list_benchmark;
  cout<<"seed="<<seed<<" repeats="<<repeats<<'\n';
#ifndef BUCKET_LIST_HAS_TATYAM
  cout<<"SKIP tatyam: local header unavailable\n";
#endif
  cout<<"type,N,Q,work,range,container,median_ms,min_ms,max_ms,checksum\n"<<fixed<<setprecision(6);
  suite<ll>("ll");
  suite<pair<ll,ll>>("pair");
  suite<tuple<ll,ll,ll>>("tuple");
  cout<<"PASS all comparisons\n";
}
