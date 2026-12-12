#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
    一个硬编码的脚本，可以方便编译资源

    vsource/particles/general/newrain.vpcf
        -> <target>/particles/general/newrain.vpcf        (拷贝给编译器)
        -> <game>/particles/general/newrain.vpcf_c        (编译器产出)
        -> 脚本同目录/newrain.vpcf_c                      (最终吐出)
"""

import shutil
import subprocess
import sys
from pathlib import Path

# ---- 可硬编码 / 可覆盖的两个位置 -------------------------------------------
DEFAULT_RC = r"C:\Program Files (x86)\Steam\steamapps\common\Counter-Strike Global Offensive\game\bin\win64\resourcecompiler.exe"
DEFAULT_ADDON = "snowtest"          # content/csgo_addons/<addon> 与 game/csgo_addons/<addon>
VSOURCE_NAME = "vsource"            # 向上识别的节点名（大小写不敏感）
KEEP_COPIES = True                  # 是否保留拷到约束目录的源，便于排查
VERBOSE = False                     # 给编译器加 -v


def find_vsource(here: Path) -> Path:
    for p in (here, *here.parents):
        if p.name.lower() == VSOURCE_NAME.lower():
            return p
    sys.exit(f"[ERROR] 从 {here} 向上没找到名为 {VSOURCE_NAME} 的目录节点")


def main() -> None:
    here = Path(__file__).resolve().parent

    rc = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(DEFAULT_RC)
    if not rc.is_file():
        sys.exit(f"[ERROR] resourcecompiler.exe 不存在: {rc}")

    # win64 -> bin -> game -> 安装根
    root = rc.parents[3]
    content_root = root / "content"
    game_root = root / "game"

    target = Path(sys.argv[2]) if len(sys.argv) > 2 else content_root / "csgo_addons" / DEFAULT_ADDON
    try:
        mod = target.relative_to(content_root)
    except ValueError:
        sys.exit(f"[ERROR] target 必须在 content 树下: {target}")

    vsource = find_vsource(here)
    rel = here.relative_to(vsource)
    content_dir = target / rel
    game_dir = game_root / mod / rel
    content_dir.mkdir(parents=True, exist_ok=True)

    files = sorted(here.glob("*.vpcf"))
    if not files:
        sys.exit(f"[ERROR] 同目录没有 .vpcf: {here}")

    print("脚本位置   :", here)
    print("vsource    :", vsource)
    print("相对路径   :", rel)
    print("编译器     :", rc)
    print("约束目录   :", content_dir)
    print("游戏侧产出 :", game_dir)
    print("最终吐出   :", here)
    print(f"待编译     : {len(files)} 个\n")

    args = [str(rc), "-i", None, "-f", "-nop4"]
    if VERBOSE:
        args.append("-v")

    ok = fail = 0
    for src in files:
        print("==>", src.name, flush=True)
        copied = content_dir / src.name
        shutil.copyfile(src, copied)

        args[2] = str(copied)
        r = subprocess.run(args, cwd=str(rc.parent), shell=False)
        if r.returncode != 0:
            print(f"    FAILED (returncode={r.returncode})\n", flush=True)
            fail += 1
            continue

        prod = game_dir / (src.stem + ".vpcf_c")
        if not prod.is_file():
            print(f"    FAILED: 产物缺失 {prod}\n", flush=True)
            fail += 1
            continue

        dst = here / prod.name
        shutil.copyfile(prod, dst)
        print(f"    -> {dst}\n", flush=True)
        ok += 1

    if not KEEP_COPIES:
        for src in files:
            (content_dir / src.name).unlink(missing_ok=True)

    print(f"DONE: {ok} ok, {fail} failed")
    sys.exit(1 if fail else 0)


if __name__ == "__main__":
    main()
