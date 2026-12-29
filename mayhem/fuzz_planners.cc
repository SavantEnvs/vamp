// RRTC / PRM / FCIT planners and path simplification on a byte-decoded environment.
#include <vamp/planning/fcit.hh>
#include <vamp/planning/prm.hh>
#include <vamp/planning/rrtc.hh>
#include <vamp/planning/simplify.hh>

#include "harness_common.hh"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 32)
    {
        return -1;
    }

    using namespace vamp::planning;
    constexpr auto res = mh::Robot::resolution;
    mh::Reader r{data, size};
    const auto mode = r.u8() % 4;
    const auto start = mh::configuration(r);
    const auto goal = mh::configuration(r);

    SimplifySettings ss;
    ss.max_iterations = r.count(0, 4);
    ss.interpolate = r.count(0, 4);
    ss.operations.clear();
    for (auto i = r.count(1, 4); i > 0; --i)
    {
        ss.operations.push_back(static_cast<SimplifyRoutine>(r.u8() % 4));
    }
    ss.reduce.max_steps = r.count(1, 10);
    ss.reduce.max_empty_steps = r.count(1, 5);
    ss.reduce.range_ratio = r.f(0.05F, 1.F);
    ss.bspline.max_steps = r.count(1, 5);
    ss.bspline.min_change = r.f(0.01F, 0.5F);
    ss.bspline.midpoint_interpolation = r.f(0.05F, 0.95F);
    ss.perturb.max_steps = r.count(1, 10);
    ss.perturb.max_empty_steps = r.count(1, 5);
    ss.perturb.perturbation_attempts = r.count(1, 5);
    ss.perturb.range = r.f(0.01F, 0.5F);

    auto rng = mh::halton();

    if (mode == 3)
    {
        // Simplify a path of byte-decoded waypoints, with no planner in front of it.
        const mh::EnvVector env(mh::environment(r, 12));
        Path<mh::Robot> path;
        path.emplace_back(start);
        for (auto i = r.count(1, 6); i > 0; --i)
        {
            path.emplace_back(mh::configuration(r));
        }
        path.emplace_back(goal);
        const auto s = simplify<mh::Robot, mh::rake, res>(path, env, ss, rng);
        (void)s;
        return 0;
    }

    RRTCSettings rs;
    rs.range = r.f(0.05F, 2.F);
    rs.dynamic_domain = r.flag();
    rs.balance = r.flag();
    rs.start_tree_first = r.flag();
    rs.max_iterations = r.count(1, 200);
    rs.max_samples = r.count(1, 200);

    const mh::EnvVector env(mh::environment(r, 12));

    if (mode == 0)
    {
        const auto res0 = RRTC<mh::Robot, mh::rake, res>::solve(start, goal, env, rs, rng);
        if (!res0.path.empty())
        {
            const auto s = simplify<mh::Robot, mh::rake, res>(res0.path, env, ss, rng);
            (void)s;
        }
    }
    else if (mode == 1)
    {
        RoadmapSettings<PRMStarNeighborParams> p(PRMStarNeighborParams(mh::Robot::dimension, mh::Robot::space_measure()));
        p.max_iterations = r.count(1, 10);
        p.max_samples = r.count(1, 150);
        p.batch_size = r.count(1, 50);
        p.optimize = r.flag();
        const auto pr = PRM<mh::Robot, mh::rake, res>::solve(start, goal, env, p, rng);
        (void)pr;
    }
    else
    {
        RoadmapSettings<FCITStarNeighborParams> p(FCITStarNeighborParams(mh::Robot::dimension, mh::Robot::space_measure()));
        p.max_iterations = r.count(1, 10);
        p.max_samples = r.count(1, 150);
        p.batch_size = r.count(1, 50);
        p.optimize = r.flag();
        const auto fr = FCIT<mh::Robot, mh::rake, res>::solve(start, goal, env, p, rng);
        (void)fr;
    }
    return 0;
}
