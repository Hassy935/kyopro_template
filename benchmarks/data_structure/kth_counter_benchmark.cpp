#include <Library/data_structure/kth_counter.hpp>

namespace {
using Clock=chrono::steady_clock;
constexpr ull seed=0x71c20261221ULL;
constexpr int trials=5;

struct Operation {
  ll p,x; // x==0 のとき p は順位．
};

struct Workload {
  vector<Operation> ops;
  vector<ll> answers;
  ll max_elements=0,final_elements=0,final_kinds=0;
};

struct Case {
  const char* name;
  int add_percent;
  enum Distribution { Wide,Heavy,Batch } distribution;
};

void check(bool ok,const char* message){
  if(!ok){
    cerr << "[FAIL] " << message << " seed=" << seed << '\n';
    exit(1);
  }
}

// 比較ベンチマークの代表3条件と同じ操作列を生成する．
Workload generate(const Case& config,int q){
  mt19937_64 rng(seed+q);
  Workload w;
  w.ops.reserve(q);
  vector<ll> active,counts;
  unordered_map<ll,size_t> positions;
  ll total=0;
  auto chance=[&](int percent){ return int(rng()%100)<percent; };
  for(int i=0;i<q;++i){
    if(total && chance(50)){
      w.ops.push_back({ll(rng()%ull(total)),0});
      continue;
    }
    bool adding=!total || chance(config.add_percent);
    if(adding){
      ll p,x=1;
      if(config.distribution==Case::Heavy){
        p=ll(rng()%16)-8;
        x=1'000'000+ll(rng()%1'000'000'000ULL);
      }else if(config.distribution==Case::Batch){
        p=ll(rng()%4096)-2048;
        x=2+ll(rng()%15);
      }else p=bit_cast<ll>(rng());
      auto [it,inserted]=positions.try_emplace(p,active.size());
      if(inserted){
        active.push_back(p);
        counts.push_back(0);
      }
      counts[it->second]+=x;
      total+=x;
      w.ops.push_back({p,x});
    }else{
      size_t j=rng()%active.size();
      ll p=active[j],x=1;
      if(config.distribution==Case::Heavy) x=min(counts[j],1'000'000+ll(rng()%1'000'000'000ULL));
      else if(config.distribution==Case::Batch) x=min(counts[j],2+ll(rng()%15));
      counts[j]-=x;
      if(!counts[j]){
        positions.erase(p);
        if(j+1<active.size()){
          positions[active.back()]=j;
          active[j]=active.back();
          counts[j]=counts.back();
        }
        active.pop_back();
        counts.pop_back();
      }
      total-=x;
      w.ops.push_back({p,-x});
    }
    w.max_elements=max(w.max_elements,total);
  }
  w.final_elements=total;
  w.final_kinds=ssize(active);

  // 座標圧縮と反復型セグメント木で独立した順位解答を求める．
  vector<ll> keys;
  for(const auto& op:w.ops) if(op.x) keys.push_back(op.p);
  sort(keys.begin(),keys.end());
  keys.erase(unique(keys.begin(),keys.end()),keys.end());
  size_t base=bit_ceil(max(size_t(1),keys.size()));
  vector<ll> tree(2*base);
  for(const auto& op:w.ops){
    if(op.x){
      size_t j=base+(lower_bound(keys.begin(),keys.end(),op.p)-keys.begin());
      tree[j]+=op.x;
      check(tree[j]>=0,"reference count");
      while(j>1){
        j/=2;
        tree[j]=tree[2*j]+tree[2*j+1];
      }
    }else{
      ll k=op.p;
      check(0<=k && k<tree[1],"reference rank");
      size_t j=1;
      while(j<base){
        j*=2;
        if(k>=tree[j]){
          k-=tree[j];
          ++j;
        }
      }
      w.answers.push_back(keys[j-base]);
    }
  }
  check(tree[1]==total,"reference total");
  return w;
}

void benchmark(const Case& config,int q){
  auto w=generate(config,q);
  array<double,trials> times{};
  ull checksum=0;
  for(int trial=0;trial<trials;++trial){
    vector<ll> answers(w.answers.size());
    auto start=Clock::now();
    KthCounter ct;
    size_t a=0;
    for(const auto& op:w.ops){
      if(op.x) ct.add(op.p,op.x);
      else answers[a++]=ct[op.p];
    }
    times[trial]=chrono::duration<double,milli>(Clock::now()-start).count();
    if(a!=answers.size() || answers!=w.answers ||
       ct.size()!=w.final_elements || ct.kinds()!=w.final_kinds){
      cerr << config.name << " Q=" << q << " trial=" << trial << '\n';
      check(false,"result mismatch");
    }
    checksum=0;
    for(ll x:answers) checksum+=ull(x);
  }
  sort(times.begin(),times.end());
  cout << config.name << '\t' << q << '\t' << w.answers.size() << '\t'
       << w.max_elements << '\t' << w.final_kinds << '\t'
       << times[trials/2] << '\t' << times.front() << '\t' << times.back()
       << '\t' << checksum << endl;
}
}

int main(){
  cout << fixed << setprecision(3);
  cout << "seed=" << seed << " trials=" << trials << '\n';
  cout << "case\tQ\tranks\tmax_size\tfinal_kinds\tmedian_ms\tmin_ms\tmax_ms\tchecksum\n";
  for(int q:{200000,1000000}){
    benchmark({"wide_mix",65,Case::Wide},q);
    benchmark({"heavy_dup",60,Case::Heavy},q);
    benchmark({"batch",55,Case::Batch},q);
  }
  cout << "[PASS] All rank results and final sizes matched.\n";
}
