# GNOME Snapshot 46.2 - Local camera fixes

## Source provenance

The local changes were compared against the original GNOME Snapshot 46.2 source archive.

- Archive: gnome-snapshot_46.2.orig.tar.bz2
- SHA256: 5cd73263f546b751f6fafb89d24ac1056d366490a0a52e99711aee5eb7a4e6e1

## Included patch

File: patches/gnome-snapshot-46.2-local-camera-fixes.patch

The patch contains two local changes:

1. aperture/src/camera.rs:
   Recreates the GStreamer source element when selecting a camera instead of attempting to reconfigure the previous element.

2. aperture/src/device_provider.rs:
   Excludes V4L2 devices whose api.v4l2.cap.driver property is isys, during initial enumeration and dynamic device addition.

## Validation

The patch was tested against a clean extraction of the original source:

    patch --dry-run -p1 < patches/gnome-snapshot-46.2-local-camera-fixes.patch

Both files passed the dry-run validation.

## Apply

From the root of a clean GNOME Snapshot 46.2 source tree:

    patch -p1 < /path/to/gnome-snapshot-46.2-local-camera-fixes.patch

These are local modifications tested on a Dell Latitude 7450. They are not claimed to be upstream GNOME changes.
