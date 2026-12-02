#!/usr/bin/env python3
"""
Xbox 360 Bluetooth — Auto-Installer (FTP & Local USB/HDD)
Zero external dependencies (Python 3 standard library only).
Works on Windows, Linux, and macOS.
"""

from __future__ import annotations

import argparse
import datetime
import ftplib
import hashlib
import io
import json
import locale
import os
import pathlib
import re
import shutil
import string
import sys
import urllib.request
from typing import Dict, List, Optional, Tuple

GITHUB_REPO = "JoaoCarlosPereira/xbox360-bluetooth"
RELEASE_API = f"https://api.github.com/repos/{GITHUB_REPO}/releases/latest"

REQUIRED_FILES = [
    ("bt360_proto.xex", "Apps/BTManager/bt360_proto.xex"),
    ("BTManager.xex", "Apps/BTManager/BTManager.xex"),
    ("rtl8761bu_fw.bin", "rtl8761bu_fw.bin"),
    ("rtl8761bu_config.bin", "rtl8761bu_config.bin"),
]

# Maps FTP volume names to DashLaunch launch.ini device prefixes.
VOLUME_TO_DASHLAUNCH = {
    "usb0": "Usb:",
    "usb": "Usb:",
    "usb1": "Usb1:",
    "usb2": "Usb2:",
    "hdd1": "Hdd:",
    "hdd": "Hdd:",
    "intmu": "IntMu:",
    "usbmu0": "UsbMu0:",
    "usbmu1": "UsbMu1:",
}

TEXT = {
    "en": {
        "banner": "=== Xbox 360 Bluetooth — Auto-Installer ===",
        "choose_mode": "Select installation method:",
        "mode_ftp": "  [1] FTP over network (Aurora / Freestyle / XeXMenu)",
        "mode_usb": "  [2] USB drive / HDD connected to this PC",
        "prompt_choice": "Choice [1-2]: ",
        "invalid_choice": "Invalid choice. Please enter 1 or 2.",
        "using_local": "Using local files from: {path}",
        "downloading": "Downloading latest release from GitHub ({repo})...",
        "downloaded_ok": "Downloaded and verified: {name}",
        "download_fail": "Failed to download release files: {err}",
        "checksum_mismatch": "SHA-256 mismatch for {name}! Aborting for safety.",
        "ftp_ip_prompt": "Xbox 360 IP address (e.g. 192.168.1.100): ",
        "ftp_port_prompt": "FTP port (Enter = 21): ",
        "ftp_user_prompt": "FTP username (Enter = xboxftp): ",
        "ftp_pass_prompt": "FTP password (Enter = xboxftp): ",
        "ftp_connecting": "Connecting to {ip}:{port} as '{user}'...",
        "ftp_retry_xbox": "Auth failed with '{user}', retrying with xbox/xbox...",
        "ftp_connected": "Connected to Xbox 360 FTP!",
        "ftp_volumes": "Detected storage volumes on Xbox 360:",
        "ftp_vol_prompt": "Select volume [{default}]: ",
        "ftp_uploading": "Uploading {src} -> /{vol}/{dst} ...",
        "usb_drives": "Detected drives / mount points:",
        "usb_path_prompt": "Enter drive number or full path (e.g. E:\\ or /media/user/XBOX): ",
        "usb_not_dir": "Path does not exist or is not a directory: {path}",
        "usb_prefix_prompt": "How will this drive be mounted on the Xbox 360?\n  [1] Usb:\\ (USB drive / external HDD — recommended)\n  [2] Hdd:\\ (Internal Xbox 360 HDD)\nChoice [1]: ",
        "usb_copying": "Copying {src} -> {dst}",
        "ini_backup": "Backed up existing launch.ini -> {name}",
        "ini_updated": "Updated launch.ini: {slot} = {value}",
        "ini_already": "launch.ini already had {slot} = {value} (updated in place).",
        "ini_created": "Created new launch.ini with {slot} = {value}",
        "ini_full": "All 5 DashLaunch plugin slots (plugin1..plugin5) are already in use:",
        "ini_replace_prompt": "Enter slot number [1-5] to replace, or press Enter to skip launch.ini: ",
        "ini_skipped": "Skipped launch.ini update. Please add {value} manually in DashLaunch.",
        "done_header": "Installation complete!",
        "done_reboot": "Reboot your Xbox 360 to load bt360_proto.xex, then launch BTManager.xex.",
        "aborted": "Installation cancelled.",
    },
    "pt": {
        "banner": "=== Xbox 360 Bluetooth — Auto-Instalador ===",
        "choose_mode": "Escolha o modo de instalação:",
        "mode_ftp": "  [1] FTP pela rede (Aurora / Freestyle / XeXMenu)",
        "mode_usb": "  [2] Pendrive / HD USB conectado neste PC",
        "prompt_choice": "Opção [1-2]: ",
        "invalid_choice": "Opção inválida. Digite 1 ou 2.",
        "using_local": "Usando arquivos locais de: {path}",
        "downloading": "Baixando última versão do GitHub ({repo})...",
        "downloaded_ok": "Baixado e verificado (SHA-256): {name}",
        "download_fail": "Falha ao baixar arquivos da release: {err}",
        "checksum_mismatch": "SHA-256 inválido para {name}! Abortando por segurança.",
        "ftp_ip_prompt": "IP do Xbox 360 (ex.: 192.168.2.184): ",
        "ftp_port_prompt": "Porta FTP (Enter = 21): ",
        "ftp_user_prompt": "Usuário FTP (Enter = xboxftp): ",
        "ftp_pass_prompt": "Senha FTP (Enter = xboxftp): ",
        "ftp_connecting": "Conectando em {ip}:{port} como '{user}'...",
        "ftp_retry_xbox": "Login falhou com '{user}', tentando xbox/xbox...",
        "ftp_connected": "Conectado ao FTP do Xbox 360!",
        "ftp_volumes": "Volumes encontrados no Xbox 360:",
        "ftp_vol_prompt": "Escolha o volume [{default}]: ",
        "ftp_uploading": "Enviando {src} -> /{vol}/{dst} ...",
        "usb_drives": "Drives / dispositivos montados encontrados:",
        "usb_path_prompt": "Digite o número do drive ou o caminho completo (ex.: E:\\ ou /media/user/XBOX): ",
        "usb_not_dir": "Caminho não existe ou não é uma pasta: {path}",
        "usb_prefix_prompt": "Como este disco será montado no Xbox 360?\n  [1] Usb:\\ (Pendrive / HD externo USB — recomendado)\n  [2] Hdd:\\ (HD interno do Xbox 360)\nOpção [1]: ",
        "usb_copying": "Copiando {src} -> {dst}",
        "ini_backup": "Backup criado do launch.ini -> {name}",
        "ini_updated": "launch.ini atualizado: {slot} = {value}",
        "ini_already": "launch.ini já tinha {slot} = {value} (atualizado no mesmo slot).",
        "ini_created": "Novo launch.ini criado com {slot} = {value}",
        "ini_full": "Todos os 5 slots do DashLaunch (plugin1..plugin5) estão ocupados:",
        "ini_replace_prompt": "Digite o slot [1-5] para substituir, ou Enter para pular o launch.ini: ",
        "ini_skipped": "launch.ini não foi alterado. Adicione {value} manualmente no DashLaunch.",
        "done_header": "Instalação concluída!",
        "done_reboot": "Reinicie o Xbox 360 para carregar o bt360_proto.xex e depois abra o BTManager.xex.",
        "aborted": "Instalação cancelada.",
    },
}


def detect_lang(override: Optional[str] = None) -> str:
    if override in ("en", "pt"):
        return override
    try:
        loc = locale.getlocale()[0] or os.environ.get("LANG", "")
    except Exception:
        loc = os.environ.get("LANG", "")
    return "pt" if loc.lower().startswith("pt") else "en"


def t(lang: str, key: str, **kwargs: object) -> str:
    return TEXT[lang][key].format(**kwargs)


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().lower()


def find_local_xbox_dir() -> Optional[pathlib.Path]:
    candidates = [
        pathlib.Path(__file__).resolve().parent.parent / "xbox",
        pathlib.Path.cwd() / "xbox",
        pathlib.Path(__file__).resolve().parent,
    ]
    for folder in candidates:
        if all((folder / name).is_file() for name, _ in REQUIRED_FILES):
            return folder
    return None


def load_release_files(lang: str, source_dir: Optional[pathlib.Path] = None) -> Dict[str, bytes]:
    if source_dir is not None:
        if all((source_dir / name).is_file() for name, _ in REQUIRED_FILES):
            print(t(lang, "using_local", path=source_dir))
            return {name: (source_dir / name).read_bytes() for name, _ in REQUIRED_FILES}
        raise RuntimeError(f"Missing required files in {source_dir}")

    local = find_local_xbox_dir()
    if local is not None:
        print(t(lang, "using_local", path=local))
        return {name: (local / name).read_bytes() for name, _ in REQUIRED_FILES}

    print(t(lang, "downloading", repo=GITHUB_REPO))
    req = urllib.request.Request(RELEASE_API, headers={"User-Agent": "xbox360-bluetooth-installer"})
    with urllib.request.urlopen(req, timeout=30) as resp:
        release = json.loads(resp.read().decode("utf-8"))

    assets = {a["name"]: a["browser_download_url"] for a in release.get("assets", [])}
    expected_hashes: Dict[str, str] = {}
    if "SHA256SUMS.txt" in assets:
        with urllib.request.urlopen(assets["SHA256SUMS.txt"], timeout=30) as resp:
            for line in resp.read().decode("utf-8", "replace").splitlines():
                parts = line.strip().split()
                if len(parts) >= 2:
                    expected_hashes[parts[1].lstrip("*")] = parts[0].lower()

    files: Dict[str, bytes] = {}
    for name, _ in REQUIRED_FILES:
        if name not in assets:
            raise RuntimeError(f"Asset '{name}' not found in latest GitHub release")
        with urllib.request.urlopen(assets[name], timeout=60) as resp:
            data = resp.read()
        if name in expected_hashes and sha256_bytes(data) != expected_hashes[name]:
            raise RuntimeError(t(lang, "checksum_mismatch", name=name))
        files[name] = data
        print(t(lang, "downloaded_ok", name=name))
    return files


def patch_launch_ini(
    existing_text: Optional[str],
    plugin_path: str,
    replace_slot: Optional[int] = None,
) -> Tuple[Optional[str], str, str, Dict[int, str]]:
    """
    Safely updates or creates a DashLaunch launch.ini to register `plugin_path`.
    Returns (new_text_or_None_if_full, status_code, slot_name, occupied_slots).
    status_code is one of: 'created', 'already', 'updated', 'full'.
    """
    if existing_text is None or not existing_text.strip():
        new_text = f"[Plugins]\r\nplugin1 = {plugin_path}\r\n"
        return new_text, "created", "plugin1", {}

    eol = "\r\n" if "\r\n" in existing_text else "\n"
    lines = existing_text.splitlines()

    plugins_start = -1
    plugins_end = len(lines)
    for idx, line in enumerate(lines):
        stripped = line.strip()
        if stripped.startswith("[") and stripped.endswith("]"):
            if stripped.lower() == "[plugins]":
                plugins_start = idx
            elif plugins_start != -1:
                plugins_end = idx
                break

    if plugins_start == -1:
        if lines and lines[-1].strip() != "":
            lines.append("")
        lines.append("[Plugins]")
        lines.append(f"plugin1 = {plugin_path}")
        return eol.join(lines) + eol, "updated", "plugin1", {}

    slot_line_idx: Dict[int, int] = {}
    slot_values: Dict[int, str] = {}
    slot_re = re.compile(r"^\s*plugin([1-5])\s*=\s*(.*?)\s*$", re.IGNORECASE)

    for idx in range(plugins_start + 1, plugins_end):
        m = slot_re.match(lines[idx])
        if m:
            num = int(m.group(1))
            val = m.group(2)
            slot_line_idx[num] = idx
            if val:
                slot_values[num] = val

    # 1. If bt360_proto.xex is already present in any slot, update it in place.
    for num, val in sorted(slot_values.items()):
        if "bt360_proto.xex" in val.lower():
            lines[slot_line_idx[num]] = f"plugin{num} = {plugin_path}"
            return eol.join(lines) + eol, "already", f"plugin{num}", slot_values

    # 2. Pick explicit replace_slot or first free slot (1..5).
    chosen: Optional[int] = replace_slot
    if chosen is None:
        for num in range(1, 6):
            if num not in slot_values:
                chosen = num
                break

    if chosen is None:
        return None, "full", "", slot_values

    new_line = f"plugin{chosen} = {plugin_path}"
    if chosen in slot_line_idx:
        lines[slot_line_idx[chosen]] = new_line
    else:
        insert_at = plugins_end
        while insert_at > plugins_start + 1 and lines[insert_at - 1].strip() == "":
            insert_at -= 1
        lines.insert(insert_at, new_line)

    return eol.join(lines) + eol, "updated", f"plugin{chosen}", slot_values


def apply_launch_ini_interactive(
    lang: str,
    existing_text: Optional[str],
    plugin_path: str,
    non_interactive: bool = False,
) -> Optional[str]:
    new_text, status, slot, occupied = patch_launch_ini(existing_text, plugin_path)
    if status == "full":
        print("\n" + t(lang, "ini_full"))
        for num in range(1, 6):
            print(f"  plugin{num} = {occupied.get(num, '')}")
        if non_interactive:
            print(t(lang, "ini_skipped", value=plugin_path))
            return None
        ans = input(t(lang, "ini_replace_prompt")).strip()
        if ans in ("1", "2", "3", "4", "5"):
            new_text, status, slot, _ = patch_launch_ini(existing_text, plugin_path, int(ans))
        else:
            print(t(lang, "ini_skipped", value=plugin_path))
            return None

    if status == "created":
        print(t(lang, "ini_created", slot=slot, value=plugin_path))
    elif status == "already":
        print(t(lang, "ini_already", slot=slot, value=plugin_path))
    else:
        print(t(lang, "ini_updated", slot=slot, value=plugin_path))
    return new_text


def ftp_ensure_dirs(ftp: ftplib.FTP, base_vol: str, rel_path: str) -> None:
    parts = [p for p in rel_path.split("/")[:-1] if p]
    ftp.cwd(f"/{base_vol}")
    for part in parts:
        try:
            ftp.cwd(part)
        except ftplib.error_perm:
            ftp.mkd(part)
            ftp.cwd(part)
    ftp.cwd(f"/{base_vol}")


def ftp_list_root_volumes(ftp: ftplib.FTP) -> List[str]:
    volumes: List[str] = []
    lines: List[str] = []
    try:
        ftp.cwd("/")
        ftp.retrlines("LIST", lines.append)
    except Exception:
        return ["Usb0", "Hdd1"]

    for line in lines:
        parts = line.split()
        if not parts:
            continue
        name = parts[-1].strip("/")
        if name.lower() in VOLUME_TO_DASHLAUNCH and name not in volumes:
            volumes.append(name)
    return volumes or ["Usb0", "Hdd1"]


def ftp_download_optional(ftp: ftplib.FTP, remote_name: str) -> Optional[bytes]:
    buf = io.BytesIO()
    try:
        ftp.retrbinary(f"RETR {remote_name}", buf.write)
        return buf.getvalue()
    except ftplib.error_perm:
        return None


def install_via_ftp(
    lang: str,
    files: Dict[str, bytes],
    ip: Optional[str] = None,
    port: int = 21,
    user: str = "xboxftp",
    password: str = "xboxftp",
    volume: Optional[str] = None,
    non_interactive: bool = False,
) -> None:
    if not ip:
        ip = input(t(lang, "ftp_ip_prompt")).strip()
        if not ip:
            print(t(lang, "aborted"))
            return
    if not non_interactive:
        port_s = input(t(lang, "ftp_port_prompt")).strip()
        if port_s.isdigit():
            port = int(port_s)
        u_in = input(t(lang, "ftp_user_prompt")).strip()
        if u_in:
            user = u_in
        p_in = input(t(lang, "ftp_pass_prompt")).strip()
        if p_in:
            password = p_in

    ftp = ftplib.FTP()
    ftp.set_pasv(True)
    print(t(lang, "ftp_connecting", ip=ip, port=port, user=user))
    ftp.connect(ip, port, timeout=10)
    try:
        ftp.login(user, password)
    except ftplib.error_perm:
        if user == "xboxftp":
            print(t(lang, "ftp_retry_xbox", user=user))
            ftp.login("xbox", "xbox")
        else:
            raise
    print(t(lang, "ftp_connected"))

    volumes = ftp_list_root_volumes(ftp)
    if not volume:
        default_vol = "Usb0" if "Usb0" in volumes else ("Hdd1" if "Hdd1" in volumes else volumes[0])
        if non_interactive:
            volume = default_vol
        else:
            print("\n" + t(lang, "ftp_volumes"))
            for v in volumes:
                prefix = VOLUME_TO_DASHLAUNCH.get(v.lower(), f"{v}:")
                print(f"  - {v}  ({prefix}\\)")
            chosen = input(t(lang, "ftp_vol_prompt", default=default_vol)).strip()
            volume = chosen if chosen else default_vol

    ftp.cwd(f"/{volume}")
    for src_name, dst_rel in REQUIRED_FILES:
        print(t(lang, "ftp_uploading", src=src_name, vol=volume, dst=dst_rel))
        ftp_ensure_dirs(ftp, volume, dst_rel)
        ftp.storbinary(f"STOR /{volume}/{dst_rel}", io.BytesIO(files[src_name]))

    ftp.cwd(f"/{volume}")
    raw_ini = ftp_download_optional(ftp, "launch.ini")
    existing_text = raw_ini.decode("latin-1") if raw_ini is not None else None

    dl_prefix = VOLUME_TO_DASHLAUNCH.get(volume.lower(), f"{volume}:")
    plugin_path = f"{dl_prefix}\\Apps\\BTManager\\bt360_proto.xex"
    new_ini = apply_launch_ini_interactive(lang, existing_text, plugin_path, non_interactive)
    if new_ini is not None:
        if raw_ini is not None:
            stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
            bak_name = f"launch.ini.bak-{stamp}"
            ftp.storbinary(f"STOR /{volume}/{bak_name}", io.BytesIO(raw_ini))
            print(t(lang, "ini_backup", name=bak_name))
        ftp.storbinary(f"STOR /{volume}/launch.ini", io.BytesIO(new_ini.encode("latin-1")))

    try:
        ftp.quit()
    except Exception:
        ftp.close()


def detect_local_drives() -> List[pathlib.Path]:
    found: List[pathlib.Path] = []
    if sys.platform.startswith("win"):
        for letter in string.ascii_uppercase:
            if letter in ("A", "B", "C"):
                continue
            p = pathlib.Path(f"{letter}:\\")
            if p.exists():
                found.append(p)
    elif sys.platform == "darwin":
        vols = pathlib.Path("/Volumes")
        if vols.is_dir():
            for child in sorted(vols.iterdir()):
                if child.is_dir() and child.name != "Macintosh HD":
                    found.append(child)
    else:
        for root in (pathlib.Path("/run/media"), pathlib.Path("/media")):
            if not root.is_dir():
                continue
            for entry in sorted(root.iterdir()):
                if entry.is_dir():
                    if (entry / "launch.ini").exists() or (entry / "Aurora").exists():
                        found.append(entry)
                    else:
                        for sub in sorted(entry.iterdir()):
                            if sub.is_dir():
                                found.append(sub)
    return found


def install_via_usb(
    lang: str,
    files: Dict[str, bytes],
    target_path: Optional[pathlib.Path] = None,
    dl_prefix: Optional[str] = None,
    non_interactive: bool = False,
) -> None:
    if target_path is None:
        drives = detect_local_drives()
        if drives:
            print("\n" + t(lang, "usb_drives"))
            for idx, d in enumerate(drives, 1):
                print(f"  [{idx}] {d}")
        raw = input(t(lang, "usb_path_prompt")).strip()
        if not raw:
            print(t(lang, "aborted"))
            return
        if raw.isdigit() and 1 <= int(raw) <= len(drives):
            target_path = drives[int(raw) - 1]
        else:
            target_path = pathlib.Path(raw).expanduser()

    if not target_path.is_dir():
        raise RuntimeError(t(lang, "usb_not_dir", path=target_path))

    if dl_prefix is None:
        if non_interactive:
            dl_prefix = "Usb:"
        else:
            ans = input(t(lang, "usb_prefix_prompt")).strip()
            dl_prefix = "Hdd:" if ans == "2" else "Usb:"

    for src_name, dst_rel in REQUIRED_FILES:
        dst = target_path / pathlib.Path(dst_rel)
        dst.parent.mkdir(parents=True, exist_ok=True)
        print(t(lang, "usb_copying", src=src_name, dst=dst))
        dst.write_bytes(files[src_name])

    ini_path = target_path / "launch.ini"
    raw_ini = ini_path.read_bytes() if ini_path.is_file() else None
    existing_text = raw_ini.decode("latin-1") if raw_ini is not None else None

    plugin_path = f"{dl_prefix}\\Apps\\BTManager\\bt360_proto.xex"
    new_ini = apply_launch_ini_interactive(lang, existing_text, plugin_path, non_interactive)
    if new_ini is not None:
        if raw_ini is not None:
            stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
            bak_path = target_path / f"launch.ini.bak-{stamp}"
            shutil.copy2(ini_path, bak_path)
            print(t(lang, "ini_backup", name=bak_path.name))
        ini_path.write_bytes(new_ini.encode("latin-1"))


def parse_args(argv: List[str]) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Xbox 360 Bluetooth Auto-Installer (FTP & Local USB/HDD)")
    p.add_argument("--mode", choices=["ftp", "usb"], help="Installation method")
    p.add_argument("--ip", help="Xbox 360 IP address (for --mode ftp)")
    p.add_argument("--port", type=int, default=21, help="FTP port (default: 21)")
    p.add_argument("--user", default="xboxftp", help="FTP username (default: xboxftp)")
    p.add_argument("--password", default="xboxftp", help="FTP password (default: xboxftp)")
    p.add_argument("--volume", help="FTP volume name (e.g. Usb0, Hdd1)")
    p.add_argument("--path", type=pathlib.Path, help="Local USB/HDD mount path (for --mode usb)")
    p.add_argument("--prefix", choices=["Usb:", "Hdd:"], help="DashLaunch prefix for --mode usb")
    p.add_argument("--source", type=pathlib.Path, help="Local directory containing .xex/.bin files")
    p.add_argument("--lang", choices=["en", "pt"], help="Installer language")
    p.add_argument("--yes", action="store_true", help="Non-interactive mode (accept defaults)")
    return p.parse_args(argv)


def main(argv: Optional[List[str]] = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)
    lang = detect_lang(args.lang)
    print(t(lang, "banner") + "\n")

    try:
        files = load_release_files(lang, args.source)
    except Exception as exc:
        print(t(lang, "download_fail", err=exc), file=sys.stderr)
        return 1

    mode = args.mode
    if mode is None:
        print("\n" + t(lang, "choose_mode"))
        print(t(lang, "mode_ftp"))
        print(t(lang, "mode_usb"))
        while True:
            ans = input(t(lang, "prompt_choice")).strip()
            if ans == "1":
                mode = "ftp"
                break
            if ans == "2":
                mode = "usb"
                break
            print(t(lang, "invalid_choice"))

    try:
        if mode == "ftp":
            install_via_ftp(
                lang,
                files,
                ip=args.ip,
                port=args.port,
                user=args.user,
                password=args.password,
                volume=args.volume,
                non_interactive=args.yes,
            )
        else:
            install_via_usb(
                lang,
                files,
                target_path=args.path,
                dl_prefix=args.prefix,
                non_interactive=args.yes,
            )
    except KeyboardInterrupt:
        print("\n" + t(lang, "aborted"))
        return 130
    except Exception as exc:
        print(f"\nError: {exc}", file=sys.stderr)
        return 1

    print("\n" + t(lang, "done_header"))
    print(t(lang, "done_reboot"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
