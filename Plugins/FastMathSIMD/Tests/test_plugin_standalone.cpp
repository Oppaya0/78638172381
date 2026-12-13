#include "FastMathDispatch.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace {

int g_failures = 0;

void Check(bool ok, const char* what)
{
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++g_failures;
    }
}

bool Near(float a, float b, float tol)
{
    return std::fabs(a - b) <= tol;
}

void RunForMode(const char* name)
{
    std::printf("mode: %s\n", name);

    const std::vector<float> in = {-6.0f, -1.0f, 0.0f, 0.5f, 1.0f, 3.0f, 6.0f};
    std::vector<float> out(in.size(), 0.0f);

    Check(FastMathBatchUnary(EFastMathUnaryOperation::Exp, in.data(), out.data(), in.size()), "BatchUnary Exp");
    Check(Near(out[2], 1.0f, 1e-3f), "Exp(0)");
    Check(FastMathBatchUnary(EFastMathUnaryOperation::Log, in.data(), out.data(), in.size()) || out.size() == 0, "BatchUnary Log runs");
    Check(FastMathBatchUnary(EFastMathUnaryOperation::Sigmoid, in.data(), out.data(), in.size()), "BatchUnary Sigmoid");
    Check(Near(out[2], 0.5f, 1e-3f), "Sigmoid(0)");
    Check(FastMathBatchUnary(EFastMathUnaryOperation::SiLU, in.data(), out.data(), in.size()), "BatchUnary SiLU");
    Check(Near(out[2], 0.0f, 1e-4f), "SiLU(0)");
    Check(FastMathBatchUnary(EFastMathUnaryOperation::Erf, in.data(), out.data(), in.size()), "BatchUnary Erf");
    Check(Near(out[2], 0.0f, 1e-4f), "Erf(0)");
    Check(out[4] > 0.70f && out[4] < 0.90f, "Erf(1) approx 0.8427 (tier1 kernel, loose)");
    Check(FastMathBatchUnary(EFastMathUnaryOperation::Gaussian, in.data(), out.data(), in.size()), "BatchUnary Gaussian");
    Check(Near(out[2], 1.0f, 0.05f), "Gaussian(0)");
    Check(out[4] < 0.45f && out[4] > 0.30f, "Gaussian(1) approx 0.3679");

    const std::vector<float> pos = {0.25f, 1.0f, 4.0f, 100.0f};
    std::vector<float> rout(pos.size(), 0.0f);
    Check(FastMathBatchUnary(EFastMathUnaryOperation::Rsqrt, pos.data(), rout.data(), pos.size()), "BatchUnary Rsqrt");
    Check(Near(rout[1], 1.0f, 1e-3f) && Near(rout[2], 0.5f, 2e-3f), "Rsqrt values");

    const std::vector<float> a = {3.0f, 0.0f, -6.0f};
    const std::vector<float> b = {4.0f, 0.0f, 8.0f};
    std::vector<float> hout(a.size(), 0.0f);
    Check(FastMathBatchBinary(EFastMathBinaryOperation::Hypot, a.data(), b.data(), hout.data(), a.size()), "BatchBinary Hypot");
    Check(Near(hout[0], 5.0f, 1e-2f) && Near(hout[2], 10.0f, 2e-2f), "Hypot values");

    std::vector<float> sinv(in.size()), cosv(in.size());
    Check(FastMathBatchSinCos(in.data(), sinv.data(), cosv.data(), in.size()), "BatchSinCos");
    Check(Near(sinv[2], 0.0f, 1e-4f) && Near(cosv[2], 1.0f, 1e-4f), "SinCos(0)");

    const std::vector<float> cur = {0.0f, 10.0f};
    const std::vector<float> tgt = {10.0f, 0.0f};
    const std::vector<float> lam = {0.0f, 1.0f};
    const std::vector<float> dt = {1.0f, 1.0f};
    std::vector<float> decayed(cur.size(), 0.0f);
    Check(FastMathBatchExpDecay(cur.data(), tgt.data(), lam.data(), dt.data(), decayed.data(), cur.size()), "BatchExpDecay");
    Check(Near(decayed[0], 0.0f, 1e-4f), "ExpDecay lambda=0");
    Check(decayed[1] > 3.0f && decayed[1] < 4.5f, "ExpDecay approx 10*e^-1");

    const std::vector<float> d2 = {0.0f, 1.0f, 4.0f};
    std::vector<float> grav(d2.size(), 0.0f);
    Check(FastMathBatchGravityFalloff(d2.data(), 0.01f, grav.data(), d2.size()), "BatchGravityFalloff");
    Check(grav[0] > grav[1] && grav[1] > grav[2], "GravityFalloff decreasing");
}

}  // namespace

int main()
{
    struct ModeCase { EFastMathSIMDMode mode; const char* name; const char* skipNote; };
    const ModeCase cases[] = {
        {EFastMathSIMDMode::Scalar, "Scalar", nullptr},
        {EFastMathSIMDMode::AVX2, "AVX2", "AVX2 unsupported on this CPU"},
        {EFastMathSIMDMode::AVX512, "AVX-512", "AVX-512 unsupported on this CPU"},
    };
    for (const auto& c : cases) {
        if (!FastMathIsSIMDModeSupported(c.mode)) {
            std::printf("skip %s: %s\n", c.name, c.skipNote ? c.skipNote : "unsupported");
            continue;
        }
        if (!FastMathSetForcedSIMDMode(c.mode)) {
            std::printf("FAIL: could not force mode %s\n", c.name);
            ++g_failures;
            continue;
        }
        RunForMode(c.name);
        FastMathClearForcedSIMDMode();
    }

    if (g_failures != 0) {
        std::printf("FAILED: %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("OK: all standalone checks passed\n");
    return 0;
}
