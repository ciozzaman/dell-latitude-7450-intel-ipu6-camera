# Related reports and external references

This page collects reports from other users describing problems
related to Intel IPU6 MIPI cameras, the Lattice USBIO bridge,
OV02E10, GNOME Snapshot, PipeWire and v4l2-relayd.

These reports are independent observations. Similar symptoms do
not necessarily imply identical root causes. Kernel versions,
Ubuntu releases, hardware revisions and driver variants matter.

## 1. Dell Latitude 7450, OV02E10 and USBIO

### Ubuntu Bug 2154140 - USBIO MTL-CVF ACPI binding

https://bugs.launchpad.net/ubuntu/+source/linux/+bug/2154140

The original Launchpad report concerns Ubuntu 26.04 and a
Latitude 7450 using the SLS Lattice USBIO bridge (2ac1:20c9),
Intel IPU6 and the OV02E10 sensor.

It describes missing associations between USBIO auxiliary devices
and ACPI nodes INTC10D1 (GPIO) and INTC10D2 (I2C). The INT3472
camera power controller consequently cannot resolve the GPIO
provider.

A separate report in the same discussion independently reproduced
related symptoms on Ubuntu 24.04.5 with kernel 7.0.0-38:

https://www.mail-archive.com/ubuntu-bugs@lists.ubuntu.com/msg6317589.html

The proposed USBIO ACPI-binding patch in this discussion is
distinct from this repository's local kernel diagnostics patch.
Do not apply it without checking the exact kernel and driver
source versions.

### Ubuntu Bug 2161320 - OV02E10 sensor probe failure / black frames

https://www.mail-archive.com/ubuntu-bugs@lists.ubuntu.com/msg6294820.html

Another Latitude 7450 report describes a detected virtual
/dev/video0 device that produces black frames. The logs include
INT3472 GPIO lookup failures, USBIO errors and OV02E10 sensor
probe failures.

This is useful when distinguishing successful creation of a
virtual V4L2 device from successful sensor initialization and
actual image capture.

### Ubuntu Bug 2171056 - USBIO DKMS and INTC10D1 on Ubuntu 26.04

https://www.mail-archive.com/ubuntu-bugs@lists.ubuntu.com/msg6323705.html

This report describes a Latitude 7450 with OV02E10 on Ubuntu
26.04.1. It identifies a USBIO DKMS GPIO driver that does not
match INTC10D1, followed by further GPIO-type problems.

This is a release- and driver-specific report, not evidence that
the same failure affects every Ubuntu 24.04 installation.

## 2. GNOME Snapshot, PipeWire and buffer handling

### Ubuntu Bug 2076315 - Snapshot with v4l2-relayd/v4l2loopback

https://bugs.launchpad.net/oem-priority/+bug/2076315

This report describes GNOME Snapshot crashing while GStreamer
processes PipeWire buffers, including failures in
gst_video_frame_copy_plane().

The proposed Noble workaround forces pipewiresrc to use
always-copy=true, changing how buffers are copied and handled
by the GStreamer pipeline.

This is directly relevant to the buffer-copy workaround documented
in this repository's src/snapshot-copy.c. The implementation
mechanisms differ, but the relevant GStreamer property and
underlying buffer-handling issue match.

## 3. Image quality and temporal noise reduction

### Dell Community - Excessive TNR / ghosting on OV02E10

https://www.dell.com/community/en/conversations/linux-general/poor-image-quality-ghostingexcessive-tnr-on-ipu6-webcam-ubuntu-2404-meteor-lake/693919bd72c11a30abeae544

A Latitude 7450 owner reports severe ghosting and blur caused
by aggressive Temporal Noise Reduction on the OV02E10 camera
under Ubuntu 24.04.

This is relevant to the local Camera HAL NR-OFF workaround
(src/nr-off.c). The external report is unresolved and does not
independently validate this repository's implementation.

## 4. Related IPU6 and GStreamer reports

### Dell Precision 5690 - v4l2-relayd and GStreamer

https://www.dell.com/community/en/conversations/linux-general/dell-precision-5690-camera-not-working-on-ubuntu-2404-v4l2-relayd-gstreamer-1242-incompatibility/698e1904763b490bb7b35fcc

This report describes a different Dell model with an Intel IPU6
camera and a failure involving v4l2-relayd 0.1.2 and GStreamer
1.24.2. It includes a direct icamerasrc test to distinguish
camera capture from relay pipeline failures.

It is a related software-stack report, not a Latitude 7450
OV02E10-specific diagnosis.

### Ubuntu Community - Latitude 7450, PipeWire and Cheese

https://discourse.ubuntu.com/t/cheese-throws-pipewire-error-mipi-camera-not-working-on-ubuntu-22-04-dell-latitude-7450/73672

A Latitude 7450 owner reports a PipeWire/GStreamer
not-negotiated error with Cheese. The report concerns Ubuntu
22.04 and does not establish the same root cause as the issues
documented here.

## 5. Independent implementation reference

### achrafsoltani/ipu6-camera

https://github.com/achrafsoltani/ipu6-camera

An independent implementation for Meteor Lake laptops using
Intel IPU6 and the Lattice USB-IO bridge. It documents the
Camera HAL, icamerasrc, USBIO drivers, PSYS and virtual V4L2
architecture.

Its tested hardware includes a ThinkPad X1 Carbon Gen 12 with
OV08F40, so it should be treated as an architectural reference,
not as an OV02E10-specific installation guide.

## Notes for readers

- Always compare the exact laptop model, sensor, kernel, Ubuntu
  release and USBIO driver variant before applying a workaround.
- A detected /dev/video device does not prove that the physical
  sensor has initialized or that captured frames contain images.
- The reports above are references, not instructions to combine
  patches from different projects.
- The local patches in this repository are documented separately
  in SNAPSHOT-PATCHES.md and KERNEL-CUSTOM-PATCHES.md.
