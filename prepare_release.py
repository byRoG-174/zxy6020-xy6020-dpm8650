import os
import shutil
import subprocess
from pathlib import Path

RELEASE_EXTENSIONS = {'.bin', '.hex', '.elf', '.dump'}
RELEASE_DIR_NAME = '_github_release_assets'

def merge_esp32c3_firmware(release_dir: Path):
    pio_home = Path.home() / '.platformio'
    pio_python = pio_home / 'penv' / 'Scripts' / 'python.exe'
    esptool_script = pio_home / 'packages' / 'tool-esptoolpy' / 'esptool.py'

    bootloader = release_dir / 'esp32-c3-mini_bootloader.bin'
    partitions = release_dir / 'esp32-c3-mini_partitions.bin'
    firmware = release_dir / 'esp32-c3-mini_firmware.bin'
    output_bin = release_dir / 'full_firmware_esp32c3.bin'

    if not all(f.exists() for f in [bootloader, partitions, firmware]):
        print('[!] Не найдены все 3 бинарника для склейки. Сначала соберите проект в PlatformIO.')
        return

    if not esptool_script.exists():
        print(f'[!] Не найден esptool.py по пути: {esptool_script}')
        return

    py_exec = str(pio_python) if pio_python.exists() else 'python'
    cmd = [
        py_exec, str(esptool_script),
        '--chip', 'esp32c3', 'merge_bin',
        '-o', str(output_bin),
        '--flash_mode', 'dio',
        '--flash_freq', '80m',
        '--flash_size', '4MB',
        '0x0000', str(bootloader),
        '0x8000', str(partitions),
        '0x10000', str(firmware)
    ]

    subprocess.run(cmd, check=True)
    print(f'[+] Единый дамп успешно собран: {output_bin.name}')

if __name__ == '__main__':
    root = Path.cwd()
    release_dir = root / RELEASE_DIR_NAME
    release_dir.mkdir(exist_ok=True)

    # Копируем свежие бинарники из .pio/build
    for path in root.rglob('*'):
        if any(part in {'.git', '.vs', RELEASE_DIR_NAME} for part in path.parts):
            continue
        if path.is_file() and path.suffix.lower() in RELEASE_EXTENSIONS:
            dest_name = f"{path.parent.name}_{path.name}" if '.pio' in path.parts else path.name
            shutil.copy2(path, release_dir / dest_name)

    merge_esp32c3_firmware(release_dir)
