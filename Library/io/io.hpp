#pragma once
#include <Library/core/common_setting.hpp>

template<class T>
istream& operator>>(istream& is, vector<T>& v);

template<class T>
istream& operator>>(istream& is, deque<T>& v);

template<class T, class U>
istream& operator>>(istream& is, pair<T,U>& p);

template<class T>
istream& operator>>(istream& is, vector<T>& v){
  for(auto& x : v) is >> x;
  return is;
}

template<class T>
istream& operator>>(istream& is, deque<T>& v){
  for(auto& x : v) is >> x;
  return is;
}

template<class T, class U>
istream& operator>>(istream& is, pair<T,U>& p){
  return is >> p.first >> p.second;
}

template<class T, class U>
ostream& operator<<(ostream& os, const pair<T,U>& p){
  return os << p.first << ' ' << p.second;
}

inline void yes(){cout << "Yes\n";}
inline void no(){cout << "No\n";}

inline void iofaster(){
  ios_base::sync_with_stdio(false);
  cin.tie(nullptr);
}

inline void coutld(int n){
  assert(n>=0);
  cout << fixed << setprecision(n);
  cerr << fixed << setprecision(n);
}

template<class V>
void coutct(const V& A, bool with_size=false){
  ll N=ssize(A);
  if(with_size) cout << N << '\n';
  if(N==0&&with_size) return;

  forr(x,A){
    cout << x;
    if(--N>0) cout << ' ';
  }
  cout << '\n';
}

template<class V>
void coutct_v(const V& A, bool with_size=false){
  ll N=ssize(A);
  if(with_size) cout << N << '\n';

  forr(x,A) cout << x << '\n';
  if(N==0&&!with_size) cout << '\n';
}

inline void coutvl(const vl& A){
  coutct(A);
}

inline void coutvl_v(const vl& A){
  coutct_v(A);
}

template<class V, class... Vs>
void cin_zip(V& a, Vs&... b){
  ll n=ssize(a);
  assert(((ssize(b)==n)&&...));

  rep(i,n){
    cin >> a[i];
    ((cin >> b[i]),...);
  }
}

inline void show(){
  cout << '\n';
}

template<class T, class... Ts>
void show(const T& x, const Ts&... xs){
  cout << x;
  ((cout << ' ' << xs), ...);
  cout << '\n';
}
