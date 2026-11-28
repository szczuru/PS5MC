# SPDX-License-Identifier: GPL-2.0-or-later
"""List installed PS4 packages; cached metadata alone is not an installation."""

import os
import re
import struct

APP_ROOTS = ("/user/app", "/mnt/ext0/user/app")
TITLE_ID = re.compile(r"[A-Z0-9]{9}\Z")


def read_title(path):
    try:
        with open(path, "rb") as source:
            data = source.read(1024 * 1024)
        magic, version, keys, values, count = struct.unpack_from("<4s4I", data)
        if magic != b"\0PSF" or not 20 + count * 16 <= keys <= values <= len(data):
            return ""
        for index in range(count):
            key, fmt, length, capacity, value = struct.unpack_from("<HHIII", data, 20 + index * 16)
            key_start = keys + key
            key_end = data.find(b"\0", key_start, values)
            start = values + value
            if key_end < 0 or length > capacity or start + length > len(data):
                return ""
            if data[key_start:key_end] == b"TITLE" and fmt == 0x0204:
                return data[start:start + length].split(b"\0", 1)[0].decode("utf-8", "replace").strip()
    except (OSError, struct.error):
        pass
    return ""


def installed_apps(roots=APP_ROOTS, metadata="/system_data/priv/appmeta"):
    apps = {}
    for root in roots:
        try:
            entries = os.listdir(root)
        except OSError:
            continue
        for title_id in entries:
            if not TITLE_ID.fullmatch(title_id) or title_id == "PSMC00001" or title_id in apps:
                continue
            app_dir = os.path.join(root, title_id)
            if not os.path.isfile(os.path.join(app_dir, "app.pkg")):
                continue
            meta_dir = os.path.join(metadata, title_id)
            name = read_title(os.path.join(meta_dir, "param.sfo"))
            if not name:
                name = read_title(os.path.join(app_dir, "sce_sys", "param.sfo"))
            icon = os.path.join(meta_dir, "icon0.png")
            apps[title_id] = (name or title_id, title_id, icon if os.path.isfile(icon) else "")
    return sorted(apps.values(), key=lambda app: (app[0].casefold(), app[1]))


def main():
    import xbmc
    import xbmcaddon
    import xbmcgui

    addon = xbmcaddon.Addon()
    apps = installed_apps()
    if not apps:
        xbmcgui.Dialog().ok(addon.getAddonInfo("name"), addon.getLocalizedString(32000))
        return
    items = []
    for name, title_id, icon in apps:
        item = xbmcgui.ListItem(label=name, label2=title_id)
        if icon:
            item.setArt({"icon": icon, "thumb": icon})
        items.append(item)
    selected = xbmcgui.Dialog().select(addon.getAddonInfo("name"), items, useDetails=True)
    if selected >= 0:
        xbmc.executebuiltin("LaunchPS4App({})".format(apps[selected][1]))


if __name__ == "__main__":
    main()
