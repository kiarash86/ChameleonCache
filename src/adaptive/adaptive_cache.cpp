// adaptive cache : FIFO or LRU, chosen with a rolling window and shadow caches
#include "cham/adaptive/adaptive_cache.hpp"

#include "cham/core/cache_factory.hpp"

#include <new>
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

////////////////////////////////////////////////////
// W, E and the first policy are checked before anything is built, so a wrong
// config always gives its own clear message
static const AdaptiveConfig &checked(const AdaptiveConfig &config)
{
    config.validate();

    return config;
}

////////////////////////////////////////////////////
AdaptiveCache::AdaptiveCache(size_t capacity,const AdaptiveConfig &config)
    : config_(checked(config)),
      window_(config_.windowSize),
      active_(CacheFactory::create(config_.initialPolicy,capacity))
{
    stats_=active_->stats();
}

//////////////////////////////////////////////////////////
// all or nothing : the two steps that can run out of memory (the copy of the key
// and the real GET) come first, everything after them cannot throw
optional<string> AdaptiveCache::get(const string &key)
{
    string saved(key);          // may throw : nothing has changed yet
    optional<string> value;

    value=active_->get(key);    // may throw, but only before it changes anything

    window_.push(move(saved));  // only GET keys are saved (cannot throw)
    gets_++;
    stats_=active_->stats();

    // first evaluation at GET number W, then at W + E, W + 2E
    if(gets_>=config_.windowSize && (gets_-config_.windowSize)%config_.interval==0)
        evaluate();             // does not throw when memory runs out (see evaluate)

    return value;
}

//////////////////////////////////////////////////////////
PutResult AdaptiveCache::put(const string &key,const string &value)
{
    PutResult r;

    r=active_->put(key,value);  // not saved in the window
    stats_=active_->stats();

    return r;
}

//////////////////////////////////////////////////////////
bool AdaptiveCache::remove(const string &key)
{
    bool removed;

    removed=active_->remove(key);   // not saved in the window
    stats_=active_->stats();

    return removed;
}

///////////////////////////////////////\\\\/////////////////////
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

    stats_=active_->stats();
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
    stats_=active_->stats();
}

//////////////////////////////////////////////////////////
// the new cache is built first (convert keeps entries, order and statistics),
// so if it throws nothing has changed
void AdaptiveCache::adoptState(const cham::core::ICache &source)
{
    if(source.capacity()!=active_->capacity())
        throw invalid_argument("source cache has another capacity");

    PolicyType start=config_.initialPolicy;

    if(source.policy()==PolicyType::FIFO || source.policy()==PolicyType::LRU)
        start=source.policy();

    auto converted=CacheFactory::convert(source,start);

    active_=move(converted);
    window_.clear();

    gets_=0;
    evaluations_=0;
    switches_=0;
    lastEvaluation_.reset();

    stats_=active_->stats();
}

//////////////////////////////////////////////////////////
void AdaptiveCache::setSwitchCallback(SwitchCallback callback)
{
    onSwitch_=move(callback);
}

//////////////////////////////////////////////////////////
uint64_t AdaptiveCache::gets() const
{
    return gets_;
}

//////////////////////////////////////////////////////////
uint64_t AdaptiveCache::evaluations() const
{
    return evaluations_;
}

//////////////////////////////////////////////////////////
uint64_t AdaptiveCache::switches() const
{
    return switches_;
}

//////////////////////////////////////////////////////////
const optional<EvaluationResult> &AdaptiveCache::lastEvaluation() const
{
    return lastEvaluation_;
}

//////////////////////////////////////////////////////////
const AdaptiveConfig &AdaptiveCache::config() const
{
    return config_;
}

///////////////////////////////////////////////\\\\\\///////////
// If memory runs out, this evaluation is skipped : nothing changes, it is not counted
// and the next one happens after E more GETs. The GET that asked for it is already done.
void AdaptiveCache::evaluate()
{
    PolicyType old;
    EvaluationResult r;

    old=active_->policy();

    try
    {
        r=PolicyEvaluator::evaluate(window_.toVector(),active_->capacity(),old);

        if(r.winner!=old)       // equal hits : the winner is the current policy
            setPolicy(r.winner);
    }
    catch(const bad_alloc &)
    {
        return;
    }

    evaluations_++;
    lastEvaluation_=r;

    if(r.winner==old)           // same policy or equal hits : no change
        return;

    switches_++;

    if(onSwitch_)
        onSwitch_(old,r.winner,r);
}

}
