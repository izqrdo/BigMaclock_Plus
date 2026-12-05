# BigMaclock Plus

A full-screen desk clock for classic Macintosh, with live outdoor temperature by ZIP code. This is a fork of [BigMaclock](https://github.com/retrotheory/BigMaclock), created by [Retro-Theory](https://github.com/retrotheory).

![Finder icon mockup showing a compact Macintosh with 9:21 on its screen, enlarged and at actual size](docs/BigMaclock-Icon-Preview.png)

## How this started

I got a Maclock, gutted it, and turned it into a [Macintosh Mini](https://github.com/wr/macintosh-mini) using Wells Riley’s project. I wanted the thing to still do what I bought it for: sit on my desk and tell me the time and temperature. Only now I wanted the clock to run inside actual Mac OS 8.1, emulated on the Raspberry Pi tucked inside the case.

I spotted BigMaclock on an old compact Mac at Jeff Geerling’s booth in his [VCF Midwest video](https://www.youtube.com/watch?v=oW-Hp8-DAB0). It was exactly what I wanted for what I’d started calling my Mini-BigMaclock. Then I noticed the temperature never changed. My tiny Mac could already reach the internet through the Pi, so why was it stuck displaying the same number?

That sent me down a rabbit hole. The result is live weather, no splash screen, and a little Mac for a Finder icon. I forked it in case anyone else wants fully functional Maclock conversion that preserves and enhances the original Maclock clock function.

## What Plus adds

- **Live weather by ZIP.** Enter a five-digit U.S. ZIP code. Preferences shows the city or postal place as you type once it recognizes the ZIP. The lookup is offline and covers 41,665 ZIPs from GeoNames. For example, `00901` shows **San Juan, PR**, and `72641` shows **Jasper, AR**.
- **An offline mode.** Live Weather is off by default on a fresh install. When off, the clock shows a fixed **20.5 °C** and makes no weather requests. That number is decorative, not a measurement.
- **Straight to the clock.** No startup splash screen. The app has a native Finder icon: a compact Mac showing **9:21**, with small and large variants.
- **12-hour time on first launch.** You can still choose 24-hour time in Preferences. If you already have a saved time format, the app keeps it.

## Screenshots

Click any screenshot to open it at full size.

| Light clock | Inverted clock |
| --- | --- |
| [![Light clock face showing 10:03 PM and the fixed 20.5 °C readout](docs/screenshots/clock-light.png)](docs/screenshots/clock-light.png) | [![Inverted clock face with white digits on a black background](docs/screenshots/clock-inverted.png)](docs/screenshots/clock-inverted.png) |
| **Gray clock** | **Finder icon** |
| [![Clock face on a dithered gray background](docs/screenshots/clock-gray.png)](docs/screenshots/clock-gray.png) | [![BigMaclock application in the classic Finder with its compact Mac icon showing 9:21](docs/screenshots/finder-icon.png)](docs/screenshots/finder-icon.png) |
| **Happy Mac mode** | **Happy Mac mode, inverted** |
| [![Black pixel-art Happy Mac face on a white background](docs/screenshots/happy-mac-light.png)](docs/screenshots/happy-mac-light.png) | [![White pixel-art Happy Mac face on a black background](docs/screenshots/happy-mac-inverted.png)](docs/screenshots/happy-mac-inverted.png) |
| **Preferences: Live Weather off** | **Preferences: ZIP preview** |
| [![Preferences with 12-hour time selected and Live Weather off](docs/screenshots/preferences-offline.png)](docs/screenshots/preferences-offline.png) | [![Preferences with Live Weather enabled and ZIP 33154 previewing Miami Beach, FL](docs/screenshots/preferences-live-weather.png)](docs/screenshots/preferences-live-weather.png) |

## Install and use

- **Emulator:** Mount [BigMaclock.dsk](BigMaclock.dsk) in your emulator and copy the app to a writable guest disk.
- **Physical Mac:** Transfer [BigMaclock.bin](BigMaclock.bin) as-is. Decode it on the classic Mac with StuffIt Expander or another MacBinary utility to preserve the resource fork. Don’t transfer a bare application through a filesystem that strips the fork.

Move the pointer to the top edge to reveal the menu bar, or click the clock face to keep it visible. Open **Apple menu → Preferences** to set the alarm or change clock, display, and weather settings. The original full-screen display, seconds option, alarm sounds, and scheduled color inversion are still there. Shortcuts: `H` for Happy Mac mode, `I` to invert colors, `G` for a gray background, and `Q` to quit.

To get live readings, check **Live Weather**, enter a recognized ZIP, and click **OK**. A blank, malformed, or unknown ZIP won’t save while Live Weather is on. Changing the ZIP starts a new lookup for the temperature without relaunching. Turning Live Weather off cancels the request and keeps the saved ZIP for next time.

Live readings are rounded to whole degrees Fahrenheit. The app uses Open Transport to fetch them directly from [Open-Meteo](https://open-meteo.com/), so the guest Mac needs working TCP/IP and DNS, but no local relay, API key, or companion app. The requests use plain HTTP, which is neither encrypted nor authenticated; the app does not follow HTTPS redirects. Open-Meteo supplies modeled outdoor conditions, not a thermometer reading at your address. If there’s no usable live reading, the clock shows `--` rather than the fixed offline number.

If you’re upgrading from an earlier Plus test build that allowed Live Weather with a blank ZIP, enter a valid ZIP to resume live readings.

## Build from source

You’ll need a [Retro68](https://github.com/autc04/Retro68) 68K toolchain with Apple’s Universal Interfaces and 68K Open Transport libraries, CMake 3.13+, Python 3, and `hfsutils` (`hformat`, `hcopy`, `humount`). The Apple SDK is not included here. Pillow is only needed if you regenerate the icon resources.

```sh
cmake -S . -B build -DRETRO68_ROOT=/path/to/retro68/toolchain -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The build produces `build/BigMaclock.bin` and a 1.44 MB `build/BigMaclock.dsk` HFS image. Use an out-of-source build directory so you don’t overwrite the checked-in downloads.

Run the host tests from the repo root after building:

```sh
python3 tests/test_weather_mode.py
cc -std=c11 -Wall -Wextra -Werror -I. weather.c tests/weather_test.c -o build/weather_test
./build/weather_test
cc -std=c11 -Wall -Wextra -Werror -I. zipcodes.c tests/zipcodes_test.c -o build/zipcodes_test
./build/zipcodes_test zipdata
```

## Credits and license

- **Retro-Theory** created [the original BigMaclock](https://github.com/retrotheory/BigMaclock), including the clock face and classic Mac application this fork builds on. See the [original project photo](bigmaclock.jpg) and [MIT license](LICENSE), which retains Retro-Theory’s copyright.
- **Jeff Geerling** put BigMaclock on my radar with his [VCF Midwest video](https://www.youtube.com/watch?v=oW-Hp8-DAB0) and contributed the [seconds display and fixes](https://github.com/retrotheory/BigMaclock/pull/6) to the original project.
- **Wells Riley** created [Macintosh Mini](https://github.com/wr/macintosh-mini), the hardware conversion that inspired this fork. The conversion is a separate project; BigMaclock Plus does not require it.
- **GeoNames** supplies the bundled postal data under CC BY 4.0. See [the ZIP data attribution](zipdata/ATTRIBUTION.txt) for the dataset, licensing, and how to refresh it. The coordinates are approximate and the table is not an authoritative USPS list.
- **Open-Meteo** supplies [live weather data](https://open-meteo.com/).
