# Axiom OS (miniEXT)

Легка навчальна ОС з мінімальним ядром, драйверами клавіатури/миші/термінала та простою журналювальною файловою системою miniEXT з персистентним зберіганням у дисковому образі (QEMU).

## Можливості

- Завантаження через Multiboot, 32-бітне ядро
- Термінал VGA (80×25), кольори, скрол, курсор
- Клавіатура: розкладка US, Caps/Num Lock, історія команд у shell
- Пам’ять: простий heap-аллокатор, статистика
- miniEXT: 4KiB блоки, суперблок, bitmap, таблиця inode, директ-блоки, базові каталоги та файли, простий синхронний запис/читання
- Утиліти: `mkfs_miniext`, `fsck_miniext`, `wavplay`, `random`

## Швидкий старт

### Залежності (Ubuntu/Debian)
```bash
sudo apt-get install build-essential nasm grub-pc-bin xorriso gcc-multilib qemu-system-x86
```

### Збірка ядра та інструментів
```bash
make            # збірка ядра та ISO
make tools-all  # збірка утиліт (mkfs, fsck, wavplay, random)
```

### Створити та відформатувати диск
```bash
dd if=/dev/zero of=disk.img bs=1M count=64
./tools/mkfs_miniext disk.img 64
./tools/fsck_miniext disk.img
```

### Запуск у QEMU
```bash
make run              # запуск ядра напряму
make run-iso          # запуск з ISO
# або
./tools/run_qemu.sh disk.img 64
```

## Команди shell
- `help`, `clear`, `echo <text>`, `meminfo`, `reboot`, `shutdown`
- Файлова система: `ls [path]`, `cd [path]`, `pwd`, `mkdir <dir>`, `rmdir <dir>`, `touch <file>`, `rm <file>`, `cat <file>`

## Про miniEXT (коротко)
- Блок 4KiB, суперблок містить `magic`, розміри, лічильники
- Inode: тип/права, розмір, 12 прямих блоків (для простоти), по одному файлу до ~48KiB
- Bitmap: алокація блоків
- Запис синхронний: виділення блоку → копіювання даних у блок → оновлення inode
- Перевірка: `fsck_miniext` валідує заголовки/bitmap/inode і виводить звіт

Примітка: базова реалізація без складних індексацій і журналу очищення; підходить для демо-персистентності у QEMU.

## Структура проєкту
```
boot/           # стартові асемблерні частини
drivers/        # клавіатура, миша, термінал, звук
fs/             # VFS і miniEXT
include/        # заголовки
tools/          # mkfs_miniext, fsck_miniext, wavplay, random, run_qemu.sh
tests/          # qemu_persist_test.sh
```

## Ліцензія
MIT License. Див. LICENSE.