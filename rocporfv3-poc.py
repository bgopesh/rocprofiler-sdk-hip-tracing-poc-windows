#!/usr/bin/env python3
"""
ROCProfiler HIP Tracing POC (rocporfv3-poc) - Windows Version

A proof-of-concept tool for tracing HIP applications on Windows.
Modeled after the Linux rocprofv3 implementation.

Usage:
    rocporfv3-poc.py --hip-trace -- <hip_application> [args...]
    rocporfv3-poc.py --hip-trace -o output.csv -- myapp.exe
    rocporfv3-poc.py --stats --hip-trace -- myapp.exe

Examples:
    # Trace the test application
    python rocporfv3-poc.py --hip-trace -- build/test-hip-app/Release/test-hip-app.exe

    # Trace with custom output file
    python rocporfv3-poc.py --hip-trace -o my_trace.csv -- myapp.exe

    # Trace with statistics
    python rocporfv3-poc.py --stats --hip-trace -- myapp.exe
"""

import os
import sys
import subprocess
import argparse
import csv
from pathlib import Path


class Config:
    """Configuration singleton for build paths"""
    script_dir = Path(__file__).parent
    build_dir = script_dir / "build" / "test-hip-app" / "Release"

    @classmethod
    def get_tracer_dll(cls):
        """Get path to mock-sdk-tracer.dll"""
        tracer_path = cls.build_dir / "mock-sdk-tracer.dll"
        if not tracer_path.exists():
            # Try to find in any Release directory
            for dll_path in cls.script_dir.glob("build/**/Release/mock-sdk-tracer.dll"):
                return str(dll_path)
        return str(tracer_path)


def parse_arguments():
    """
    Parse command line arguments.
    Modeled after rocprofv3.py argument parsing.
    """
    parser = argparse.ArgumentParser(
        prog="rocporfv3-poc",
        description="ROCProfiler HIP Tracing POC - Windows Version",
        epilog="Use '--' to separate rocporfv3-poc arguments from application arguments",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )

    # I/O Options
    io_group = parser.add_argument_group("I/O Options")
    io_group.add_argument(
        "-o", "--output-file",
        type=str,
        default="hip_trace_output.csv",
        help="Output CSV file name (default: hip_trace_output.csv)"
    )

    # Tracing Options
    trace_group = parser.add_argument_group("Tracing Options")
    trace_group.add_argument(
        "--hip-trace",
        action="store_true",
        help="Enable HIP API tracing"
    )
    trace_group.add_argument(
        "--kernel-trace",
        action="store_true",
        help="Enable kernel dispatch tracing (placeholder for POC)"
    )
    trace_group.add_argument(
        "--memory-copy-trace",
        action="store_true",
        help="Enable memory copy tracing (placeholder for POC)"
    )


    # Advanced Options
    advanced_group = parser.add_argument_group("Advanced Options")
    advanced_group.add_argument(
        "--verbose", "-v",
        action="store_true",
        help="Enable verbose output"
    )
    advanced_group.add_argument(
        "--test-mode",
        action="store_true",
        help="Run the built-in test application (for testing)"
    )

    # Parse known args (before --) and application args (after --)
    args, remaining = parser.parse_known_args()

    # Split rocporfv3-poc args from application args at "--"
    app_args = []
    rocp_args = remaining[:]

    for idx, arg in enumerate(remaining):
        if arg == "--":
            rocp_args = remaining[0:idx]
            app_args = remaining[(idx + 1):]
            break

    # Re-parse with only rocporfv3-poc args
    if rocp_args:
        parser.print_help()
        print(f"\n[ERROR] Unknown arguments before '--': {rocp_args}")
        sys.exit(1)

    # Validate application arguments
    if not app_args and not args.test_mode:
        parser.print_help()
        print("\n[ERROR] No application specified. Use '--' followed by application path.")
        print("\nExamples:")
        print("  rocporfv3-poc.py --hip-trace -- myapp.exe")
        print("  rocporfv3-poc.py --test-mode  # Run built-in test")
        sys.exit(1)

    return args, app_args


def setup_environment(args):
    """
    Set up environment variables for tracing.
    Modeled after rocprofv3.py update_env() function.
    """
    # Determine output path
    output_file = args.output_file
    output_path = os.getcwd()

    # Get tracer DLL path
    tracer_dll = Config.get_tracer_dll()
    if not Path(tracer_dll).exists():
        print(f"[ERROR] Tracer DLL not found: {tracer_dll}")
        print("Please build the project first.")
        return False

    # Build environment dictionary (inherit current environment)
    app_env = os.environ.copy()

    # Core rocprofiler-register environment variables
    app_env["ROCPROFILER_REGISTER_LIBRARY"] = tracer_dll
    app_env["ROCPROFILER_REGISTER_VERBOSE"] = "1" if args.verbose else "0"

    # Output configuration
    app_env["ROCPROFILER_OUTPUT_FILE"] = output_file

    # Tracing flags (for future expansion)
    if args.hip_trace:
        app_env["ROCPROF_HIP_RUNTIME_TRACE"] = "1"
        app_env["ROCPROF_HIP_COMPILER_TRACE"] = "1"

    if args.kernel_trace:
        app_env["ROCPROF_KERNEL_TRACE"] = "1"

    if args.memory_copy_trace:
        app_env["ROCPROF_MEMORY_COPY_TRACE"] = "1"


    # Add build directory to PATH so DLLs can be found
    build_dir = str(Config.build_dir)
    app_env["PATH"] = build_dir + os.pathsep + app_env.get("PATH", "")

    return app_env


def run_application(app_args, app_env, verbose=False):
    """
    Run the target application with tracing enabled.
    Modeled after rocprofv3.py run() function.
    """
    if verbose:
        print(f"\n[rocporfv3-poc] Launching application: {' '.join(app_args)}")
        print(f"[rocporfv3-poc] Working directory: {os.getcwd()}")
        print(f"[rocporfv3-poc] Tracing enabled")
        print()

    try:
        # Use subprocess.run() with the prepared environment
        # (Windows equivalent of os.execvpe on Linux)
        result = subprocess.run(
            app_args,
            env=app_env,
            check=False  # Don't raise on non-zero exit
        )

        return result.returncode

    except FileNotFoundError:
        print(f"\n[ERROR] Application not found: {app_args[0]}")
        print("Please check the path and try again.")
        return 1
    except Exception as e:
        print(f"\n[ERROR] Failed to run application: {e}")
        import traceback
        traceback.print_exc()
        return 1


def check_csv_output(csv_path):
    """Check if CSV trace output was generated"""
    if not os.path.exists(csv_path):
        print(f"\n[WARNING] CSV output file not found: {csv_path}")
        print("Tracing may not have been enabled or application did not use HIP APIs.")
        return False

    try:
        with open(csv_path, 'r') as f:
            reader = csv.DictReader(f)
            rows = list(reader)

            if len(rows) == 0:
                print(f"\n[WARNING] CSV file is empty: {csv_path}")
                return False

        print(f"\n[rocporfv3-poc] Trace output: {os.path.abspath(csv_path)}")
        print(f"[rocporfv3-poc] Total API calls captured: {len(rows)}")
        return True

    except Exception as e:
        print(f"\n[ERROR] Failed to read CSV: {e}")
        return False


def main():
    """Main entry point"""
    print("=" * 80)
    print("           ROCProfiler HIP Tracing POC (rocporfv3-poc)")
    print("=" * 80)

    # Parse arguments
    args, app_args = parse_arguments()

    # Handle test mode
    if args.test_mode:
        test_exe = Config.build_dir / "test-hip-app.exe"
        if not test_exe.exists():
            print(f"\n[ERROR] Test application not found: {test_exe}")
            print("Please build the project first.")
            return 1
        app_args = [str(test_exe)]
        print(f"\n[TEST MODE] Running built-in test application")

    # Validate tracing is enabled
    if not args.hip_trace:
        print("\n[WARNING] No tracing options enabled.")
        print("Use --hip-trace to enable HIP API tracing.")
        print("Running application without tracing...\n")

    # Setup environment
    app_env = setup_environment(args)
    if not app_env:
        return 1

    if args.verbose:
        print("\n[rocporfv3-poc] Environment Configuration:")
        for key in sorted([k for k in app_env.keys() if k.startswith("ROCPROF")]):
            print(f"  {key} = {app_env[key]}")
        print()

    # Determine output CSV path
    csv_path = args.output_file

    # Run application
    print(f"[rocporfv3-poc] Running: {' '.join(app_args)}")
    print("=" * 80)
    print()

    exit_code = run_application(app_args, app_env, verbose=args.verbose)

    print()
    print("=" * 80)
    print(f"[rocporfv3-poc] Application exited with code: {exit_code}")
    print("=" * 80)

    # Check output if tracing was enabled
    if args.hip_trace:
        if check_csv_output(csv_path):
            print(f"\n[SUCCESS] Tracing completed successfully!")
            print(f"Output: {os.path.abspath(csv_path)}")
        else:
            print(f"\n[WARNING] Tracing output not available")

    return exit_code


if __name__ == "__main__":
    sys.exit(main())
