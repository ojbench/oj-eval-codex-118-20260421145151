#include "src.hpp"
int main(){
  fraction<long long> f;
  std::cout<<f<<"\n";
  f = fraction<long long>(6,12);
  std::cout<<f<<"\n";
  f = f ^ -1ll;
  std::cout<<f<<"\n";
  f += fraction<long long>(5,2);
  std::cout<<f<<"\n";
  std::cout<<static_cast<double>(f)<<"\n";
  std::cout<<(f< fraction<long long>(10) )<<"\n";
  return 0;
}
