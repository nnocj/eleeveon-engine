#pragma once
#include <cstddef>
#include <algorithm>
namespace eleeveon::engine {
inline constexpr std::size_t instanceBatchLimit=256;
// Round to the nearest 8-level RGB bucket; preserve endpoints.
inline constexpr unsigned batchChannel(unsigned c){return std::min(255u, ((std::min(c,255u)+4u)/8u)*8u);}
inline constexpr unsigned batchColor(unsigned r,unsigned g,unsigned b){return (batchChannel(r)<<16)|(batchChannel(g)<<8)|batchChannel(b);}

template<class F> void instanceChunks(std::size_t count,F emit){for(std::size_t start=0;start<count;){auto n=std::min(instanceBatchLimit,count-start);emit(start,n);start+=n;}}
}
