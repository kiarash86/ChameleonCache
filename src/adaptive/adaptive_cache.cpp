// adaptive cache : FIFO or LRU, chosen with a rolling window and shadow caches
#include "cham/adaptive/adaptive_cache.hpp"

#include "cham/core/cache_factory.hpp"

#include <stdexcept>
#include <utility>

using namespace std;
using cham::core::CacheFactory;
using cham::core::CacheStats;
using cham::core::Entry;
using cham::core::PolicyType;
using cham::core::PutResult;

namespace cham::adaptive
{

//////////////////////////////////////////////////////////
const AdaptiveConfig &AdaptiveCache::checkedConfig(const AdaptiveConfig &config)
{
    config.validate();
    return config;
}

//////////////////////////////////////////////////////////
AdaptiveCache::AdaptiveCache(size_t capacity,const AdaptiveConfig &config)
    : config_(checkedConfig(config)),
      window_(config_.windowSize),
      active_(CacheFactory::create(config_.initialPolicy,capacity))
{
    syncStats();
}

//////////////////////////////////////////////////////////
optional<string> AdaptiveCache::get(const string &key)
{
    optional<string> value;

    value=active_->get(key);

    window_.push(key);          // only GET keys are saved
    gets_++;
    syncStats();

    if(isEvaluationTime())
        evaluate();

    return value;
}

//////////////////////////////////////////////////////////
PutResult AdaptiveCache::put(const string &key,const string &value)
{
    PutResult r;

    r=active_->put(key,value);  // not saved in the window
    syncStats();

    return r;
}

//////////////////////////////////////////////////////////
bool AdaptiveCache::remove(const string &key)
{
    bool removed;

    removed=active_->remove(key);   // not saved in the window
    syncStats();

    return removed;
}

//////////////////////////////////////////////////////////
// everything starts again from zero
// the policy stays (it is a mode, not data)
void AdaptiveCache::clear()
{
    active_->clear();
    window_.clear();

    gets_=0;
    evaluations_=0;
    switches_=0;
    lastEvaluation_.reset();

    syncStats();
}

//////////////////////////////////////////////////////////
vector<Entry> AdaptiveCache::snapshot() const
{
    return active_->snapshot();
}

//////////////////////////////////////////////////////////
size_t AdaptiveCache::size() const
{
    return active_->size();
}

//////////////////////////////////////////////////////////
size_t AdaptiveCache::capacity() const
{
    return active_->capacity();
}

//////////////////////////////////////////////////////////
const CacheStats &AdaptiveCache::stats() const
{
    return stats_;
}

//////////////////////////////////////////////////////////
PolicyType AdaptiveCache::policy() const
{
    return PolicyType::ADAPTIVE;
}

//////////////////////////////////////////////////////////
PolicyType AdaptiveCache::activePolicy() const
{
    return active_->policy();
}

//////////////////////////////////////////////////////////
// entries, their order and the statistics are kept (CacheFactory::convert)
// the new cache is built first, so if it throws nothing has changed
void AdaptiveCache::setPolicy(PolicyType policy)
{
    if(policy!=PolicyType::FIFO && policy!=PolicyType::LRU)
        throw invalid_argument("adaptive cache can only use FIFO or LRU");

    if(policy==active_->policy())
        return;

    active_=CacheFactory::convert(*active_,policy);
    syncStats();
}

//////////////////////////////////////////////////////////
void AdaptiveCache::setSwitchCallback(SwitchCallback callback)
{
    onSwitch_=move(callback);
}

//////////////////////////////////////////////////////////
uint64_t AdaptiveCache::gets() const noexcept
{
    return gets_;
}

//////////////////////////////////////////////////////////
uint64_t AdaptiveCache::evaluations() const noexcept
{
    return evaluations_;
}

//////////////////////////////////////////////////////////
uint64_t AdaptiveCache::switches() const noexcept
{
    return switches_;
}

//////////////////////////////////////////////////////////
const optional<EvaluationResult> &AdaptiveCache::lastEvaluation() const noexcept
{
    return lastEvaluation_;
}

//////////////////////////////////////////////////////////
const AdaptiveConfig &AdaptiveCache::config() const noexcept
{
    return config_;
}

//////////////////////////////////////////////////////////
// first evaluation at GET number W, then at W+E, W+2E, ...
bool AdaptiveCache::isEvaluationTime() const
{
    if(gets_<config_.windowSize)
        return false;

    return (gets_-config_.windowSize)%config_.interval==0;
}

//////////////////////////////////////////////////////////
void AdaptiveCache::evaluate()
{
    PolicyType old;
    EvaluationResult r;

    old=active_->policy();
    r=PolicyEvaluator::evaluate(window_.toVector(),active_->capacity(),old);

    evaluations_++;
    lastEvaluation_=r;

    if(r.winner==old)           // same policy or equal hits : no change
        return;

    setPolicy(r.winner);
    switches_++;

    if(onSwitch_)
        onSwitch_(old,r.winner,r);
}

//////////////////////////////////////////////////////////
void AdaptiveCache::syncStats()
{
    stats_=active_->stats();
}

}
