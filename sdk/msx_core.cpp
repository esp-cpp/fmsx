// MSX (fMSX) as an emulator-SDK core: the port's own glue (../port/msx.cpp,
// on emu-sdk's compat layer) behind emu::sdk::Core. fMSX reads the game (a
// cartridge or a disk image) and its BIOS files itself, and keeps its memory
// pool in the firmware's scratch block (LaunchInfo::scratch, SDK 1.2).
#include <cstdio>
#include <string>

#include "box-emu.hpp"
#include "emu/sdk.hpp"
#include "msx.hpp"

namespace sdk = emu::sdk;

namespace {

constexpr uint16_t kWidth = 256, kHeight = 228;

class MsxCore final : public sdk::Core {
public:
  sdk::Status start(const sdk::LaunchInfo &game) noexcept override {
    if (!game.rom_path || !*game.rom_path) {
      return sdk::Status::Unsupported;
    }
    BoxEmu::get().launch(game); // (its scratch block: the port's memory pool)
    init_msx(game.rom_path, nullptr, 0);
    started_ = true;
    return sdk::Status::Ok;
  }

  void run() noexcept override { run_msx_rom(); }

  void reset() noexcept override { reset_msx(); }

  bool save_state(const char *path) noexcept override {
    if (!path || !*path) {
      return false;
    }
    save_msx(path);
    return true;
  }

  bool load_state(const char *path) noexcept override {
    // (the port loads it at its next frame: only an existing file)
    FILE *f = path && *path ? fopen(path, "rb") : nullptr;
    if (!f) {
      return false;
    }
    fclose(f);
    load_msx(path);
    return true;
  }

  sdk::Frame frame() noexcept override {
    const auto buffer = get_msx_video_buffer();
    if (buffer.empty()) {
      return {};
    }
    return {reinterpret_cast<const uint16_t *>(buffer.data()), kWidth, kHeight, kWidth};
  }

  void paused(bool on) noexcept override {
    if (on) {
      pause_msx();
    }
  }

  void stop() noexcept override {
    if (started_) {
      deinit_msx();
      started_ = false;
    }
  }

private:
  bool started_ = false;
};

MsxCore s_core;

const sdk::CoreInfo s_info = {
    .size = sizeof(sdk::CoreInfo),
    .sdk_version = sdk::kVersion,
    .name = "msx",
    .version = MSX_CORE_VERSION,
    .save_extension = "_msx.sav",
    .display_width = kWidth,
    .display_height = kHeight,
    .core = &s_core,
    .settings = nullptr,
    .setting_count = 0,
};

} // namespace

EMU_SDK_CORE(s_info)
