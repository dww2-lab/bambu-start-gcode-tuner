#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""配置 / 编译 Bambu Studio 主工程（Windows + VS2022 + Ninja）。

用法示例：
    # 首次配置 + 编译
    python scripts/build_app.py configure --src C:\\src\\BambuStudio --deps C:\\bs-deps

    # 之后只改 GUI 文件，增量编译（约 40 秒）
    python scripts/build_app.py build --src C:\\src\\BambuStudio -j 16

关键点：configure 固定带上 -DBBL_RELEASE_TO_PUBLIC=1。缺了它，产物按内部测试版运行，
会去读空的 BambuStudioInternal 配置目录，表现为主页空白、预设读不出来、带文件启动即退出。
"""
import argparse
import glob
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time

VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"),
                       "Microsoft Visual Studio", "Installer", "vswhere.exe")


def find_vs():
    """返回 (MSVC 工具目录, VS 安装目录)，取最新一个带 C++ 工具的实例。"""
    if not os.path.isfile(VSWHERE):
        sys.exit("找不到 vswhere.exe：请安装 Visual Studio 2022（含 C++ 桌面开发工作负载）")
    out = subprocess.run([VSWHERE, "-latest", "-products", "*",
                          "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                          "-property", "installationPath"],
                         capture_output=True, text=True).stdout.strip()
    if not out:
        sys.exit("vswhere 没找到带 VC 工具的 VS 实例")
    vs = out.splitlines()[0].strip()
    msvc_dirs = sorted(glob.glob(os.path.join(vs, r"VC\Tools\MSVC\*")))
    if not msvc_dirs:
        sys.exit("没找到 MSVC 工具目录")
    return msvc_dirs[-1], vs


def find_sdk():
    root = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"),
                        "Windows Kits", "10")
    inc = os.path.join(root, "Include")
    if not os.path.isdir(inc):
        sys.exit("找不到 Windows SDK，请安装 Windows 10/11 SDK")
    versions = sorted(v for v in os.listdir(inc) if v.startswith("10."))
    if not versions:
        sys.exit("Windows SDK 目录里没有版本")
    return root, versions[-1]


def build_env(msvc, vs, sdk_root, sdk, deps):
    """拼出 cl.exe 需要的最简环境（INCLUDE / LIB / PATH），不必启动 vcvars。"""
    env = dict(os.environ)
    env["INCLUDE"] = ";".join([
        os.path.join(msvc, "include"),
        os.path.join(sdk_root, "Include", sdk, "ucrt"),
        os.path.join(sdk_root, "Include", sdk, "shared"),
        os.path.join(sdk_root, "Include", sdk, "um"),
        os.path.join(sdk_root, "Include", sdk, "winrt"),
    ])
    env["LIB"] = ";".join([
        os.path.join(msvc, "lib", "x64"),
        os.path.join(sdk_root, "Lib", sdk, "ucrt", "x64"),
        os.path.join(sdk_root, "Lib", sdk, "um", "x64"),
    ])
    cmake_dir = glob.glob(os.path.join(vs, r"Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin"))
    ninja_dir = glob.glob(os.path.join(vs, r"Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja"))
    if deps:
        env["PKG_CONFIG_PATH"] = os.path.join(deps, "lib", "pkgconfig")
    env["PATH"] = os.pathsep.join(filter(None, [
        os.path.join(msvc, "bin", "Hostx64", "x64"),
        os.path.join(vs, r"MSBuild\Current\Bin"),
        os.path.join(sdk_root, "bin", sdk, "x64"),
        *(cmake_dir[:1]), *(ninja_dir[:1]),
        os.path.join(deps, "bin") if deps else None,
        env.get("PATH", ""),
    ]))
    cmake = None
    if cmake_dir:
        cmake = os.path.join(cmake_dir[0], "cmake.exe")
    cmake = cmake or shutil.which("cmake")
    if not cmake:
        sys.exit("找不到 cmake.exe")
    return env, cmake


def write_tunerinfo(src, bld):
    """编译成功后，在 BambuStudio.dll 旁边生成 <同名>.tunerinfo 清单。

    内容: studio_version / dll_sha256 / built_at
    用途: 安装器在 DLL 版本资源不可读时降级比对（版本按清单 + 哈希核对）。
    """
    dll = os.path.join(bld, "src", "BambuStudio.dll")
    if not os.path.isfile(dll):
        print("write_tunerinfo: 找不到", dll, "，跳过")
        return
    version = ""
    inc = os.path.join(src, "version.inc")
    try:
        with open(inc, "r", encoding="utf-8", errors="replace") as f:
            m = re.search(r'set\(SLIC3R_VERSION\s+"([^"]+)"\)', f.read())
        if m:
            version = m.group(1)
    except OSError as e:
        print("write_tunerinfo: 读 version.inc 失败:", e)
    h = hashlib.sha256()
    with open(dll, "rb") as f:
        for chunk in iter(lambda: f.read(8 * 1024 * 1024), b""):
            h.update(chunk)
    info = dll + ".tunerinfo"
    with open(info, "w", encoding="utf-8", newline="\n") as f:
        f.write("studio_version=%s\n" % version)
        f.write("dll_sha256=%s\n" % h.hexdigest())
        f.write("built_at=%s\n" % time.strftime("%Y-%m-%d %H:%M:%S"))
        f.write("source=https://github.com/dww2-lab/bambu-start-gcode-tuner\n")
    print("write_tunerinfo: 已生成", info, "（studio_version=%s）" % (version or "未知"))


def main():
    ap = argparse.ArgumentParser(description="配置 / 编译 Bambu Studio 主工程")
    ap.add_argument("mode", choices=["configure", "build", "all"], help="configure / build / all")
    ap.add_argument("--src", required=True, help="BambuStudio 源码根目录")
    ap.add_argument("--build", default=None, help="构建目录，默认 <src>/build_app")
    ap.add_argument("--deps", default=None, help="依赖前缀（build_win.bat -d 的目录）")
    ap.add_argument("--pkgconfig", default=None, help="pkg-config 可执行文件（Windows 上常需指向 .bat）")
    ap.add_argument("-j", "--jobs", default=str(os.cpu_count() or 8))
    args = ap.parse_args()

    src = os.path.abspath(args.src)
    bld = os.path.abspath(args.build or os.path.join(src, "build_app"))
    deps = os.path.abspath(args.deps) if args.deps else None

    msvc, vs = find_vs()
    sdk_root, sdk = find_sdk()
    env, cmake = build_env(msvc, vs, sdk_root, sdk, deps)
    cl = os.path.join(msvc, "bin", "Hostx64", "x64", "cl.exe")

    def run(cmd):
        print("命令:", " ".join(cmd), flush=True)
        t0 = time.time()
        rc = subprocess.call(cmd, cwd=bld if os.path.isdir(bld) else src, env=env)
        print(f"退出码 {rc}，用时 {(time.time() - t0) / 60:.1f} 分钟", flush=True)
        if rc != 0:
            sys.exit(rc)

    if args.mode in ("configure", "all"):
        cmd = [cmake, "-S", src, "-B", bld, "-G", "Ninja",
               "-DCMAKE_BUILD_TYPE=Release",
               "-DBBL_RELEASE_TO_PUBLIC=1",
               "-DBBL_INTERNAL_TESTING=0",
               "-DCMAKE_C_COMPILER=" + cl,
               "-DCMAKE_CXX_COMPILER=" + cl]
        if deps:
            cmd.append("-DCMAKE_PREFIX_PATH=" + deps)
        if args.pkgconfig:
            cmd.append("-DPKG_CONFIG_EXECUTABLE=" + os.path.abspath(args.pkgconfig))
        run(cmd)

    if args.mode in ("build", "all"):
        run([cmake, "--build", bld, "-j", str(args.jobs)])
        write_tunerinfo(src, bld)


if __name__ == "__main__":
    main()
