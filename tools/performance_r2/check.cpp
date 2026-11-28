#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include "original_pipeline.h"
#include "original_usage.h"
#include "video_core/renderer_vulkan/pipeline_eviction_policy.h"
#include "video_core/buffer_cache/usage_tracker.h"

void check(bool result) { if (!result) throw std::runtime_error("Differential mismatch"); }
volatile size_t sink{};
using Clock = std::chrono::steady_clock;
template<class F> double time_us(F f, size_t repetitions) {
    const auto begin = Clock::now();
    for (size_t i = 0; i < repetitions; ++i) sink = f(i);
    return std::chrono::duration<double, std::micro>(Clock::now()-begin).count()/repetitions;
}
int main(int argc, char**) {
    std::mt19937_64 rng{410};
    for (size_t i=0; i<20000; ++i) {
        std::vector<u64> ages(rng()%1025);
        for (auto& v: ages) v = i%2 ? rng()%37 : rng();
        const size_t built=ages.size()+rng()%100;
        const size_t kept=i%3==0 ? built-rng()%(built+1) : rng()%(built+2);
        check(OriginalVulkan::PipelinesToEvict(ages,built,kept)==Vulkan::PipelinesToEvict(ages,built,kept));
    }
    size_t queries=0;
    for (size_t i=0; i<40; ++i) {
        const u64 capacity=4096*(1+rng()%1024)+rng()%4096;
        VideoCommon::OriginalUsageTracker original(capacity);
        VideoCommon::UsageTracker revised(capacity);
        VideoCommon::Nx2Perf::g_verify = i%2;
        VideoCommon::BackX::g_verify = i%2;
        for (size_t j=0; j<10000; ++j) {
            const u64 offset=rng()%(capacity+8192), length=j%7==0?0:rng()%(capacity+1);
            if (j%17==0) { original.Reset(); revised.Reset(); }
            else if(j%3==0) { original.Track(offset,length); revised.Track(offset,length); }
            else { check(original.IsUsed(offset,length)==revised.IsUsed(offset,length)); ++queries; }
            check(std::ranges::equal(original.Pages(),revised.Pages()));
            check(original.IsUsed(offset,0)==revised.IsUsed(offset,0)); ++queries;
            const u64 edge = j%2 ? ~u64{0} - (rng()%4096) : rng()%(capacity+8192);
            check(original.IsUsed(edge,length)==revised.IsUsed(edge,length)); ++queries;
        }
    }
    std::cout<<"PASS: 20000 eviction comparisons; "<<queries<<" usage queries; 400000 bitmap comparisons\n";
    if(argc==1) return 0;
    VideoCommon::Nx2Perf::g_verify=false; VideoCommon::BackX::g_verify=false;
    std::vector<u64> ages(20000); for(auto& v:ages) v=rng()%10000;
    for(size_t count:{size_t{100},size_t{1000},size_t{5000},size_t{15000}}) {
        auto a=[&](size_t i){return OriginalVulkan::PipelinesToEvict(ages,ages.size(),ages.size()-count)[i%count];};
        auto b=[&](size_t i){return Vulkan::PipelinesToEvict(ages,ages.size(),ages.size()-count)[i%count];};
        std::cout<<"evict "<<count<<"/20000 us (old/new): ";
        for(int trial=0;trial<3;++trial) { double x,y; if(trial%2){y=time_us(b,80);x=time_us(a,80);}else{x=time_us(a,80);y=time_us(b,80);} std::cout<<x<<"/"<<y<<" "; }
        std::cout<<"\n";
    }
    VideoCommon::OriginalUsageTracker a(256*1024*1024);
    VideoCommon::UsageTracker b(256*1024*1024);
    a.Track(128*1024*1024,4096); b.Track(128*1024*1024,4096);
    auto old=[&](size_t i){return a.IsUsed(i%4096,64*1024*1024);};
    auto now=[&](size_t i){return b.IsUsed(i%4096,64*1024*1024);};
    std::cout<<"usage sparse disjoint 64 MiB us (old/new): "<<time_us(old,20000)<<"/"<<time_us(now,20000)<<"\n";
}
