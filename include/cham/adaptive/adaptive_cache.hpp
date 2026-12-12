// Adaptive cache : chooses between FIFO and LRU by itself
#ifndef CHAM_ADAPTIVE_ADAPTIVE_CACHE_HPP
#define CHAM_ADAPTIVE_ADAPTIVE_CACHE_HPP

#include "cham/adaptive/adaptive_config.hpp"
#include "cham/adaptive/policy_evaluator.hpp"
#include "cham/adaptive/ringbuffer.hpp"
#include "cham/core/ICache.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace cham::adaptive
{

//////////////////////////////////////////////////////////

class AdaptiveCache final : public cham::core::ICache
{
    public:
        using SwitchCallback=std::function<void(cham::core::PolicyType from,
                                                cham::core::PolicyType to,
                                                const EvaluationResult &)>;

    private:
        AdaptiveConfig config_;
        RingBuffer window_;
        std::unique_ptr<cham::core::ICache> active_;   // the real cache (FIFO or LRU)
        cham::core::CacheStats stats_;
        std::uint64_t gets_=0;
        std::uint64_t evaluations_=0;
        std::uint64_t switches_=0;
        std::optional<EvaluationResult> lastEvaluation_;
        SwitchCallback onSwitch_;

        static const AdaptiveConfig &checkedConfig(const AdaptiveConfig &config);
        bool isEvaluationTime() const;
        void evaluate();
        void syncStats();

    public:
        explicit AdaptiveCache(std::size_t capacity,const AdaptiveConfig &config=AdaptiveConfig());

        std::optional<std::string> get(const std::string &key) override;
        cham::core::PutResult put(const std::string &key,const std::string &value) override;
        bool remove(const std::string &key) override;
        void clear() override;

        [[nodiscard]] std::vector<cham::core::Entry> snapshot() const override;
        [[nodiscard]] std::size_t size() const override;
        [[nodiscard]] std::size_t capacity() const override;
        [[nodiscard]] const cham::core::CacheStats &stats() const override;
        [[nodiscard]] cham::core::PolicyType policy() const override;   // always ADAPTIVE

        // adaptive extras
        [[nodiscard]] cham::core::PolicyType activePolicy() const;      // FIFO or LRU now
        void setPolicy(cham::core::PolicyType policy);                  // by hand, not counted
        void setSwitchCallback(SwitchCallback callback);

        [[nodiscard]] std::uint64_t gets() const noexcept;
        [[nodiscard]] std::uint64_t evaluations() const noexcept;
        [[nodiscard]] std::uint64_t switches() const noexcept;          // changes made by evaluation
        [[nodiscard]] const std::optional<EvaluationResult> &lastEvaluation() const noexcept;
        [[nodiscard]] const AdaptiveConfig &config() const noexcept;
};

}

#endif
