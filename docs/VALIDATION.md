# Validation and evidence notes

This file separates observations from interpretation.

## Confirmed on the tested machine

- Ubuntu 24.04.5 LTS, kernel `7.0.14-l1a0b5`.
- Secure Boot enabled.
- Custom kernel modules reported matching vermagic and the locally enrolled MOK signer.
- USBIO bridge and I2C child driver modules loaded.
- OV02E10 / IPU6 camera path produced video through `icamerasrc`.
- `v4l2-relayd@default.service` enabled and active.
- `/dev/video0` exposed as `Intel MIPI Camera`.
- Relay output configured as NV12, 1920×1080, 30 fps.
- NR-OFF shim emitted its confirmation message in the relay journal.
- Snapshot was rebuilt from local source and repeatedly switched between Intel and LifeCam devices after the two local Aperture changes and PipeWire shim.
- The working state was checked after reboot.

## Observations that are not established root causes

- Earlier OV02E10 probe attempts returned `-121` on I2C register access.
- ACPI GPIO/dependency warnings appeared during investigation.
- GNVS `L1A0` was read as `0x0010` by a guarded, read-only diagnostic.
- PSYS was loaded, but no evidence established that it is needed for this capture pipeline.
- USBIO/I2C source changes added logging; they were not shown to alter transfer behavior.

## Reproducibility limits

The exact source trees, local build options, firmware, Camera HAL, MOK, GRUB configuration, package versions and device state matter. The repository records the known working settings, but does not include proprietary HAL binaries, firmware blobs, the complete kernel source tree, or the user's signing key.
