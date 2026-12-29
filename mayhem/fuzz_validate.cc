// Forward kinematics + collision checking: validate_motion between two byte-decoded configurations
// against a byte-decoded environment (spheres, capsules, cylinders, cuboids, height field, point cloud).
#include <vamp/collision/capt.hh>

#include "harness_common.hh"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 32)
    {
        return -1;
    }

    mh::Reader r{data, size};
    const auto a = mh::configuration(r);
    const auto b = mh::configuration(r);
    auto env = mh::environment(r, 24);

    if (r.flag())
    {
        std::vector<vamp::collision::Point> pts;
        for (auto i = r.count(1, 24); i > 0; --i)
        {
            const auto p = mh::point(r, 1.5F);
            pts.push_back({p[0], p[1], p[2]});
        }
        env.pointclouds.emplace_back(pts, 0.01F, 0.1F, r.f(0.001F, 0.05F));
    }

    const mh::EnvVector env_v(env);
    const auto valid = vamp::planning::validate_motion<mh::Robot, mh::rake, mh::Robot::resolution>(a, b, env_v);
    (void)valid;
    return 0;
}
