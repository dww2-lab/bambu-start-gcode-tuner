# Windows 编译说明

补丁本身只有几百行 C++，但它是 Bambu Studio 的一部分，所以必须走完整构建流程。下面是作者实际跑通的路径（Windows 10/11 + VS2022 BuildTools + MSVC 14.44 + Windows SDK 26100）。

## 0. 环境

- Visual Studio 2022（BuildTools 或完整版均可，需「使用 C++ 的桌面开发」工作负载）
- Windows SDK 10.0.26100（或更高）
- CMake + Ninja（VS 自带）
- Perl、NASM（VS 的 CMake 工程会自动下载，也可自行准备）
- 磁盘：源码约 1.3 GB，依赖构建约 8-10 GB，编译产物约 3 GB

## 1. 取源码并打补丁

```bat
git clone --branch v02.09.02.65 https://github.com/bambulab/BambuStudio.git
cd BambuStudio
git -c core.autocrlf=false apply -p1 --check ..\bambu-start-gcode-tuner\patches\*.patch
git -c core.autocrlf=false apply -p1 ..\bambu-start-gcode-tuner\patches\*.patch
```

`-c core.autocrlf=false` 是必要的：Windows 上全局 `core.autocrlf=true` 时，`git apply` 会把写入的工作区文件转成 CRLF，补丁上下文行与磁盘行尾就不一致了，后续再打补丁会失败。若已经打歪了，`git checkout -- .` 回到干净状态重来。

五个补丁是**纯插入**，冲突只可能出现在版本不一致时。若版本相同而 `git apply` 报 `patch does not apply`，先 `git diff` 看上游那一带是否被改动。

## 2. 构建依赖

上游自带 `build_win.bat`，它负责把 deps 工程（Boost、OpenCV、OCCT、wxWidgets、FFmpeg……）拉下来并编译：

```bat
build_win.bat -d C:\bs-deps
```

首次约 1-2 小时（视机器与网络）。也可以用本仓库 `scripts/build_app.py` 的等价流程自己配置，见下节。

## 3. 配置主工程（关键开关）

```bat
cmake -S . -B build_app -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_PREFIX_PATH=C:\bs-deps ^
  -DPKG_CONFIG_EXECUTABLE=<perl>\bin\pkg-config.bat ^
  -DBBL_RELEASE_TO_PUBLIC=1 ^
  -DBBL_INTERNAL_TESTING=0
```

**`-DBBL_RELEASE_TO_PUBLIC=1` 不能省。**

`version.inc` 里 `BBL_RELEASE_TO_PUBLIC` 默认是 `0`，此时编译产物按「内部测试版」行为运行：配置目录是 `BambuStudioInternal`（空目录），于是一启动主页空白、预设列表读不出来、带文件启动还会直接退出。第一次作者就是被这个坑了两轮全量重编。寄存器里对应的是 `BBL_RELEASE_TO_PUBLIC:UNINITIALIZED=1`，可用 `build_app\CMakeCache.txt` 复核。

## 4. 编译

```bat
cmake --build build_app -j 16
```

- 全量：约 12 分钟（16 核）
- 只改了 GUI 文件后增量：约 40 秒，只重编两个 `.obj` 再链接 `BambuStudio.dll`

产物：`build_app\src\bambu-studio.exe`、`build_app\src\BambuStudio.dll`。

## 5. 跑起来

替换官方 DLL（需管理员、先关 Studio）：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install.ps1 `
  -Source .\build_app\src\BambuStudio.dll `
  -Target "C:\Program Files\Bambu Studio"
```

或者便携运行，不碰官方安装：

```bat
BambuStudio\bambu-studio.exe --datadir D:\bs-dev-data
```

便携运行时需要把官方安装目录里的运行库一并复制过去，见下面的缺失 DLL 清单。

## 踩坑清单

1. **`Could NOT find PkgConfig`** → 指定 `-DPKG_CONFIG_EXECUTABLE=<perl>\bin\pkg-config.bat`。CMake 的 FindPkgConfig 在 Windows 上找不到 `pkg-config.exe` 时不会自己找 `.bat`。
2. **FFmpeg 链接失败**：自动生成的 `.pc` 里 `prefix=` 可能是相对路径，或只给了裸 `.lib`。改成绝对路径，且保留 `-L` / `-l` 两组参数。
3. **Boost 的 `patch-info.txt` 丢失**（ExternalProject 的 stamp 与源码目录不同步）→ 重跑一次 deps 的 CMake 配置即可重建 stamp，不要手工造文件。
4. **下载源问题**：mpfr 换 `ftp.gnu.org`；eigen 用 `git fetch` 后自行打包；zlib 偶发哈希校验失败（换了镜像）→ 临时对准哈希或换回官方 URL。
5. **运行期缺 DLL**：FFmpeg 6 个、OCCT 38 个、`WebView2Loader.dll`。从官方 `C:\Program Files\Bambu Studio` 里复制，不要自己编。
6. **单实例互斥**：同时开着正式版 Studio 时，开发版带文件启动会被判定为第二实例并退出。用 `--datadir` 独立配置目录可规避。
7. **DLL 被占用**：`Copy-Item` 报占用时，先把旧的改名（`BambuStudio.dll.loaded.bak`）再拷贝，`scripts\install.ps1` 已经这样处理。
8. **防火墙弹窗**：首次启动可能出现 `Shell_SystemDialog` 之类提示并卡在初始化，关掉即可，不影响功能。

## 只想验证 G-code 改写逻辑

`StartGcodeTuner.hpp` 是纯标准库（只依赖 `nlohmann/json` 与 `boost::nowide`），可以脱离 GUI 单独编译成测试程序，对一个预设文件跑「关→开」round-trip，验证输出与原文件逐字节一致。作者就是用这个方式在没有界面的情况下先验证改写正确性的。
