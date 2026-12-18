// tests of PolicyEvaluator (two shadow caches, pure function)
#include "helpers/check.hpp"
#include "cham/adaptive/policy_evaluator.hpp"
#include "cham/core/cache_factory.hpp"

#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
using cham::adaptive::EvaluationResult;
using cham::adaptive::PolicyEvaluator;
using cham::core::PolicyType;

//////////////////////////////////////////////////////////
int main()
{
    // example of the course : capacity 2, window 1 2 1 3 1 2
    // FIFO has 1 hit, LRU has 2 hits -> LRU wins
    {
        vector<string> w={"1","2","1","3","1","2"};
        EvaluationResult r;

        r=PolicyEvaluator::evaluate(w,2,PolicyType::FIFO);

        CHECK(r.fifo.hits==1);
        CHECK(r.fifo.misses==5);
        CHECK(r.lru.hits==2);
        CHECK(r.lru.misses==4);
        CHECK(r.winner==PolicyType::LRU);

        // LRU is already the current policy : it stays
        CHECK(PolicyEvaluator::evaluate(w,2,PolicyType::LRU).winner==PolicyType::LRU);
    }

    //////////////////////////////////////////////////////
    // FIFO is better : capacity 2, window A B A C B
    // FIFO : miss miss hit miss(evict A) hit  -> 2 hits
    // LRU  : miss miss hit miss(evict B) miss -> 1 hit
    {
        vector<string> w={"A","B","A","C","B"};
        EvaluationResult r;

        r=PolicyEvaluator::evaluate(w,2,PolicyType::LRU);

        CHECK(r.fifo.hits==2);
        CHECK(r.lru.hits==1);
        CHECK(r.winner==PolicyType::FIFO);
    }

    //////////////////////////////////////////////////////
    // equal hits : the current policy stays (both directions)
    {
        vector<string> same={"A","A","A","A"};          // 3 hits for both
        vector<string> scan={"A","B","C","D","E","F"};  // no hit at all

        CHECK(PolicyEvaluator::evaluate(same,2,PolicyType::FIFO).winner==PolicyType::FIFO);
        CHECK(PolicyEvaluator::evaluate(same,2,PolicyType::LRU).winner==PolicyType::LRU);
        CHECK(PolicyEvaluator::evaluate(scan,2,PolicyType::FIFO).winner==PolicyType::FIFO);
        CHECK(PolicyEvaluator::evaluate(scan,2,PolicyType::LRU).winner==PolicyType::LRU);
    }

    //////////////////////////////////////////////////////
    // the shadows count their own evictions
    {
        vector<string> w={"A","B","C","D"};
        EvaluationResult r;

        r=PolicyEvaluator::evaluate(w,2,PolicyType::FIFO);

        CHECK(r.fifo.evictions==2);
        CHECK(r.lru.evictions==2);
    }

    //////////////////////////////////////////////////////
    // empty window : nothing to compare
    {
        vector<string> w;
        EvaluationResult r;

        r=PolicyEvaluator::evaluate(w,3,PolicyType::LRU);

        CHECK(r.winner==PolicyType::LRU);
        CHECK(r.fifo.requests()==0);
        CHECK(r.lru.requests()==0);
    }

    //////////////////////////////////////////////////////
    // same input -> same output
    {
        vector<string> w={"1","2","1","3","1","2"};
        EvaluationResult a,b;

        a=PolicyEvaluator::evaluate(w,2,PolicyType::FIFO);
        b=PolicyEvaluator::evaluate(w,2,PolicyType::FIFO);

        CHECK(a.fifo.hits==b.fifo.hits);
        CHECK(a.lru.hits==b.lru.hits);
        CHECK(a.winner==b.winner);
    }

    //////////////////////////////////////////////////////
    // wrong arguments
    {
        vector<string> w={"A"};

        CHECK_THROWS((void)PolicyEvaluator::evaluate(w,0,PolicyType::FIFO),invalid_argument);
        CHECK_THROWS((void)PolicyEvaluator::evaluate(w,2,PolicyType::ADAPTIVE),invalid_argument);
        CHECK_THROWS((void)PolicyEvaluator::evaluate(w,2,PolicyType::LFU),invalid_argument);
    }

    //////////////////////////////////////////////////////
    // Smaller shadows must not change the result. Reference : two shadows with the full
    // capacity, built by the factory, same cache-aside replay.
    {
        const size_t capacities[]={1,2,3,7,40,100,150,5000};
        unsigned long long state=12345;     // simple generator, the test does not need <random>

        for(size_t windowSize : {size_t(1),size_t(5),size_t(30),size_t(100)})
        {
            vector<string> w;

            for(size_t i=0;i<windowSize;i++)
            {
                state=state*6364136223846793005ULL+1442695040888963407ULL;
                w.push_back("k"+to_string((state>>33)%60));
            }

            for(size_t capacity : capacities)
            {
                auto fifo=cham::core::CacheFactory::create(PolicyType::FIFO,capacity);
                auto lru=cham::core::CacheFactory::create(PolicyType::LRU,capacity);

                for(const string &key : w)
                {
                    if(!fifo->get(key).has_value()) fifo->put(key,"1");
                    if(!lru->get(key).has_value()) lru->put(key,"1");
                }

                EvaluationResult r=PolicyEvaluator::evaluate(w,capacity,PolicyType::FIFO);

                CHECK(r.fifo.hits==fifo->stats().hits);
                CHECK(r.fifo.misses==fifo->stats().misses);
                CHECK(r.fifo.evictions==fifo->stats().evictions);
                CHECK(r.lru.hits==lru->stats().hits);
                CHECK(r.lru.misses==lru->stats().misses);
                CHECK(r.lru.evictions==lru->stats().evictions);
            }
        }
    }

    //////////////////////////////////////////////////////
    // A huge capacity works and an empty window is fine (a shadow cannot have capacity 0)
    {
        vector<string> w={"A","B","A"};
        EvaluationResult r=PolicyEvaluator::evaluate(w,size_t(1)<<40,PolicyType::LRU);

        CHECK(r.fifo.hits==1);
        CHECK(r.lru.hits==1);
        CHECK(r.winner==PolicyType::LRU);

        EvaluationResult empty=PolicyEvaluator::evaluate({},10,PolicyType::FIFO);

        CHECK(empty.fifo.hits==0);
        CHECK(empty.winner==PolicyType::FIFO);
    }

    return 0;
}
