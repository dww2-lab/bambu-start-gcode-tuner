// write_preset 文件级测试：复制一份 A1 模板，走完整 关->幂等->还原 链路
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <slic3r/GUI/StartGcodeTuner.hpp>

namespace fs = std::filesystem;
using namespace Slic3r::GUI::start_gcode_tuner;

static std::string slurp(const std::string& p)
{
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static int fails = 0;
static void check(bool ok, const std::string& what)
{
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", what.c_str());
    if (!ok) ++fails;
}

int main(int argc, char** argv)
{
    const std::string src = argv[1];   // 原始模板
    const std::string dst = argv[2];   // 测试副本
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
    const std::string orig = slurp(dst);

    // 1. 关流量 + 关震动
    std::map<std::string, bool> want;
    want["gcode_flow_cali"]       = false;
    want["gcode_vibration_check"] = false;
    const WriteResult r1 = write_preset(dst, want);
    check(r1.ok && r1.changed, "apply(off): ok+changed");
    check(!r1.backup.empty(), "apply(off): backup created (.capbak)");

    const std::string modified = slurp(dst);
    const auto st1 = state([&] { std::string g; read_gcode_from_json(dst, g); return g; }());
    check(st1.count("gcode_flow_cali") && !st1.at("gcode_flow_cali"), "state after: flow=off");
    check(st1.count("gcode_vibration_check") && !st1.at("gcode_vibration_check"), "state after: vibe=off");

    // 2. 幂等：同样目标再写一次 → no change
    const WriteResult r2 = write_preset(dst, want);
    check(r2.ok && !r2.changed, "idempotent: no change");
    check(slurp(dst) == modified, "idempotent: bytes unchanged");

    // 3. 还原备份 → 与原始逐字节一致
    fs::copy_file(dst + ".capbak", dst, fs::copy_options::overwrite_existing);
    check(slurp(dst) == orig, "restore: byte-identical to original");

    // 4. 清理 capbak
    fs::remove(dst + ".capbak");
    printf("RESULT: %s\n", fails == 0 ? "ALL PASS" : "FAILURES");
    return fails == 0 ? 0 : 1;
}
