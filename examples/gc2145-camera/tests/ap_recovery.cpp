#include "../main/ap_recovery.h"
#include <cassert>

int main()
{
    ApRecovery r;
    // AP remains up throughout normal station churn.
    for (int i = 0; i < 120000; i += 50) assert(!r.due(true, i));
    assert(!r.due(false, 120000));
    assert(!r.due(false, 120999));
    assert(r.due(false, 121000));
    assert(!r.due(false, 122999));
    assert(r.due(false, 123000));
    assert(!r.due(false, 126999));
    assert(r.due(false, 127000));
    assert(!r.due(false, 200000));
    assert(!r.due(true, 210000));
    assert(!r.due(false, 211000));
    assert(!r.due(false, 220000)); // flapping cannot replenish budget
    assert(!r.due(true, 230000));
    assert(!r.due(true, 290000));
    assert(!r.due(false, 291000));
    assert(r.due(false, 292000));
    assert(r.attempt() == 1);
    assert(!r.due(true, 292010));
    assert(!r.due(true, 299000));
}
