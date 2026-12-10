#include <Library/io/io.hpp>
#include <Library/data_structure/indexed_set.hpp>

namespace {

void check(bool ok, const char* label){
  if(ok) return;
  cerr << "io: " << label << '\n';
  exit(1);
}

template<class T>
void expect_input(const char* label, const char* input, T value, const T& expected){
  istringstream in(input);
  check(&(in >> value)==&in, "stream reference");
  check(!in.fail() && value==expected, label);
  string extra;
  check(bool(in >> extra) && extra=="end", "remaining input");
}

void stream_failures(){
  deque<ll> short_input(3,99);
  istringstream missing("-2");
  missing >> short_input;
  check(missing.fail() && missing.eof() && !missing.bad(), "missing input state");
  check(short_input==deque<ll>{-2,99,99}, "missing input values and size");

  deque<ll> invalid_input(3,99);
  istringstream invalid("5 x 19");
  invalid >> invalid_input;
  check(invalid.fail() && !invalid.eof() && !invalid.bad(), "invalid input state");
  check(invalid_input.size()==3 && invalid_input.front()==5 &&
        invalid_input.back()==99, "invalid input values and size");
  invalid.clear();
  string token;
  ll next=0;
  check(bool(invalid >> token >> next) && token=="x" && next==19,
        "input remaining after clearing failbit");
}

void expect_output(string_view label, string_view expected, auto emit){
  ostringstream captured;
  auto* original=cout.rdbuf(captured.rdbuf());
  emit();
  cout.rdbuf(original);
  const string actual=captured.str();
  if(actual==expected) return;
  cerr << "io: " << label << "\nexpected: " << quoted(string(expected))
       << "\nactual:   " << quoted(actual) << '\n';
  exit(1);
}

template<class V>
void expect_container(const string& label, const V& values,
                      string_view horizontal, string_view vertical,
                      string_view sized_horizontal, string_view sized_vertical){
  expect_output(label+" / coutct without size", horizontal, [&]{ coutct(values,false); });
  expect_output(label+" / coutct_v without size", vertical, [&]{ coutct_v(values,false); });
  expect_output(label+" / coutct with size", sized_horizontal, [&]{ coutct(values,true); });
  expect_output(label+" / coutct_v with size", sized_vertical, [&]{ coutct_v(values,true); });
}

void container_output(){
  expect_output("coutct default", "-3 0 2\n", []{ coutct(vl{-3,0,2}); });
  expect_output("coutct_v default", "-3\n0\n2\n", []{ coutct_v(vl{-3,0,2}); });
  expect_container("vector<ll>", vl{-3,0,2}, "-3 0 2\n", "-3\n0\n2\n",
                   "3\n-3 0 2\n", "3\n-3\n0\n2\n");
  expect_container("vector<string>", vstr{"red blue","green"}, "red blue green\n",
                   "red blue\ngreen\n", "2\nred blue green\n", "2\nred blue\ngreen\n");
  expect_container("vector<pair<ll,ll>>", vc<pair<ll,ll>>{{1,-2},{3,4}}, "1 -2 3 4\n",
                   "1 -2\n3 4\n", "2\n1 -2 3 4\n", "2\n1 -2\n3 4\n");
  expect_container("vector<bool>", vector<bool>{true,false,true}, "1 0 1\n", "1\n0\n1\n",
                   "3\n1 0 1\n", "3\n1\n0\n1\n");
  expect_container("array", array{8,3}, "8 3\n", "8\n3\n", "2\n8 3\n", "2\n8\n3\n");
  expect_container("deque", deque<int>{7,-8}, "7 -8\n", "7\n-8\n", "2\n7 -8\n", "2\n7\n-8\n");
  expect_container("set", set<int,greater<int>>{1,3,1}, "3 1\n", "3\n1\n",
                   "2\n3 1\n", "2\n3\n1\n");
  expect_container("multiset", multiset<int>{3,1,1}, "1 1 3\n", "1\n1\n3\n",
                   "3\n1 1 3\n", "3\n1\n1\n3\n");
  expect_container("empty vector", vl{}, "\n", "\n", "0\n", "0\n");
  expect_container("empty array", array<int,0>{}, "\n", "\n", "0\n", "0\n");
  expect_container("empty set", set<ll>{}, "\n", "\n", "0\n", "0\n");
  expect_container("one element", deque<ll>{-5}, "-5\n", "-5\n", "1\n-5\n", "1\n-5\n");

  static_assert(is_same_v<decltype(&coutvl),void(*)(const vl&)>);
  static_assert(is_same_v<decltype(&coutvl_v),void(*)(const vl&)>);
  expect_output("coutvl", "-3 0 2\n", []{ coutvl(vl{-3,0,2}); });
  expect_output("coutvl_v", "-3\n0\n2\n", []{ coutvl_v(vl{-3,0,2}); });
  expect_output("empty coutvl", "\n", []{ coutvl(vl{}); });
  expect_output("empty coutvl_v", "\n", []{ coutvl_v(vl{}); });
}

void indexed_container_output(){
  const vector values{4,-1,2,4};
  expect_container("IndexedSet", IndexedSet<int>{values}, "-1 2 4\n", "-1\n2\n4\n",
                   "3\n-1 2 4\n", "3\n-1\n2\n4\n");
  expect_container("IndexedMultiset", IndexedMultiset<int>{values}, "-1 2 4 4\n", "-1\n2\n4\n4\n",
                   "4\n-1 2 4 4\n", "4\n-1\n2\n4\n4\n");
  expect_container("IndexedSet with greater", IndexedSet<int,greater<int>>{values}, "4 2 -1\n", "4\n2\n-1\n",
                   "3\n4 2 -1\n", "3\n4\n2\n-1\n");
  expect_container("IndexedMultiset with greater", IndexedMultiset<int,greater<int>>{values},
                   "4 4 2 -1\n", "4\n4\n2\n-1\n", "4\n4 4 2 -1\n", "4\n4\n4\n2\n-1\n");
  const IndexedSet<pair<int,int>> pairs(vector{pair{2,0},pair{1,9},pair{1,-2},pair{1,9}});
  expect_container("IndexedSet of pairs", pairs, "1 -2 1 9 2 0\n", "1 -2\n1 9\n2 0\n",
                   "3\n1 -2 1 9 2 0\n", "3\n1 -2\n1 9\n2 0\n");
  expect_container("empty IndexedSet", IndexedSet<int>{}, "\n", "\n", "0\n", "0\n");
  expect_container("empty IndexedMultiset", IndexedMultiset<int>{}, "\n", "\n", "0\n", "0\n");
}

void pair_output(){
  ostringstream out;
  const pair<ll,string> p{-4,"red"};
  check(&(out << p)==&out, "pair output stream reference");
  check(out.str()=="-4 red", "pair stream output");
  out.str("");
  out << pair{pair{1,2},pair{3,4}};
  check(out.str()=="1 2 3 4", "nested pair stream output");

  expect_output("show pair", "1 -2\n", []{ show(pair{1LL,-2LL}); });
  expect_output("show with pairs", "1 -2 mid 3 4\n", []{
    show(pair{1LL,-2LL}, "mid", pair{3LL,4LL});
  });
}

} // namespace

int main(){
  expect_input("empty deque", "end", deque<ll>{}, deque<ll>{});
  expect_input("one integer", "-9 end", deque<ll>(1), deque<ll>{-9});
  expect_input("several integers", "3 -4 0 end", deque<ll>(3), deque<ll>{3,-4,0});
  expect_input("strings", "red blue end", deque<str>(2), deque<str>{"red","blue"});

  using P=pair<ll,ll>;
  expect_input("deque of pairs", "1 -2 3 4 end",
               deque<P>(2), deque<P>{{1,-2},{3,4}});
  expect_input("deque of vectors", "1 2 -3 end",
               deque<vl>{vl(2),{},vl(1)}, deque<vl>{{1,2},{},{-3}});
  expect_input("deque of deques", "1 2 -3 end",
               deque<deque<ll>>{deque<ll>(1),{},deque<ll>(2)},
               deque<deque<ll>>{{1},{},{2,-3}});
  expect_input("vector of deques", "1 2 -3 end",
               vc<deque<ll>>{deque<ll>(2),{},deque<ll>(1)},
               vc<deque<ll>>{{1,2},{},{-3}});
  expect_input("pair of deques", "1 -2 3 end",
               pair{deque<ll>(1),deque<ll>(2)}, pair{deque<ll>{1},deque<ll>{-2,3}});
  expect_input("vector of integers", "-1 2 end", vl(2), vl{-1,2});
  expect_input("vector of vectors", "2 -1 end", vvl{vl(1),vl(1)}, vvl{{2},{-1}});
  expect_input("pair of scalars", "-1 ok end", pair<ll,str>{}, pair<ll,str>{-1,"ok"});

  istringstream in("4 -5 text 7 8");
  deque<ll> integers(2);
  deque<str> words(1);
  pair<vl,ll> last{vl(1),0};
  check(bool(in >> integers >> words >> last), "chained input state");
  check(integers==deque<ll>{4,-5} && words==deque<str>{"text"} &&
        last==pair{vl{7},8LL}, "chained input values");
  stream_failures();
  container_output();
  indexed_container_output();
  pair_output();
  cout << "io: all checks passed\n";
}
