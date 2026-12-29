// Convex polytopes: cddlib vertex<->halfspace conversion, GJK, sphere-polytope collision.
#include <stdexcept>

#include "harness_common.hh"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 16)
    {
        return -1;
    }

    namespace f = vamp::collision::factory;
    mh::Reader r{data, size};
    const bool from_vertices = r.flag();
    vamp::collision::Environment<float> env;

    // cddlib conversion throws std::runtime_error (polytope_convert.hh) when the vertex or plane set is
    // degenerate; callers are expected to handle it, so it is not a finding.
    try
    {
    if (from_vertices)
    {
        std::vector<std::array<float, 3>> v;
        for (auto i = r.count(4, 20); i > 0; --i)
        {
            v.push_back(mh::point(r, 1.F));
        }
        env.polytopes.emplace_back(f::polytope::from_vertices(v));
    }
    else
    {
        std::vector<std::array<float, 4>> planes;
        for (auto i = r.count(4, 16); i > 0; --i)
        {
            planes.push_back({r.f(-1.F, 1.F), r.f(-1.F, 1.F), r.f(-1.F, 1.F), r.f(0.05F, 1.F)});
        }
        env.polytopes.emplace_back(f::polytope::from_planes(planes));
    }
    }
    catch (const std::runtime_error &)
    {
        return 0;
    }

    for (auto i = r.count(1, 8); i > 0; --i)
    {
        const auto c = mh::point(r, 1.5F);
        env.spheres.emplace_back(f::sphere::array(c, r.f(0.01F, 0.6F)));
    }
    env.sort();

    const vamp::collision::Environment<vamp::FloatVector<mh::rake>> env_v(env);
    const auto a = mh::configuration(r);
    const auto b = mh::configuration(r);
    const auto ok = vamp::planning::validate_motion<mh::Robot, mh::rake, mh::Robot::resolution>(a, b, env_v);
    (void)ok;
    return 0;
}
