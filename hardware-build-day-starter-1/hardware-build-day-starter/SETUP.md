# Set up this laptop for Hardware Build Day

**These steps are for Claude Code.** A student has asked you to get their own
laptop ready for Hardware Build Day (Saturday 12 December). Most of them have
never used a terminal, so do the whole setup yourself:

- Before each command, say in one plain sentence what it does.
- Install only from the official sources named below. Don't install anything
  else (no Homebrew, no IDE) unless they ask.
- Never use sudo or admin rights yourself. If something needs a password, a
  click on a pop-up or an admin prompt, tell them exactly what to click or type,
  then wait for them.
- Some downloads are big. Give installs and the board package up to 10 minutes.
- Don't change anything else on their laptop.
- If a step fails twice, stop. Show them the exact error and tell them to ask an
  organiser (at the build day, flip the help card to red).

Claude Code already works (you're running in it), and the serial library is
bundled in `bridge/vendor`, so nothing needs `pip install`. The Windows commands
below are PowerShell: if your shell is Git Bash, run them through
`powershell -NoProfile -Command`.

## 1. Put this folder in their home folder

It should be `~/hardware-build-day-starter` (Windows:
`C:\Users\<them>\hardware-build-day-starter`), not inside Downloads, OneDrive
or a second folder of the same name. Move it if needed, then work from inside it.

## 2. Python 3.9 or newer

Check first: `py --version` on Windows, `python3 --version` on Mac and Linux.
Skip this step if it's 3.9 or newer.

- **Windows.** Install the Python install manager (python.org's recommended
  route, no admin needed), then a Python runtime:
  ```powershell
  winget install 9NQ7512CXL7T -e --accept-package-agreements --accept-source-agreements --disable-interactivity
  py install default
  py --version
  ```
  On Windows always use `py`, never `python`: `python` can open the Microsoft
  Store instead. If winget is missing or the Store is blocked, try
  `winget install -e --id Python.Python.3.13 --scope user --accept-package-agreements --accept-source-agreements`;
  failing that, ask them to install Python from python.org with "Add python.exe
  to PATH" ticked.
- **Mac.** If `python3` makes a "command line developer tools" window pop up,
  tell them to click Install, then Agree. It takes 5 to 15 minutes, so don't
  wait: carry on with steps 3 and 4 while it installs, and check `python3` again
  before step 6. Run `xcode-select --install` if no window appears. The python3
  this gives (3.9) is fine.
- **Linux.** python3 is normally there already. If not, ask them to run
  `sudo apt install python3` in a separate terminal.

## 3. Arduino CLI

Check first: `arduino-cli version`, or the full path below. Skip if it works.

- **Windows (PowerShell).** The official download, into their own folder:
  ```powershell
  $ProgressPreference = 'SilentlyContinue'
  $dir = Join-Path $env:LOCALAPPDATA 'Programs\arduino-cli'
  New-Item -ItemType Directory -Force -Path $dir | Out-Null
  Invoke-WebRequest -UseBasicParsing -Uri 'https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip' -OutFile "$env:TEMP\arduino-cli.zip"
  Expand-Archive -Path "$env:TEMP\arduino-cli.zip" -DestinationPath $dir -Force
  & "$dir\arduino-cli.exe" version
  ```
  Then add it to their PATH so new terminals find it:
  ```powershell
  $dir = Join-Path $env:LOCALAPPDATA 'Programs\arduino-cli'
  $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
  if (-not $userPath) { $userPath = '' }
  if (($userPath -split ';') -notcontains $dir) {
    [Environment]::SetEnvironmentVariable('Path', ($userPath.TrimEnd(';') + ';' + $dir).TrimStart(';'), 'User')
  }
  ```
  Your own shell keeps the PATH it started with, so for the rest of the setup
  call it as `& "$dir\arduino-cli.exe"`.
- **Mac and Linux.** The official download, into `~/.local/bin`:
  ```bash
  mkdir -p ~/.local/bin
  case "$(uname -s)-$(uname -m)" in
    Darwin-arm64) f=macOS_ARM64 ;;
    Darwin-*) f=macOS_64bit ;;
    Linux-aarch64|Linux-arm64) f=Linux_ARM64 ;;
    *) f=Linux_64bit ;;
  esac
  curl -fsSL "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_$f.tar.gz" | tar -xzf - -C ~/.local/bin arduino-cli
  ~/.local/bin/arduino-cli version
  ```
  If `~/.local/bin` isn't on their PATH, add
  `export PATH="$HOME/.local/bin:$PATH"` to `~/.zshrc` (Mac) or `~/.bashrc`
  (Linux), once. For the rest of the setup call it as `~/.local/bin/arduino-cli`.

## 4. The UNO R4 board package and libraries

About 150 MB to download, and 600 MB once installed. Use the full path from
step 3 if `arduino-cli` isn't found by name:
```
arduino-cli core update-index
arduino-cli core install arduino:renesas_uno
arduino-cli lib install ArduinoGraphics Servo "DHT sensor library" "Adafruit Unified Sensor"
```

## 5. Linux only: permission to use the USB port

If `groups` doesn't list `dialout`, ask them to run
`sudo usermod -aG dialout $USER` in a separate terminal, then log out and back
in once you've finished.

## 6. Prove it works

```
py check_setup.py --full          (Windows)
python3 check_setup.py --full     (Mac and Linux)
```

This builds the gadget's code for the UNO R4 and asks Claude one question the
way the gadget will. Fix anything marked FIX and run it again until
it ends with "All good!". A NOTE that no board is plugged in is expected: the
boards are handed out on the day. On Linux, the USB-port FIX stays until they've
logged out and back in: once everything else is OK, that's fine.

## 7. Tell them they're done

In three or four short lines:
- it all works, and what their gadget said in the test
- to start building, open a new terminal (Windows: PowerShell; Mac: Terminal),
  type `cd hardware-build-day-starter`, then `claude`
- if the build day hasn't started yet: bring a charger, and go easy on Claude
  until then, because building and the gadget share one usage limit with the
  Claude app
