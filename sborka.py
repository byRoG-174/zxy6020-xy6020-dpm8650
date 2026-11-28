import os
import shutil
import subprocess
from pathlib import Path

# Настройки расширений для сбора в папку релиза
RELEASE_EXTENSIONS = {'.bin', '.hex', '.elf', '.dump'}
RELEASE_DIR_NAME = '_github_release_assets'

GITIGNORE_CONTENT = """# PlatformIO
.pio/
.vscode/.browse.c_cpp.db*
.vscode/c_cpp_properties.json
.vscode/launch.json
.vscode/ipch

# Visual Studio (MSVC)
.vs/
[Dd]ebug/
[Rr]elease/
x64/
x86/
*.user
*.suo
*.sln.docstates
*.obj
*.pdb
*.ilk

# Дампы, логи и бинарники
*.bin
*.elf
*.hex
*.dump
*.log
_github_release_assets/
"""

def create_gitignore(root: Path):
    gitignore_path = root / '.gitignore'
    if not gitignore_path.exists():
        gitignore_path.write_text(GITIGNORE_CONTENT, encoding='utf-8')
        print('[+] Создан файл .gitignore')
    else:
        print('[!] Файл .gitignore уже существует (оставлен без изменений)')

def create_readme_stub(root: Path):
    readme_path = root / 'README.md'
    if not readme_path.exists():
        content = f"# {root.name}\n\n## Описание проекта\nКраткое описание функционала.\n\n## Сборка\nПроект настроен для PlatformIO / MSVC.\n"
        readme_path.write_text(content, encoding='utf-8')
        print('[+] Создан шаблон README.md')

def collect_release_files(root: Path):
    release_dir = root / RELEASE_DIR_NAME
    release_dir.mkdir(exist_ok=True)
    count = 0

    for path in root.rglob('*'):
        # Пропускаем системные папки git, vs и саму папку релиза
        if any(part in {'.git', '.vs', RELEASE_DIR_NAME} for part in path.parts):
            continue
        
        if path.is_file() and path.suffix.lower() in RELEASE_EXTENSIONS:
            # Берем прошивки из папки сборки .pio/build или из корня/подпапок
            dest_name = f"{path.parent.name}_{path.name}" if '.pio' in path.parts else path.name
            shutil.copy2(path, release_dir / dest_name)
            count += 1

    print(f'[+] Собрано {count} бинарных файлов/дампов в папку: {RELEASE_DIR_NAME}/')

def init_local_git(root: Path):
    git_dir = root / '.git'
    if not git_dir.exists():
        subprocess.run(['git', 'init'], cwd=root, check=True)
        print('[+] Локальный Git-репозиторий инициализирован')
    else:
        print('[!] Git-репозиторий уже инициализирован')

    subprocess.run(['git', 'add', '.'], cwd=root, check=True)
    status = subprocess.run(['git', 'status', '--short'], cwd=root, capture_output=True, text=True)
    
    print('\n--- Файлы, готовые к локальному коммиту ---')
    print(status.stdout if status.stdout else 'Нет новых изменений для коммита.')

if __name__ == '__main__':
    project_root = Path.cwd()
    print(f'Подготовка проекта в директории: {project_root}\n')
    
    create_gitignore(project_root)
    create_readme_stub(project_root)
    collect_release_files(project_root)
    init_local_git(project_root)
    
    print('\nГотово! Для фиксации локальной версии выполните: git commit -m "Initial commit"')
