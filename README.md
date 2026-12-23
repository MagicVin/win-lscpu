# CPU Features Detector

A lightweight Windows command-line utility written in C to detect and report CPU capabilities using the CPUID instruction and XGETBV.

The project is designed to identify CPU vendor information, processor family/model, supported instruction sets, and operating-system support for extended processor states.

## Features

- **CPU Identification**
  - CPU vendor and brand name
  - CPU family, model, and stepping
  - Logical processor count

- **Instruction Set Detection**
  - SSE, SSE2, SSE3, SSSE3
  - SSE4.1, SSE4.2
  - AES, SHA
  - AVX, AVX2, FMA
  - BMI1, BMI2
  - AVX-512F, AVX-512DQ, AVX-512CD
  - AVX-512BW, AVX-512VL
  - VAES, VPCLMULQDQ

- **Extended Processor State Support**
  - XSAVE and OSXSAVE
  - XSAVES
  - XCR0 register detection
  - AVX and AVX-512 OS state support

- **CPU Feature Usability**
  - Distinguishes hardware-supported features from features that are usable by the operating system.
  - Checks the relevant XCR0 state components before reporting AVX-family features as usable.

## Requirements

- Windows 10 or Windows 11
- Microsoft Visual C++ (MSVC) compiler
- Windows SDK
- x64 build environment

The source code uses MSVC intrinsics, including `__cpuid`, `__cpuidex`, and `_xgetbv`.

## Build

### 1. Install the Build Environment

Install Visual Studio Community with the following workload:

- Desktop development with C++

Ensure that the MSVC x64/x86 build tools and Windows SDK are installed.

### 2. Open the MSVC Developer Command Prompt

Open **x64 Native Tools Command Prompt for VS** from the Windows Start menu.

This initializes the required compiler and linker environment variables.

### 3. Compile

Navigate to the project directory:

```cmd
cd /d E:\lscpu
```

Compile the source code:

```cmd
cl /nologo /W4 /O2 /TC /MT lscpu.c /Fe:lscpu.exe
```

Compiler options:

| Option | Description |
|---|---|
| `/nologo` | Suppress the compiler startup banner |
| `/W4` | Enable a high warning level |
| `/O2` | Optimize for speed |
| `/TC` | Compile the source file as C |
| `/MT` | Link the static multithreaded C runtime |
| `/Fe:` | Specify the output executable name |

The generated executable is:

```text
lscpu.exe
```

## Usage

Run the executable from the command prompt:

```cmd
lscpu.exe
```

The program prints CPU identification information, supported instruction sets, and extended processor state information.

## Notes

- CPU instruction-set support is determined using CPUID.
- AVX-family usability also depends on operating-system support for saving and restoring extended processor states.
- XSAVES support is detected separately from XSAVE.
- Results may vary depending on the CPU model, firmware configuration, and operating-system support.
- This utility is intended for CPU capability inspection and does not benchmark processor performance.
