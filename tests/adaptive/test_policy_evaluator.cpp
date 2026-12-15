// tests of PolicyEvaluator (two shadow caches, pure function)
#include "helpers/check.hpp"
#include "cham/adaptive/policy_evaluator.hpp"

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

    return 0;
}
