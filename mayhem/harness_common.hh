// Shared byte decoding for the vamp harnesses. Every byte string decodes to a valid, finite
// problem: floats are scaled from 16-bit integers into a bounded range (vamp is compiled with
// -fno-honor-nans/-infinities, so non-finite floats are outside its contract).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <vamp/collision/factory.hh>
#include <vamp/planning/validate.hh>
#include <vamp/random/halton.hh>
#include <vamp/robots/panda.hh>

namespace mh
{
    using Robot = vamp::robots::Panda;
    static constexpr std::size_t rake = vamp::FloatVectorWidth;
    using EnvInput = vamp::collision::Environment<float>;
    using EnvVector = vamp::collision::Environment<vamp::FloatVector<rake>>;

    struct Reader
    {
        const uint8_t *p;
        std::size_t n;

        auto u8() -> uint8_t
        {
            if (n == 0)
            {
                return 0;
            }
            n--;
            return *p++;
        }

        auto u16() -> uint16_t
        {
            const uint16_t lo = u8();
            return static_cast<uint16_t>(lo | (static_cast<uint16_t>(u8()) << 8));
        }

        // Uniform-ish float in [lo, hi].
        auto f(float lo, float hi) -> float
        {
            return lo + (hi - lo) * (static_cast<float>(u16()) / 65535.F);
        }

        // Integer in [lo, hi].
        auto count(unsigned lo, unsigned hi) -> unsigned { return lo + (u8() % (hi - lo + 1)); }
        auto flag() -> bool { return (u8() & 1) != 0; }
    };

    // vamp::rng::Halton's default constructor calls the member function bases() before the object exists
    // (halton.hh:42, UBSan vptr), and its initializer_list constructor goes through pack_and_pad(), which
    // reads a std::vector after moving it (interface.hh:964). So build it from the public Configuration
    // constructor, with the same first primes that bases() uses.
    inline auto halton() -> vamp::rng::RNG<Robot>::Ptr
    {
        alignas(vamp::FloatVectorAlignment) std::array<float, Robot::dimension> a{2.F, 3.F, 5.F, 7.F, 11.F, 13.F, 17.F};
        return std::make_shared<vamp::rng::Halton<Robot>>(Robot::Configuration(a));
    }

    inline auto point(Reader &r, float extent) -> std::array<float, 3>
    {
        return {r.f(-extent, extent), r.f(-extent, extent), r.f(-extent, extent)};
    }

    inline auto configuration(Reader &r) -> Robot::Configuration
    {
        Robot::ConfigurationArray a;
        for (auto &v : a)
        {
            v = r.f(-3.0F, 3.0F);
        }
        return Robot::Configuration(a);
    }

    // Spheres, capsules, cylinders, cuboids and one height field around the robot.
    inline auto environment(Reader &r, unsigned max_each) -> EnvInput
    {
        namespace f = vamp::collision::factory;
        EnvInput env;
        for (auto i = r.count(0, max_each); i > 0; --i)
        {
            auto c = point(r, 1.5F);
            env.spheres.emplace_back(f::sphere::array(c, r.f(0.01F, 0.6F)));
        }
        for (auto i = r.count(0, max_each / 2); i > 0; --i)
        {
            auto a = point(r, 1.5F);
            auto b = point(r, 1.5F);
            env.capsules.emplace_back(f::capsule::endpoints::array(a, b, r.f(0.01F, 0.4F)));
        }
        for (auto i = r.count(0, max_each / 4); i > 0; --i)
        {
            auto a = point(r, 1.5F);
            auto b = point(r, 1.5F);
            env.cylinders.emplace_back(f::cylinder::endpoints::array(a, b, r.f(0.01F, 0.4F)));
        }
        for (auto i = r.count(0, max_each / 2); i > 0; --i)
        {
            auto c = point(r, 1.5F);
            env.cuboids.emplace_back(f::cuboid::flat(
                c[0], c[1], c[2],
                r.f(-3.2F, 3.2F), r.f(-3.2F, 3.2F), r.f(-3.2F, 3.2F),
                r.f(0.01F, 0.5F), r.f(0.01F, 0.5F), r.f(0.01F, 0.5F)));
        }
        if (r.flag())
        {
            const std::size_t xd = r.count(2, 6);
            const std::size_t yd = r.count(2, 6);
            std::vector<float> data(xd * yd);
            for (auto &d : data)
            {
                d = r.f(0.F, 1.F);
            }
            env.heightfields.emplace_back(vamp::collision::HeightField<float>(
                r.f(-1.F, 1.F), r.f(-1.F, 1.F), r.f(-0.5F, 0.5F),
                r.f(0.05F, 0.5F), r.f(0.05F, 0.5F), r.f(0.1F, 1.F), xd, yd, data));
        }
        env.sort();
        return env;
    }
}  // namespace mh
