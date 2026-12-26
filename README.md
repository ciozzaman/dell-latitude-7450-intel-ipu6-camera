# Dell Latitude 7450: Intel IPU6EPMTL Camera on Ubuntu 24.04

**Status:** Working configuration verified by the system owner after reboot, with Secure Boot enabled.  
**Hardware scope:** Dell Latitude 7450, Intel IPU6EPMTL camera pipeline, OV02E10 sensor, and SLS Lattice USBIO bridge.  
**Software scope:** Ubuntu 24.04.5 LTS (Noble), custom kernel `7.0.14-l1a0b5`, Intel `icamerasrc`, `v4l2-relayd`, `v4l2loopback`, PipeWire, and a locally rebuilt GNOME Snapshot application.

This repository documents one working configuration on one specific laptop. It is not a claim that the same kernel build or workarounds are required on every IPU6 laptop.

## The problem this repository addresses

The Dell Latitude 7450 has an internal MIPI webcam based on the
Intel IPU6EPMTL platform and an OV02E10 image sensor, connected
through an SLS Lattice USBIO bridge.

On the Ubuntu installation investigated here, the physical camera
hardware was present but was not initially available as a working
camera in normal desktop applications.

**A camera that is not listed by the desktop, that has no usable
`/dev/video` device, or that produces a black image is not
necessarily missing or defective hardware.** The IPU6 camera
requires a complete kernel, firmware and userspace software pipeline
before ordinary applications can use it.

On the tested Dell Latitude 7450, we brought the internal camera
into operation by configuring and integrating the relevant components:

- Lattice USBIO bridge and its GPIO/I2C connections.
- OV02E10 sensor and Intel IPU6 camera drivers.
- Intel Camera HAL and `icamerasrc`.
- GStreamer and `v4l2-relayd`.
- `v4l2loopback` and PipeWire, exposing the camera to ordinary
  Linux applications.
- Additional application-specific workarounds for GNOME Snapshot.

The verified video path is:

`OV02E10 → Intel IPU6EPMTL / Camera HAL → icamerasrc →
v4l2-relayd → v4l2loopback → PipeWire / V4L2 applications`

**Result:** the internal camera is exposed as `Intel MIPI Camera`
at `/dev/video0`. Video capture was verified at 1920×1080 and
30 fps, including after reboot on the documented machine.

This repository records the hardware identification, kernel and
driver investigation, USBIO and ACPI diagnostics, Camera HAL
workarounds, GStreamer/PipeWire integration, GNOME Snapshot
modifications, helper code and validation procedures. It is intended
to help other Latitude 7450 owners investigate and reproduce the result.

The tested configuration is specific to one Dell Latitude 7450
running Ubuntu 24.04.5 LTS. It is not a universal installer,
and not every modification described here will necessarily be
required on another machine. It is not an official Dell or Ubuntu
solution. Read the hardware scope, caveats, patch provenance and
verification notes before applying any changes.

Common search terms:
- Dell Latitude 7450 webcam not detected Linux
- Dell Latitude 7450 internal camera not working Ubuntu
- Dell Latitude 7450 MIPI camera Linux
- Intel IPU6 camera not detected Ubuntu 24.04
- Intel IPU6EPMTL webcam Linux
- OV02E10 camera Linux driver
- OVTI02E1 camera sensor
- SLS Lattice USBIO 2ac1:20c9
- Intel MIPI Camera black screen
- v4l2-relayd icamerasrc IPU6
- Dell Latitude 7450 webcam Ubuntu 24.04.5

## Results

The internal camera was confirmed working after a reboot. The user also confirmed repeated switching between the internal Intel camera and an external Microsoft LifeCam in the rebuilt Snapshot application.

The final video path is:

```text
OV02E10 sensor
    │
    ▼
Intel IPU6EPMTL / Intel Camera HAL
    │
    ▼
icamerasrc (GStreamer)
    │
    ▼
v4l2-relayd
    │
    ▼
appsrc → videoconvert → v4l2sink
    │
    ▼
v4l2loopback (/dev/video0, "Intel MIPI Camera")
    │
    ├── PipeWire
    └── V4L2 applications
```

The configured relay output is 1920×1080, NV12, 30 fps.

## Important caveats

- `7.0.14-l1a0b5` is the tested, locally built kernel identifier in this case. Do not assume it is an Ubuntu stock kernel or an officially released upstream version.
- The available source comparison found diagnostic logging additions in `usbio.c` and `i2c-usbio.c`; these additions instrumented the USBIO/I2C path. They were not demonstrated to be functional fixes.
- The targeted comparison found no source changes in `ov02e10.c`, `gpio-usbio.c`, or `drivers/platform/x86/intel/int3472/discrete.c`.
- A read-only ACPI diagnostic read GNVS field `L1A0` as `0x0010`. This is an observation, not proof that the field value caused the original camera failure.
- The PSYS module was present and loaded in the working kernel, but the available evidence does not establish that it is required for this video-capture path.
- The report distinguishes verified working configuration from diagnostic instrumentation and hypotheses. Do not copy every experimental diagnostic modification blindly.
- Secure Boot was enabled on the tested system. The relevant custom kernel modules reported the user's locally enrolled MOK signing certificate as signer.
- Paths containing a specific local username have been replaced with generic paths or variables where practical.

## Hardware and software identification

| Item | Observed value |
|---|---|
| Laptop | Dell Latitude 7450 |
| Distribution | Ubuntu 24.04.5 LTS, Noble |
| Tested kernel | `7.0.14-l1a0b5` |
| Camera sensor ACPI node | `OVTI02E1:00` |
| Sensor | OV02E10 |
| Intel IPU6 PCI ID | `8086:7d19` |
| USBIO bridge USB ID | `2ac1:20c9` |
| USB bridge location | USB `3-5` |
| USBIO I2C adapter | `i2c-16` |
| Relay virtual camera | `/dev/video0`, `Intel MIPI Camera` |
| Relay source | `icamerasrc buffer-count=7` |
| Relay output | NV12, 1920×1080, 30/1 fps |
| Snapshot source package | `gnome-snapshot 46.2-1ubuntu2` |
| Snapshot Cargo metadata | version `46.0.0`, Rust GStreamer `0.22`, GTK4 binding `0.8` |

## Kernel configuration and Secure Boot

The working kernel was built locally from the source tree under the user's home directory and installed as `7.0.14-l1a0b5`. It was configured with a local version suffix and signed modules.

Relevant configuration observed:

```text
CONFIG_MODULE_SIG=y
CONFIG_MODULE_SIG_KEY="certs/MOK-signing.pem"
CONFIG_I2C_USBIO=m
CONFIG_GPIO_USBIO=m
CONFIG_VIDEO_OV02E10=m
CONFIG_VIDEO_INTEL_IPU6=m
```

The installed modules checked during the audit included:

- `usbio.ko`
- `i2c-usbio.ko`
- `gpio-usbio.ko`
- `ov02e10.ko`
- `intel-ipu6.ko`
- `intel-ipu6-isys.ko`
- `intel-ipu6-psys.ko`

The inspected modules had matching `7.0.14-l1a0b5` vermagic and were signed by the local Secure Boot MOK certificate.

The custom kernel was configured as the top-level GRUB entry while retaining fallback kernels:

```bash
GRUB_DEFAULT=0
GRUB_TIMEOUT_STYLE=menu
GRUB_TIMEOUT=10
GRUB_TOP_LEVEL="/boot/vmlinuz-7.0.14-l1a0b5"
```

The system's `/etc/grub.d/10_linux` was verified to support `GRUB_TOP_LEVEL`. This is a machine-specific boot configuration, not a universal instruction. Keep a known-good fallback kernel and verify Secure Boot/MOK enrollment before changing boot configuration.

## USBIO and I2C investigation

The internal sensor is connected through the platform's USBIO bridge. The investigation identified:

- USB bridge `2ac1:20c9`, connected as `3-5`.
- USBIO-backed I2C adapter `i2c-16`.
- ACPI nodes including `OVTI02E1:00`, `INT3472:01`, and `INT3472:0c`.
- GPIO and I2C child drivers associated with the USBIO bridge.

Early logs included sensor probe failures such as `-121` (`Remote I/O`) on an initial register write, as well as ACPI GPIO/dependency warnings. These messages were useful in identifying the area of failure, but the final working state does not establish one single root cause.

### Source comparison findings

The targeted source comparison between the baseline and custom source trees found differences in:

- `drivers/usb/misc/usbio.c`
- `drivers/i2c/busses/i2c-usbio.c`

The differences added diagnostic messages for USBIO error packets, ACPI binding selection/results, I2C descriptor information, and I2C bus configuration. The corresponding diagnostic strings were also found in the installed modules, confirming that the instrumented code was compiled.

The same targeted comparison found no differences in:

- `drivers/media/i2c/ov02e10.c`
- `drivers/gpio/gpio-usbio.c`
- `drivers/platform/x86/intel/int3472/discrete.c`

Do not describe the USBIO/I2C logging as a functional repair. It improved observability.

## ACPI GNVS diagnostic

A read-only ACPI diagnostic was added to inspect the `L1A0` field. The checked field was constrained to a specific SystemMemory region and field offset before reading:

- Region base: `0x51CF3000`
- Region length: `0xDAC`
- Field offset: `0x62A`
- Field width: 16 bits
- Physical address read: `0x51CF362A`

The active kernel logged:

```text
READL1: automatic GNVS diagnostic starting
READL1: L1A0 = 0x0010
READL1: automatic GNVS diagnostic finished
```

The implementation was read-only and guarded by checks on the ACPI region and field metadata. This diagnostic is not part of the final camera data path, and the observed value is not proof of causality. Treat the ACPI changes as an investigative aid, not a required camera fix.

## Camera relay configuration

The persistent relay configuration at `/etc/v4l2-relayd.d/default.conf` was:

```ini
VIDEOSRC=icamerasrc buffer-count=7
FORMAT=NV12
WIDTH=1920
HEIGHT=1080
FRAMERATE=30/1
CARD_LABEL=Intel MIPI Camera
```

The loopback configuration at `/etc/modprobe.d/v4l2loopback.conf` was:

```ini
options v4l2loopback devices=1 exclusive_caps=1 card_label="Intel MIPI Camera"
```

The relay service was enabled and active:

```bash
systemctl enable v4l2-relayd@default.service
systemctl is-enabled v4l2-relayd@default.service
systemctl is-active v4l2-relayd@default.service
```

The relay's effective pipeline was observed as:

```text
icamerasrc buffer-count=7
  → appsrc
  → videoconvert
  → v4l2sink device=/dev/video0
```

The service exposes a conventional V4L2 device to applications which cannot directly use the Intel camera HAL source.

## Camera noise-reduction workaround (`libnr-off.so`)

The working relay service used a small `LD_PRELOAD` library to intercept the Camera HAL function `camera_set_parameters()`. It locates the IPU6EPMTL HAL shared object, resolves the original function and the C++ `Parameters::setNrMode()` method, sets the noise-reduction mode to `0` (OFF), and then calls the original function.

The source is included in [`src/nr-off.c`](src/nr-off.c).

The persistent systemd drop-in was:

`/etc/systemd/system/v4l2-relayd@default.service.d/nr-off.conf`

```ini
[Service]
Environment="LD_PRELOAD=/usr/local/lib/libnr-off.so"
```

The library and source were installed at:

```text
/usr/local/lib/libnr-off.so
/usr/local/src/nr-off.c
```

The relay journal confirmed execution with messages of the form:

```text
[NR-OFF] NR impostato OFF, camera id=0
```

This is a HAL-level workaround, not a kernel driver patch. It is tied to the HAL library and C++ symbol names present on the tested installation. A HAL update could change those symbols and make the shim fail. Check the journal after updates.

## GNOME Snapshot modifications

The installed source directory was named `gnome-snapshot-46.2`, with Debian source metadata `gnome-snapshot 46.2-1ubuntu2`. Its `Cargo.toml` declared version `46.0.0`. The source directory did not contain a Git repository, so no upstream commit hash was established.

The Debian patch series listed `use-vendored-crates.patch`, `fix-meson-build.diff`, and `Disable-clippy-tests.patch`; `patch-aperture.diff` was commented out. The two local Aperture changes described below must not be attributed to the Debian patch series.

### 1. Filter non-user-facing IPU6 `isys` nodes

The device provider was changed to accept only `Video/Source` devices and reject entries whose `api.v4l2.cap.driver` property is `isys`. The filter was applied both to initial device enumeration and to newly added devices.

This removed 48 misleading `isys` entries from the application's camera list, leaving the two usable cameras observed on this system (the Intel relay and the external LifeCam).

Conceptual implementation:

```rust
fn is_camera_device(device: &gst::Device) -> bool {
    if device.device_class() != "Video/Source" {
        return false;
    }

    let is_isys = if let Some(properties) = device.properties() {
        properties
            .get::<String>("api.v4l2.cap.driver")
            .is_ok_and(|driver| driver == "isys")
    } else {
        false
    };

    !is_isys
}
```

The actual local source also applies this predicate in the initial enumeration and `DeviceAdded` handling.

### 2. Recreate the source element when switching cameras

In `aperture/src/camera.rs`, the source element creation path was changed to create a fresh element for the newly selected device rather than reusing the previous element. The observed local code included:

```rust
let device = self.device();
let _ = previous;
create_element(&device)
```

This change was tested by repeatedly switching between the Intel camera and the external LifeCam.

### 3. PipeWire `always-copy` compatibility shim

The GStreamer preload library in [`src/snapshot-copy.c`](src/snapshot-copy.c) intercepts:

- `gst_element_factory_make()`
- `gst_element_factory_create()`
- `gst_element_factory_create_with_properties()`

When the created element is `pipewiresrc`, it sets the `always-copy` property to `TRUE`. The shim was introduced after investigating a PipeWire/GStreamer buffer-lifetime crash in `gst_video_frame_copy_plane`. With the shim enabled, Snapshot was tested successfully.

Build dependencies used in the final build command were GObject, GStreamer and `libdl`:

```bash
gcc -shared -fPIC \
    -o libsnapshot-copy.so \
    src/snapshot-copy.c \
    -l:libgobject-2.0.so.0 \
    -l:libgstreamer-1.0.so.0 \
    -ldl
```

Install the library to `/usr/local/lib/libsnapshot-copy.so` and load it only for the Snapshot process.

### 4. Snapshot launcher and prewarm

The final launcher performed a short V4L2 stream from the relay before starting Snapshot, then set `LD_PRELOAD` for the PipeWire copy shim:

```sh
#!/bin/sh
sg video -c '/usr/bin/v4l2-ctl -d /dev/video0 --stream-mmap=3 --stream-count=30 --stream-to=/dev/null' >/dev/null 2>&1 || true
export LD_PRELOAD=/usr/local/lib/libsnapshot-copy.so
exec /path/to/rebuilt/snapshot "$@"
```

The prewarm was used because the relay-backed Intel camera was more reliable after an initial stream had been opened. The launcher was installed as `~/.local/bin/snapshot-fixed`, and a local desktop entry pointed to it.

The user account was not a member of the `video` group; the launcher used `sg video -c` for the prewarm command. Do not assume the same group membership or device permissions on another installation.

## Reproducible verification checklist

Run these checks after boot and after any kernel, HAL, PipeWire, GStreamer or Snapshot update.

```bash
# Kernel and Secure Boot
uname -r
mokutil --sb-state

# Kernel modules
lsmod | grep -E 'ipu6|usbio|i2c_usbio|gpio_usbio|ov02e10|v4l2loopback'
modinfo usbio | grep -E '^(filename|vermagic|signer):'
modinfo ov02e10 | grep -E '^(filename|vermagic|signer):'

# Relay
systemctl is-enabled v4l2-relayd@default.service
systemctl is-active v4l2-relayd@default.service
systemctl show v4l2-relayd@default.service -p Environment -p DropInPaths

# Virtual camera
v4l2-ctl --list-devices
v4l2-ctl -d /dev/video0 --get-fmt-video

# Stream test (the account needs access to the video group)
sg video -c 'timeout 8s v4l2-ctl -d /dev/video0 --stream-mmap=3 --stream-count=30 --stream-to=/dev/null'

# HAL noise-reduction shim
journalctl -b -u v4l2-relayd@default.service --no-pager | grep '\[NR-OFF\]'

# Snapshot / PipeWire
journalctl --user -b --no-pager | grep -Ei 'snapshot|pipewire|gst_video_frame_copy_plane'
```

A successful stream test and an active relay do not by themselves prove that Snapshot camera switching works. Test both cameras in the application and switch between them repeatedly.

## Troubleshooting observations

| Symptom / log | Interpretation and next check |
|---|---|
| OV02E10 first register write returns `-121` | I2C Remote I/O error observed during early investigation. Check USBIO bridge, I2C adapter, ACPI dependencies and sensor probe logs. |
| `INT3472` GPIO/dependency warnings | Check ACPI GPIO controller availability and regulator/clock dependencies. Do not assume a warning alone explains the failure. |
| Many `isys` devices shown as cameras | These were internal IPU6 pipeline nodes, not useful user-facing cameras in this setup. Apply the provider filter. |
| Snapshot crashes in PipeWire/GStreamer buffer copy | The tested preload shim sets `pipewiresrc always-copy=TRUE`; confirm the crash signature before applying it elsewhere. |
| Intel relay camera initially fails but works after stream open | The tested launcher prewarms `/dev/video0` before Snapshot starts. |
| `[NR-OFF] ERRORE: simbolo non trovato` | HAL ABI/symbol mismatch or HAL library not loaded as expected. Inspect the installed HAL and exported symbols before relying on the shim. |
| Snapshot switches to a camera but shows stale/failed source | The local patch recreates the source element on device change. Verify the patched source is the one actually built and launched. |

## Files in this repository

- `src/nr-off.c` — Camera HAL noise-reduction override.
- `src/snapshot-copy.c` — GStreamer PipeWire `always-copy` shim.
- `config/v4l2-relayd-default.conf` — relay configuration.
- `config/v4l2loopback.conf` — loopback module configuration.
- `config/nr-off.conf` — systemd drop-in.
- `docs/VALIDATION.md` — concise validation and evidence notes.

## Observed camera path, workarounds and diagnostics

The repository records a working configuration, but not every local
modification is established as a prerequisite for every IPU6 system.

### Camera capture path

The observed capture path uses the OV02E10 sensor, Intel IPU6 camera
stack and HAL, `icamerasrc`, `v4l2-relayd` and `v4l2loopback`.
The relay exposes the camera as a conventional V4L2 device.

### Workarounds used by the tested configuration

- `src/nr-off.c` is a userspace Camera HAL shim. It is loaded through
  the systemd drop-in for `v4l2-relayd@default` only; it is not a
  kernel modification or a system-wide preload.
- `src/snapshot-copy.c` is a GStreamer shim used by the Snapshot
  launcher. It sets `pipewiresrc`'s `always-copy` property and is
  scoped to that application process.
- The local GNOME Snapshot patch filters internal IPU6 `isys` nodes
  and recreates the source element when switching cameras.

These workarounds were used and tested on the documented machine.
Their necessity and compatibility on other hardware or software
versions have not been established.

### Diagnostic and investigative changes

The local kernel patch records USBIO logging, an ACPI GNVS read-only
diagnostic and the local PSYS build inclusion. These changes must not
be interpreted as demonstrated repairs for the OV02E10 sensor or as
universal camera requirements. The observed `L1A0` value and the
presence of PSYS do not establish causality.

See [GNOME Snapshot patch provenance](docs/SNAPSHOT-PATCHES.md)
and [local kernel changes](docs/KERNEL-CUSTOM-PATCHES.md) for the
exact patch contents, scope and validation notes.
## Related reports

See [RELATED-REPORTS.md](docs/RELATED-REPORTS.md) for external reports covering USBIO/ACPI, OV02E10, GNOME Snapshot, PipeWire and GStreamer issues.

## AI assistance, verification and limitations

### AI assistance and authorship

This repository was developed with substantial assistance from
OpenAI ChatGPT. ChatGPT contributed extensively to the technical
investigation, analysis of diagnostic logs and source code, development
and review of local code and patches, troubleshooting scripts, and
preparation of the documentation.

The repository owner provided the test hardware and diagnostic
outputs, executed the commands, made decisions about which changes
to apply, and verified the observed working configuration.

The owner does not claim to have independently designed or
expert-reviewed every technical implementation detail. The repository
is an account of a collaborative, AI-assisted troubleshooting process,
not a claim of independent professional kernel or camera-driver
development.

### Verification scope

The reported working configuration was observed on one Dell Latitude
7450 with the specific hardware, firmware, Ubuntu release, kernel,
Camera HAL and userspace components documented in this repository.

Successful operation on this machine does not establish compatibility
with other Latitude 7450 revisions, other IPU6 laptops, different
sensors, kernels, firmware versions or software combinations.

AI-generated suggestions and code can contain errors or omit relevant
hardware-specific considerations. The included patches, scripts and
diagnostic interpretations should therefore be reviewed rather than
treated as authoritative or universally applicable instructions.

### Risks and warranty

Some procedures documented here modify kernel sources, build or install
software, change system services, or alter camera configuration.
Applying them on another system may cause camera failure, software
instability, boot problems or other unintended effects.

Users are responsible for reviewing commands, understanding their
effects, keeping backups and retaining a known-good recovery or boot
option before making system-level changes.

The repository is provided "AS IS", without a guarantee that its
instructions or code will work on another system. No ongoing technical
support or compatibility guarantee is offered. See the repository
licence for the applicable warranty disclaimer.

## Credits and upstreaming

This is a device-specific configuration documented with substantial assistance from OpenAI ChatGPT. It is not an official Dell, Canonical, Intel or GNOME solution.

Before submitting upstream bug reports, reduce the issue to the smallest relevant component and include sanitized logs, exact hardware IDs, kernel version, module versions and reproduction steps. Do not publish private serial numbers, machine UUIDs, account names, personal paths, full ACPI tables or unrelated diagnostic data.

## License

The documentation and original helper code in this repository are offered under the MIT License. This does not relicense GNOME Snapshot, Linux, Intel camera HAL components, GStreamer, PipeWire or other third-party software. Their original licenses remain applicable.
