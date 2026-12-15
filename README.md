<div align="center">
<picture>
  <source media="(prefers-color-scheme: light)" srcset="images/logo_1.jpeg">
  <source media="(prefers-color-scheme: dark)" srcset="images/logo_2.jpeg">
  <img src="images/logo_2.jpeg" width="300">
</picture>
</div>

# SpoolmanScale

### *One Scale to rule them all.*

[![Discord](https://img.shields.io/badge/Discord-Join%20the%20community-5865F2?style=for-the-badge&logo=discord&logoColor=white)](https://discord.gg/K3KmKnrWhP)
[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/formfollowsfunction)

🌐 **Everything in one place:** the brand-new SpoolmanScale website, [www.spoolmanscale.com](https://spoolmanscale.com/)

**SpoolmanScale** is an ESP32 filament scale with an NFC reader, a touchscreen and open-source firmware. Place a spool on it: the scale reads its tag, pulls the spool from your filament manager and lets you update the weight, log a drying date, set a location or archive it. No phone needed. It also writes NFC tags, creates spools right at the scale and prints labels. It works with [Spoolman](https://github.com/Donkie/Spoolman), [FilaMan](https://github.com/Fire-Devils/filaman-system) and [BamBuddy](https://github.com/maziggy/BamBuddy) on your own network, and with [Spooly](#spooly) online, without a server of your own. You can switch between them at any time.

More than 400 scales built, inventories of more than 300 spools, and only 5-star ratings on MakerWorld.

Yes, another filament scale – but hear me out, this one might actually earn a spot next to your printer. 😄

What the scale can do at a glance is on the [website](https://spoolmanscale.com/), how to build and use it in the [documentation](https://niko11111.github.io/SpoolmanScale-Docs/).

> [!IMPORTANT]
> **SpoolmanScale is a front end, not a database.** Your spools do not live on the scale. The scale is a hardware add-on for filament managers that already exist, are well thought out and have large communities of their own, and it needs one of them: it reads your spools from there, weighs them and writes the result back.
>
> **No filament manager yet?** Then SpoolmanScale is the perfect way to get started. The easiest is [Spooly](#spooly), an online service: no server, no hardware at home, set up in minutes. If you would rather host it yourself, run Spoolman, FilaMan or BamBuddy on your network, for example on a Raspberry Pi with [SpoolmanScale Pro](https://niko11111.github.io/SpoolmanScale-Docs/pro/).

---

## New in 0.9.0

- 🌍 **Spooly, the first online backend** – no server of your own needed, see [Spooly](#spooly) below
- 🔌 **More hardware** – the PN7160 NFC reader with OpenPrintTag, the HX711 as an alternative to the NAU7802, a speaker, a room climate sensor and a battery gauge, all optional
- 🏷️ **More tag formats** – TigerTag, Creality CFS, Snapmaker and OpenPrintTag (with the PN7160 reader) are read and turned into spools, and TigerTag and Creality CFS are written as well
- 🎨 **A new look** – many screens reworked, and a completely new, guided first setup
- 🌐 **Almost every setting in the browser** – with the same names and tiles as on the scale
- 🖨️ **AMS** – up to twelve units and the H3C's AMS 3H, and the bay in print stands out

Everything else is in the [release notes](https://github.com/Niko11111/SpoolmanScale/releases/tag/v0.9.0).

---

## Download

Firmware is available via the [Web Flasher](https://niko11111.github.io/SpoolmanScale) or as a direct download from [Releases](https://github.com/Niko11111/SpoolmanScale/releases). Already have a scale? Update it right on the device: **Settings → System → Firmware Update → Update via GitHub**.

[![Latest Release](https://img.shields.io/github/v/release/Niko11111/SpoolmanScale?style=for-the-badge&color=28d49a)](https://github.com/Niko11111/SpoolmanScale/releases/latest)

<a href="https://niko11111.github.io/SpoolmanScale-Docs/">
  <img src="https://img.shields.io/badge/📖%20Documentation-Full%20Build%20Guide%2C%20Wiring%20%26%20Setup-28d49a?style=for-the-badge&logoColor=white" alt="Documentation"/>
</a>

Questions or trouble? Have a look at [Troubleshooting](https://niko11111.github.io/SpoolmanScale-Docs/help/troubleshooting/) and the [FAQ](https://niko11111.github.io/SpoolmanScale-Docs/help/faq/), or join the [Discord](https://discord.gg/K3KmKnrWhP), happy to help. Bugs and feature requests are best as a [GitHub issue](https://github.com/Niko11111/SpoolmanScale/issues). Discord not for you? Email [support@spoolmanscale.com](mailto:support@spoolmanscale.com).

---
<div align="center">
<img src="images/SpoolmanScale_3.jpeg" width="300"> <img src="images/SpoolmanScale_4.jpeg" width="300">

<img src="images/SpoolmanScale_5.jpeg" width="200"> <img src="images/SpoolmanScale_6.jpeg" width="200"> <img src="images/SpoolmanScale_7.jpeg" width="200">

<img src="images/screen_main_spool.png" width="260"> <img src="images/screen_ams.png" width="260"> <img src="images/screen_create_from_tag.png" width="260">

<img src="images/screen_three_spools.png" width="260"> <img src="images/screen_vendor.png" width="260"> <img src="images/screen_climate.jpg" width="260">

<img src="images/screen_backend_spooly.jpg" width="260">

</div>

---

## Features

- ⚖️ **Weighing** – a NAU7802 or HX711 load cell amplifier, TARE and optional auto-tare. The scale shows what is on the pad against what your inventory says is left and writes the new weight back. The empty spool comes per spool, filament or vendor, from 153 spools built in or your own presets, down to the gram. No tag and no entry? Hold TARE, pick the empty spool, and the display shows only the filament. [Weighing & calibration](https://niko11111.github.io/SpoolmanScale-Docs/use/weighing/)
- 🏷️ **Reads the tags of many makers** – Bambu Lab, Creality CFS, Snapmaker, Anycubic ACE, TigerTag, OpenSpool and FilaMan, and with the PN7160 reader also OpenPrintTag. Which tag works with which reader: [Spools, tags & printers](https://niko11111.github.io/SpoolmanScale-Docs/use/compatibility/)
- 🔗 **Links and writes tags** – any NTAG sticker or MIFARE card can be linked to a spool, and the scale writes OpenSpool, FilaMan, Anycubic ACE, TigerTag and Creality CFS, with every backend. A spool can carry a tag on each side, so a single reader is enough. When you link, the spool whose remaining weight matches the pad comes first, and the scale asks before tag and spool disagree. [NFC tags](https://niko11111.github.io/SpoolmanScale-Docs/use/tags/)
- 🧵 **Creates spools at the scale** – from a maker's tag with material, colour and temperatures filled in, from a blank tag, without any tag by its ID, or as a copy of the spool that is running low
- 🔀 **Four backends** – Spoolman, FilaMan and BamBuddy on your network, Spooly online, with https and servers behind a key or a password. A second server for each backend, for example a test server, is one click away in the browser. [Backends](https://niko11111.github.io/SpoolmanScale-Docs/use/backends/)
- 🖨️ **AMS view** – with FilaMan and BamBuddy: up to twelve units with their bays, material, colour, remaining filament, humidity and temperature, and the bay in print highlighted. Tap a bay for the spool behind it. [AMS view](https://niko11111.github.io/SpoolmanScale-Docs/use/ams/)
- 🌡️ **Drying, location and room climate** – a colour-coded drying date with thresholds per material, storage locations with a popup when you take a spool off, and with the optional SHT4x sensor the room's humidity and temperature with 24 hour curves. [Drying & location](https://niko11111.github.io/SpoolmanScale-Docs/use/drying/)
- 🏷️ **Label printing** – print spool and filament labels right at the scale on Bluetooth label printers from Phomemo and NIIMBOT, and experimentally the Brady M511 on 38 mm continuous stock, with a QR code that opens the spool in your backend. Printers are added step by step, and for that I depend on the community: ask for yours with the [request form](https://spoolmanscale.com/label-printer/) or as a [GitHub issue](https://github.com/Niko11111/SpoolmanScale/issues), or add it yourself in a pull request. [Label printers](https://niko11111.github.io/SpoolmanScale-Docs/use/printers/)
- 🌐 **Web interface** – the scale's own pages, as usable on a phone as on a desktop: nearly every setting of the scale, backend and printer setup, a label editor, tags, the live log and firmware updates. Parts you would rather not expose can be switched off one by one, and the pages can sit inside FilaMan or BamBuddy. [The web interface](https://niko11111.github.io/SpoolmanScale-Docs/use/web/)
- ⚙️ **Setup and updates** – a guided first setup on the touchscreen, Wi-Fi also from the Web Flasher or your phone, flashing in the browser, and updates over the air, on the device or from the browser. [Updating the firmware](https://niko11111.github.io/SpoolmanScale-Docs/use/updating/)
- 🎨 **Themes and languages** – dark and light, in the colours of your backend or with your own accent colour, in German, English and French
- 🔋 **Extras** – a speaker for acoustic feedback, a battery gauge, display dimming and deep sleep with waking by touch, by a spool or by an NFC tag. Without a load cell the device works as a pure tag terminal
- 🩺 **Easy debugging** – the scale recognises the most common faults, says so in plain words and tells you what to do. The log and screenshots of the display are in the browser. [Troubleshooting](https://niko11111.github.io/SpoolmanScale-Docs/help/troubleshooting/)

---

## Hardware

📦 **Don't want to source and solder the parts yourself?** I'm working on a kit, join the waitlist on [www.spoolmanscale.com](https://spoolmanscale.com/#kit). More about the kit and the partners I am looking for under [Contact](#contact).

The main parts, with rough prices:

| Part | Roughly |
|---|---|
| WT32-SC01 **Plus** (ESP32-S3, 480×320 touch). The plain WT32-SC01 does not work | $35 |
| NFC reader: PN532, or PN7160 (needed for OpenPrintTag) | $5 or $22 |
| Load cell amplifier: NAU7802, or HX711 | $12 or $3 |
| Load cell YZC-133, 2 kg | $5 |
| Cables to plug it all together, USB-C panel mount | $15 |
| **Total, depending on the parts** | **$63 to $89** |

> [!IMPORTANT]
> **Rough estimates only. No taxes, no shipping, no customs, nothing included.** Depending on the country you order to, shipping, customs and import fees can add a good deal on top.

Which parts, which shops and what your build costs: put it together in the **[configurator](https://niko11111.github.io/SpoolmanScale-Docs/build/bom/)**. It is the up-to-date parts list, with the optional parts (speaker, room climate sensor, battery gauge) and current prices. Why PN532 or PN7160, NAU7802 or HX711: [Hardware choices](https://niko11111.github.io/SpoolmanScale-Docs/help/hardware/).

Yes, it costs a bit, so decide beforehand whether it is worth it to you. 3D printing is a hobby, and for anyone who treats themselves to a few good printers it is probably not a big investment, but nobody has to buy it. Shipping, customs and import fees are out of my hands, that is simply how imports from China are today. A kit will not be much cheaper either: a seller pays the same fees, and the legal rules for selling electronics cost a lot of time and money. Know a shop that has the parts for less? I am always happy about a link.

The 3D printable enclosure is available on MakerWorld, under MakerWorld's own license:
👉 [makerworld.com/@FormFollowsF](https://makerworld.com/de/models/2713675-spoolmanscale#profileId-3005075)

<a href="https://makerworld.com/de/models/2713675-spoolmanscale#profileId-3005075">
  <img src="https://img.shields.io/badge/🖨%203D%20Files-Download%20on%20MakerWorld-1a8cff?style=for-the-badge" alt="MakerWorld"/>
</a>

---

## Before you build

SpoolmanScale is a DIY project that takes some skills: soldering a few wires, some care during assembly, and a bit of thought when something does not work right away. I try to keep a simple guide for every configuration, so that nobody orders parts they do not need, but with this many options it cannot be totally simple yet. More than 400 scales have been built so far, with few problems, and those were mostly solved quickly on [Discord](https://discord.gg/K3KmKnrWhP).

Guides, wiring plans and print files are being improved step by step, and the case will get a reworked base plate for the new parts. Not convinced yet? Give it a few weeks: follow [@spoolmanscale on Instagram](https://www.instagram.com/spoolmanscale/), watch this repository for new releases (**Watch → Custom → Releases**) and check back now and then. The project keeps going: it gets more features and becomes easier to build.

---

## Getting Started

**1. Order parts & print the enclosure**
Put your build together in the [configurator](https://niko11111.github.io/SpoolmanScale-Docs/build/bom/), order the parts and print the enclosure while you wait for shipping.

**2. Flash the board first**
Before assembling, flash via the [Web Flasher](https://niko11111.github.io/SpoolmanScale). Verify it works before wiring.

**3. Wire & assemble**
Step by step in the [build guide](https://niko11111.github.io/SpoolmanScale-Docs/build/), every pin in [Wiring](https://niko11111.github.io/SpoolmanScale-Docs/build/wiring/). Never go by the colours of the wires, always by the pin number.

**4. First start**
A guided setup takes you through four steps: Wi-Fi, backend, server and scale. Wi-Fi can be typed on the touchscreen, sent from your phone through the scale's own access point, or set while flashing. The scale checks the server right away, calibrates last, and at the end takes on the colours of the backend you chose. More in [Flashing & first setup](https://niko11111.github.io/SpoolmanScale-Docs/use/).

<div align="center">
<img src="images/screen_setup_welcome.jpg" width="260"> <img src="images/screen_setup_done.jpg" width="260">
</div>

Calibrate with a known weight before you trust the scale: until then the weight is wrong and may jump around. That is normal, not a defect and not a wiring mistake.

---

## Server Setup

On first boot the scale asks which filament manager you use and then only shows the steps that apply. Details for every backend: [Backends](https://niko11111.github.io/SpoolmanScale-Docs/use/backends/).

<a id="spooly"></a>
### <img src="images/spooly_logo.png" height="20" align="top"> Spooly (online)

[![Works with Spooly](https://spooly.eu/abzeichen/works-with-spooly.svg)](https://spoolmanscale.com/go/spooly/github)

**The easiest way to start with filament management**, above all if you have no filament manager yet and no server at home. [Spooly](https://spoolmanscale.com/go/spooly/github) runs online: no Raspberry Pi, nothing to host, update or maintain. At the scale it feels like a local backend, even in speed.

- Prints are imported from Bambu Cloud, Prusa Connect and Anycubic Cloud, so the used filament is booked with nothing running at home. Klipper printers are in beta through the open-source [Spooly Bridge](https://github.com/Blanus-1/spooly-bridge)
- Apps for [iPhone](https://apps.apple.com/app/id6759335319) and [Android](https://play.google.com/store/apps/details?id=eu.spooly.app), and the browser, so your inventory is with you wherever you are
- Add spools by scanning the barcode on the box, costs and statistics per print

**What you need:** Spooly Pro, because Spooly opens its interface only to Pro accounts. The 14-day free trial counts, so you can try it with the scale first.

**Setting it up:** in Spooly open Settings › Printers & devices › Devices & keys and create a key of the type "Scale". On the scale choose Spooly as the backend: the address is filled in already, only the key goes in.

**Discount code `SPOOLMANSCALE`:** 20 % off the first year of Spooly Pro, monthly or yearly, until 31 January 2027. It only works when you subscribe at [spooly.eu/pro](https://spoolmanscale.com/go/spooly-pro/github), not through the iPhone or Android app.

### <img src="https://raw.githubusercontent.com/Niko11111/SpoolmanScale/main/images/Logo_Spoolman.png" height="20" align="top"> Spoolman

**Spoolman 0.27 or newer** stores tags the native way: a spool can carry several, and a scan at the scale can open that spool in your browser. Older versions work too, see [Backends](https://niko11111.github.io/SpoolmanScale-Docs/use/backends/).

**Recommended add-on: [OpenSpoolMan](https://github.com/drndos/openspoolman)**
OpenSpoolMan reads over MQTT which filament is loaded in which AMS tray of your Bambu printer. It finds spools by the UUID in `extra.tag`: set **Also in extra field** to `extra.tag` in the scale's Spoolman settings, and it recognizes your linked spools instantly.

### <img src="https://raw.githubusercontent.com/Niko11111/SpoolmanScale/main/images/filaman_logo.png" height="20" align="top"> FilaMan

Tags go into FilaMan's native field, so a spool you link here is recognised by **FilaMan's own smartphone app** as well. FilaMan needs an **API key** and a **device token**, both entered on the scale's built-in web page. It reaches furthest into the tag features: write jobs sent from FilaMan, tags read into its inventory, and labels from FilaMan's label designer, also printed on the PC.

**Recommended add-on: [Bambu Usage Tracker](https://github.com/Niko11111/FilaManBambuUsage)**
For anyone running Bambu spools: it counts filament as it is printed and books it against the right spool, so your inventory stays right without weighing after every job.

**Recommended add-on: [SpoolmanScale for FilaMan](https://github.com/Niko11111/filaman-spoolmanscale-plugin/releases/latest)**
Shows the scale's web interface inside FilaMan, with its own entry in the navigation.

### <img src="https://raw.githubusercontent.com/Niko11111/SpoolmanScale/main/images/BamBuddy_logo.png" height="20" align="top"> BamBuddy

BamBuddy needs an **API key**. It keeps its inventory in its own database or uses a Spoolman server behind it; the scale detects which of the two it is talking to and says so in the status bar. BamBuddy is very strong with several Bambu printers in LAN or Developer Mode.

### Other servers

Any server that implements the [integration specification](https://github.com/Niko11111/SpoolmanScale-Integration) works with the scale, also online services that do not run on your own network: choose **Internet** in the backend selection. A checker is included.

---

## Roadmap

### Planned

- 🌍 **More languages** – Italian, Spanish and Portuguese
- 🏷️ **Tags of more makers** – Qidi tags, read and turned into spools. The Elegoo Canvas needs tags written in its own format, which is planned as well
- 🔌 **Active spool to Klipper** – the spool you weigh becomes the active spool on your printer, through Moonraker
- 🖨️ **A new printer menu** – sorted by task: the current printer with its size and options, and "Add printer" over Bluetooth or Wi-Fi
  - **Soon:** continuous tape on the printers supported today, more label sizes, and the printers waiting in open pull requests, such as the Brady M511
  - **Next:** network printers over Wi-Fi, starting with the Brother QL series
  - **Hard:** printers with classic Bluetooth only, such as most Brother P-touch models, cannot connect directly, because the ESP32-S3 speaks only Bluetooth Low Energy. Printing to any network printer, for example over IPP, is a big step as well
- 🔧 **A reworked case** – a new base plate with better cable routing and mounts for the new parts, and an NFC reader that can move up and down to where your spools carry their tags

### Community requests & ideas

- More ideas welcome – open an issue or join the [Discord](https://discord.gg/K3KmKnrWhP)!

---

## Support This Project

A lot of my free time has gone into building SpoolmanScale. If you enjoy using it, please help spread the word:

- 🌐 **Visit the website** – everything in one place: [www.spoolmanscale.com](https://spoolmanscale.com/)
- ⭐ **Star this repo on GitHub** – it helps more people discover the project
- ⭐⭐⭐⭐⭐ **Rate 5 stars & boost on MakerWorld** – every like, rating and boost helps: [makerworld.com/@FormFollowsF](https://makerworld.com/de/models/2713675-spoolmanscale#profileId-3005075)
- ☕ **Support on Ko-fi** – even a single euro makes a difference: [ko-fi.com/formfollowsfunction](https://ko-fi.com/formfollowsfunction)
- 💬 **Join the Discord** – share your build, report issues, or just say hi: [discord.gg/K3KmKnrWhP](https://discord.gg/K3KmKnrWhP)
- 📸 **Follow on Instagram and show your build** – post your SpoolmanScale and tag [@spoolmanscale](https://www.instagram.com/spoolmanscale/)

Have a feature request? Post it in the [Discord](https://discord.gg/K3KmKnrWhP) or [open an issue](https://github.com/Niko11111/SpoolmanScale/issues) – I read every one of them and do my best to make it happen.

**Thank you for your support. It means a lot. 🙏**

---

## Contact

- **Help with your scale:** ask in the [Discord](https://discord.gg/K3KmKnrWhP) first, report bugs and feature requests as a [GitHub issue](https://github.com/Niko11111/SpoolmanScale/issues). Discord not for you? [support@spoolmanscale.com](mailto:support@spoolmanscale.com)
- **Kits, partnerships, collaborations:** shops, filament and printer makers, manufacturers, creators and press, write to [info@spoolmanscale.com](mailto:info@spoolmanscale.com)

**A kit is in the works.** I am putting a kit together, and at the same time I am working through what selling electronics involves. In Germany and the EU that means CE marking, registering for the take-back of electronics and packaging, and the product safety rules. Join the waitlist on [www.spoolmanscale.com](https://spoolmanscale.com/#kit) to hear when it is ready.

**Outside Europe?** At first I can only sell the kit within the EU myself, but requests already come from much further away. So I am looking for partners:

- someone who would like to build and sell the scale in the US or another region
- a company in China that assembles and ships kits like this

Tips and contacts are just as welcome. Write to [info@spoolmanscale.com](mailto:info@spoolmanscale.com).

---

## License

SpoolmanScale is licensed under the [GNU General Public License v3.0 or later](LICENSE). You may use, change and share it, also commercially; whoever distributes a changed version, for example on pre-flashed scales, must publish its source under the same license.

The license covers the firmware and everything else in this repository. The enclosure is not part of it: it is a MakerWorld Exclusive under the Standard Digital File License - Community Use (SDFL-C).

---

## Credits

**[@Simon-CR](https://github.com/Simon-CR)** contributed large parts of SpoolmanScale: the web interface rebuilt as separate pages with access gates, writing NFC tags from the browser, both halves of FilaMan's device tag protocol, the firmware page that checks GitHub for updates, and in 0.8.0 the live tag page with raw data and the Snapmaker tag decoding. Plenty of ideas for what comes next, too - thank you.

**[@nanostra](https://github.com/nanostra)** (Frédéric Dubus) translated the scale and the web interface into French.

**[@akira69](https://github.com/akira69)** built label printer support in his fork, which was the groundwork and proof of concept for label printing.

The codebase was refactored with major help from **[@DanielNagy](https://github.com/DanielNagy)**, which made the multi-backend architecture possible in the first place.

**Tobi**, who builds [Spooly](https://spoolmanscale.com/go/spooly/github), welcomed the scale with open arms and added a key type of its own for it.

Thanks also to everyone who sent code, tests and logs, among them @Jensilein, @Eifel-Joe, @wolfrage76, @Joerg-MUC, @NDRST, @danuvius92, @alfo, @nikpcenicni, @mithkr, mc-red, dox, Vik and sticky.

---

*Not affiliated with Spoolman, FilaMan or BamBuddy, uses their REST APIs. Spooly is an official partner.*
