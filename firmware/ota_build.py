# Wetterstation – OTA-Passwort beim Bauen (PlatformIO extra_script, läuft vor dem Kompilieren)
#
# Das Passwort steht nirgends im Projekt. Es kommt aus der Umgebungsvariablen WETTER_OTA_PASS
# (z. B. aus ~/.config/wetterstation/ota.env geladen). Einkompiliert wird nur der MD5-Hash
# (ArduinoOTA.setPasswordHash). Ohne Variable wird OTA komplett weggelassen.
#
# Schutz: Ohne Passwort wird nicht hochgeladen (weder USB noch WLAN). Eine Firmware ohne OTA auf der
# verbauten Station hiesse: Gehäuse öffnen. Ein reiner Kompilier-Check läuft deshalb ohne Passwort
# und darf nie geflasht werden.

import hashlib
import os

Import("env")  # noqa: F821 (von PlatformIO bereitgestellt)

pw = os.environ.get("WETTER_OTA_PASS", "")
pioenv = env["PIOENV"]  # noqa: F821
uploading = "upload" in COMMAND_LINE_TARGETS  # noqa: F821

if pw:
    env.Append(CPPDEFINES=[("WETTER_OTA_HASH", env.StringifyMacro(hashlib.md5(pw.encode("utf-8")).hexdigest()))])  # noqa: F821
    print("*** OTA: an (Passwort aus WETTER_OTA_PASS, nur als MD5-Hash einkompiliert) – Umgebung %s ***" % pioenv)
else:
    print("*** OTA: aus (WETTER_OTA_PASS nicht gesetzt) – Umgebung %s. Diese Firmware NICHT flashen. ***" % pioenv)
    if uploading:
        print("*** Abbruch: Ohne WETTER_OTA_PASS wird nicht hochgeladen. Zuerst: set -a; . ~/.config/wetterstation/ota.env; set +a ***")
        env.Exit(1)  # noqa: F821
