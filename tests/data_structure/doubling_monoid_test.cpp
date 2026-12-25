#include <Library/data_structure/doubling_monoid.hpp>
#include <Library/math/monoid.hpp>

#ifndef NDEBUG
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {
constexpr ull seed=0xD0B11AA02026ULL;
constexpr ll largest=numeric_limits<ll>::max();
ll trial=0;

template<class S> S add(S a,S b){ return a+b; }
template<class S> S zero(){ return 0; }
ll maximum(ll a,ll b){ return max(a,b); }
ll bottom(){ return numeric_limits<ll>::min(); }
bool always(ll){ return true; }
bool never(ll){ return false; }

using Sum=DoublingMonoid<ll,add<ll>,zero<ll>>;
using WideSum=DoublingMonoid<i128,add<i128>,zero<i128>>;
using Max=DoublingMonoid<ll,maximum,bottom>;
static_assert(is_same_v<doubling_monoid<ll,add<ll>,zero<ll>>,Sum>);
static_assert(is_constructible_v<Sum,const vl&,const vector<ll>&>);
static_assert(is_constructible_v<Sum,const vl&,const vector<ll>&,ll>);
static_assert(is_same_v<decltype(declval<const Sum&>().size()),ll>);
static_assert(is_same_v<decltype(declval<const Sum&>().limit()),ll>);
static_assert(is_same_v<decltype(&Sum::extend),void (Sum::*)(ll)>);
static_assert(is_same_v<decltype(&Sum::jump),ll (Sum::*)(ll,ll)>);
static_assert(is_same_v<decltype(&Sum::prod),ll (Sum::*)(ll,ll)>);
static_assert(is_same_v<decltype(&Sum::jump_prod),pair<ll,ll> (Sum::*)(ll,ll)>);
static_assert(is_same_v<decltype(declval<Sum&>().max_right(0,0,always)),ll>);
static_assert(is_same_v<decltype(declval<Sum&>().min_right(0,0,never)),ll>);
static_assert(is_same_v<decltype(declval<Sum&>().max_right(0,always)),ll>);
static_assert(is_same_v<decltype(declval<Sum&>().min_right(0,never)),ll>);

void check(bool ok,const char* label,ll v=-1,ll k=-1,ll threshold=-1){
  if(ok) return;
  cerr << label << " seed=" << seed << " case=" << trial
       << " v=" << v << " k=" << k << " threshold=" << threshold << '\n';
  exit(1);
}

template<class Table,class S,class F,class G>
void verify_search(Table& table,ll v,const vector<S>& prefix,F f,G g,ll threshold){
  const ll k=ssize(prefix)-1;
  ll last=0,first=-1;
  for(ll i=0;i<=k;++i){
    if(f(prefix[i])) last=i;
    if(first<0 && g(prefix[i])) first=i;
  }
  check(table.max_right(v,k,f)==last,"naive max_right",v,k,threshold);
  check(table.min_right(v,k,g)==first,"naive min_right",v,k,threshold);
}

ll covered(ll k){
  ll result=1;
  while(result<k) result=2*result+1;
  return result;
}

void boundary_cases(){
  for(ll K:{0LL,1LL,largest}){
    Sum empty({},{},K);
    empty.extend(largest);
    check(empty.size()==0 && empty.limit()==0,"empty size or limit",-1,K);
  }
  Sum no_steps({1,0},{5,8});
  check(no_steps.size()==2 && no_steps.limit()==1,"default size or limit");
  for(ll v=0;v<2;++v){
    check(no_steps.jump(v,0)==v && no_steps.prod(v,0)==0 &&
          no_steps.jump_prod(v,0)==pair{v,0LL},"zero steps query",v,0);
    check(no_steps.max_right(v,0,always)==0 && no_steps.min_right(v,0,always)==0 &&
          no_steps.min_right(v,0,never)==-1 && no_steps.limit()==1,"zero steps search",v,0);
  }
  Sum self({0},{1},largest);
  check(self.jump_prod(0,largest)==pair{0LL,largest},"maximum sum and length",0,largest);
  auto before=[](ll x){ return x<largest; };
  auto at_limit=[](ll x){ return x==largest; };
  check(self.max_right(0,largest,before)==largest-1 &&
        self.min_right(0,largest,at_limit)==largest,"first match at LLONG_MAX",0,largest);
  check(self.max_right(0,largest,always)==largest && self.min_right(0,largest,never)==-1 &&
        self.min_right(0,largest,always)==0,"constant predicates",0,largest);

  vl A{1,2,0},W{3,4,8};
  Sum copied_input(A,W);
  A.assign(3,0);
  W.assign(3,0);
  check(copied_input.jump_prod(0,2)==pair{2LL,7LL},"input ownership",0,2);
  ++trial;
}

void lazy_cases(){
  Sum sum({1,0},{5,8});
  sum.extend(2);
  check(sum.limit()==3 && sum.jump_prod(0,3)==pair{1LL,18LL},"explicit extension");
  sum.extend(0);
  check(sum.prod(0,1)==5 && sum.limit()==3,"small requests keep the table");
  check(sum.prod(0,4)==26 && sum.limit()==7,"prod extension",0,4);
  check(sum.jump_prod(0,8)==pair{0LL,52LL} && sum.limit()==15,"jump_prod extension",0,8);
  check(sum.max_right(0,16,always)==16 && sum.limit()==31,"bounded max_right extension",0,16);
  check(sum.min_right(0,32,never)==-1 && sum.limit()==63,"bounded min_right extension",0,32);

  Sum all({0},{1}),none({0},{1});
  check(all.max_right(0,always)==largest && all.limit()==largest,"unbounded all true");
  check(none.min_right(0,always)==0 && none.limit()==1,"unbounded match at zero");
  check(none.min_right(0,largest,always)==0 && none.limit()==1,"bounded match at zero");
  check(none.min_right(0,never)==-1 && none.limit()==largest,"unbounded all false");
}

void unbounded_boundaries(){
  for(int bit=0;bit<63;++bit){
    const ll power=1LL<<bit;
    for(ll boundary:{power-1,power,power+1}){
      if(boundary==0) continue;
      Sum max_table({0},{1}),min_table({0},{1});
      check(max_table.max_right(0,[boundary](ll x){ return x<boundary; })==boundary-1 &&
            max_table.limit()==covered(boundary),"unbounded max_right boundary",0,boundary);
      check(min_table.min_right(0,[boundary](ll x){ return x>=boundary; })==boundary &&
            min_table.limit()==covered(boundary),"unbounded min_right boundary",0,boundary);
    }
  }
  Sum max_table({0},{1}),min_table({0},{1});
  check(max_table.max_right(0,[](ll x){ return x<largest; })==largest-1 &&
        max_table.limit()==largest,"unbounded last true before LLONG_MAX",0,largest);
  check(min_table.min_right(0,[](ll x){ return x>=largest; })==largest &&
        min_table.limit()==largest,"unbounded first true at LLONG_MAX",0,largest);
  check(min_table.min_right(0,[](ll x){ return x>=3; })==3 && min_table.limit()==largest,
        "small unbounded request keeps the table",0,3);
}

void exhaustive_cases(){
  const ll K=9;
  for(ll n=1;n<=3;++n){
    ll cases=1;
    for(ll i=0;i<n;++i) cases*=n;
    vl A(n),W(n);
    for(ll code=0;code<cases;++code){
      ll digits=code;
      for(ll& x:A){
        x=digits%n;
        digits/=n;
      }
      for(ll mask=0;mask<(1LL<<n);++mask){
        for(ll v=0;v<n;++v) W[v]=(mask>>v)&1;
        Sum sum(A,W,K);
        check(sum.size()==n && sum.limit()==covered(K),"exhaustive size or limit");
        for(ll v=0;v<n;++v){
          ll end=v;
          vl prefix{0};
          for(ll k=0;k<=K;++k){
            check(sum.jump(v,k)==end && sum.prod(v,k)==prefix.back() &&
                  sum.jump_prod(v,k)==pair{end,prefix.back()},"exhaustive query",v,k);
            for(ll threshold=0;threshold<=prefix.back()+1;++threshold){
              auto below=[threshold](ll x){ return x<threshold+1; };
              auto reach=[threshold](ll x){ return x>=threshold; };
              verify_search(sum,v,prefix,below,reach,threshold);
            }
            prefix.push_back(prefix.back()+W[end]);
            end=A[end];
          }
        }
        ++trial;
      }
    }
  }
}

void random_cases(){
  mt19937_64 rng(seed);
  for(int t=0;t<200;++t){
    const ll n=1+ll(rng()%50),K=ll(rng()%66);
    vl A(n),W(n);
    for(ll v=0;v<n;++v){
      A[v]=ll(rng()%ull(n));
      W[v]=ll(rng()%17);
    }
    Sum sum(A,W);
    vl signed_weights=W;
    for(ll& x:signed_weights) x-=8;
    Max mx(A,signed_weights);
    for(int q=0;q<18;++q){
      const ll v=ll(rng()%ull(n)),k=ll(rng()%ull(K+1));
      ll end=v;
      vl sums{0},maxima{bottom()};
      for(ll i=0;i<k;++i){
        sums.push_back(sums.back()+W[end]);
        maxima.push_back(max(maxima.back(),signed_weights[end]));
        end=A[end];
      }
      check(sum.jump_prod(v,k)==pair{end,sums.back()},"random sum",v,k);
      check(mx.jump_prod(v,k)==pair{end,maxima.back()},"random maximum",v,k);
      const ll sum_bound=ll(rng()%ull(sums.back()+2));
      verify_search(sum,v,sums,[sum_bound](ll x){ return x<=sum_bound; },
                    [sum_bound](ll x){ return x>=sum_bound; },sum_bound);
      const ll max_bound=ll(rng()%19)-9;
      verify_search(mx,v,maxima,[max_bound](ll x){ return x<=max_bound; },
                    [max_bound](ll x){ return x>=max_bound; },max_bound);
    }
    ++trial;
  }
}

struct SumOrbit {
  vl order;
  vector<i128> prefix{0};
  ll cycle_start;

  SumOrbit(const vl& A,const vector<i128>& W,ll v){
    vl seen(A.size(),-1);
    while(seen[v]==-1){
      seen[v]=ssize(order);
      order.push_back(v);
      prefix.push_back(prefix.back()+W[v]);
      v=A[v];
    }
    cycle_start=seen[v];
  }

  pair<ll,i128> query(ll k) const {
    if(k<ssize(order)) return {order[k],prefix[k]};
    const ll period=ssize(order)-cycle_start;
    const ll rest=k-cycle_start;
    const ll end=cycle_start+rest%period;
    const i128 round=prefix.back()-prefix[cycle_start];
    return {order[end],prefix[end]+round*(rest/period)};
  }

  ll first_at_least(ll k,i128 threshold) const {
    if(query(k).second<threshold) return -1;
    ll lo=0,hi=k;
    while(lo<hi){
      const ll mid=lo+(hi-lo)/2;
      if(query(mid).second<threshold) lo=mid+1;
      else hi=mid;
    }
    return lo;
  }
};

void verify_large(WideSum& sum,const SumOrbit& ref,ll v,ll k){
  const auto expected=ref.query(k);
  check(sum.jump(v,k)==expected.first && sum.prod(v,k)==expected.second &&
        sum.jump_prod(v,k)==expected,"orbit query",v,k);
  for(i128 threshold:{i128(0),expected.second/2,expected.second,expected.second+1}){
    const ll first=ref.first_at_least(k,threshold);
    const ll after=ref.first_at_least(k,threshold+1);
    check(sum.min_right(v,k,[threshold](i128 x){ return x>=threshold; })==first,
          "orbit min_right",v,k);
    check(sum.max_right(v,k,[threshold](i128 x){ return x<=threshold; })==(after<0 ? k : after-1),
          "orbit max_right",v,k);
  }
}

void huge_cases(){
  const vl A{1,2,3,1,2,4,7,6,8};
  const vector<i128> W{4,0,7,0,0,3,6,0,0};
  vector<SumOrbit> orbits;
  for(ll v=0;v<ssize(A);++v) orbits.emplace_back(A,W,v);
  for(int bit=0;bit<63;++bit){
    const ll power=1LL<<bit;
    for(ll K:{power-1,power,power+1}){
      WideSum sum(A,W,K);
      check(sum.size()==ssize(A) && sum.limit()==covered(K),"power boundary size or limit",-1,K);
      for(ll v=0;v<ssize(A);++v) verify_large(sum,orbits[v],v,K);
      ++trial;
    }
  }
  WideSum sum(A,W,largest),lazy(A,W);
  mt19937_64 rng(seed+1);
  for(ll v=0;v<ssize(A);++v){
    for(ll k:{largest-2,largest-1,largest}) verify_large(sum,orbits[v],v,k);
    for(int q=0;q<20;++q){
      const ll k=ll(rng()>>1);
      const auto& ref=orbits[v];
      verify_large(sum,ref,v,k);
      const i128 threshold=ref.query(k).second+(q%2);
      const ll first=ref.first_at_least(largest,threshold);
      check(lazy.min_right(v,[threshold](i128 x){ return x>=threshold; })==first,
            "unbounded orbit min_right",v,k);
      const ll after=ref.first_at_least(largest,threshold+1);
      check(lazy.max_right(v,[threshold](i128 x){ return x<=threshold; })==
            (after<0 ? largest : after-1),"unbounded orbit max_right",v,k);
    }
  }
  ++trial;
}

string concat(const string& a,const string& b){ return a+b; }
string empty_text(){ return {}; }

struct Join {
  using S=string;
  static S op(const S& a,const S& b){ return a+b; }
  static S e(){ return {}; }
};
static_assert(is_same_v<doubling_monoid<Join>,doubling_monoid<string,Join::op,Join::e>>);
static_assert(is_same_v<doubling_monoid<monoid_sum>,DoublingMonoid<ll,monoid_sum::op,monoid_sum::e>>);

template<class S,auto op,auto e>
S first_weight(doubling_monoid<S,op,e>& table){ return table.prod(0,1); }

void monoid_cases(){
  const vl A{2,0,1};
  doubling_monoid<Join> text(A,{"a","b","c"});
  check(text.prod(0,0).empty() && text.prod(0,5)=="acbac","custom ordered monoid");
  doubling_monoid<MonoidSum<int>> sum(A,{1,2,3},4);
  check(first_weight(sum)==1,"alias deduction");
  check(sum.jump_prod(0,5)==pair{1LL,10} &&
        sum.max_right(0,5,[](int x){ return x<=6; })==3,"integer sum");
  using Entry=pair<ll,ll>;
  const vector<Entry> weights{{4,0},{4,1},{4,2}};
  doubling_monoid<monoid_argmin> mn(A,weights);
  doubling_monoid<monoid_argmax> mx(A,weights);
  check(mn.prod(2,0)==Entry{0,-1} && mx.prod(2,0)==Entry{0,-1},"empty arg aggregation");
  check(mn.prod(2,2)==weights[1] && mx.prod(2,2)==weights[1],"smaller index visited later");
  ++trial;
}

struct Affine {
  ll a,b;
  Affine()=delete;
  Affine(ll a_,ll b_): a(a_),b(b_) {}
  ll apply(ll x) const { return (a*x+b)%97; }
  bool operator==(const Affine&) const=default;
};

Affine compose(const Affine& a,const Affine& b){ return {b.a*a.a%97,b.apply(a.b)}; }
Affine identity(){ return {1,0}; }

void noncommutative_cases(){
  const vl A{1,2,3,4,5,6,1};
  const vector<string> W{"a","","bc","","x","yz",""};
  const vector<Affine> maps{{2,1},{3,4},{5,6},{1,0},{2,7},{3,8},{1,0}};
  const ll K=18;
  DoublingMonoid<string,concat,empty_text> text(A,W);
  DoublingMonoid<Affine,compose,identity> affine(A,maps);
  for(ll v=0;v<ssize(A);++v){
    ll end=v,at_zero=0,at_one=1;
    vector<string> prefix(1);
    for(ll k=0;k<=K;++k){
      check(text.jump_prod(v,k)==pair{end,prefix.back()},"ordered concatenation",v,k);
      const auto [next,map]=affine.jump_prod(v,k);
      check(next==end && map.apply(0)==at_zero && map.apply(1)==at_one &&
            affine.prod(v,k)==map,"ordered affine composition",v,k);
      for(ll cut=0;cut<=k;++cut){
        const string target=prefix[cut]+'#';
        auto matches=[&target](const string& x){ return target.starts_with(x); };
        auto differs=[&target](const string& x){ return !target.starts_with(x); };
        verify_search(text,v,prefix,matches,differs,cut);
      }
      prefix.push_back(prefix.back()+W[end]);
      at_zero=maps[end].apply(at_zero);
      at_one=maps[end].apply(at_one);
      end=A[end];
    }
    const string target=prefix.back()+'#';
    string acc;
    end=v;
    ll first=0;
    do {
      acc+=W[end];
      end=A[end];
      ++first;
    }while(target.starts_with(acc));
    check(text.max_right(v,[&target](const string& x){ return target.starts_with(x); })==first-1,
          "unbounded ordered max_right",v,first);
    check(text.min_right(v,[&target](const string& x){ return !target.starts_with(x); })==first,
          "unbounded ordered min_right",v,first);
  }
  ++trial;
}

ll op_calls=0,identity_calls=0;
ll counted_add(ll a,ll b){ ++op_calls; return a+b; }
ll counted_identity(){ ++identity_calls; return 0; }

void operation_counts(){
  op_calls=identity_calls=0;
  DoublingMonoid<ll,counted_add,counted_identity> table({1,0},{1,1});
  check(op_calls==0 && identity_calls==0,"base level uses the input values");
  check(table.jump(0,4)==0 && table.limit()==7 && op_calls==4 && identity_calls==0,
        "jump builds both tables only for new levels",0,4);
  table.extend(1);
  check(table.jump(0,3)==1 && table.limit()==7 && op_calls==4 && identity_calls==0,
        "small requests do not rebuild",0,3);
  check(table.prod(0,4)==4 && op_calls==5 && identity_calls==1,"jump built aggregate values",0,4);
  op_calls=identity_calls=0;
  table.extend(largest);
  check(table.limit()==largest && op_calls==2*(63-3) && identity_calls==0,
        "extend appends only missing levels",0,largest);
  op_calls=identity_calls=0;
  check(table.jump(0,largest)==1 && table.jump(1,0)==1,"jump only",0,largest);
  check(op_calls==0 && identity_calls==0,"jump calls no aggregate operations",0,largest);
  const ll bound=largest/3;
  auto within=[bound](ll x){ return x<=bound; };
  auto beyond=[bound](ll x){ return x>bound; };
  check(table.max_right(0,largest,within)==bound && op_calls<=63,"max_right operation count");
  op_calls=0;
  check(table.min_right(0,largest,beyond)==bound+1 && op_calls<=63,"min_right operation count");
  op_calls=0;
  check(table.max_right(0,within)==bound && op_calls<=2*63-1,"unbounded max_right operation count");
  op_calls=0;
  check(table.min_right(0,beyond)==bound+1 && op_calls<=2*63-1,"unbounded min_right operation count");
}

void assertion_cases(){
#ifndef NDEBUG
  const struct {
    const char* condition;
    void (*run)();
  } cases[]{
    {"K>=0",[]{ (void)Sum({0},{1},-1); }},
    {"A.size()==W.size()",[]{ (void)Sum({0},{}); }},
    {"all_of",[]{ (void)Sum({-1},{1}); }},
    {"all_of",[]{ (void)Sum({1},{1}); }},
    {"k>=0",[]{ Sum({},{}).extend(-1); }},
    {"v<size()",[]{ (void)Sum({},{}).jump(0,0); }},
    {"0<=v",[]{ (void)Sum({0},{1}).prod(-1,0); }},
    {"v<size()",[]{ (void)Sum({0},{1}).jump_prod(1,0); }},
    {"k>=0",[]{ (void)Sum({0},{1}).jump_prod(0,-1); }},
    {"k>=0",[]{ (void)Sum({0},{1}).max_right(0,-1,always); }},
    {"k>=0",[]{ (void)Sum({0},{1}).min_right(0,-1,always); }},
    {"v<size()",[]{ (void)Sum({},{}).max_right(0,always); }},
    {"v<size()",[]{ (void)Sum({0},{1}).min_right(1,always); }},
    {"f(acc)",[]{ (void)Sum({0},{1}).max_right(0,0,never); }},
    {"f(acc)",[]{ (void)Sum({0},{1}).max_right(0,never); }},
  };
  for(const auto& test:cases){
    int fds[2];
    check(pipe(fds)==0,"assertion pipe");
    const pid_t child=fork();
    check(child>=0,"assertion fork");
    if(child==0){
      const rlimit no_core{0,0};
      if(setrlimit(RLIMIT_CORE,&no_core)!=0 || dup2(fds[1],STDERR_FILENO)<0) _exit(2);
      close(fds[0]);
      close(fds[1]);
      test.run();
      _exit(0);
    }
    close(fds[1]);
    string diagnostics;
    char buffer[512];
    for(ssize_t count;(count=read(fds[0],buffer,sizeof(buffer)))!=0;){
      if(count<0 && errno==EINTR) continue;
      check(count>0,"assertion read");
      diagnostics.append(buffer,count);
    }
    close(fds[0]);
    int status=0;
    pid_t waited;
    do {
      waited=waitpid(child,&status,0);
    }while(waited<0 && errno==EINTR);
    if(waited!=child || !WIFSIGNALED(status) || WTERMSIG(status)!=SIGABRT ||
       !diagnostics.contains("Assertion") || !diagnostics.contains(test.condition)){
      cerr << diagnostics;
      check(false,test.condition);
    }
  }
#endif
}
} // namespace

int main(){
  boundary_cases();
  lazy_cases();
  unbounded_boundaries();
  exhaustive_cases();
  random_cases();
  huge_cases();
  noncommutative_cases();
  monoid_cases();
  operation_counts();
  assertion_cases();
}
