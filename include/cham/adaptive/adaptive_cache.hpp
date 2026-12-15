// Adaptive cache : chooses between FIFO and LRU by itself
#ifndef CHAM_ADAPTIVE_ADAPTIVE_CACHE_HPP
#define CHAM_ADAPTIVE_ADAPTIVE_CACHE_HPP

#include "cham/adaptive/adaptive_config.hpp"
#include "cham/adaptive/policy_evaluator.hpp"
#include "cham/adaptive/ringbuffer.hpp"
#include "cham/core/ICache.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace cham::adaptive
{

//////////////////////////////////////////////////////////
// It owns a real cache (fifo or lru) and gives every operation to it.
// Only GET keys go into the window. At GET number W, and then after
// every e new gets, the window is the best a tested on two shadow caches and the
// better policy is used.
class AdaptiveCache : public cham::core::ICache
{
    public:
        // called when the policy changes : old policy, new policy, the evaluation
        using SwitchCallback=std::function<void(cham::core::PolicyType,
                                                cham::core::PolicyType,
                                                const EvaluationResult &)>;

    private:
        AdaptiveConfig config_;
        RingBuffer window_;
        std::unique_ptr<cham::core::ICache> active_;   // the real cache
        cham::core::CacheStats stats_;                 // copy of its numbers (stays valid after a switch)
        std::uint64_t gets_=0;
        std::uint64_t evaluations_=0;
        std::uint64_t switches_=0;
        std::optional<EvaluationResult> lastEvaluation_;
        SwitchCallback onSwitch_;

        void evaluate();

    public:
        // throws std::invalid_argument for capacity 0 or a wrong config
        explicit AdaptiveCache(std::size_t capacity,const AdaptiveConfig &config=AdaptiveConfig());

        // ICache
        std::optional<std::string> get(const std::string &key) override;
        cham::core::PutResult put(const std::string &key,const std::string &value) override;
        bool remove(const std::string &key) override;
        void clear() override;

        std::vector<cham::core::Entry> snapshot() const override;
        std::size_t size() const override;
        std::size_t capacity() const override;
        const cham::core::CacheStats &stats() const override;
        cham::core::PolicyType policy() const override;          // always ADAPTIVE

        // adaptive extras
        cham::core::PolicyType activePolicy() const;             // FIFO or LRU now
        void setPolicy(cham::core::PolicyType policy);           // by hand, not counted
        void setSwitchCallback(SwitchCallback callback);

        std::uint64_t gets() const;
        std::uint64_t evaluations() const;
        std::uint64_t switches() const;                          // changes made by evaluation
        const std::optional<EvaluationResult> &lastEvaluation() const;
        const AdaptiveConfig &config() const;
};

}

#endif
