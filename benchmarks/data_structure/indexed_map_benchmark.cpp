#include <Library/data_structure/indexed_map.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

using Clock=std::chrono::steady_clock;
using Entry=std::pair<ll,ll>;
using Flags=std::vector<unsigned char>;
using IndexMap=IndexedMap<ll,ll>;
using TreeMap=std::map<ll,ll>;
using HashMap=std::unordered_map<ll,ll>;

constexpr ll Q=200'000;
constexpr int trials=5;
constexpr ull seed=0x494E44584D415039ULL;
constexpr ll missing=-1;
constexpr std::uint32_t key_mask=0x7fffffffU;
constexpr std::uint32_t key_multiplier=0x9e3779b9U;
constexpr std::uint32_t key_inverse=0x144cbc89U;
static_assert(key_multiplier*key_inverse==1);
constexpr std::array containers{"IndexedMap","std::map","unordered_no_reserve","unordered_reserve"};

enum class Kind { bulk, hit, miss, assign, insert_ascending, insert_random, erase, mixed, ge, index, rank, scan };
constexpr std::array workloads{"bulk","find_hit","find_miss","assign_existing","insert_ascending",
                               "insert_random","erase_existing","mixed","ge","index","rank","scan"};

ll key_of(ll id){
  // 上位31ビットで要素番号を復元できる．下位32ビットも混ぜてハッシュの剰余を分散させる．
  auto high=(std::uint32_t(id)*key_multiplier)&key_mask;
  auto low=std::uint32_t(id)+std::uint32_t(seed);
  low=(low^(low>>16))*std::uint32_t(0x85ebca6bU);
  low=(low^(low>>13))*std::uint32_t(0xc2b2ae35U);
  low^=low>>16;
  return ll((ull(high)<<32)|low);
}

ll id_of(ll key){
  return (std::uint32_t(ull(key)>>32)*key_inverse)&key_mask;
}

ll random_value(std::mt19937_64& rng){ return ll(rng()>>1); }

struct Digest {
  ull keys=0,values=0;
  ll count=0;

  void add(ll key,ll value){
    keys+=ull(key);
    values+=ull(value);
    ++count;
  }

  bool operator==(const Digest&) const=default;
};

struct Workload {
  Kind kind;
  const std::vector<Entry>& initial;
  const std::vector<Entry>& operations;
};

struct Reference {
  vl values;
  vl numbers;
  std::vector<Entry> entries;
  Flags outcomes;
  Digest final;
  ll min_size,max_size;

  explicit Reference(ll n):values(n+Q,missing),min_size(n),max_size(n) {}

  ull answer_checksum() const {
    ull checksum=0;
    for(ll x:numbers) checksum=checksum*1000003+ull(x);
    for(auto [key,value]:entries) checksum=(checksum*1000003+ull(key))*1000003+ull(value);
    for(unsigned char ok:outcomes) checksum=checksum*1000003+ok;
    return checksum;
  }
};

Reference reference(const Workload& work,const std::vector<Entry>& sorted){
  ll size=std::ssize(work.initial);
  Reference ref(size);
  for(auto [key,value]:work.initial) ref.values[id_of(key)]=value;

  for(size_t i=0;i<work.operations.size();++i){
    auto [key,value]=work.operations[i];
    switch(work.kind){
      case Kind::hit:
      case Kind::miss: {
        ll id=id_of(key);
        ref.numbers.push_back(id<std::ssize(ref.values) ? ref.values[id] : missing);
        break;
      }
      case Kind::assign: {
        auto& old=ref.values[id_of(key)];
        bool added=old==missing;
        ref.outcomes.push_back(added);
        size+=added;
        old=value;
        break;
      }
      case Kind::insert_ascending:
      case Kind::insert_random:
      case Kind::erase:
      case Kind::mixed: {
        auto& old=ref.values[id_of(key)];
        bool erase=work.kind==Kind::erase || (work.kind==Kind::mixed && i%2==0);
        bool changed=erase ? old!=missing : old==missing;
        ref.outcomes.push_back(changed);
        if(changed){
          old=erase ? missing : value;
          size+=erase ? -1 : 1;
        }
        break;
      }
      case Kind::ge:
      case Kind::rank: {
        auto it=std::ranges::lower_bound(sorted,key,{},&Entry::first);
        if(work.kind==Kind::ge){
          ref.entries.push_back(it==sorted.end() ? Entry{missing,missing} : *it);
        }else ref.numbers.push_back(it-sorted.begin());
        break;
      }
      case Kind::index:
        ref.entries.push_back(sorted[key]);
        break;
      case Kind::bulk:
      case Kind::scan:
        std::abort();
    }
    ref.min_size=std::min(ref.min_size,size);
    ref.max_size=std::max(ref.max_size,size);
  }

  for(ll i=0;i<std::ssize(ref.values);++i){
    if(ref.values[i]!=missing) ref.final.add(key_of(i),ref.values[i]);
  }
  return ref;
}

double elapsed_ms(Clock::time_point start){
  return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

template<class T>
void observe(const T& value){
  asm volatile("" : : "g"(&value) : "memory");
}

struct Trial {
  ll n;
  std::string_view workload,container;
  int repeat;

  [[noreturn]] void fail(std::string_view reason,ll step=-1) const {
    std::cerr << "[FAIL] N=" << n << " workload=" << workload << " container=" << container
              << " trial=" << repeat << " seed=" << seed << " step=" << step << ' ' << reason << '\n';
    std::exit(1);
  }

  template<class Map>
  void verify(const Map& map,const Reference& ref) const {
    if(ll(map.size())!=ref.final.count) fail("final size differs");
    Flags seen(ref.values.size());
    Digest digest;
    ll previous=missing;
    for(auto&& [key,value]:map){
      ll id=id_of(key);
      if(key<0 || id>=std::ssize(ref.values) || key_of(id)!=key ||
         ref.values[id]==missing || value!=ref.values[id] || seen[id]){
        fail("unexpected, wrong or duplicate final entry",id);
      }
      if constexpr(!std::is_same_v<Map,HashMap>){
        if(key<=previous) fail("final iteration order differs",id);
        previous=key;
      }
      seen[id]=1;
      digest.add(key,value);
    }
    if(digest!=ref.final) fail("final checksum differs");
  }

  template<class Result,class Run>
  double measure(const std::vector<Result>& expected,Run run) const {
    std::vector<Result> actual(expected.size());
    const auto start=Clock::now();
    run(actual);
    observe(actual);
    double elapsed=elapsed_ms(start);
    auto difference=std::mismatch(actual.begin(),actual.end(),expected.begin());
    if(difference.first!=actual.end()) fail("operation result differs",difference.first-actual.begin());
    return elapsed;
  }
};

template<class Map,bool Reserve>
Map build(const std::vector<Entry>& initial,ll capacity){
  if constexpr(std::is_same_v<Map,IndexMap>) return Map(initial);
  else if constexpr(Reserve){
    Map map;
    map.reserve(capacity);
    map.insert(initial.begin(),initial.end());
    return map;
  }else return Map(initial.begin(),initial.end());
}

template<class Map>
double scan(const Map& map,const Reference& ref,const Trial& trial){
  Digest result;
  auto start=Clock::now();
  for(auto&& [key,value]:map) result.add(key,value);
  observe(result);
  double elapsed=elapsed_ms(start);
  if(result!=ref.final) trial.fail("scan checksum differs");
  return elapsed;
}

template<class Map>
double measure_ordered(const Map& map,const Workload& work,const Reference& ref,const Trial& trial){
  if(work.kind==Kind::ge){
    return trial.measure(ref.entries,[&](auto& result){
      const auto end=map.end();
      for(size_t i=0;i<result.size();++i){
        ll key=work.operations[i].first;
        auto it=[&]{
          if constexpr(std::is_same_v<Map,IndexMap>) return map.ge(key);
          else return map.lower_bound(key);
        }();
        if(it==end) result[i]={missing,missing};
        else result[i]={it->first,it->second};
      }
    });
  }
  if(work.kind==Kind::index){
    return trial.measure(ref.entries,[&](auto& result){
      for(size_t i=0;i<result.size();++i){
        ll k=work.operations[i].first;
        if constexpr(std::is_same_v<Map,IndexMap>){
          auto [key,value]=map.at_index(k);
          result[i]={key,value};
        }else{
          auto it=std::next(map.begin(),k);
          result[i]={it->first,it->second};
        }
      }
    });
  }
  return trial.measure(ref.numbers,[&](auto& result){
    for(size_t i=0;i<result.size();++i){
      ll key=work.operations[i].first;
      if constexpr(std::is_same_v<Map,IndexMap>) result[i]=map(key);
      else result[i]=std::distance(map.begin(),map.find(key));
    }
  });
}

template<class Map>
bool insert_entry(Map& map,const Entry& e){
  if constexpr(std::is_same_v<Map,IndexMap>) return map.insert(e.first,e.second).second;
  else return map.insert(e).second;
}

template<class Map>
double measure_operations(Map& map,const Workload& work,const Reference& ref,const Trial& trial){
  const auto& ops=work.operations;
  switch(work.kind){
    case Kind::hit:
    case Kind::miss:
      return trial.measure(ref.numbers,[&](auto& result){
        const auto& read_only=std::as_const(map);
        const auto end=read_only.end();
        for(size_t i=0;i<result.size();++i){
          auto it=read_only.find(ops[i].first);
          result[i]=it==end ? missing : it->second;
        }
      });
    case Kind::assign:
      return trial.measure(ref.outcomes,[&](auto& result){
        for(size_t i=0;i<result.size();++i){
          const auto& e=ops[i];
          if constexpr(std::is_same_v<Map,IndexMap>) result[i]=map.set(e.first,e.second).second;
          else result[i]=map.insert_or_assign(e.first,e.second).second;
        }
      });
    case Kind::insert_ascending:
    case Kind::insert_random:
      return trial.measure(ref.outcomes,[&](auto& result){
        for(size_t i=0;i<result.size();++i) result[i]=insert_entry(map,ops[i]);
      });
    case Kind::erase:
      return trial.measure(ref.outcomes,[&](auto& result){
        for(size_t i=0;i<result.size();++i) result[i]=map.erase(ops[i].first)!=0;
      });
    case Kind::mixed:
      return trial.measure(ref.outcomes,[&](auto& result){
        for(size_t i=0;i<result.size();i+=2){
          result[i]=map.erase(ops[i].first)!=0;
          result[i+1]=insert_entry(map,ops[i+1]);
        }
      });
    case Kind::ge:
    case Kind::index:
    case Kind::rank:
      if constexpr(!std::is_same_v<Map,HashMap>){
        return measure_ordered(std::as_const(map),work,ref,trial);
      }
      break;
    case Kind::scan:
      return scan(std::as_const(map),ref,trial);
    case Kind::bulk:
      break;
  }
  trial.fail("unsupported workload");
}

template<class Map,bool Reserve=false>
double sample(const Workload& work,const Reference& ref,const Trial& trial){
  if(work.kind==Kind::bulk){
    auto start=Clock::now();
    auto map=build<Map,Reserve>(work.initial,ref.max_size);
    observe(map);
    double elapsed=elapsed_ms(start);
    trial.verify(map,ref);
    return elapsed;
  }
  auto map=build<Map,Reserve>(work.initial,ref.max_size);
  auto elapsed=measure_operations(map,work,ref,trial);
  trial.verify(map,ref);
  return elapsed;
}

constexpr ll tree_linear_limit=10'000;

int comparison_count(Kind kind,ll n){
  if(kind==Kind::ge) return 2;
  if(kind==Kind::index || kind==Kind::rank) return n<=tree_linear_limit ? 2 : 1;
  return int(containers.size());
}

void benchmark(const Workload& work,const std::vector<Entry>& sorted){
  ll n=std::ssize(work.initial);
  auto ref=reference(work,sorted);
  auto name=workloads[size_t(work.kind)];
  ll operations=work.operations.empty() ? n : std::ssize(work.operations);
  std::cout << "CASE " << n << ' ' << name << " operations=" << operations
            << " size=" << (work.kind==Kind::bulk ? 0 : n) << "->" << ref.final.count
            << " min=" << (work.kind==Kind::bulk ? 0 : ref.min_size) << " max=" << ref.max_size
            << " answers=" << ref.answer_checksum() << " key_sum=" << ref.final.keys
            << " value_sum=" << ref.final.values << '\n';

  const int count=comparison_count(work.kind,n);
  std::array<std::array<double,trials>,containers.size()> readings{};
  for(int repeat=0;repeat<trials;++repeat){
    for(int offset=0;offset<count;++offset){
      int i=(repeat+offset)%count;
      Trial trial{n,name,containers[i],repeat+1};
      auto& elapsed=readings[i][repeat];
      switch(i){
        case 0: elapsed=sample<IndexMap>(work,ref,trial); break;
        case 1: elapsed=sample<TreeMap>(work,ref,trial); break;
        case 2: elapsed=sample<HashMap>(work,ref,trial); break;
        case 3: elapsed=sample<HashMap,true>(work,ref,trial); break;
      }
      std::cout << "TRIAL " << n << ' ' << name << ' ' << containers[i]
                << ' ' << trial.repeat << ' ' << elapsed << '\n';
    }
  }

  for(int i=0;i<count;++i){
    auto times=readings[i];
    std::sort(times.begin(),times.end());
    double median=times[trials/2];
    std::cout << "RESULT " << n << ' ' << name << ' ' << operations << ' ' << containers[i]
              << ' ' << median << ' ' << times.front() << ' ' << times.back()
              << ' ' << median*1'000'000/operations << '\n';
  }
  std::cout.flush();
}

std::vector<Entry> random_keys(ll first,ll last,ll count,std::mt19937_64& rng){
  std::uniform_int_distribution<ll> id(first,last);
  std::vector<Entry> ops;
  ops.reserve(count);
  for(ll i=0;i<count;++i) ops.emplace_back(key_of(id(rng)),0);
  return ops;
}

std::vector<Entry> replacements(ll n,std::mt19937_64& rng){
  vl active(n);
  std::iota(active.begin(),active.end(),0LL);
  std::uniform_int_distribution<ll> slot(0,n-1);
  std::vector<Entry> ops;
  ops.reserve(Q);
  for(ll i=0;i<Q/2;++i){
    ll& old=active[slot(rng)];
    ops.emplace_back(key_of(old),0);
    ops.emplace_back(key_of(n+i),random_value(rng));
    old=n+i;
  }
  return ops;
}

void run(ll n){
  std::mt19937_64 rng(seed+ull(n));
  std::vector<Entry> initial;
  initial.reserve(n);
  for(ll id=0;id<n;++id) initial.emplace_back(key_of(id),random_value(rng));
  auto sorted=initial;
  std::sort(sorted.begin(),sorted.end());
  std::shuffle(initial.begin(),initial.end(),rng);
  auto bench=[&](Kind kind,const std::vector<Entry>& ops={}){
    benchmark({kind,initial,ops},sorted);
  };

  bench(Kind::bulk);
  bench(Kind::hit,random_keys(0,n-1,Q,rng));
  bench(Kind::miss,random_keys(n+Q,n+2*Q-1,Q,rng));
  auto updates=random_keys(0,n-1,Q,rng);
  for(auto& e:updates) e.second=random_value(rng);
  bench(Kind::assign,updates);

  std::vector<Entry> fresh;
  fresh.reserve(Q);
  for(ll id=n;id<n+Q;++id) fresh.emplace_back(key_of(id),random_value(rng));
  std::sort(fresh.begin(),fresh.end());
  bench(Kind::insert_ascending,fresh);
  std::shuffle(fresh.begin(),fresh.end(),rng);
  bench(Kind::insert_random,fresh);
  bench(Kind::erase,{initial.begin(),initial.begin()+std::min(n,Q)});
  bench(Kind::mixed,replacements(n,rng));

  auto near=random_keys(0,n-1,Q/2,rng);
  auto absent=random_keys(n+Q,n+2*Q-1,Q/2-2,rng);
  near.insert(near.end(),absent.begin(),absent.end());
  near.emplace_back(std::numeric_limits<ll>::min(),0);
  near.emplace_back(std::numeric_limits<ll>::max(),0);
  std::shuffle(near.begin(),near.end(),rng);
  bench(Kind::ge,near);

  // std::map の線形走査は小規模に絞り，N=10,000 では同一の20,000クエリで比較する．
  const ll order_queries=n==tree_linear_limit ? 20'000 : Q;
  std::uniform_int_distribution<ll> index(0,n-1);
  std::vector<Entry> positions;
  positions.reserve(order_queries);
  for(ll i=0;i<order_queries;++i) positions.emplace_back(index(rng),0);
  bench(Kind::index,positions);
  bench(Kind::rank,random_keys(0,n-1,order_queries,rng));
  bench(Kind::scan);
}

} // namespace

int main(){
  std::cout << std::fixed << std::setprecision(6)
            << "IndexedMap benchmark seed=" << seed << " Q=" << Q << " trials=" << trials << '\n'
            << "TRIAL N workload container trial ms\n"
            << "RESULT N workload operations container median_ms min_ms max_ms median_ns/op\n";
  for(ll n:{1'000,10'000,100'000,1'000'000}) run(n);
  std::cout << "[PASS] All operation results, checksums and final maps matched.\n";
}
