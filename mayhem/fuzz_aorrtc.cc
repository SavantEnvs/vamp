// AORRTC (asymptotically optimal RRT-Connect, uses RRTC, nigh nearest neighbours, PHS sampling) on a
// byte-decoded environment, start, goals and small iteration limits.
#include <vamp/planning/aorrtc.hh>

#include "harness_common.hh"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 32)
    {
        return -1;
    }

    mh::Reader r{data, size};
    const auto start = mh::configuration(r);
    std::vector<mh::Robot::Configuration> goals;
    for (auto i = r.count(1, 3); i > 0; --i)
    {
        goals.emplace_back(mh::configuration(r));
    }

    vamp::planning::AORRTCSettings s;
    s.rrtc.range = r.f(0.05F, 2.F);
    s.rrtc.dynamic_domain = r.flag();
    s.rrtc.balance = r.flag();
    s.rrtc.start_tree_first = r.flag();
    s.rrtc.max_iterations = r.count(1, 200);
    s.rrtc.max_samples = r.count(1, 200);
    s.optimize = r.flag();
    s.cost_bound_resample = r.flag();
    s.simplify_intermediate = r.flag();
    s.use_phs = r.flag();
    s.anytime = r.flag();
    s.max_iterations = r.count(1, 20);
    s.max_internal_iterations = r.count(1, 200);
    s.max_samples = r.count(1, 400);
    s.max_cost_bound_resamples = r.count(1, 20);
    s.simplify.max_iterations = r.count(0, 3);

    const mh::EnvVector env(mh::environment(r, 12));
    auto rng = mh::halton();
    const auto result = vamp::planning::AORRTC<mh::Robot, mh::rake, mh::Robot::resolution>::solve(
        start, goals, env, s, rng);
    (void)result;
    return 0;
}
