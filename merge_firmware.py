# PlatformIO extra script: merge bootloader + partition table + application
# (and LittleFS, when it has been built) into .pio/build/<env>/firmware.merged.bin
# so Wokwi simulates the real 8 MB flash layout instead of its default 4 MB,
# app-only partition table.
#
# See https://docs.wokwi.com/vscode/platformio#esp32-application-image-vs-full-image

Import("env")

from os.path import isfile, join

# Offset of the `spiffs` (LittleFS) partition in the board's default_8MB.csv.
# If you change board_build.partitions, update this from:
#   python ~/.platformio/packages/framework-arduinoespressif32/tools/gen_esp32part.py \
#     .pio/build/seeed_xiao_esp32s3/partitions.bin
FS_OFFSET = "0x670000"


def _esptool_invocation(env):
    """Return (argv prefix, merge command, flash-mode flag, flash-size flag).

    PlatformIO's espressif32 platform renamed the uploader package in 8.0.0:
      - 7.x and older: `tool-esptoolpy` (esptool 4.x), run through Python as
        `esptool.py merge_bin --flash_mode ... --flash_size ...`
      - 8.0.0 and newer: `tool-esptool` (esptool 5.x), a standalone launcher
        using `esptool merge-bin --flash-mode ... --flash-size ...`
    """
    platform = env.PioPlatform()

    def package_dir(name):
        # get_package_dir() raises KeyError when the platform manifest does not
        # list that package, so probe instead of assuming either name exists.
        try:
            return platform.get_package_dir(name) or ""
        except KeyError:
            return ""

    pkg_dir = package_dir("tool-esptool")
    if pkg_dir:
        for launcher in ("esptool", "esptool.exe"):
            path = join(pkg_dir, launcher)
            if isfile(path):
                return (
                    ['"%s"' % path],
                    "merge-bin",
                    "--flash-mode",
                    "--flash-size",
                )

    pkg_dir = package_dir("tool-esptoolpy")
    script = join(pkg_dir, "esptool.py")
    if isfile(script):
        return (
            ['"$PYTHONEXE"', '"%s"' % script],
            "merge_bin",
            "--flash_mode",
            "--flash_size",
        )

    raise RuntimeError(
        "esptool not found: expected tool-esptool (esptool 5.x) or "
        "tool-esptoolpy (esptool 4.x) in the espressif32 platform packages"
    )


def merge_firmware(source, target, env):
    board = env.BoardConfig()
    build_dir = env.subst("$BUILD_DIR")
    merged = join(build_dir, "firmware.merged.bin")
    esptool_argv, merge_cmd, flash_mode_flag, flash_size_flag = (
        _esptool_invocation(env)
    )

    images = [
        (offset, env.subst(path))
        for offset, path in env.get("FLASH_EXTRA_IMAGES", [])
    ]
    images.append((env.subst("$ESP32_APP_OFFSET"), str(target[0])))

    fs_image = join(build_dir, env.subst("$ESP32_FS_IMAGE_NAME") + ".bin")
    if FS_OFFSET and isfile(fs_image):
        images.append((FS_OFFSET, fs_image))

    cmd = esptool_argv + [
        "--chip",
        board.get("build.mcu", "esp32"),
        merge_cmd,
        "-o",
        '"%s"' % merged,
        flash_mode_flag,
        board.get("build.flash_mode", "dio"),
        flash_size_flag,
        board.get("upload.flash_size", "4MB"),
    ]
    for offset, path in images:
        cmd += [offset if isinstance(offset, str) else hex(offset), '"%s"' % path]

    env.Execute(
        env.VerboseAction(
            " ".join(cmd), "Merging firmware images into %s" % merged
        )
    )


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_firmware)
