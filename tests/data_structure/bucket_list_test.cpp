#include <Library/data_structure/bucket_list.hpp>

namespace bucket_list_test {
constexpr ull seed=0xB0C1E7ULL;
mt19937_64 rng(seed);
const char* phase="initial";
ll step=-1;

void check(bool ok,const char* msg){
  if(!ok){
    cerr<<"FAIL "<<phase<<" step="<<step<<" seed="<<seed<<": "<<msg<<'\n';
    exit(1);
  }
}
#define BL_CHECK(...) check((__VA_ARGS__),#__VA_ARGS__)
}

struct BucketListTestAccess {
  template<class T> static constexpr ll base=BucketList<T>::B;
  template<class T> static constexpr ll short_limit=BucketList<T>::SHORT_LIMIT;

  template<class T> static auto layout(const BucketList<T>& a){
    vc<tuple<ll,bool,size_t,const void*>> v;
    for(const auto& b:a.a) v.eb(b.size(),b.reversed,b.v.capacity(),b.v.data());
    return v;
  }

  template<class T> static void verify(const BucketList<T>& a){
    using namespace bucket_list_test;
    ll sum=0,prev=-1;
    for(const auto& b:a.a){
      ll s=b.size();
      BL_CHECK(0<s && s<=2*a.B);
      if(prev>=0) BL_CHECK(prev+s>=a.B);
      BL_CHECK(b.v.capacity()<=4*size_t(s)+4);
      sum+=s;
      prev=s;
    }
    BL_CHECK(sum==a.n);
    BL_CHECK(a.a.empty()==a.empty());
    BL_CHECK(a.a.capacity()<=4*a.a.size()+4);
    if(a.empty()) BL_CHECK(a.a.capacity()==0);
  }

  template<class T> static vc<bool> flags(const BucketList<T>& a){
    vc<bool> v;
    for(const auto& b:a.a) v.pb(b.reversed);
    return v;
  }
};

namespace bucket_list_test {
template<class T> void verify(const BucketList<T>& a,const vc<T>& v){
  BucketListTestAccess::verify(a);
  BL_CHECK(a.size()==std::ssize(v));
  BL_CHECK(a.empty()==v.empty());
  BL_CHECK(a.to_vector()==v);
  BL_CHECK(std::equal(a.cbegin(),a.cend(),v.begin(),v.end()));
  BL_CHECK(std::equal(a.crbegin(),a.crend(),v.rbegin(),v.rend()));
  if(!v.empty()){
    BL_CHECK(a.front()==v.front() && a.back()==v.back());
    ll k=rng()%v.size();
    BL_CHECK(a[k]==v[k]);
    BL_CHECK(*prev(a.end())==v.back());
  }
}

template<class T> void concepts(){
  using A=BucketList<T>;
  static_assert(is_same_v<A,bucket_list<T>>);
  static_assert(is_same_v<bk_list<T>,bucket_list<T>>);
  static_assert(bidirectional_iterator<typename A::iterator>);
  static_assert(bidirectional_iterator<typename A::const_iterator>);
  static_assert(bidirectional_iterator<typename A::reverse_iterator>);
  static_assert(bidirectional_iterator<typename A::const_reverse_iterator>);
  static_assert(!random_access_iterator<typename A::iterator>);
  static_assert(convertible_to<typename A::iterator,typename A::const_iterator>);
  static_assert(!convertible_to<typename A::const_iterator,typename A::iterator>);
  static_assert(is_same_v<decltype(declval<A&>()[0]),T&>);
  static_assert(is_same_v<decltype(declval<const A&>()[0]),const T&>);
  static_assert(is_same_v<decltype(declval<A&>().front()),T&>);
  static_assert(is_same_v<decltype(declval<const A&>().back()),const T&>);
  static_assert(is_same_v<iter_reference_t<typename A::iterator>,T&>);
  static_assert(is_same_v<iter_reference_t<typename A::const_iterator>,const T&>);
  static_assert(is_same_v<decltype(declval<A&>().size()),ll>);
  static_assert(is_same_v<decltype(declval<A&>().pop(0)),T>);
  static_assert(is_same_v<decltype(declval<A&>().to_vector()),vc<T>>);
}

template<class T> void typed(const T& x,const T& y,const T& z){
  concepts<T>();
  ll b=BucketListTestAccess::base<T>;
  BucketList<T> a;
  verify(a,{});
  BucketList<T> zeros(2*b+1);
  verify(zeros,vc<T>(2*b+1));
  BucketList<T> filled(2*b+1,x);
  verify(filled,vc<T>(2*b+1,x));
  vc<T> v(3*b+3,x);
  v[b-1]=y; v[b]=z; v[2*b]=y;
  BucketList<T> from(v);
  verify(from,v);
  vc<T> moved=v;
  BucketList<T> mv(std::move(moved));
  BL_CHECK(moved.empty());
  verify(mv,v);
  moved.pb(x);
  BucketList<T> list{x,y,z};
  verify(list,{x,y,z});
  list.reverse(0,3);
  verify(list,{z,y,x});
  list.rotate(0,1,3);
  verify(list,{y,x,z});
  a=from;
  verify(a,v);
  BL_CHECK(a==from);
  auto& self=a;
  a=self; a=std::move(self);
  verify(a,v);
  BucketList<T> moved_list(std::move(a));
  verify(a,{});
  verify(moved_list,v);
  a.push_back(z);
  moved_list=std::move(a);
  verify(a,{});
  verify(moved_list,{z});
  a.swap(from);
  verify(a,v);
  verify(from,{});
  a.join(a); a.insert(0,a); a.join(std::move(a)); a.insert(a.size(),std::move(a));
  verify(a,v);

  a.reverse();
  std::reverse(v.begin(),v.end());
  auto flags=BucketListTestAccess::flags(a);
  a.reverse(b-2,b+3);
  std::reverse(v.begin()+b-2,v.begin()+b+3);
  a.rotate(b-2,b,b+3);
  std::rotate(v.begin()+b-2,v.begin()+b,v.begin()+b+3);
  verify(a,v);
  a[b]=z; v[b]=z;
  a.front()=y; v.front()=y;
  a.back()=z; v.back()=z;
  auto it=a.begin();
  typename BucketList<T>::const_iterator cit=it;
  BL_CHECK(it==cit && cit==it);
  BL_CHECK(it.operator->()==std::addressof(a.front()));
  ll i=0;
  for(;it!=a.end();){
    auto old=it++;
    BL_CHECK(*old==v[i]);
    *old=x; v[i++]=x;
  }
  for(auto rit=a.rbegin();rit!=a.rend();++rit) *rit=y;
  std::fill(v.begin(),v.end(),y);
  BL_CHECK(BucketListTestAccess::flags(a)==flags);
  verify(a,v);
  it=a.end();
  for(ll j=a.size();j>0;){
    auto old=it--;
    BL_CHECK(*it==v[--j]);
    auto next_it=it;
    BL_CHECK(++next_it==old);
  }
  BL_CHECK(it==a.begin());

  a.insert(b,a[0]); v.insert(v.begin()+b,T(v[0]));
  a.push_front(a.back()); v.insert(v.begin(),T(v.back()));
  a.push_back(a.front()); v.pb(T(v.front()));
  a.resize(a.size()+b,a[b]); v.resize(v.size()+b,T(v[b]));
  verify(a,v);
  a.insert(1,vc<T>{x,y,z}); v.insert(v.begin()+1,{x,y,z});
  const vc<T> more={z,x};
  a.insert(b,more); v.insert(v.begin()+b,more.begin(),more.end());
  verify(a,v);
  a.resize(a.size()+3); v.resize(v.size()+3);
  a.resize(a.size()-4,x); v.resize(v.size()-4,x);
  verify(a,v);
  a.reverse(b-1,2*b+1); std::reverse(v.begin()+b-1,v.begin()+2*b+1);
  a.rotate(1,b,2*b); std::rotate(v.begin()+1,v.begin()+b,v.begin()+2*b);
  verify(a,v);
  auto tail=a.split(b);
  vc<T> tv(v.begin()+b,v.end()); v.resize(b);
  verify(a,v); verify(tail,tv);
  a.join(std::move(tail)); v.insert(v.end(),tv.begin(),tv.end());
  verify(a,v); verify(tail,{});
  auto mid=a.extract(b-1,2*b+1);
  tv.assign(v.begin()+b-1,v.begin()+2*b+1);
  v.erase(v.begin()+b-1,v.begin()+2*b+1);
  verify(a,v); verify(mid,tv);
  a.insert(1,std::move(mid)); v.insert(v.begin()+1,tv.begin(),tv.end());
  verify(a,v); verify(mid,{});
  BL_CHECK(a.pop(b)==v[b]); v.erase(v.begin()+b);
  a.pop_front(); v.erase(v.begin());
  a.pop_back(); v.pop_back();
  a.erase(1); v.erase(v.begin()+1);
  a.erase(2,5); v.erase(v.begin()+2,v.begin()+5);
  verify(a,v);
  BL_CHECK(a.count(x)==std::count(v.begin(),v.end(),x));
  auto found=std::find(v.begin(),v.end(),z);
  BL_CHECK(a.find(z)==(found==v.end()?-1:found-v.begin()));
  BL_CHECK(a.contains(y)==(std::find(v.begin(),v.end(),y)!=v.end()));
  a.sort(); std::sort(v.begin(),v.end()); verify(a,v);
  a.stable_sort(greater<T>{}); std::stable_sort(v.begin(),v.end(),greater<T>{}); verify(a,v);
  a.sort(greater<T>{}); std::sort(v.begin(),v.end(),greater<T>{}); verify(a,v);
  a.stable_sort(); std::stable_sort(v.begin(),v.end()); verify(a,v);
  ll calls=0;
  ll removed=a.erase_if([&](const T& val){ ++calls; return val==y; });
  BL_CHECK(calls==std::ssize(v));
  BL_CHECK(removed==ll(std::erase(v,y)));
  verify(a,v);
  a.clear(); verify(a,{});
  BL_CHECK(a.find(x)==-1 && !a.contains(x) && a.count(x)==0);
  BL_CHECK(a.erase_if([](const T&){ return true; })==0);
}

void exhaustive(){
  phase="exhaustive";
  for(ll n=0;n<=9;++n){
    vl v(n); iota(v.begin(),v.end(),0);
    forc(l,0,n) forc(r,l,n){
      BucketList<ll> a(v);
      auto ref=v;
      a.reverse(l,r); std::reverse(ref.begin()+l,ref.begin()+r);
      verify(a,ref);
      a=BucketList<ll>(v); ref=v;
      auto mid=a.extract(l,r);
      verify(mid,vl(v.begin()+l,v.begin()+r));
      ref.erase(ref.begin()+l,ref.begin()+r);
      verify(a,ref);
      a.insert(l,mid); verify(a,v); verify(mid,{});
      a.erase(l,r); verify(a,ref);
      forc(m,l,r){
        a=BucketList<ll>(v); ref=v;
        a.rotate(l,m,r); std::rotate(ref.begin()+l,ref.begin()+m,ref.begin()+r);
        verify(a,ref);
      }
    }
    forc(k,0,n){
      BucketList<ll> a(v);
      auto tail=a.split(k);
      verify(a,vl(v.begin(),v.begin()+k)); verify(tail,vl(v.begin()+k,v.end()));
      a.join(tail); verify(a,v); verify(tail,{});
    }
  }
}

void random_test(ll initial,ll steps){
  phase="random";
  array<BucketList<ll>,3> a;
  array<vl,3> v;
  rep(i,3){
    v[i].resize(initial);
    for(auto& x:v[i]) x=rng()%101;
    a[i]=BucketList<ll>(v[i]);
  }
  for(step=0;step<steps;++step){
    ll i=rng()%3,j=(i+1+rng()%2)%3;
    auto& x=a[i]; auto& y=a[j];
    auto& p=v[i]; auto& q=v[j];
    ll n=x.size(),k=rng()%(n+1),l=rng()%(n+1),r=rng()%(n+1);
    if(l>r) std::swap(l,r);
    ll m=l+rng()%(r-l+1),val=rng()%101;
    switch(rng()%18){
      case 0: x.insert(k,val); p.insert(p.begin()+k,val); break;
      case 1: if(k<n){ x.erase(k); p.erase(p.begin()+k); } break;
      case 2: x.reverse(); std::reverse(p.begin(),p.end()); break;
      case 3: x.reverse(l,r); std::reverse(p.begin()+l,p.begin()+r); break;
      case 4: x.rotate(l,m,r); std::rotate(p.begin()+l,p.begin()+m,p.begin()+r); break;
      case 5: {
        auto tail=x.split(k);
        vl tv(p.begin()+k,p.end()); p.resize(k);
        verify(x,p); verify(tail,tv);
        y.join(tail); q.insert(q.end(),tv.begin(),tv.end()); verify(tail,{});
        break;
      }
      case 6: {
        auto mid=x.extract(l,r);
        vl mv(p.begin()+l,p.begin()+r); p.erase(p.begin()+l,p.begin()+r);
        verify(x,p); verify(mid,mv);
        ll pos=rng()%(q.size()+1);
        y.insert(pos,mid); q.insert(q.begin()+pos,mv.begin(),mv.end()); verify(mid,{});
        break;
      }
      case 7: x.insert(k,y); p.insert(p.begin()+k,q.begin(),q.end()); q.clear(); break;
      case 8: x.erase(l,r); p.erase(p.begin()+l,p.begin()+r); break;
      case 9: if(k<n){ BL_CHECK(x.pop(k)==p[k]); p.erase(p.begin()+k); } break;
      case 10: x.push_back(val); p.pb(val); break;
      case 11: x.push_front(val); p.insert(p.begin(),val); break;
      case 12: if(k<n){ x[k]=val; p[k]=val; } break;
      case 13: {
        ll size=rng()%(2*initial+1);
        x.resize(size,val); p.resize(size,val); break;
      }
      case 14: {
        vl add(rng()%max(1LL,initial/2),val);
        x.insert(k,add); p.insert(p.begin()+k,add.begin(),add.end()); break;
      }
      case 15: {
        ll calls=0;
        ll cnt=x.erase_if([&](const ll& z){ ++calls; return z%11==0; });
        BL_CHECK(calls==n);
        BL_CHECK(cnt==ll(std::erase_if(p,[](ll z){ return z%11==0; })));
        break;
      }
      case 16: x.swap(y); p.swap(q); break;
      case 17: x.join(y); p.insert(p.end(),q.begin(),q.end()); q.clear(); break;
    }
    rep(jj,3) verify(a[jj],v[jj]);
    if(p.size()>size_t(8*initial+64)){
      x.resize(initial); p.resize(initial); verify(x,p);
    }
  }
}

void boundaries(){
  phase="boundaries";
  ll b=BucketListTestAccess::base<ll>;
  vl v(5*b+1); iota(v.begin(),v.end(),0);
  for(ll k:{1LL,b-1,b,b+1,2*b-1,2*b,2*b+1,5*b}){
    for(bool rev:{false,true}){
      BucketList<ll> a(v);
      vl ref=v;
      if(rev){ a.reverse(); std::reverse(ref.begin(),ref.end()); }
      auto tail=a.split(k);
      verify(a,vl(ref.begin(),ref.begin()+k)); verify(tail,vl(ref.begin()+k,ref.end()));
      a.join(tail); verify(a,ref); verify(tail,{});
      a.insert(k,-1); ref.insert(ref.begin()+k,-1); verify(a,ref);
      a.erase(k); ref.erase(ref.begin()+k); verify(a,ref);
    }
  }
  BucketList<ll> a;
  vl ref;
  rep(i,5*b+7){
    a.push_front(i); ref.insert(ref.begin(),i);
    BucketListTestAccess::verify(a);
  }
  verify(a,ref);
  a.reverse(); std::reverse(ref.begin(),ref.end());
  while(!ref.empty()){
    a.pop_back(); ref.pop_back();
    BucketListTestAccess::verify(a);
    if(ref.size()%b==0) verify(a,ref);
  }
  verify(a,{});
  a.resize(200000,7); BucketListTestAccess::verify(a);
  a.erase(1,199999); verify(a,{7,7});
  a.resize(4*b,9); ref=vl(4*b,9); ref[0]=ref[1]=7; verify(a,ref);
  a.erase_if([](ll){ return true; }); verify(a,{});
}

void short_ranges(){
  phase="short ranges";
  ll b=BucketListTestAccess::base<ll>,limit=BucketListTestAccess::short_limit<ll>;
  ll n=4*b+3;
  vl initial(n);
  iota(initial.begin(),initial.end(),0);
  for(int mode=0;mode<3;++mode){
    BucketList<ll> base(initial);
    vl v=initial;
    if(mode==1){
      base.reverse();
      std::reverse(v.begin(),v.end());
    }else if(mode==2){
      auto tail=base.split(2*b);
      tail.reverse();
      base.join(tail);
      std::reverse(v.begin()+2*b,v.end());
      auto flags=BucketListTestAccess::flags(base);
      BL_CHECK(std::count(flags.begin(),flags.end(),true)>0);
      BL_CHECK(std::count(flags.begin(),flags.end(),false)>0);
    }
    verify(base,v);
    for(ll len:{0LL,1LL,2LL,max(0LL,limit-1),limit,limit+1}){
      for(ll l:{0LL,1LL,b-1,b,b+1,2*b-1,2*b,2*b+1,n-len}){
        if(l+len>n) continue;
        ll r=l+len;
        {
          auto a=base;
          auto layout=BucketListTestAccess::layout(a);
          auto ref=v;
          a.reverse(l,r);
          std::reverse(ref.begin()+l,ref.begin()+r);
          verify(a,ref);
          if(len<=limit) BL_CHECK(BucketListTestAccess::layout(a)==layout);
        }
        for(ll m:{l,min(l+1,r),l+len/2,max(l,r-1),r}){
          auto a=base;
          auto layout=BucketListTestAccess::layout(a);
          auto ref=v;
          a.rotate(l,m,r);
          std::rotate(ref.begin()+l,ref.begin()+m,ref.begin()+r);
          verify(a,ref);
          if(len<=limit || m==l || m==r) BL_CHECK(BucketListTestAccess::layout(a)==layout);
        }
      }
    }
  }

  // 短い列の全区間操作もバケットを維持する．
  for(ll len:{0LL,1LL,limit}){
    vl v(len);
    iota(v.begin(),v.end(),0);
    BucketList<ll> a(v);
    a.reverse();
    std::reverse(v.begin(),v.end());
    auto layout=BucketListTestAccess::layout(a);
    a.reverse(0,len);
    std::reverse(v.begin(),v.end());
    verify(a,v);
    BL_CHECK(BucketListTestAccess::layout(a)==layout);
    a.rotate(0,len/2,len);
    std::rotate(v.begin(),v.begin()+len/2,v.end());
    verify(a,v);
    BL_CHECK(BucketListTestAccess::layout(a)==layout);
  }
}

struct GuardedMove {
  ll value;
  inline static ll moves=0;
  explicit GuardedMove(ll x):value(x){}
  GuardedMove(const GuardedMove&)=delete;
  GuardedMove& operator=(const GuardedMove&)=delete;
  GuardedMove(GuardedMove&& src) noexcept:value(std::exchange(src.value,-1)){ ++moves; }
  GuardedMove& operator=(GuardedMove&& src) noexcept {
    BL_CHECK(this!=&src);
    value=std::exchange(src.value,-1);
    ++moves;
    return *this;
  }
};

void erase_if_moves(){
  phase="erase_if moves";
  ll b=BucketListTestAccess::base<GuardedMove>,n=3*b+1;
  // 削除なし・全削除・交互・先頭のみ・末尾のみ．
  for(int mode=0;mode<5;++mode){
    vc<GuardedMove> v;
    rep(i,n) v.eb(i);
    BucketList<GuardedMove> a(std::move(v));
    auto tail=a.split(b);
    tail.reverse();
    a.join(tail);
    vl logical;
    for(const auto& x:a) logical.pb(x.value);
    vl expected;
    auto remove=[&](ll k){
      return mode==1 || (mode==2 && k%2==0) ||
             (mode==3 && k==0) || (mode==4 && k==n-1);
    };
    rep(i,n) if(!remove(i)) expected.pb(logical[i]);
    GuardedMove::moves=0;
    ll calls=0;
    ll removed=a.erase_if([&](auto& x){
      static_assert(is_const_v<remove_reference_t<decltype(x)>>);
      BL_CHECK(calls<n && x.value==logical[calls]);
      return remove(calls++);
    });
    BL_CHECK(calls==n);
    BL_CHECK(removed==n-std::ssize(expected));
    if(mode==0 || mode==1) BL_CHECK(GuardedMove::moves==0);
    BucketListTestAccess::verify(a);
    BL_CHECK(a.size()==std::ssize(expected));
    ll i=0;
    for(const auto& x:a) BL_CHECK(x.value==expected[i++]);
    BL_CHECK(i==a.size());
  }
}

void stable(){
  phase="stable";
  using P=pair<ll,ll>;
  ll b=BucketListTestAccess::base<P>;
  vc<P> v(4*b+3);
  rep(i,std::ssize(v)) v[i]={i%7,i};
  BucketList<P> a(v);
  a.reverse(); std::reverse(v.begin(),v.end());
  auto cmp=[](const P& x,const P& y){ return x.first<y.first; };
  a.stable_sort(cmp); std::stable_sort(v.begin(),v.end(),cmp); verify(a,v);
  a.reverse(); std::reverse(v.begin(),v.end());
  vc<P> seen;
  ll cnt=a.erase_if([&](const P& x){ seen.pb(x); return x.first%2==0; });
  BL_CHECK(seen==v);
  BL_CHECK(cnt==ll(std::erase_if(v,[](const P& x){ return x.first%2==0; })));
  verify(a,v);
}

struct Tracked {
  ll value=0;
  inline static ll copies=0,moves=0;
  Tracked()=default;
  explicit Tracked(ll x):value(x){}
  Tracked(const Tracked& x):value(x.value){ ++copies; }
  Tracked(Tracked&& x) noexcept:value(x.value){ ++moves; }
  Tracked& operator=(const Tracked& x){ value=x.value; ++copies; return *this; }
  Tracked& operator=(Tracked&& x) noexcept { value=x.value; ++moves; return *this; }
};

void boundary_transfers(){
  phase="boundary transfers";
  ll b=BucketListTestAccess::base<Tracked>;
  vc<Tracked> v;
  rep(i,30*b) v.eb(i);
  BucketList<Tracked> a(std::move(v));
  a.reverse();
  Tracked::copies=Tracked::moves=0;
  auto tail=a.split(10*b);
  a.join(tail);
  BL_CHECK(Tracked::copies==0 && Tracked::moves==0);
  auto mid=a.extract(3*b+1,25*b-1);
  a.insert(3*b+1,mid);
  BL_CHECK(Tracked::copies==0 && Tracked::moves<12*b);
  BucketListTestAccess::verify(a);
  BucketListTestAccess::verify(tail);
  BucketListTestAccess::verify(mid);
  ll k=30*b;
  for(const auto& x:a) BL_CHECK(x.value==--k);
  BL_CHECK(k==0);
}

void move_only(){
  phase="move-only";
  vc<unique_ptr<ll>> v;
  rep(i,3000) v.pb(make_unique<ll>(i));
  BucketList<unique_ptr<ll>> a(std::move(v));
  BL_CHECK(v.empty());
  a.reverse();
  auto tail=a.split(1234);
  a.join(tail);
  a.sort([](const auto& x,const auto& y){ return *x<*y; });
  ll k=0;
  for(auto& x:a) BL_CHECK(*x==k++);
  BL_CHECK(k==3000);
  BL_CHECK(*a.pop(10)==10);
  a.erase_if([](const auto& x){ return *x%2; });
  BucketListTestAccess::verify(a);
}
}

int main(){
  using namespace bucket_list_test;
  phase="types";
  typed<ll>(1,2,3);
  typed<bool>(false,true,false);
  typed<pair<ll,ll>>({1,2},{2,3},{3,4});
  typed<tuple<ll,ll,ll>>({1,2,3},{2,3,4},{3,4,5});
  typed<string>("alpha","beta","gamma");
  exhaustive();
  boundaries();
  short_ranges();
  erase_if_moves();
  stable();
  move_only();
  boundary_transfers();
  random_test(16,5000);
  random_test(3*BucketListTestAccess::base<ll>,2500);
  cout<<"PASS bucket_list seed="<<seed<<'\n';
}
