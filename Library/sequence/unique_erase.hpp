#pragma once
#include <Library/core/common_setting.hpp>

// 連続する等しい要素を1つにまとめる．
template<class C>
void unique_erase(C& A){
  A.erase(unique(nall(A)),A.end());
}
