#!/usr/bin/env python3
"""
Ward-Beck Systems (WBSps.ca) - 2030 DSP Suite
=============================================
Automated Build, DSP Verification, and REAPER Deployment Script
---------------------------------------------------------------
1. Configures and compiles all 10 Ward-Beck DSP modules + CLAP plugins in Release mode.
2. Executes the multi-module DSP verification test harness.
3. Automatically installs all plugins into REAPER plugin directories:
   - ~/.clap/                     (Linux native CLAP plugin directory)
   - ~/.vst3/                     (Standard Linux VST3 bundle directory)
   - ~/.vst/                      (Linux VST plugin directory)
   - ~/.config/REAPER/UserPlugins (REAPER UserPlugins directory)
4. Purges REAPER plugin cache for WBS plugins and triggers REAPER rescan API.
5. Displays a deployment summary and quick-test instructions.

Usage:
  python3 "build and deploy.py"                 # Build, test, deploy & trigger rescan
  python3 "build and deploy.py" --clean         # Wipe build directory and rebuild
  python3 "build and deploy.py" --test-only     # Run verification tests only
  python3 "build and deploy.py" --rescan-only   # Trigger REAPER rescan only
  python3 "build and deploy.py" --launch-reaper # Deploy and start REAPER
"""

import sys
import os
import shutil
import subprocess
import hashlib
from pathlib import Path
import multiprocessing
import argparse
import time

SCRIPT_DIR = Path(__file__).resolve().parent
VST_SOURCE_DIR = SCRIPT_DIR / "vst"
BUILD_DIR = VST_SOURCE_DIR / "build"
HOME_DIR = Path.home()

# REAPER directories and files
REAPER_CONFIG_DIR = HOME_DIR / ".config" / "REAPER"
REAPER_CLAP_DIR = HOME_DIR / ".clap"
REAPER_VST3_DIR = HOME_DIR / ".vst3"
REAPER_VST_DIR = HOME_DIR / ".vst"
REAPER_USERPLUGINS_DIR = REAPER_CONFIG_DIR / "UserPlugins"

REAPER_BINARIES = [
    HOME_DIR / "opt" / "REAPER" / "reaper",
    Path("/usr/bin/reaper"),
    Path("/usr/local/bin/reaper"),
    Path("/opt/reaper/reaper")
]

# REAPER Action IDs
ACTION_RESCAN_VST = 41846
ACTION_CLEAR_RESCAN_VST = 41847

PLUGIN_TARGETS = [
    "wbs_vst_suite",
    "wbs_m404_m464_filter",
    "wbs_m402_stepped_eq",
    "wbs_m462a_channel_eq",
    "wbs_m462b_parametric_eq",
    "wbs_m522b_st_console_eq",
    "wbs_m406_pwm_compressor",
    "wbs_m480_broadcast_limiter",
    "wbs_m4141_power_summing",
    "wbs_pod22_loudness_meter",
    "wbs_master_channel_strip",
    "wbs_m7880_intercom_panel",
    "wbs_m467_noise_gate",
    "wbs_xtm4_test_meter",
    "wbs_xtm51_surround_meter",
    "wbs_r6400_crosspoint_matrix",
    "wbs_m466_compressor_limiter",
    "wbs_m468_de_esser",
    "wbs_xtm32_matrix_meter",
    "wbs_xtm64_matrix_meter"
]

PLUGIN_TITLES = {
    "wbs_vst_suite": "Ward-Beck Systems Complete Suite (19 Plugins Bundle)",
    "wbs_m404_m464_filter": "Ward-Beck M404/M464 Cutoff Filters",
    "wbs_m402_stepped_eq": "Ward-Beck M402 Stepped Equalizer",
    "wbs_m462a_channel_eq": "Ward-Beck M462A Channel Equalizer",
    "wbs_m462b_parametric_eq": "Ward-Beck M462B Parametric Equalizer",
    "wbs_m522b_st_console_eq": "Ward-Beck M522B ST Broadcast EQ",
    "wbs_m406_pwm_compressor": "Ward-Beck M406 PWM Compressor",
    "wbs_m480_broadcast_limiter": "Ward-Beck M480 Broadcast Limiter",
    "wbs_m4141_power_summing": "Ward-Beck 4-141 Power Summing",
    "wbs_pod22_loudness_meter": "Ward-Beck POD22 Dual Loudness Meter",
    "wbs_master_channel_strip": "Ward-Beck Master Channel Strip",
    "wbs_m7880_intercom_panel": "Ward-Beck M7880 Intercom Panel & IFB Station",
    "wbs_m467_noise_gate": "Ward-Beck M467 Noise Gate & Edgewise Meter",
    "wbs_xtm4_test_meter": "Ward-Beck XTM-4 Extended Range Test Meter Monitor",
    "wbs_xtm51_surround_meter": "Ward-Beck XTM 5.1 Surround Test Meter",
    "wbs_r6400_crosspoint_matrix": "Ward-Beck R6400 Crosspoint Matrix Router",
    "wbs_m466_compressor_limiter": "Ward-Beck M466 Broadcast Compressor / Limiter",
    "wbs_m468_de_esser": "Ward-Beck M468 Precision De-Esser",
    "wbs_xtm32_matrix_meter": "Ward-Beck XTM-32 Precision Matrix Meter Bridge",
    "wbs_xtm64_matrix_meter": "Ward-Beck XTM-64 High-Density Matrix Meter Bridge"
}

def print_banner():
    print("=" * 76)
    print(" 🚀 WARD-BECK SYSTEMS (WBSps.ca) - BUILD & REAPER DEPLOYMENT ENGINE 🚀")
    print("=" * 76)
    print(f" Source Directory: {VST_SOURCE_DIR}")
    print(f" Build Directory:  {BUILD_DIR}")
    print(f" Target Host:      REAPER on Linux ({multiprocessing.cpu_count()} CPU cores)")
    print("=" * 76)

def find_reaper_binary():
    for candidate in REAPER_BINARIES:
        if candidate.exists() and candidate.is_file():
            return candidate
    which_reaper = shutil.which("reaper")
    if which_reaper:
        return Path(which_reaper)
    return None

def is_reaper_running():
    try:
        out = subprocess.check_output(["ps", "aux"], text=True)
        for line in out.splitlines():
            if "reaper" in line.lower() and "oom_reaper" not in line and "grep" not in line and "deploy" not in line:
                return True
    except Exception:
        pass
    return False

def sha256_file(filepath: Path) -> str:
    hasher = hashlib.sha256()
    with open(filepath, "rb") as f:
        while chunk := f.read(65536):
            hasher.update(chunk)
    return hasher.hexdigest()

def step1_configure_and_build(clean=False):
    print("\n📦 STEP 1: Configuring & Compiling DSP Engine & CLAP Plugins...")
    if clean and BUILD_DIR.exists():
        print(f"  Cleaning previous build at {BUILD_DIR}...")
        shutil.rmtree(BUILD_DIR)

    BUILD_DIR.mkdir(parents=True, exist_ok=True)

    cmake_args = [
        "cmake",
        "-B", str(BUILD_DIR),
        "-S", str(VST_SOURCE_DIR),
        "-DCMAKE_BUILD_TYPE=Release"
    ]
    print(f"  Configuring CMake (Release mode)...")
    res = subprocess.run(cmake_args)
    if res.returncode != 0:
        print("❌ CMake configuration failed!")
        sys.exit(1)

    cpu_count = multiprocessing.cpu_count()
    build_args = [
        "cmake",
        "--build", str(BUILD_DIR),
        "-j", str(cpu_count)
    ]
    print(f"  Compiling targets using {cpu_count} parallel threads...")
    res = subprocess.run(build_args)
    if res.returncode != 0:
        print("❌ Compilation failed!")
        sys.exit(1)

    print("  ✓ All DSP libraries, test harnesses, and CLAP plugins compiled successfully!")

def step2_run_verification_tests():
    print("\n🧪 STEP 2: Running Real-Time Multi-Module Verification Test...")
    test_exe = BUILD_DIR / "wbs_vst_suite_test"
    if not test_exe.exists():
        print(f"❌ Test executable not found: {test_exe}")
        sys.exit(1)

    res = subprocess.run([str(test_exe)])
    if res.returncode != 0:
        print("❌ Verification test failed! Deployment aborted.")
        sys.exit(1)
    print("  ✓ Real-time audio DSP, oversampling, and ballistics verified successfully!")

    # Run DMF-MXL Integration Pipeline Test
    mxl_test_exe = BUILD_DIR / "test_mxl_pipeline"
    if mxl_test_exe.exists():
        print("\n🌐 Running DMF-MXL Shared Memory & Futex Integration Test...")
        res_mxl = subprocess.run([str(mxl_test_exe)])
        if res_mxl.returncode != 0:
            print("❌ MXL Pipeline test failed! Deployment aborted.")
            sys.exit(1)
        print("  ✓ DMF-MXL Continuous Audio Flow producer, consumer, and micro-server verified successfully!")

def step3_deploy_plugins():
    print("\n🚚 STEP 3: Deploying Built Plugins to REAPER Plugin Directories...")

    # Ensure directories exist
    REAPER_CLAP_DIR.mkdir(parents=True, exist_ok=True)
    REAPER_VST_DIR.mkdir(parents=True, exist_ok=True)
    REAPER_VST3_DIR.mkdir(parents=True, exist_ok=True)
    REAPER_USERPLUGINS_DIR.mkdir(parents=True, exist_ok=True)

    deployed_count = 0

    for target in PLUGIN_TARGETS:
        clap_binary = BUILD_DIR / f"{target}.clap"
        if not clap_binary.exists():
            print(f"  ⚠️ Warning: {clap_binary.name} was not found in build directory.")
            continue

        title = PLUGIN_TITLES.get(target, target)

        # 1. ~/.clap/
        dest_clap = REAPER_CLAP_DIR / f"{target}.clap"
        shutil.copy2(clap_binary, dest_clap)

        # 2. ~/.vst/ (as standard Linux shared object)
        dest_vst = REAPER_VST_DIR / f"{target}.so"
        shutil.copy2(clap_binary, dest_vst)

        # 3. ~/.vst3/ (standard bundle structure)
        vst3_bundle_dir = REAPER_VST3_DIR / f"{target}.vst3" / "Contents" / "x86_64-linux"
        vst3_bundle_dir.mkdir(parents=True, exist_ok=True)
        dest_vst3_so = vst3_bundle_dir / f"{target}.so"
        shutil.copy2(clap_binary, dest_vst3_so)

        # 4. ~/.config/REAPER/UserPlugins/
        dest_userplugin = REAPER_USERPLUGINS_DIR / f"{target}.so"
        shutil.copy2(clap_binary, dest_userplugin)

        checksum = sha256_file(dest_clap)[:12]
        print(f"  ✓ Installed: [{target}.clap] -> {title}")
        print(f"      SHA256: {checksum}... | Deployed to ~/.clap, ~/.vst, ~/.vst3, and UserPlugins")
        deployed_count += 1

    # Deploy Standalone ALSA Executable & Interactive Shell
    standalone_bin = BUILD_DIR / "wbs_standalone"
    if standalone_bin.exists():
        dest_standalone = SCRIPT_DIR / "wbs_standalone"
        if dest_standalone.exists():
            dest_standalone.unlink()
        shutil.copy2(standalone_bin, dest_standalone)
        os.chmod(dest_standalone, 0o755)
        print(f"\n  ✓ Installed Standalone Application:")
        print(f"      {dest_standalone} (executable with native ALSA I/O + X11 GUI)")

    shell_bin = BUILD_DIR / "wbs_shell"
    if shell_bin.exists():
        dest_shell = SCRIPT_DIR / "wbs_shell"
        if dest_shell.exists():
            dest_shell.unlink()
        shutil.copy2(shell_bin, dest_shell)
        os.chmod(dest_shell, 0o755)
        root_shell = SCRIPT_DIR.parent / "wbs_shell"
        if root_shell.exists():
            root_shell.unlink()
        shutil.copy2(shell_bin, root_shell)
        try:
            shutil.copy2(shell_bin, root_shell)
            os.chmod(root_shell, 0o755)
        except Exception:
            pass
        print(f"  ✓ Installed Interactive Audio Shell (All Plugins + Sound Card I/O):")
        print(f"      {dest_shell}")
        print(f"      {root_shell}")

    mxl_bin = BUILD_DIR / "wbs_mxl_host"
    if mxl_bin.exists():
        dest_mxl = SCRIPT_DIR / "wbs_mxl_host"
        if dest_mxl.exists():
            dest_mxl.unlink()
        shutil.copy2(mxl_bin, dest_mxl)
        os.chmod(dest_mxl, 0o755)
        root_mxl = SCRIPT_DIR.parent / "wbs_mxl_host"
        if root_mxl.exists():
            root_mxl.unlink()
        try:
            shutil.copy2(mxl_bin, root_mxl)
            os.chmod(root_mxl, 0o755)
        except Exception:
            pass
        print(f"  ✓ Installed MXL DSP Micro-Server Host (Dynamic Media Facility):")
        print(f"      {dest_mxl}")
        print(f"      {root_mxl}")

    print(f"\n  ✓ Successfully deployed {deployed_count} plugin binaries, standalone app, interactive shell, and MXL host to all destinations.")

def step4_purge_cache_and_rescan():
    print("\n⚡ STEP 4: Purging Stale REAPER Cache & Dispatched Re-Scan...")

    reaper_bin = find_reaper_binary()
    running = is_reaper_running()

    print(f"  REAPER Binary:  {reaper_bin if reaper_bin else 'Not detected'}")
    print(f"  REAPER State:   {'RUNNING 🟢' if running else 'STOPPED ⚪'}")

    # Purge stale cache entries from REAPER INI files
    ini_files = [
        REAPER_CONFIG_DIR / "reaper-clap-linux-x86_64.ini",
        REAPER_CONFIG_DIR / "reaper-clap-x86_64.ini",
        REAPER_CONFIG_DIR / "reaper-vstplugins64.ini"
    ]

    for ini_path in ini_files:
        if not ini_path.exists():
            continue
        try:
            content = ini_path.read_text(encoding="utf-8", errors="ignore")
            lines = content.splitlines()
            filtered = [
                l for l in lines 
                if not any(k in l.lower() for k in ["wbs_", "ca.wbsps", "ward-beck", "ward_beck"])
            ]
            if len(lines) != len(filtered):
                ini_path.write_text("\n".join(filtered) + "\n", encoding="utf-8")
                purged_count = len(lines) - len(filtered)
                print(f"  ✓ Purged {purged_count} stale cache entries from {ini_path.name}")
        except Exception as e:
            print(f"  ⚠️ Note on {ini_path.name}: {e}")

    # Trigger rescan
    if reaper_bin and reaper_bin.exists():
        if running:
            print(f"  ⚡ REAPER is running: Dispatched Action ID {ACTION_CLEAR_RESCAN_VST} (Clear & Rescan)...")
            try:
                subprocess.run([str(reaper_bin), "-action", str(ACTION_CLEAR_RESCAN_VST)], timeout=4, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                print("  ✓ Clear cache & rescan action signal sent to active REAPER instance.")
            except Exception as e:
                print(f"  ⚠️ Action dispatch note: {e}")
        else:
            print("  ℹ️ REAPER is currently stopped. Cache has been purged, so REAPER will automatically")
            print("     rescan and register all new Ward-Beck plugins immediately on next launch.")

def step5_print_summary(reaper_bin):
    print("\n" + "=" * 76)
    print(" 🎉 WARD-BECK SYSTEMS PLUGINS READY FOR TESTING IN REAPER! 🎉")
    print("=" * 76)
    print(" Available Plugins in REAPER FX Browser:")
    for idx, target in enumerate(PLUGIN_TARGETS, 1):
        print(f"  {idx:2d}. {PLUGIN_TITLES[target]:<54} ({target}.clap)")
    print("-" * 76)
    print(" How to Test in REAPER:")
    print("  1. Launch REAPER:   " + (str(reaper_bin) if reaper_bin else "reaper"))
    print("  2. Create a track (Ctrl+T) and click the 'FX' button.")
    print("  3. In the FX filter search bar, type: 'Ward-Beck' or 'WBS'")
    print("  4. You can add the individual module (e.g. M402 EQ, M406 Comp, POD22 Meter)")
    print("     or load 'Ward-Beck Systems Complete Suite' to access all modules!")
    print("-" * 76)
    print(" 🌐 Live Parameter Telemetry Web Server:")
    print("  URL:   http://127.0.0.1:8030")
    print("  Run:   python3 \"build and deploy.py\" --web")
    print("  Docs:  http://127.0.0.1:8030/docs")
    print("=" * 76)

def main():
    parser = argparse.ArgumentParser(description="Ward-Beck Systems VST/CLAP Build & REAPER Deployer")
    parser.add_argument("--clean", action="store_true", help="Wipe build directory and rebuild from scratch")
    parser.add_argument("--test-only", action="store_true", help="Run verification DSP tests only")
    parser.add_argument("--rescan-only", action="store_true", help="Purge REAPER cache and trigger rescan only")
    parser.add_argument("--launch-reaper", action="store_true", help="Launch REAPER after successful deployment")
    parser.add_argument("--standalone", action="store_true", help="Launch the standalone audio application only (skips full build/deploy)")
    parser.add_argument("--no-standalone", "--no-launch", dest="no_standalone", action="store_true", help="Do not launch standalone audio application after deployment")
    parser.add_argument("--background", "-b", action="store_true", help="Launch standalone application in background (non-blocking)")
    parser.add_argument("--shell", action="store_true", help="Launch the interactive audio shell (real-time soundcard audio + all plugins rack)")
    parser.add_argument("--mxl", action="store_true", help="Launch the Ward-Beck MXL DSP Micro-Server Host (Dynamic Media Facility)")
    parser.add_argument("--domain", type=str, default="/dev/shm/mxl", help="MXL domain directory path (default: /dev/shm/mxl)")
    parser.add_argument("--in-flow", type=str, default="", help="Input MXL flow UUID to subscribe")
    parser.add_argument("--module", type=int, default=0, help="Initial module index (0-12) for standalone/MXL mode")
    parser.add_argument("--rack", action="store_true", help="Enable multi-module DSP rack mode in MXL host")
    parser.add_argument("--web", "--web-server", dest="web_server", action="store_true", help="Launch the live parameter telemetry web server")
    parser.add_argument("--port", type=int, default=8030, help="Web server HTTP/WS port (default: 8030)")
    args = parser.parse_args()

    print_banner()

    reaper_bin = find_reaper_binary()

    if args.mxl:
        mxl_path = SCRIPT_DIR / "wbs_mxl_host"
        if not mxl_path.exists():
            print("MXL Micro-Server Host executable not found; building first...")
            step1_configure_and_build(clean=args.clean)
            step3_deploy_plugins()

        print("\n🌐 Launching Ward-Beck MXL DSP Micro-Server Host...")
        cmd = [str(mxl_path), "--domain", args.domain, "--module", str(args.module)]
        if args.in_flow:
            cmd += ["--in-flow", args.in_flow]
        if args.rack:
            cmd += ["--rack"]
        subprocess.run(cmd)
        return

    if args.web_server:
        server_script = SCRIPT_DIR / "web" / "server.py"
        print(f"\n🌐 Starting Ward-Beck Systems Live Parameter Web Server on port {args.port}...")
        cmd = [sys.executable, str(server_script), "--port", str(args.port)]
        subprocess.run(cmd)
        return

    if args.shell:
        shell_path = SCRIPT_DIR / "wbs_shell"
        if not shell_path.exists():
            print("Interactive shell executable not found; building first...")
            step1_configure_and_build(clean=args.clean)
            step3_deploy_plugins()

        print("\n🎛️ Launching Ward-Beck Interactive Audio Shell...")
        cmd = [str(shell_path)]
        subprocess.run(cmd)
        return

    if args.standalone:
        standalone_path = SCRIPT_DIR / "wbs_standalone"
        if not standalone_path.exists():
            print("Standalone executable not found in deploy directory; building first...")
            step1_configure_and_build(clean=args.clean)
            step3_deploy_plugins()

        print(f"\n🎙️ Launching Ward-Beck Standalone Audio Application (Module #{args.module})...")
        cmd = [str(standalone_path), "--module", str(args.module)]
        subprocess.run(cmd)
        return

    if args.rescan_only:
        step4_purge_cache_and_rescan()
        return

    if args.test_only:
        step2_run_verification_tests()
        return

    # Full workflow
    step1_configure_and_build(clean=args.clean)
    step2_run_verification_tests()
    step3_deploy_plugins()
    step4_purge_cache_and_rescan()
    step5_print_summary(reaper_bin)

    if args.launch_reaper:
        if reaper_bin and reaper_bin.exists():
            print(f"\n🚀 Launching REAPER from {reaper_bin}...")
            subprocess.Popen([str(reaper_bin)])
        else:
            print("❌ Cannot launch REAPER: executable not found.")

    if not args.no_standalone:
        standalone_path = SCRIPT_DIR / "wbs_standalone"
        if not standalone_path.exists():
            standalone_path = BUILD_DIR / "wbs_standalone"

        if standalone_path.exists():
            has_display = bool(os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY"))
            if has_display:
                print(f"\n🎙️ Launching Ward-Beck Standalone Audio Application (Module #{args.module})...")
                cmd = [str(standalone_path), "--module", str(args.module)]
                if args.background:
                    proc = subprocess.Popen(cmd)
                    print(f"  ✓ Standalone application launched in background (PID: {proc.pid}).")
                else:
                    try:
                        subprocess.run(cmd)
                    except KeyboardInterrupt:
                        print("\nStandalone application closed.")
            else:
                print("\nℹ️ Headless environment detected (no DISPLAY); skipping automatic GUI standalone launch.")
                print(f"   To run headlessly, use the MXL micro-server: python3 \"build and deploy.py\" --mxl")
        else:
            print(f"\n⚠️ Standalone application binary not found at {standalone_path}.")

if __name__ == "__main__":
    main()
