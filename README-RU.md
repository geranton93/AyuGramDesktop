# AyuGram

![AyuGram Лого](.github/AyuGram.png) ![AyuChan](.github/AyuChan.png)

[ [English](README.md)  | Русский ]

## Функции и Фишки

- Полный режим призрака (настраиваемый)
- История удалений и изменений сообщений
- Кастомизация шрифта
- Режим Стримера
- Локальный телеграм премиум
- Переводчик
- Превью медиа и быстрая реакция при сильном нажатии на тачпад (macOS)
- Улучшенный вид

И многое другое. Посмотрите нашу [Документацию](https://docs.ayugram.one/desktop/) для более подробной информации.

<h3>
  <details>
    <summary>Превью</summary>
    <table>
      <tr>
        <td><img src='.github/demos/demo1.png' width='268' alt='Preferences'></td>
        <td><img src='.github/demos/demo2.png' width='268' alt='AyuGram Options'></td>
        <td><img src='.github/demos/demo3.png' width='268' alt='Message Filters'></td>
      </tr>
      <tr>
        <td><img src='.github/demos/demo4.png' width='268' alt='Appearance'></td>
        <td><img src='.github/demos/demo5.png' width='268' alt='Chats'></td>
      </tr>
    </table>
  </details>
</h3>

## Установка

Канонические сборки этого форка публикуются в [последнем стабильном релизе форка](https://github.com/geranton93/AyuGramDesktop/releases/latest).
Полный [список релизов](https://github.com/geranton93/AyuGramDesktop/releases) используйте, если намеренно устанавливаете beta или pre-release.
Обновлятор форка доверяет только релизам из `geranton93/AyuGramDesktop`.

| Платформа | Готовая сборка |
| --- | --- |
| macOS 12 и новее, Apple Silicon | Есть |
| macOS, Intel | Пока нет, [соберите сами](docs/building-mac.md) |
| Windows x64, x86, ARM64 | Пока нет, [соберите сами](docs/building-win.md) |
| Linux x64 | Пока нет, [соберите сами](docs/building-linux.md) или возьмите пакет сообщества ниже |

### Windows

Готовой сборки этого форка для Windows пока нет. Пакеты Winget и Scoop поддерживаются сообществом: они устанавливают
другую сборку AyuGram, без изменений и обновлятора этого форка.

#### Сборка вручную

Следуйте [руководству по сборке форка](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-win.md), если
вы хотите собрать AyuGram сами.

### macOS

#### Релиз форка

Скачайте `.dmg` из [последнего стабильного релиза форка](https://github.com/geranton93/AyuGramDesktop/releases/latest),
откройте его и перетащите AyuGram в `Applications`. Опубликованная сборка предназначена для Apple Silicon и macOS 12 или новее.

С помощью [GitHub CLI](https://cli.github.com/) её можно скачать командами:

```bash
gh release download --repo geranton93/AyuGramDesktop --pattern '*.dmg' --dir "$HOME/Downloads"
open "$HOME/Downloads"/*.dmg
```

Сборка не подписана сертификатом Apple Developer ID и не нотаризована, поэтому macOS блокирует её при первом запуске.
Чтобы разрешить запуск, один раз попробуйте открыть AyuGram, затем нажмите «Всё равно открыть» в Системных настройках,
раздел «Конфиденциальность и безопасность». Контрольные суммы опубликованы в релизе рядом со сборкой.

Homebrew cask поддерживается сообществом, а не этим форком.

#### Сборка вручную

Для сборки из исходников используйте [руководство по сборке macOS](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-mac.md).

### Linux x64

Готовой сборки этого форка для Linux пока нет. Используйте [руководство по сборке Linux](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-linux.md)
или один из пакетов сообщества ниже.

### Arch Linux

Следующие Linux-пакеты поддерживаются сообществом. Это удобные варианты установки, но они не контролируются этим форком
и могут не использовать fork-specific updater. Чтобы получить именно этот форк, соберите приложение из исходников.

#### Из исходников (рекомендованный способ)

Установите `ayugram-desktop` из [AUR](https://aur.archlinux.org/packages/ayugram-desktop).

#### Готовые бинарники

Установите `ayugram-desktop-bin` из [AUR](https://aur.archlinux.org/packages/ayugram-desktop-bin).

Примечание: данный пакет собирается не нами.

### NixOS

#### Флейк (рекомендуется)

Установите `ayugram-desktop` из [ndfined-crp/ayugram-desktop](https://github.com/ndfined-crp/ayugram-desktop)

#### Nixpkgs

Установите `ayugram-desktop` из [nixpkgs](https://search.nixos.org/packages?channel=unstable&show=ayugram-desktop)

### ALT Linux

[Sisyphus](https://packages.altlinux.org/en/sisyphus/srpms/ayugram-desktop/)

### Gentoo Linux

Инструкцию по установке можно найти в [этом репозитории](https://codeberg.org/OverLessArtem/ayugram-ebuild-gentoo).

### Void Linux
Инструкцию по установке можно найти в [этом репозитории](https://codeberg.org/OverLessArtem/ayugram-template-void)

### EPM

`epm play ayugram`

### Fedora

Из репозитория [RPM Fusion](https://admin.rpmfusion.org/pkgdb/package/free/ayugram-desktop/).

```bash
dnf install ayugram-desktop
```

### Любой другой Линукс дистрибутив

Flatpak: https://github.com/0FL01/AyuGramDesktop-flatpak

Или следуйте [руководству по сборке форка](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-linux.md).

## Локальные проверки перед коммитом

Один раз включите версионируемый pre-commit hook в этом checkout:

```bash
git config --local core.hooksPath .githooks
```

Он проверяет именно staged-снимок: ищет файлы и шаблоны учётных данных через
Gitleaks, проверяет workflow и shell-скрипты, разбирает изменённые Python/JSON/XML,
проверяет материалы доверия обновлятора, запускает OSV-Scanner для изменённых
манифестов зависимостей и выполняет целевые тесты обновлятора. Полный [план локальных
quality-gates](Telegram/build/quality/README.md) описывает установку инструментов,
дополнительные анализаторы и полный режим проверки.

## Пожертвования

Вам нравится использовать **AyuGram**? Оставьте нам чаевые!

[Здесь доступные варианты.](https://docs.ayugram.one/donate/)

## Использованные материалы

### Телеграм клиенты

- [Telegram Desktop](https://github.com/telegramdesktop/tdesktop)
- [Kotatogram](https://github.com/kotatogram/kotatogram-desktop)
- [64Gram](https://github.com/TDesktop-x64/tdesktop)
- [Forkgram](https://github.com/forkgram/tdesktop)

### Использованные библиотеки

- [JSON for Modern C++](https://github.com/nlohmann/json)
- [SQLite](https://github.com/sqlite/sqlite)
- [sqlite_orm](https://github.com/fnc12/sqlite_orm)

### Иконки

- [Solar Icon Set](https://www.figma.com/community/file/1166831539721848736)

### Боты

- [TelegramDB](https://t.me/tgdatabase) для получения юзернейма по ID (до закрытия бесплатной версии 2 апреля 2026)
