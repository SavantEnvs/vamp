// Point-cloud filtering and CAPT (collision affordance point tree) construction and queries.
#include <vamp/collision/capt.hh>
#include <vamp/collision/filter.hh>

#include "harness_common.hh"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 24)
    {
        return -1;
    }

    mh::Reader r{data, size};
    std::vector<vamp::collision::Point> pts;
    for (auto i = r.count(1, 64); i > 0; --i)
    {
        const auto p = mh::point(r, 2.F);
        pts.push_back({p[0], p[1], p[2]});
    }

    const float r_min = r.f(0.005F, 0.1F);
    const float r_max = r_min + r.f(0.01F, 0.5F);
    const float r_point = r.f(0.001F, 0.1F);

    const auto o = mh::point(r, 1.F);
    const auto lo = mh::point(r, 2.F);
    const auto hi = mh::point(r, 2.F);
    const auto filtered = vamp::collision::filter_pointcloud(
        pts,
        r.f(0.F, 0.5F),
        r.f(0.5F, 4.F),
        vamp::collision::Point{o[0], o[1], o[2]},
        vamp::collision::Point{lo[0], lo[1], lo[2]},
        vamp::collision::Point{hi[0], hi[1], hi[2]},
        r.flag());

    const vamp::collision::CAPT capt(filtered.empty() ? pts : filtered, r_min, r_max, r_point);
    if (!capt.is_valid())
    {
        return 0;
    }

    for (auto i = r.count(1, 16); i > 0; --i)
    {
        const auto c = mh::point(r, 2.F);
        const auto q = capt.collides(vamp::collision::Point{c[0], c[1], c[2]}, r.f(r_min, r_max));
        (void)q;
    }
    return 0;
}
