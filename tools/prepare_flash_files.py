"""Copy the ESP32 boot_app0 image beside each built firmware binary."""

from pathlib import Path
from shutil import copy2

Import("env")


def prepare_flash_files(source, target, env):
    framework_dir = env.PioPlatform().get_package_dir(
        "framework-arduinoespressif32"
    )
    if not framework_dir:
        raise RuntimeError("PlatformIO ESP32 Arduino framework package was not found")

    source_file = Path(framework_dir) / "tools" / "partitions" / "boot_app0.bin"
    destination = Path(env.subst("$BUILD_DIR")) / "boot_app0.bin"
    if not source_file.is_file():
        raise RuntimeError(f"Required flash image was not found: {source_file.name}")

    copy2(source_file, destination)
    print(f"Flash Download Tool support: {destination}")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", prepare_flash_files)
