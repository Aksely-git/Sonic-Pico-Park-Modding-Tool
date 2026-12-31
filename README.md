<p align="center"><img src="assets/logo.png" width="96" alt="logo"></p>

# Sonic Pico Park Modding Tool

**v2.1 · Windows x64 · C++ / Win32** · Author: **Aksely_**

## Русский

Программа для создания модов Sonic Pico Park. Собирает баннер, сведения о моде и ваши файлы в ZIP-архив для [Sonic Pico Park Mod Manager](https://github.com/SmileyWorld/Sonic-Pico-Park-Mod-Manager).

### Использование
1. Скачайте `SPP-Modding-Tool-Setup.exe` из раздела Releases и установите.
2. Выберите баннер, заполните поля, добавьте PNG-файлы или папку.
3. Нажмите «Создать мод» и импортируйте полученный ZIP в менеджер.

Имя и размер каждого PNG должны совпадать с оригинальной текстурой игры.

*Программа создана с использованием ИИ (Claude от Anthropic).*

## English

A tool for making Sonic Pico Park mods. It packs a banner, mod details and your files into a ZIP archive for Sonic Pico Park Mod Manager.

1. Download `SPP-Modding-Tool-Setup.exe` from Releases and install it.
2. Choose a banner, fill in the fields, add PNG files or a folder.
3. Click **Create mod** and import the ZIP into the manager.

Each PNG must match the name and size of the original game texture.

*This program was made with the help of AI (Claude by Anthropic).*

## 2.0

- Проверка имён и размеров текстур (укажите папку игры в настройках). / Texture name and size check (set the game folder in Settings).
- Перетаскивание файлов и папок. / Drag and drop.
- Удаление выбранных файлов. / Remove selected files.

## 2.1

- Сохранение мода в ZIP или SPP. / Save mods as ZIP or SPP.
- Открытие .sppproj двойным щелчком, свой значок. / Open .sppproj by double-click, new file icon.
- Настройка цветов и шрифта. / Custom colors and font.

## Mod format / Формат мода

```
MyMod.zip
├── mod.json
├── banner.png
└── assets.spp      (ZIP inside / внутри обычный ZIP)
```

## Build / Сборка

Linux, MinGW-w64 + NSIS:

```sh
sh build.sh
```

---
Unofficial fan project, not affiliated with SEGA or TECOPARK. / Неофициальный фанатский проект.
