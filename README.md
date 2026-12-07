# Rad Pro ESPHome

ESPHome firmware that turns an **ESP32-S3-DevKitC-1-N16R8** into a Wi-Fi bridge for Geiger counters running [Rad Pro](https://github.com/Gissio/radpro). The board acts as USB host, polls the counter using the [Rad Pro USB protocol](https://github.com/Gissio/radpro/blob/main/docs/comm.md) and exposes the readings to Home Assistant.

> **Status:** the firmware compiles but has not yet been tested on an ESP32. A FNIRSI GC-01 (CH32F103C8, Rad Pro 3.2, `0483:5740`) answered the component's read requests, and accepted new time and time zone values, when tested from a PC.

## Supported USB interfaces

The counter is detected by its USB serial chip. Connect one counter at a time.

| USB chip                       | USB ID                            | Typically                          |
| ------------------------------ | --------------------------------- | ---------------------------------- |
| CH340 / CH341                  | `1A86:7523`, `1A86:7522`, `1A86:5523` | Bosean FS-600/FS-1000/FS-5000, GQ GMC-800 |
| CH9102 / CH343                 | `1A86:55D4`, `1A86:55D3`          | FNIRSI GC-01                       |
| STM32 virtual COM port         | `0483:5740`                       | Counters using native USB, e.g. newer FNIRSI GC-01 |
| FTDI FT232R / FT230X           | `0403:6001`, `0403:6015`          | FS2011 with added USB adapter      |

The model column is a guide, based on the Rad Pro documentation and source and on [radpro-wifi-bridge](https://github.com/SunboX/radpro-wifi-bridge). If your counter is not detected, look for `Device descriptor: vid ... pid ...` in the logs, and add a matching `usb_uart` entry in `radpro.yaml`.

## Entities

- Count rate (CPM) and dose rate (µSv/h, using the counter's tube sensitivity)
- Pulse count, tube lifetime, tube sensitivity, battery voltage
- Counter model, firmware, ID and tube type
- Counter connected and counter powered
- Clock drift, an **Auto clock sync** switch and a **Sync clock** button

## Clock sync

The time and time zone come from Home Assistant.

- With **Auto clock sync** on (the default), the counter's clock is checked when it connects and once a day, and set if it is more than 5 seconds out. The time zone is checked on every poll, so daylight saving changes follow.
- **Sync clock** sets both immediately, even with automatic sync off.
- Rad Pro records a clock change in its data log, and changing the clock interrupts a data log download.

## Hardware setup

On the DevKitC-1, close these solder jumpers first (pictures in [this guide](https://github.com/SunboX/radpro-wifi-bridge/blob/main/docs/assembly.md); check them against your board revision):

- **USB-OTG** (underside): supplies 5 V to the counter
- **IN/OUT** (top): listed in that guide as needed for USB host mode

Then:

- **UART** USB port: power, flashing and logs
- **USB** port: the Geiger counter

**FS2011:** it needs a [USB adapter modification](https://github.com/Gissio/radpro/blob/main/docs/devices/FS2011/install.md), and its guide says not to use batteries while powered over USB.

## Install

You need ESPHome 2026.11.0 or newer and two files: [`radpro.yaml`](radpro.yaml) and your secrets. ESPHome downloads the component from this repository when it builds.

1. Put `radpro.yaml` in your ESPHome config directory (usually `/config/esphome/` with the Home Assistant add-on). On the command line, any folder will do.
2. Add the keys from [`secrets.yaml.example`](secrets.yaml.example) to a `secrets.yaml` in the same folder. If you already have that file, add only the missing keys.
3. Flash the board. The first time, use its **UART** USB port; later updates can use Wi-Fi.
   - **Dashboard:** choose **Install** on the Rad Pro device.
   - **Command line:**

     ```sh
     pip install esphome
     esphome run radpro.yaml
     ```
4. Add the discovered device in Home Assistant, using your API encryption key.

### Optional uploads

The bridge can also send readings to [Radmon](https://radmon.org), [OpenRadiation](https://www.openradiation.org) and a self-hosted [radpro-web](https://github.com/Heppie/radpro-web) page. All are off by default and have not yet been tested against the live services.

To turn one on, in your `radpro.yaml`:

1. Uncomment `packages:` and the line for the service.
2. Uncomment that service's settings under `substitutions`.
3. Add the matching secrets to `secrets.yaml` (see [`secrets.yaml.example`](secrets.yaml.example)).

Uploads pause while the counter is unplugged or powered off. Check each service's terms, and remember that what you upload becomes public, including any location you give it.

**Radmon** ([settings](packages/radmon.yaml)) sends the count rate every 60 seconds. Create a station on radmon.org and use its data sending password, not your login password. The password is part of the upload address, so the package turns off ESPHome's `http_request` log messages.

**OpenRadiation** ([settings](packages/openradiation.yaml)) sends the average dose rate every 5 minutes with your location.

- Request an API key from dev@openradiation.net, and read the [terms of use](https://www.openradiation.org/conditions-dutilisation). The account name and password are optional.
- `openradiation_context` starts as `test`, which OpenRadiation does not store. Once the log shows measurements being accepted, change it to `routine` to publish them.
- If you leave out the account, remove both `openradiation_user` and `openradiation_password`.

**radpro-web** ([settings](packages/radpro_web.yaml)) sends the count and dose rate every 60 seconds, with the counter's model, firmware, tube type, tube sensitivity and tube operating time, to your own [radpro-web](https://github.com/Heppie/radpro-web) server, which shows them on a public page with a graph. Set `radpro_web_url` to the server's upload port on your network, such as `http://192.168.1.10:8081`, and `radpro_web_token` to its `WRITE_TOKEN`. The upload uses plain HTTP, so keep that port on your local network.

### Developing the component

To build your local changes, clone this repository and set the source in `radpro.yaml` to your local folder:

```yaml
external_components:
  - source: components
    components: [radpro]
```

The upload packages can be loaded locally in the same way:

```yaml
packages:
  radmon: !include packages/radmon.yaml
  openradiation: !include packages/openradiation.yaml
  radpro_web: !include packages/radpro_web.yaml
```

## Credits

- [Rad Pro](https://github.com/Gissio/radpro) by Gissio ([MIT](https://github.com/Gissio/radpro/blob/main/LICENSE)): the counter firmware and the [USB protocol](https://github.com/Gissio/radpro/blob/main/docs/comm.md) this component implements.
- [radpro-wifi-bridge](https://github.com/SunboX/radpro-wifi-bridge) by André Fiedler / SunboX (code [GPL-3.0-or-later, documentation CC BY-SA 4.0](https://github.com/SunboX/radpro-wifi-bridge/blob/main/LICENSE)): reference for hardware setup and counter USB details.

This is a separate project, not affiliated with or endorsed by either.

## License

[MIT](LICENSE) for the files in this repository. Compiled firmware also includes [ESPHome](https://github.com/esphome/esphome/blob/dev/LICENSE), whose C++ runtime is GPLv3, so follow GPLv3 if you distribute firmware binaries.
