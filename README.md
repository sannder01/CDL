# CDL

**Windows that disappear from screen recordings and streams on Hyprland.**

You see the window as usual. Anyone watching your screen share, stream, or recording sees no black box at all: they see what is *behind* the window (your wallpaper and other windows), as if it were not there.

Hyprland already has the `no_screen_share` window rule, but it paints hidden windows as **black rectangles**. CDL is a small Hyprland plugin that makes them **fully transparent** in whole-monitor captures.

It also comes with a ready-made setup:

- **Ghost terminal**: a small floating dropdown terminal on `` SUPER + ` `` (the key left of `1`), hidden from capture
- **Private stash**: `SUPER + H` shows a hidden workspace; any window you put there (`SUPER + ALT + H`) is hidden from capture
- **gpu-screen-recorder fix**: an optional wrapper so recordings made with gpu-screen-recorder respect the rule too

> 🇷🇺 Описание на русском: [ниже](#по-русски).

## Requirements

- **Hyprland 0.57.x** with the **Lua config**. The plugin hooks Hyprland internals, so other versions may fail to build or need code changes.
- Hyprland headers (Arch, CachyOS, etc.: included in the `hyprland` package; Fedora: `hyprland-devel`)
- `g++`, `make`, `pkg-config`
- Any distro is fine as long as the above is true. GNOME/KDE are **not** supported: CDL only works on Hyprland.

## Install

```sh
git clone https://github.com/sannder01/CDL.git
cd CDL
./install.sh               # builds the plugin into ~/.local/share/cdl and loads it
./install.sh --recorder    # same + the gpu-screen-recorder wrapper (asks for sudo)
```

Then copy the parts you want from [`config/hyprland.lua`](config/hyprland.lua) into your Hyprland config:

1. loading the plugin on startup (required for transparency)
2. the ghost terminal (uses `foot`; there is a line for `kitty` in the file)
3. the private stash

Reload Hyprland (or log out and back in).

### Do I need `--recorder`?

Only if you record with **gpu-screen-recorder** (for example the Caelestia shell's recorder). By default it grabs the image straight from the GPU (KMS) and bypasses Hyprland, so nothing can hide windows. The wrapper makes monitor recordings go through the desktop portal instead. The first time, a "Select what to share" dialog appears: pick your monitor and keep "Remember this choice" checked.

OBS, Discord, browsers and other apps that show that dialog already go through the portal, so they don't need it.

## Usage

| Keys | Action |
|---|---|
| `` SUPER + ` `` | show / hide the ghost terminal (the first press starts it) |
| `SUPER + H` | show / hide the private stash |
| `SUPER + ALT + H` | move the active window to the private stash |

Any other window can be hidden too: give it `no_screen_share = true` in a window rule.

## How it works

When an app captures your screen, Hyprland normally copies the finished screen image and paints every `no_screen_share` window black: what was behind the window is not in that image anymore, so it cannot be shown.

CDL hooks two functions in Hyprland's screen-share code. While a hidden window is visible on the monitor being captured, it renders the capture frame **again from scratch, skipping hidden windows**. Hyprland already does this for workspace capture. When no hidden window is on screen, nothing changes and nothing extra is rendered.

## Limitations

- Only **whole-monitor** captures become transparent. If an app captures a **part** of the screen (a region), hidden windows stay black. They are still hidden.
- While a hidden window is on screen **and** something is capturing, the GPU renders each captured frame twice. On an Intel UHD 600 laptop Hyprland stayed at 2–7% CPU during recording.
- Apps that grab the screen straight from the GPU (KMS) bypass Hyprland completely. No Hyprland rule or plugin can hide windows from them.
- A phone camera pointed at your screen sees everything 🙂

## Tested

Hyprland 0.57.2 on Arch Linux, Intel UHD 600:

- `grim` screenshots
- `wf-recorder` (CPU and GPU/dmabuf buffers)
- `gpu-screen-recorder` through the portal

OBS, Discord and browsers use the same portal path, but they were not tested directly.

## Updating Hyprland

After a Hyprland update the old plugin refuses to load (version check), it does not crash anything. `load.sh` then rebuilds it automatically and sends a notification. If the build fails, see `~/.local/share/cdl/build.log`.

## Uninstall

```sh
hyprctl plugin unload ~/.local/share/cdl/cdl.so
rm -r ~/.local/share/cdl
sudo rm /usr/local/bin/gpu-screen-recorder   # only if you used --recorder
```

and remove the CDL lines from your Hyprland config.

---

## По-русски

**CDL** делает так, что окна на Hyprland **не видно на записи экрана и при трансляции**. Ты видишь окно как обычно, а зритель видит то, что под ним (обои и другие окна), будто окна нет. Чёрного прямоугольника, который рисует стандартное правило `no_screen_share`, тоже нет.

В комплекте:

- **ghost-терминал**: маленький выпадающий терминал на `` SUPER + ` `` (клавиша Ё), невидимый на записи;
- **приватная шторка**: `SUPER + H` показывает скрытое рабочее пространство, а окна в нём (отправлять туда через `SUPER + ALT + H`) на записи не видно;
- **обёртка для gpu-screen-recorder**: нужна, только если пишешь им (например, запись в Caelestia).

**Нужно:** Hyprland 0.57.x с конфигом на Lua, заголовки Hyprland, `g++`, `make`. Дистрибутив не важен. GNOME и KDE не поддерживаются.

**Установка:** `./install.sh` (или `./install.sh --recorder`, чтобы поставить ещё и обёртку). Потом нужные куски из `config/hyprland.lua` добавляешь в свой конфиг Hyprland.

**Ограничения:** прозрачными окна становятся, только когда записывают весь экран целиком. Если записывают часть экрана, окно остаётся чёрным прямоугольником, но всё равно скрытым. После обновления Hyprland плагин пересоберётся сам.

## License

MIT
