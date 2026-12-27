# Bar pet

![Pets walking on the bar](media/demo.gif)

Pixel-art pets that live on the [WinRust](https://github.com/HuhDept/WinRust) bar. They walk, run, sit, nap, groom, eat, play tag and chase a ball. Without WinRust they live on the Windows taskbar.

Seven animals (cat, dog, fox, rabbit, duck, penguin, capybara), 26 coats, up to 12 pets, each with a name.

## Install

Download `bar-pet.zip` from the [latest release](https://github.com/merenyprkc/bar-pet/releases/latest), run `bar-pet.exe` and choose **Yes**. It copies itself to `%LOCALAPPDATA%\WinRust\bar-pet\` and adds `bar-pet.txt` to `%APPDATA%\WinRust\mods\`. The exe is not signed, so SmartScreen may warn about it; the source is in `src`.

Search card (Alt+Space): **Bar pet: settings**, **Bar pet: throw a ball**, **Bar pet: close**.

## Remove

Run **Bar pet: close**, then delete `%APPDATA%\WinRust\mods\bar-pet.txt`, `%LOCALAPPDATA%\WinRust\bar-pet` and `%APPDATA%\BarPet`.

## Build

MinGW-w64: `cd src && ./build.sh` (in MSYS2: `P= ./build.sh`).
