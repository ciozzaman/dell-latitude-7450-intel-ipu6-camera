# Local kernel changes

This document records the local source modifications in the working
kernel tree, compared with the Ubuntu HWE 7.0.0-44 source tree.

The corresponding patch is:

`patches/kernel-local-diagnostics.patch`

It is intended to be applied to the matching Ubuntu HWE 7.0.0-44
source tree, not to an arbitrary upstream Linux release.

## 1. USBIO diagnostic logging

File: `drivers/usb/misc/usbio.c`

Local changes:
- Log the USBIO error response header, actual transfer length and
  bounded payload when the device reports an error.
- Log I2C descriptor indices, firmware IDs and capabilities.
- Log the ACPI child selected during USBIO device binding.

These changes improve diagnosis of USBIO, I2C and ACPI enumeration.
They do not change the normal successful transfer path.

## 2. ACPI debugger diagnostic

Files:
- `drivers/acpi/acpica/dbinput.c`
- `drivers/acpi/acpica/dbtest.c`

The `TEST` debugger command is made available outside the
`ACPI_APPLICATION` conditional block.

The local implementation adds an `L1A0` test which:
- Looks up the GNVS `L1A0` field.
- Checks that it is a valid ACPI RegionField.
- Restricts access to the expected SystemMemory region and field
  metadata.
- Reads the field without writing to it.
- Runs automatically through a late initcall and logs the result.

The diagnostic was observed to report `L1A0 = 0x0010` on the
tested Latitude 7450.

Important: this is a local diagnostic modification, not an upstream
ACPI fix. It also changes the available ACPI debugger TEST subcommands;
the original OBJECTS and PREDEFINED entries are removed from the
local test table. Do not treat this as a general-purpose ACPI debugger
patch or assume it is suitable for production kernels.

## 3. IPU6 PSYS build inclusion

File: `drivers/media/pci/intel/ipu6/Makefile`

The local change adds:

`obj-$(CONFIG_VIDEO_INTEL_IPU6) += psys/`

This includes the PSYS subdirectory in the IPU6 build when the
IPU6 configuration is enabled.

The presence of the PSYS module in the resulting kernel does not,
by itself, establish that PSYS is required for video capture.

## 4. Relationship to Ubuntu source changes

These local changes are separate from fixes already present in the
Ubuntu HWE 7.0.0-44 source package.

In particular, the Ubuntu source already contains changes to:
- USBIO receive-buffer length validation and response validation.
- USBIO disconnect list handling.
- GPIO USBIO ACPI device matching.
- IPU6 DWC PHY frequency-range selection.
- IPU6 asynchronous notifier cleanup.
- IPU6 auxiliary-device data lifetime handling.

Those Ubuntu changes are not reproduced in the local patch.

## 5. Reproducibility

From the root of the matching Ubuntu kernel source tree:

```bash
patch --dry-run -p1 < /path/to/kernel-local-diagnostics.patch
patch -p1 < /path/to/kernel-local-diagnostics.patch


```

## 6. Interpretation and limitations

This patch is a record of differences between the inspected local
kernel source tree and the matching Ubuntu HWE source baseline.
It is not a ready-made camera fix and is not evidence that each
change is needed to make the camera work.

In particular:

- USBIO logging improves observability; it does not demonstrate
  that USB transfers were repaired.
- The `L1A0` diagnostic is an investigative, read-only addition.
  The observed value `0x0010` does not prove that the field caused
  the camera failure.
- Adding `psys/` to the IPU6 Makefile changes which code is built.
  The presence of the PSYS module does not prove that PSYS is
  required for the video-capture path.
- Ubuntu HWE changes described above are part of the baseline and
  are not local changes represented by this patch.

Treat this patch as a provenance and reproducibility record.
Review it against the exact source version before applying it to
another kernel tree. Do not apply it to a running system merely
because the documented camera configuration works.
