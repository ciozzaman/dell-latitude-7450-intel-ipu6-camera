# Porting the Dell Latitude 7450 IPU6 Camera Setup to Newer Ubuntu and Kernel Versions

## Purpose

This document records the kernel-source investigation and integration work
used to get the internal OV02E10 camera working on a Dell Latitude 7450.

Its purpose is to make future upgrades easier, including migrations to
Ubuntu 26.04 and later releases.

It is a porting and verification procedure, not a promise that the current
implementation will work unchanged on a newer kernel.

The central rule is:

**Inspect the target kernel first. Reapply only changes that are still
missing and still required. Never blindly replay the historical changes.**

## 1. Reference hardware and working configuration

The configuration documented by this project was tested on:

- Laptop: Dell Latitude 7450
- Intel IPU6EPMTL PCI ID: `8086:7d19`
- Camera sensor: OV02E10, ACPI identifier `OVTI02E1:00`
- USBIO bridge: USB ID `2ac1:20c9`
- Operating system: Ubuntu 24.04.5 LTS
- Custom kernel: `7.0.14-l1a0b5`
- Secure Boot: enabled

The working image-capture pipeline is:

`OV02E10 -> Intel IPU6EPMTL / Camera HAL -> icamerasrc -> v4l2-relayd -> v4l2loopback -> PipeWire`

The camera is exposed to desktop applications as `Intel MIPI Camera`,
with 1920x1080 at 30 fps verified after reboot.

This is a device-specific result. It must not be interpreted as proof that
the same changes are necessary for every IPU6 laptop or every Ubuntu release.

## 2. Historical source trees used for the investigation

The original Ubuntu source tree was:

`~/acpi-camera/linux-hwe-7.0-7.0.0`

The customised source tree was:

`~/acpi-camera/noble-source/linux-hwe-7.0-7.0.0`

Both trees reported kernel version 7.0.14 in their Makefiles.

The Ubuntu changelog identified the source packages as:

- `linux (7.0.0-44.44) resolute`
- `linux-hwe-7.0 (7.0.0-44.44~24.04.1) noble`

The customised source tree also contained the local upstream package entry
`linux-upstream (7.0.14-1) noble`.

The customised `.config` matched the installed kernel configuration
`/boot/config-7.0.14-l1a0b5`.

SHA-256:

`746b1521e6cef7eb1b1429c88f8194ad0baf4bdf7c44e00ab053cc79e1eddbe1`

Relevant configuration options included:

```text
CONFIG_USB_USBIO=m
CONFIG_I2C_USBIO=m
CONFIG_GPIO_USBIO=m
CONFIG_VIDEO_INTEL_IPU6=m
CONFIG_VIDEO_OV02E10=m
CONFIG_INTEL_SKL_INT3472=m
CONFIG_IPU_BRIDGE=m
```

These are reference values from the tested configuration. A future kernel
may use different options, dependencies, names or driver arrangements.
Check the target kernel's Kconfig files before reusing them.

## 3. Classification of the historical source changes

The source comparison identified the following differences.

| Source file or directory | Historical difference | Classification |
|---|---|---|
| `drivers/media/pci/intel/ipu6/psys/` | Intel PSYS source imported | Driver integration |
| `include/uapi/linux/ipu-psys.h` | Intel PSYS UAPI header imported | Driver integration |
| `drivers/media/pci/intel/ipu6/Makefile` | Added `obj-$(CONFIG_VIDEO_INTEL_IPU6) += psys/` | Build integration |
| `drivers/usb/misc/usbio.c` | Additional diagnostic logging | Diagnostic only |
| `drivers/i2c/busses/i2c-usbio.c` | Additional diagnostic logging | Diagnostic only |
| `drivers/gpio/gpio-usbio.c` | No source difference found | Unmodified |
| `drivers/media/i2c/ov02e10.c` | No source difference found | Unmodified |

The USBIO and I2C-USBIO changes add diagnostic messages. They do not
constitute demonstrated functional fixes for USBIO, ACPI binding or I2C
communication.

The OV02E10 driver itself was identical in the compared source trees.

Do not describe the diagnostic logging patches as required camera fixes.

## 4. Intel PSYS source provenance

The PSYS implementation was imported from:

`https://github.com/intel/ipu6-drivers`

The exact locally verified source commit was:

`e52f5e8f1da6aac7063358ec85514d603e51e44e`

Commit title:

`Merge pull request #468 from mishrasaras/fix-ipu6-oob-and-mutex`

Commit date recorded locally:

`2026-11-04 11:33:31 +0530`

The following files were compared between the Intel repository and the
customised Ubuntu source tree. Their SHA-256 hashes matched exactly:

- `drivers/media/pci/intel/ipu6/psys/ipu6-psys.c`
- `drivers/media/pci/intel/ipu6/psys/ipu-psys.c`
- `drivers/media/pci/intel/ipu6/psys/ipu-psys.h`
- `drivers/media/pci/intel/ipu6/psys/Makefile`
- `include/uapi/linux/ipu-psys.h`

A complete comparison of the tracked PSYS source files also found no
missing or different files.

The Intel PSYS Makefile and source files were therefore imported without
source modifications in the compared tree.

The Ubuntu IPU6 Makefile did not originally include the PSYS subdirectory.
The customised tree added:

```make
obj-$(CONFIG_VIDEO_INTEL_IPU6) += psys/
```

The Intel repository's own IPU6 Makefile also contained this inclusion.

### Important limitation

The PSYS module was observed loaded on the working system. This does not
prove that PSYS is required for ordinary image capture. The camera capture
pipeline uses the IPU6 ISYS path, and the necessity of PSYS for this
particular webcam setup has not been established experimentally.

Do not remove PSYS from a working system merely on the basis of this
observation. Equally, do not assume that PSYS must always be imported into
future kernels.

## 5. Preserved historical patches

The repository contains these patch files:

| Patch | Purpose | Classification |
|---|---|---|
| `kernel-patches/0001-usbio-diagnostic-logging.patch` | Extra USBIO error and ACPI/I2C descriptor logging | Diagnostic |
| `kernel-patches/0002-i2c-usbio-diagnostic-logging.patch` | Extra I2C-USBIO configuration logging | Diagnostic |
| `kernel-patches/0003-ipu6-enable-psys.patch` | Adds PSYS to the IPU6 Makefile | Build integration |

These patches were generated from the original Ubuntu source tree and
the customised source tree.

Their recorded SHA-256 hashes are:

```text
650f6ee287329e3e70a5408a214a4570147fb45815eafd907a07eab5aa66e5c4  0001-usbio-diagnostic-logging.patch
51924334ecc4fa1885c5b8fdbee4bc1511d382d905abdd3d64ba9ea2ff721128  0002-i2c-usbio-diagnostic-logging.patch
388ab79870b1fdfbc519a8f96f69fde6cbe066322dcca7a9baec7187608f8fe1  0003-ipu6-enable-psys.patch
```

All three patches passed `patch --dry-run -p1` against the original
Ubuntu source tree used during this investigation.

The dry-run verification proves applicability to that historical source
tree only. It does not prove applicability to a newer kernel.

## 6. Procedure for a future Ubuntu or kernel upgrade

### Step 1: Identify the exact target kernel

Record:

- Ubuntu release and package version;
- kernel version and flavour (generic, OEM, HWE or other);
- source package version;
- source repository or archive URL;
- architecture;
- relevant installed kernel configuration.

Do not assume that a newer Ubuntu release uses the same source layout,
driver versions or build system as Ubuntu 24.04.

Keep the original target source tree unchanged. Use a separate working
copy for any porting changes.

### Step 2: Check whether the required drivers are already present

Inspect the target source tree before importing anything.

Check for:

- USBIO support;
- I2C-USBIO support;
- GPIO-USBIO support;
- the IPU6 platform driver and ISYS implementation;
- the OV02E10 sensor driver;
- INT3472 support;
- IPU6 bridge support;
- the PSYS directory, source files, UAPI header and Makefile integration.

Search by both filenames and relevant Kconfig symbols. Names and directory
layouts can change between kernel versions.

If a driver or integration is already present, determine whether it is
functionally equivalent before considering an import.

Do not overwrite a newer upstream implementation with an older copy.

### Step 3: Check PSYS before importing it

If PSYS is absent and there is evidence that it is needed, use the Intel
repository as a source reference.

Historical reference:

`https://github.com/intel/ipu6-drivers`

Historical commit:

`e52f5e8f1da6aac7063358ec85514d603e51e44e`

For a future port, first inspect the target kernel's existing IPU6 code,
Kconfig, Makefiles, headers and compatibility interfaces.

The historical Intel commit is a provenance reference, not a guarantee
that its code is compatible with a future kernel.

If importing is justified:

1. Obtain the exact Intel source revision.
2. Review the PSYS source and UAPI header.
3. Compare them with any PSYS implementation already in the target tree.
4. Integrate the required source files and Makefile entries.
5. Adapt compatibility code only where the target kernel requires it.
6. Review licensing, dependencies and build integration.
7. Record every adaptation as a separate patch.

Do not replace the target kernel's entire IPU6 directory with the Intel
repository's directory. The Intel driver tree and Ubuntu kernel tree have
different surrounding code and may have diverged.

### Step 4: Review the historical patches individually

The patches in `kernel-patches/` have different purposes.

- `0001` and `0002` are diagnostic logging only. Apply them only when
  equivalent diagnostics are still needed and the source context matches.
- `0003` adds the PSYS subdirectory to the IPU6 Makefile. Apply it only
  if PSYS has been integrated and the target Makefile does not already
  include it.

Before applying any patch to a new source tree, run a dry-run first:

```bash
patch --dry-run -p1 -d /path/to/target-kernel-source \
  < /path/to/repository/docs/kernel-patches/0001-usbio-diagnostic-logging.patch
```

Repeat for the other patches only when appropriate.

A successful dry-run is necessary but not sufficient: inspect the
resulting changes and verify that they still make sense in the new source.

Never force a patch through rejected or offset hunks without understanding
the differences.

### Step 5: Review kernel configuration

Compare the target kernel's configuration options with the historical
reference in section 2.

Check the target kernel's Kconfig definitions and dependencies. Do not
blindly copy the old `.config` or assume that every option still exists.

In particular, verify the configuration for USBIO, I2C-USBIO, GPIO-USBIO,
IPU6, OV02E10, INT3472 and IPU bridge support.

Determine whether each component should be built into the kernel (`=y`)
or as a module (`=m`) according to the target kernel's architecture and
packaging.

### Step 6: Build and install in a controlled way

Use the target Ubuntu kernel's documented packaging and build procedure.
Ubuntu kernel packages may require packaging-specific configuration,
patches, ABI handling and build steps.

Do not assume that a generic upstream kernel build procedure is a
drop-in replacement for Ubuntu's kernel packaging workflow.

Before installation:

- preserve a known-working kernel as a fallback;
- retain the matching kernel configuration;
- ensure all required modules are built;
- check module dependencies and symbol versions;
- sign modules if required by Secure Boot;
- enrol and verify the signing key as appropriate;
- verify that the bootloader retains a working fallback entry.

Do not remove the existing working kernel until the new one has been
tested successfully.

### Step 7: Validate the complete camera pipeline

A successful kernel build is not proof that the camera works.

Verify the relevant hardware and software layers independently:

1. IPU6 PCI device detection.
2. ACPI enumeration and INT3472 binding.
3. USBIO bridge detection and communication.
4. I2C bus and sensor detection.
5. OV02E10 driver binding.
6. IPU6 ISYS device and media pipeline.
7. Intel Camera HAL and `icamerasrc`.
8. `v4l2-relayd` and `v4l2loopback`.
9. PipeWire and desktop camera applications.

Test image capture at the expected resolution and frame rate.
Test after a reboot, not only in the current session.
If Secure Boot is enabled, verify that the new modules load correctly
under Secure Boot.

Keep diagnostic evidence, kernel logs, configuration files and exact
package versions for each successful port.

## 7. Keep kernel and userspace changes separate

The working camera setup depends on more than kernel source changes.

The project also documents userspace components and workarounds, including:

- Intel Camera HAL and its AIQB configuration;
- `icamerasrc`;
- `v4l2-relayd`;
- `v4l2loopback`;
- the temporal noise-reduction workaround (`libnr-off.so`);
- the GNOME Snapshot source and PipeWire-copy workarounds.

These components must be checked separately when upgrading Ubuntu.
A working kernel does not guarantee that the matching userspace stack
or camera application will continue to work.

The `libnr-off.so` workaround is specific to the tested Camera HAL
implementation. It does not modify the AIQB calibration profile and
must not be treated as a general IPU6 fix.

## 8. Record every future port

For each new Ubuntu/kernel version, record:

- Ubuntu release and kernel package version;
- source repository and exact source revision;
- original and modified files;
- patches applied, skipped or adapted;
- configuration differences;
- build and module-signing results;
- Secure Boot status;
- camera tests and results;
- unresolved issues and limitations.

Keep new changes separate from the historical patches. Do not silently
rewrite the original investigation record.

## 9. What this investigation does and does not establish

Established:

- The tested Dell Latitude 7450 camera configuration works on the
  documented Ubuntu 24.04.5 and custom kernel setup.
- The historical PSYS files were compared against the exact local Intel
  repository revision recorded above.
- The tracked PSYS files compared equal.
- The historical IPU6 Makefile integration was identified.
- USBIO and I2C-USBIO source changes were diagnostic logging additions.
- The GPIO-USBIO and OV02E10 source files were unchanged in the comparison.
- The three historical patches passed dry-run checks against the original
  Ubuntu source tree.

Not established:

- That PSYS is essential for image capture on this laptop.
- That the historical Intel PSYS commit will compile unchanged on future
  kernels.
- That these changes fix every Dell Latitude 7450 or IPU6 camera.
- That the setup works on Ubuntu 26.04 or any later release without
  further investigation.
- That the diagnostic logging changes fix the underlying USBIO or ACPI
  behaviour.
- That the userspace workarounds are suitable for every Camera HAL version.

## 10. AI assistance and verification

ChatGPT was used extensively to assist with source investigation,
comparison, patch preparation, troubleshooting and documentation.

The hardware tests, terminal commands and verification were carried out
on the author's Dell Latitude 7450. The repository records the observed
results and the limitations of the investigation.

AI assistance does not replace independent review, reproducible tests
or verification on other hardware.

## Related project documentation

See the repository README and the other documents under `docs/` for the
hardware investigation, working userspace pipeline, kernel changes,
diagnostic results, workaround implementation and GNOME Snapshot changes.
